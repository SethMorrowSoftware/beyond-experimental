/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

/* Printing in a web standalone.
 *
 * A page cannot talk to a printer: it can only ask the browser to print a
 * document, and the browser's print dialog then lets the user pick the
 * printer, the copies and the pages, or save the document as a PDF. So the
 * web engine draws each page that a stack prints as a picture, at 300 dots
 * an inch, as the desktop engine draws a card on the screen, and when
 * printing closes, the browser prints the pictures, one a page, on paper
 * of the size and orientation that the print properties say
 * (em-printer.js). The engine waits until the browser has them, as a
 * desktop engine waits until the system has its pages. It has no dialog of
 * its own to show before that, so answer printer, answer page setup and
 * open printing with dialog go on as if the user clicked OK, and the
 * browser's dialog opens when printing closes.
 *
 * open printing to pdf, and printing with the printerOutput set to
 * "file:<path>", write the pages to that file as a PDF instead, with the
 * anchors, links and bookmarks that print anchor, print link and print
 * bookmark make. Its pages are the same pictures, where a desktop engine's
 * PDF has the text and shapes themselves. A file written under /downloads
 * goes to the user as a download (em-filehandle.cpp), and ask file returns
 * a path there. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "oxtio.h"

#include "globals.h"
#include "engine-settings.h"
#include "uidc.h"
#include "context.h"
#include "graphicscontext.h"
#include "printer.h"

#include "em-printer.h"
#include "em-printer-pdf.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <strings.h>
#include <algorithm>
#include <string>
#include <vector>

/* These functions are implemented in JavaScript (em-printer.js) */
extern "C" bool OXTEmscriptenPrinterUsesLetter(void);
extern "C" uint32_t OXTEmscriptenPrintJobBegin(const unichar_t *p_title, size_t p_title_length);
extern "C" bool OXTEmscriptenPrintJobAddPage(uint32_t p_job, const uint8_t *p_rgba, uint32_t p_width, uint32_t p_height, double p_width_pt, double p_height_pt);
extern "C" void OXTEmscriptenPrintJobEnd(uint32_t p_job);
extern "C" bool OXTEmscriptenPrintJobIsPrinting(uint32_t p_job);
extern "C" bool OXTEmscriptenPrintJobFailed(uint32_t p_job);
extern "C" void OXTEmscriptenPrintJobRelease(uint32_t p_job);

/* A page's picture has 300 dots an inch, unless that is more pixels than
 * a browser's canvas can have (Safari's limit is 16.7 million), so paper
 * bigger than 11 by 17 inches gets fewer */
static const double kOXTEmscriptenPrintResolution = 300.0;
static const double kOXTEmscriptenPrintMaxPixels = 16000000.0;
static const double kOXTEmscriptenPrintMaxSide = 16384.0;

/* A4 paper, in points (the default paper, unless the browser's language is
 * of a country that uses US Letter) */
static const int32_t kOXTEmscriptenPrintA4Width = 595;
static const int32_t kOXTEmscriptenPrintA4Height = 842;

/* ================================================================
 * The printer's device: a print job
 * ================================================================ */

class OXTEmscriptenPrinterDevice: public OXTPrinterDevice
{
public:
	OXTEmscriptenPrinterDevice(OXTPrinter *p_printer);
	virtual ~OXTEmscriptenPrinterDevice(void);

	/* Starts the job: with <p_pdf_path> nil, the browser prints its pages,
	 * or else they go to that file as a PDF, with <p_pdf_info> */
	OXTPrinterResult Start(OXTStringRef p_title, OXTStringRef p_pdf_path, OXTArrayRef p_pdf_info);

	/* Ends the job: the browser prints its pages, or the PDF is written */
	OXTPrinterResult Finish(void);

	virtual const char *Error(void) const;
	virtual OXTPrinterResult Cancel(void);
	virtual OXTPrinterResult Show(void);
	virtual OXTPrinterResult Begin(const OXTPrinterRectangle &p_src_rect, const OXTPrinterRectangle &p_dst_rect, OXTContext *&r_context);
	virtual OXTPrinterResult End(OXTContext *p_context);
	virtual OXTPrinterResult Anchor(const char *p_name, double p_x, double p_y);
	virtual OXTPrinterResult Link(const char *p_destination, const OXTPrinterRectangle &p_area, OXTPrinterLinkType p_type);
	virtual OXTPrinterResult Bookmark(const char *p_title, double p_x, double p_y, int p_depth, bool p_closed);

private:
	OXTPrinterResult GetState(void) const;
	OXTPrinterResult Fail(void);

	bool StartPage(void);
	bool EndPage(void);
	void DropPage(void);

	/* A point of the page (the units of its rectangle, from its top left)
	 * in the PDF's points, from its bottom left */
	double PageX(double p_x) const;
	double PageY(double p_y) const;

	OXTPrinter *m_printer;

	/* The browser's job, or the PDF */
	uint32_t m_job;
	OXTEmscriptenPDFWriter *m_pdf;
	OXTStringRef m_pdf_path;
	OXTArrayRef m_pdf_info;

	bool m_cancelled;
	bool m_failed;

	/* The page being drawn: its picture, and its paper in points */
	bool m_page_started;
	uint8_t *m_page_pixels;
	uint32_t m_page_width;
	uint32_t m_page_height;
	OXTGContextRef m_page_context;
	double m_page_width_pt;
	double m_page_height_pt;
	double m_page_scale;
};

OXTEmscriptenPrinterDevice::OXTEmscriptenPrinterDevice(OXTPrinter *p_printer)
	: m_printer(p_printer),
	  m_job(0), m_pdf(nullptr), m_pdf_path(nil), m_pdf_info(nil),
	  m_cancelled(false), m_failed(false),
	  m_page_started(false), m_page_pixels(nullptr), m_page_width(0), m_page_height(0),
	  m_page_context(nil), m_page_width_pt(0), m_page_height_pt(0), m_page_scale(1)
{
}

OXTEmscriptenPrinterDevice::~OXTEmscriptenPrinterDevice(void)
{
	DropPage();
	if (m_job != 0)
	{
		OXTEmscriptenPrintJobRelease(m_job);
	}
	delete m_pdf;
	OXTValueRelease(m_pdf_path);
	OXTValueRelease(m_pdf_info);
}

OXTPrinterResult
OXTEmscriptenPrinterDevice::Start(OXTStringRef p_title, OXTStringRef p_pdf_path, OXTArrayRef p_pdf_info)
{
	if (p_pdf_path != nil)
	{
		m_pdf_path = OXTValueRetain(p_pdf_path);
		if (p_pdf_info != nil)
		{
			m_pdf_info = OXTValueRetain(p_pdf_info);
		}
		m_pdf = new (nothrow) OXTEmscriptenPDFWriter;
		if (m_pdf == nullptr)
		{
			return Fail();
		}
		return PRINTER_RESULT_SUCCESS;
	}

	OXTAutoStringRefAsUTF16String t_title;
	if (!t_title.Lock(p_title != nil ? p_title : kOXTEmptyString))
	{
		return Fail();
	}
	m_job = OXTEmscriptenPrintJobBegin(t_title.Ptr(), t_title.Size());
	if (m_job == 0)
	{
		return Fail();
	}
	return PRINTER_RESULT_SUCCESS;
}

OXTPrinterResult
OXTEmscriptenPrinterDevice::Finish(void)
{
	OXTPrinterResult t_result = GetState();

	/* The last page, which no print break ended */
	if (t_result == PRINTER_RESULT_SUCCESS && m_page_started && !EndPage())
	{
		t_result = Fail();
	}

	if (m_pdf != nullptr)
	{
		/* A PDF has a page, if only a blank one, as the desktop's has */
		if (t_result == PRINTER_RESULT_SUCCESS && m_pdf->GetPageCount() == 0 &&
		    (!StartPage() || !EndPage()))
		{
			t_result = Fail();
		}
		if (t_result == PRINTER_RESULT_SUCCESS && !m_pdf->Close(m_pdf_path, m_pdf_info))
		{
			t_result = Fail();
		}
	}
	else if (m_job != 0 && t_result == PRINTER_RESULT_SUCCESS)
	{
		/* The browser gets the pages once it has made their pictures into
		 * files, and prints them. The engine waits until it has, running
		 * no messages meanwhile, as when the system takes a desktop
		 * engine's pages (a handler that the page calls cannot wait: the
		 * pages print when they can). */
		OXTEmscriptenPrintJobEnd(m_job);
		while (!OXTEngineIsQuitting() && OXTEmscriptenPrintJobIsPrinting(m_job))
		{
			if (OXTscreen->wait(60.0, False, True))
			{
				break;
			}
		}
		if (OXTEmscriptenPrintJobFailed(m_job))
		{
			t_result = Fail();
		}
	}

	if (m_job != 0)
	{
		OXTEmscriptenPrintJobRelease(m_job);
		m_job = 0;
	}
	DropPage();
	return t_result;
}

const char *
OXTEmscriptenPrinterDevice::Error(void) const
{
	return m_failed ? "printing failed" : nullptr;
}

OXTPrinterResult
OXTEmscriptenPrinterDevice::GetState(void) const
{
	if (m_cancelled)
	{
		return PRINTER_RESULT_CANCEL;
	}
	if (m_failed)
	{
		return PRINTER_RESULT_ERROR;
	}
	return PRINTER_RESULT_SUCCESS;
}

OXTPrinterResult
OXTEmscriptenPrinterDevice::Fail(void)
{
	m_failed = true;
	return PRINTER_RESULT_ERROR;
}

/* Cancelling forgets the pages: none print, and no PDF is written */
OXTPrinterResult
OXTEmscriptenPrinterDevice::Cancel(void)
{
	OXTPrinterResult t_state = GetState();
	if (t_state != PRINTER_RESULT_SUCCESS)
	{
		return t_state;
	}
	m_cancelled = true;
	DropPage();
	if (m_job != 0)
	{
		OXTEmscriptenPrintJobRelease(m_job);
		m_job = 0;
	}
	delete m_pdf;
	m_pdf = nullptr;
	return PRINTER_RESULT_CANCEL;
}

OXTPrinterResult
OXTEmscriptenPrinterDevice::Show(void)
{
	OXTPrinterResult t_state = GetState();
	if (t_state != PRINTER_RESULT_SUCCESS)
	{
		return t_state;
	}
	if (!m_page_started && !StartPage())
	{
		return Fail();
	}
	if (!EndPage())
	{
		return Fail();
	}
	return PRINTER_RESULT_SUCCESS;
}

/* The context draws on the page's picture: the source rectangle (of the
 * card) maps to the destination rectangle (of the page), which clips it */
OXTPrinterResult
OXTEmscriptenPrinterDevice::Begin(const OXTPrinterRectangle &p_src_rect, const OXTPrinterRectangle &p_dst_rect, OXTContext *&r_context)
{
	r_context = nullptr;
	OXTPrinterResult t_state = GetState();
	if (t_state != PRINTER_RESULT_SUCCESS)
	{
		return t_state;
	}
	if (!m_page_started && !StartPage())
	{
		return Fail();
	}

	double t_src_width = p_src_rect.right - p_src_rect.left;
	double t_src_height = p_src_rect.bottom - p_src_rect.top;
	double t_dst_width = p_dst_rect.right - p_dst_rect.left;
	double t_dst_height = p_dst_rect.bottom - p_dst_rect.top;

	OXTGContextSave(m_page_context);
	/* The page's units in pixels */
	OXTGContextScaleCTM(m_page_context, m_page_width / (m_page_width_pt / m_page_scale),
	                   m_page_height / (m_page_height_pt / m_page_scale));
	OXTGContextClipToRect(m_page_context, OXTGRectangleMake(p_dst_rect.left, p_dst_rect.top, t_dst_width, t_dst_height));
	OXTGContextTranslateCTM(m_page_context, p_dst_rect.left, p_dst_rect.top);
	OXTGContextScaleCTM(m_page_context, t_src_width > 0 ? t_dst_width / t_src_width : 1,
	                   t_src_height > 0 ? t_dst_height / t_src_height : 1);
	OXTGContextTranslateCTM(m_page_context, -p_src_rect.left, -p_src_rect.top);

	r_context = new (nothrow) OXTGraphicsContext(m_page_context);
	if (r_context == nullptr)
	{
		OXTGContextRestore(m_page_context);
		return Fail();
	}
	return PRINTER_RESULT_SUCCESS;
}

OXTPrinterResult
OXTEmscriptenPrinterDevice::End(OXTContext *p_context)
{
	if (p_context != nullptr)
	{
		delete p_context;
		if (m_page_context != nil)
		{
			OXTGContextRestore(m_page_context);
		}
	}
	return GetState();
}

double
OXTEmscriptenPrinterDevice::PageX(double p_x) const
{
	return p_x * m_page_scale;
}

double
OXTEmscriptenPrinterDevice::PageY(double p_y) const
{
	return m_page_height_pt - p_y * m_page_scale;
}

/* Anchors, links and bookmarks are a PDF's: a printer has none */
OXTPrinterResult
OXTEmscriptenPrinterDevice::Anchor(const char *p_name, double p_x, double p_y)
{
	OXTPrinterResult t_state = GetState();
	if (t_state != PRINTER_RESULT_SUCCESS || m_pdf == nullptr)
	{
		return t_state;
	}
	if (!m_page_started && !StartPage())
	{
		return Fail();
	}
	m_pdf->AddAnchor(p_name, PageX(p_x), PageY(p_y));
	return PRINTER_RESULT_SUCCESS;
}

/* A link of no type is to a URI if its destination starts with a scheme
 * (letters and a colon), or else to an anchor, as on the desktop */
OXTPrinterResult
OXTEmscriptenPrinterDevice::Link(const char *p_destination, const OXTPrinterRectangle &p_area, OXTPrinterLinkType p_type)
{
	OXTPrinterResult t_state = GetState();
	if (t_state != PRINTER_RESULT_SUCCESS || m_pdf == nullptr)
	{
		return t_state;
	}
	if (!m_page_started && !StartPage())
	{
		return Fail();
	}

	if (p_type == kOXTPrinterLinkUnspecified)
	{
		const char *t_char = p_destination;
		while ((*t_char >= 'a' && *t_char <= 'z') || (*t_char >= 'A' && *t_char <= 'Z'))
		{
			t_char++;
		}
		p_type = (*t_char == ':' && t_char != p_destination) ? kOXTPrinterLinkURI : kOXTPrinterLinkAnchor;
	}
	m_pdf->AddLink(p_destination, p_type == kOXTPrinterLinkURI, PageX(p_area.left), PageY(p_area.bottom),
	               PageX(p_area.right), PageY(p_area.top));
	return PRINTER_RESULT_SUCCESS;
}

OXTPrinterResult
OXTEmscriptenPrinterDevice::Bookmark(const char *p_title, double p_x, double p_y, int p_depth, bool p_closed)
{
	OXTPrinterResult t_state = GetState();
	if (t_state != PRINTER_RESULT_SUCCESS || m_pdf == nullptr)
	{
		return t_state;
	}
	if (!m_page_started && !StartPage())
	{
		return Fail();
	}
	m_pdf->AddBookmark(p_title, PageX(p_x), PageY(p_y), p_depth > 0 ? uint32_t(p_depth) : 0, p_closed);
	return PRINTER_RESULT_SUCCESS;
}

/* A page is white paper of the size and orientation that the printer has
 * when it starts */
bool
OXTEmscriptenPrinterDevice::StartPage(void)
{
	OXTPrinterOrientation t_orientation = m_printer->GetPageOrientation();
	if (t_orientation == PRINTER_ORIENTATION_LANDSCAPE || t_orientation == PRINTER_ORIENTATION_REVERSE_LANDSCAPE)
	{
		m_page_width_pt = m_printer->GetPageHeight();
		m_page_height_pt = m_printer->GetPageWidth();
	}
	else
	{
		m_page_width_pt = m_printer->GetPageWidth();
		m_page_height_pt = m_printer->GetPageHeight();
	}
	m_page_scale = m_printer->GetPageScale();
	if (m_page_width_pt < 1 || m_page_height_pt < 1 || !(m_page_scale > 0))
	{
		return false;
	}

	double t_resolution = kOXTEmscriptenPrintResolution / 72.0;
	t_resolution = std::min(t_resolution, sqrt(kOXTEmscriptenPrintMaxPixels / (m_page_width_pt * m_page_height_pt)));
	t_resolution = std::min(t_resolution, kOXTEmscriptenPrintMaxSide / std::max(m_page_width_pt, m_page_height_pt));
	m_page_width = std::max(uint32_t(1), uint32_t(round(m_page_width_pt * t_resolution)));
	m_page_height = std::max(uint32_t(1), uint32_t(round(m_page_height_pt * t_resolution)));

	size_t t_size = size_t(m_page_width) * m_page_height * 4;
	m_page_pixels = static_cast<uint8_t *>(malloc(t_size));
	if (m_page_pixels == nullptr)
	{
		return false;
	}
	memset(m_page_pixels, 0xFF, t_size);
	if (!OXTGContextCreateWithPixels(m_page_width, m_page_height, m_page_width * 4, m_page_pixels, true, m_page_context))
	{
		DropPage();
		return false;
	}

	m_page_started = true;
	return true;
}

/* The page's picture, on white where it is not opaque, goes to the
 * browser or into the PDF */
bool
OXTEmscriptenPrinterDevice::EndPage(void)
{
	uint8_t *t_pixel = m_page_pixels;
	uint8_t *t_end = m_page_pixels + size_t(m_page_width) * m_page_height * 4;
	for (; t_pixel < t_end; t_pixel += 4)
	{
		/* The colours are premultiplied by the alpha, which is last */
		uint8_t t_white = 255 - t_pixel[3];
		if (t_white != 0)
		{
			t_pixel[0] += t_white;
			t_pixel[1] += t_white;
			t_pixel[2] += t_white;
			t_pixel[3] = 255;
		}
	}

	bool t_success;
	if (m_pdf != nullptr)
	{
		t_success = m_pdf->AddPage(m_page_pixels, m_page_width, m_page_height, m_page_width_pt, m_page_height_pt);
	}
	else
	{
		t_success = OXTEmscriptenPrintJobAddPage(m_job, m_page_pixels, m_page_width, m_page_height,
		                                        m_page_width_pt, m_page_height_pt);
	}

	DropPage();
	return t_success;
}

void
OXTEmscriptenPrinterDevice::DropPage(void)
{
	if (m_page_context != nil)
	{
		OXTGContextRelease(m_page_context);
		m_page_context = nil;
	}
	free(m_page_pixels);
	m_page_pixels = nullptr;
	m_page_started = false;
}

/* ================================================================
 * The printer
 * ================================================================ */

class OXTEmscriptenPrinter: public OXTPrinter
{
public:
	/* The browser's printer has no name; the printer of open printing to
	 * pdf is called "pdf", as on the desktop, and has the options */
	OXTEmscriptenPrinter(OXTStringRef p_name, OXTArrayRef p_pdf_info);
	virtual ~OXTEmscriptenPrinter(void);

protected:
	virtual void DoInitialize(void);
	virtual void DoFinalize(void);
	virtual bool DoReset(OXTStringRef p_name);
	virtual bool DoResetSettings(OXTDataRef p_settings);
	virtual bool DoFetchName(OXTStringRef& r_name);
	virtual void DoFetchSettings(void *&r_buffer, uint4 &r_length);
	virtual void DoResync(void);
	virtual OXTPrinterDialogResult DoPrinterSetup(bool p_window_modal, Window p_owner);
	virtual OXTPrinterDialogResult DoPageSetup(bool p_window_modal, Window p_owner);
	virtual OXTPrinterResult DoBeginPrint(OXTStringRef p_document, OXTPrinterDevice *&r_device);
	virtual OXTPrinterResult DoEndPrint(OXTPrinterDevice *p_device);

private:
	void ResetPaper(void);

	OXTStringRef m_name;
	OXTArrayRef m_pdf_info;
};

OXTEmscriptenPrinter::OXTEmscriptenPrinter(OXTStringRef p_name, OXTArrayRef p_pdf_info)
	: m_name(OXTValueRetain(p_name)), m_pdf_info(nil)
{
	if (p_pdf_info != nil)
	{
		m_pdf_info = OXTValueRetain(p_pdf_info);
	}
}

OXTEmscriptenPrinter::~OXTEmscriptenPrinter(void)
{
	/* The printer of open printing to pdf lasts as long as its print loop
	 * (exec-printing.cpp); finalizing twice does no harm */
	Finalize();
	OXTValueRelease(m_pdf_info);
	OXTValueRelease(m_name);
}

/* The paper is the browser's language's country's, as on the desktop it
 * is the default printer's: US Letter, which the printer starts with, in
 * the countries that use it, or else A4 */
void
OXTEmscriptenPrinter::ResetPaper(void)
{
	if (OXTEmscriptenPrinterUsesLetter())
	{
		SetPageSize(PRINTER_DEFAULT_PAGE_WIDTH, PRINTER_DEFAULT_PAGE_HEIGHT);
	}
	else
	{
		SetPageSize(kOXTEmscriptenPrintA4Width, kOXTEmscriptenPrintA4Height);
	}
}

void
OXTEmscriptenPrinter::DoInitialize(void)
{
	if (m_pdf_info == nil && OXTStringIsEmpty(m_name))
	{
		ResetPaper();
	}
}

void
OXTEmscriptenPrinter::DoFinalize(void)
{
}

/* The browser's printer is the only one: setting the printerName to empty
 * resets it, and any other name is unknown */
bool
OXTEmscriptenPrinter::DoReset(OXTStringRef p_name)
{
	if (p_name != nil && !OXTStringIsEmpty(p_name))
	{
		return OXTStringIsEqualTo(p_name, m_name, kOXTCompareCaseless);
	}
	ResetPaper();
	return true;
}

/* It has no settings of its own (the printerSettings is empty) */
bool
OXTEmscriptenPrinter::DoResetSettings(OXTDataRef p_settings)
{
	return OXTDataIsEmpty(p_settings);
}

bool
OXTEmscriptenPrinter::DoFetchName(OXTStringRef& r_name)
{
	return OXTStringCopy(m_name, r_name);
}

void
OXTEmscriptenPrinter::DoFetchSettings(void *&r_buffer, uint4 &r_length)
{
	r_buffer = nullptr;
	r_length = 0;
}

/* It prints the whole page, in colour: the copies, collating and two sides
 * are the browser dialog's to choose */
void
OXTEmscriptenPrinter::DoResync(void)
{
	SetDeviceRectangle(GetPageRectangle());
	SetDeviceFeatures(PRINTER_FEATURE_COLOR);
	m_resync = false;
}

/* The browser's print dialog opens when the pages print */
OXTPrinterDialogResult
OXTEmscriptenPrinter::DoPrinterSetup(bool p_window_modal, Window p_owner)
{
	return PRINTER_DIALOG_RESULT_OKAY;
}

OXTPrinterDialogResult
OXTEmscriptenPrinter::DoPageSetup(bool p_window_modal, Window p_owner)
{
	return PRINTER_DIALOG_RESULT_OKAY;
}

OXTPrinterResult
OXTEmscriptenPrinter::DoBeginPrint(OXTStringRef p_document, OXTPrinterDevice *&r_device)
{
	OXTEmscriptenPrinterDevice *t_device = new (nothrow) OXTEmscriptenPrinterDevice(this);
	if (t_device == nullptr)
	{
		return PRINTER_RESULT_ERROR;
	}
	r_device = t_device;

	/* The printerOutput "file:<path>" (or open printing to pdf) writes a
	 * PDF; "device" and "preview" print, as the browser's dialog previews
	 * the pages */
	OXTAutoStringRef t_path;
	if (GetDeviceOutputType() == PRINTER_OUTPUT_FILE)
	{
		const char *t_location = GetDeviceOutputLocation();
		if (t_location == nullptr || *t_location == '\0' ||
		    !OXTStringCreateWithBytes(reinterpret_cast<const byte_t *>(t_location), strlen(t_location),
		                             kOXTStringEncodingUTF8, false, &t_path))
		{
			return PRINTER_RESULT_ERROR;
		}
	}

	return t_device->Start(p_document, *t_path, m_pdf_info);
}

OXTPrinterResult
OXTEmscriptenPrinter::DoEndPrint(OXTPrinterDevice *p_device)
{
	OXTEmscriptenPrinterDevice *t_device = static_cast<OXTEmscriptenPrinterDevice *>(p_device);
	OXTPrinterResult t_result = t_device->Finish();
	delete t_device;
	return t_result;
}

/* ================================================================
 * Creating the printers
 * ================================================================ */

OXTPrinter *
OXTEmscriptenPrinterCreate(void)
{
	return new (nothrow) OXTEmscriptenPrinter(kOXTEmptyString, nil);
}

/* As MCCustomPrinterCreate() makes the desktop's (customprinter.cpp) */
bool
OXTEmscriptenPDFPrinterCreate(OXTStringRef p_filename, OXTArrayRef p_options, OXTPrinter *&r_printer)
{
	if (p_filename == nil || OXTStringIsEmpty(p_filename))
	{
		return false;
	}

	OXTAutoArrayRef t_options;
	if (p_options != nil)
	{
		t_options = OXTValueRetain(p_options);
	}
	else
	{
		t_options = OXTValueRetain(kOXTEmptyArray);
	}

	OXTEmscriptenPrinter *t_printer = new (nothrow) OXTEmscriptenPrinter(OXTSTR("pdf"), *t_options);
	if (t_printer == nullptr)
	{
		return false;
	}

	t_printer->Initialize();
	t_printer->SetDeviceOutput(PRINTER_OUTPUT_FILE, p_filename);
	OXTPrinter *t_current = OXTPrintingGetPrinter();
	t_printer->SetPageSize(t_current->GetPageWidth(), t_current->GetPageHeight());
	t_printer->SetPageOrientation(t_current->GetPageOrientation());
	t_printer->SetPageMargins(t_current->GetPageLeftMargin(), t_current->GetPageTopMargin(),
	                          t_current->GetPageRightMargin(), t_current->GetPageBottomMargin());
	t_printer->SetPageScale(t_current->GetPageScale());
	t_printer->SetLayoutShowBorders(t_current->GetLayoutShowBorders());
	t_printer->SetLayoutSpacing(t_current->GetLayoutRowSpacing(), t_current->GetLayoutColumnSpacing());
	t_printer->SetLayoutRowsFirst(t_current->GetLayoutRowsFirst());
	t_printer->SetLayoutScale(t_current->GetLayoutScale());
	t_printer->SetDeviceRectangle(t_printer->GetPageRectangle());

	r_printer = t_printer;
	return true;
}
