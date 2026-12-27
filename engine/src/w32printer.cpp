/* Copyright (C) 2003-2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

// The printers of Windows: their settings, their dialogs and their jobs. What Windows
// says of a printer is in w32printer-info.cpp, and the drawing in
// w32printer-drawing.cpp.

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "dispatch.h"
#include "image.h"
#include "stack.h"
#include "util.h"
#include "globals.h"
#include "printer.h"
#include "stacklst.h"

#include "w32dc.h"
#include "w32printer.h"
#include "w32printer-info.h"
#include "w32printer-drawing.h"

///////////////////////////////////////////////////////////////////////////////

// OXT-Beyond: what FetchDialogData has made for a dialog that was cancelled
static void WindowsFreeDialogData(HGLOBAL p_devmode_handle, HGLOBAL p_devnames_handle)
{
	if (p_devmode_handle != NULL)
		GlobalFree(p_devmode_handle);
	if (p_devnames_handle != NULL)
		GlobalFree(p_devnames_handle);
}

// SN-2014-08-07: [[ Bug 13084 ]] Update the Windows structures to the Unicode ones
HRESULT WindowsPrintDlgEx(PRINTDLGEXW *p_dlg)
{
	return PrintDlgExW(p_dlg);
}

////////////////////////////////////////////////////////////////////////////////

MCWindowsPrinterDevice::MCWindowsPrinterDevice(void)
{
	m_dc = NULL;
	m_error = NULL;
	m_page_started = false;
}

MCWindowsPrinterDevice::~MCWindowsPrinterDevice(void)
{
	free(m_error);
}

void MCWindowsPrinterDevice::SetError(const char *p_message)
{
	free(m_error);
	m_error = strdup(p_message);
}

const char *MCWindowsPrinterDevice::Error(void) const
{
	return m_error;
}

// SN-2014-12-22: [[ Bug 14278 ]] Function updated to take wchar params
MCPrinterResult MCWindowsPrinterDevice::Start(HDC p_dc, const wchar_t *p_document_name, const wchar_t *p_output_file)
{
    // SN-2014-12-22: [[ Bug 14278 ]] Document name and output file now encoded as UTF16 chars
	DOCINFOW t_info;
	t_info . cbSize = sizeof(DOCINFOW);
	t_info . lpszDocName = p_document_name;
	t_info . lpszOutput = p_output_file;
	t_info . lpszDatatype = NULL;
	t_info . fwType = 0;
	
	if (StartDocW(p_dc, &t_info) <= 0)
	{
		SetError("unable to start document");
		return PRINTER_RESULT_ERROR;
	}

	m_dc = p_dc;
	m_page_started = false;

	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCWindowsPrinterDevice::Finish(void)
{
	if (m_dc != NULL && m_page_started && EndPage(m_dc) <= 0)
	{
		Cancel();
		SetError("unable to end page");
		return PRINTER_RESULT_ERROR;
	}

	if (m_dc != NULL && EndDoc(m_dc) <= 0)
	{
		SetError("unable to finish document"); 
		return PRINTER_RESULT_ERROR;
	}

	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCWindowsPrinterDevice::Cancel(void)
{
	if (m_dc != NULL)
	{
		AbortDoc(m_dc);
		m_dc = NULL;
	}

	return PRINTER_RESULT_CANCEL;
}

MCPrinterResult MCWindowsPrinterDevice::Show(void)
{
	if (m_dc == NULL)
		return PRINTER_RESULT_SUCCESS;

	if (!m_page_started && StartPage(m_dc) <= 0)
	{
		Cancel();
		SetError("unable to begin page");
		return PRINTER_RESULT_ERROR;
	}

	if (EndPage(m_dc) <= 0)
	{
		Cancel();
		SetError("Unable to end page");
		return PRINTER_RESULT_ERROR;
	}

	m_page_started = false;

	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCWindowsPrinterDevice::Begin(const MCPrinterRectangle& p_src_rect, const MCPrinterRectangle& p_dst_rect, MCContext*& r_context)
{
	if (m_dc == NULL)
		return PRINTER_RESULT_SUCCESS;

	if (!m_page_started && StartPage(m_dc) <= 0)
	{
		Cancel();
		SetError("unable to begin page");
		return PRINTER_RESULT_ERROR;
	}

	// Calculate the convex integer hull of the source rectangle.
	//
	MCRectangle t_src_rect_hull;
	t_src_rect_hull . x = (int4)floor(p_src_rect . left);
	t_src_rect_hull . y = (int4)floor(p_src_rect . top);
	t_src_rect_hull . width = (int4)(ceil(p_src_rect . right) - floor(p_src_rect . left));
	t_src_rect_hull . height = (int4)(ceil(p_src_rect . bottom) - floor(p_src_rect . top));

	// Create a GDI-based meta context targetting the previously computed
	// rectangle
	//
	MCGDIMetaContext *t_context;
	t_context = new (nothrow) MCGDIMetaContext(t_src_rect_hull);
	r_context = t_context;

	m_src_rect = p_src_rect;
	m_dst_rect = p_dst_rect;

	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCWindowsPrinterDevice::End(MCContext* p_raw_context)
{
	if (m_dc == NULL)
		return PRINTER_RESULT_SUCCESS;

	MCGDIMetaContext *t_context;
	t_context = static_cast<MCGDIMetaContext *>(p_raw_context);
	t_context -> render(m_dc, m_src_rect, m_dst_rect);

	delete t_context;

	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCWindowsPrinterDevice::Anchor(const char *name, double x, double y)
{
	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCWindowsPrinterDevice::Link(const char *dest, const MCPrinterRectangle& area, MCPrinterLinkType type)
{
	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCWindowsPrinterDevice::Bookmark(const char *title, double x, double y, int depth, bool closed)
{
	return PRINTER_RESULT_SUCCESS;
}

///////////////////////////////////////////////////////////////////////////////

void MCWindowsPrinter::DoInitialize(void)
{
	m_valid = false;
	// SN-2015-03-18: [[ Win shutdown crash ]] Avoid memory leak at printer
	//  initialisation
	MCValueAssign(m_name, kMCEmptyString);
	m_devmode = NULL;
	
	m_dc = NULL;
	m_dc_locked = false;
	m_dc_changed = false;

	DoReset(kMCEmptyString);
}

void MCWindowsPrinter::DoFinalize(void)
{
	if (m_dc != NULL)
		DeleteDC(m_dc);
	m_dc_locked = false;
	m_dc_changed = false;

	MCValueRelease(m_name);
	// SN-2015-03-18: [[ Win shutdown crash ]] Do not over-release m_name
	m_name = NULL;

	free(m_devmode);
	m_devmode = NULL;
	m_valid = false;
}

bool MCWindowsPrinter::DoReset(MCStringRef p_name)
{
	// Get a copy of the printer name - fetching the default
	// name if the incoming name is NULL.
	//
	MCAutoStringRef t_name;
	if (MCStringIsEmpty(p_name))
	{
		WindowsGetDefaultPrinter(&t_name);
		if (MCStringIsEmpty(*t_name))
			return false;
	}
	else
		t_name = p_name;

	// Fetch the DEVMODE for the printer with the given name
	//
	DEVMODEW *t_devmode;
	t_devmode = WindowsGetPrinterInfo(*t_name);
	if (t_devmode == NULL)
	{
		return false;
	}

	// Reset the printer properties based on the name and devmode
	// Ownership of these pointers passes to 'Reset'.
	//
	Reset(*t_name, t_devmode);

	return true;
}

bool MCWindowsPrinter::DoResetSettings(MCDataRef p_settings)
{
	if (MCDataIsEmpty(p_settings))
		return DoReset(kMCEmptyString);

	// Attempt to decode the settings string into name and devmode
	// This call also automatically validates the settings
	//
	MCAutoStringRef t_name;
	DEVMODEW *t_devmode;
	if (!DecodeSettings(p_settings, &t_name, t_devmode))
		return false;

	// Reset the printer properties based on the name and devmode
	// Ownership of these pointers passes to 'Reset'.
	//
	Reset(*t_name, t_devmode, true);

	return true;
}

bool MCWindowsPrinter::DoFetchName(MCStringRef& r_name)
{
	return MCStringCopy(m_name, r_name);
}

void MCWindowsPrinter::DoFetchSettings(void*& r_buffer, uint4& r_length)
{
	Synchronize();

	MCAutoDataRef t_data;
	EncodeSettings(m_name, m_devmode, &t_data);

	// This is ugly. Hopefully printing will get sorted out soon...
	// OXT-Beyond: free takes the buffer away (MCDataCreateWithBytesAndRelease)
	void *t_buffer;
	r_buffer = nil;
	r_length = 0;
	if (*t_data != nil && MCMemoryAllocateCopy(MCDataGetBytePtr(*t_data), MCDataGetLength(*t_data), t_buffer))
	{
		r_buffer = t_buffer;
		r_length = MCDataGetLength(*t_data);
	}
}

void MCWindowsPrinter::DoResync(void)
{
	Synchronize();
	m_resync = false;
}

///////////////////////////////////////////////////////////////////////////////

MCPrinterDialogResult MCWindowsPrinter::DoPrinterSetup(bool p_window_modal, Window p_owner)
{
	HGLOBAL t_devmode_handle, t_devnames_handle;
	if (!FetchDialogData(t_devmode_handle, t_devnames_handle))
		return PRINTER_DIALOG_RESULT_ERROR;

	int t_range_count;
	t_range_count = MCU_max(0, GetJobRangeCount());

	// OXT-Beyond: room for all that the script has set, which can be more than 64
	int t_max_range_count;
	t_max_range_count = MCU_max(64, t_range_count);

	PRINTPAGERANGE *t_ranges;
	t_ranges = new (nothrow) PRINTPAGERANGE[t_max_range_count];
	for(int i = 0; i < t_range_count; ++i)
	{
		t_ranges[i] . nFromPage = GetJobRanges()[i] . from;
		t_ranges[i] . nToPage = GetJobRanges()[i] . to;
	}

	MCPrinterDialogResult t_result;
	bool t_apply;
	t_apply = false;
	if (MCOSVersionGetCurrent() >= MCOSVersionMake(5,0,0))
	{
		// SN-2014-08-07: [[ Bug 13084 ]] Update the Windows structures to the Unicode ones
		PRINTDLGEXW t_dlg;
		memset(&t_dlg, 0, sizeof(PRINTDLGEXW));
		t_dlg . lStructSize = sizeof(PRINTDLGEXW);
		t_dlg . Flags = PD_USEDEVMODECOPIESANDCOLLATE;
		t_dlg . nStartPage = START_PAGE_GENERAL;
		t_dlg . hDevMode = t_devmode_handle;
		t_dlg . hDevNames = t_devnames_handle;
		t_dlg . hwndOwner = p_owner != NULL ? (HWND)p_owner -> handle . window : NULL;
		
		MCPrinterPageRangeCount t_count;

		t_count = GetJobRangeCount();

		switch(GetJobRangeCount())
		{
		case PRINTER_PAGE_RANGE_ALL:
			t_dlg . Flags |= PD_ALLPAGES;
		break;

		case PRINTER_PAGE_RANGE_CURRENT:
			t_dlg . Flags |= PD_CURRENTPAGE;
		break;

		case PRINTER_PAGE_RANGE_SELECTION:
			t_dlg . Flags |= PD_SELECTION;
		break;

		default:
			t_dlg . Flags |= PD_PAGENUMS;
		break;
		}

		// OXT-Beyond: "Print to file" is as the script has it
		if (GetDeviceOutputType() == PRINTER_OUTPUT_FILE)
			t_dlg . Flags |= PD_PRINTTOFILE;

		t_dlg . nPageRanges = t_range_count;
		t_dlg . nMaxPageRanges = t_max_range_count;
		t_dlg . lpPageRanges = t_ranges;
		
		t_dlg . nMinPage = 0;
		t_dlg . nMaxPage = 65535;
	
		HRESULT t_dialog_result;
		t_dialog_result = WindowsPrintDlgEx(&t_dlg);

		if (t_dialog_result == S_OK)
		{
			switch(t_dlg . dwResultAction)
			{
			case PD_RESULT_APPLY:
				t_result = PRINTER_DIALOG_RESULT_CANCEL;
				t_apply = true;
			break;
			case PD_RESULT_CANCEL:
				t_result = PRINTER_DIALOG_RESULT_CANCEL;
			break;
			case PD_RESULT_PRINT:
				t_result = PRINTER_DIALOG_RESULT_OKAY;
				t_apply = true;
			break;
			default:
				t_result = PRINTER_DIALOG_RESULT_CANCEL;
			break;
			}
		}
		else
			t_result = PRINTER_DIALOG_RESULT_ERROR;

		if ((t_dlg . Flags & PD_SELECTION) != 0)
			t_range_count = PRINTER_PAGE_RANGE_SELECTION;
		else if ((t_dlg . Flags & PD_CURRENTPAGE) != 0)
			t_range_count = PRINTER_PAGE_RANGE_CURRENT;
		else if ((t_dlg . Flags & PD_PAGENUMS) != 0)
			t_range_count = t_dlg . nPageRanges;
		else
			// OXT-Beyond: PD_ALLPAGES has no bit of its own, it is 0
			t_range_count = PRINTER_PAGE_RANGE_ALL;

		t_devmode_handle = t_dlg . hDevMode;
		t_devnames_handle = t_dlg . hDevNames;
	}
	else
	{
		// SN-2014-08-07: [[ Bug 13084 ]] Update the Windows structures to the Unicode ones
		PRINTDLGW t_dlg;
		memset(&t_dlg, 0, sizeof(PRINTDLGW));
		t_dlg . lStructSize = sizeof(PRINTDLGW);
		t_dlg . Flags = PD_USEDEVMODECOPIESANDCOLLATE;
		t_dlg . hDevMode = t_devmode_handle;
		t_dlg . hDevNames = t_devnames_handle;
		t_dlg . hwndOwner = p_owner != NULL ? (HWND)p_owner -> handle . window : NULL;
		
		switch(GetJobRangeCount())
		{
		case PRINTER_PAGE_RANGE_ALL:
			t_dlg . Flags |= PD_ALLPAGES;
		break;

		case PRINTER_PAGE_RANGE_CURRENT:
		case PRINTER_PAGE_RANGE_SELECTION:
			t_dlg . Flags |= PD_SELECTION;
		break;

		default:
			t_dlg . Flags |= PD_PAGENUMS;
		break;
		}

		if (t_range_count > 0)
		{
			t_dlg . nFromPage = (WORD)t_ranges[0] . nFromPage;
			t_dlg . nToPage = (WORD)t_ranges[t_range_count - 1] . nToPage;
		}

		t_dlg . nMinPage = 0;
		t_dlg . nMaxPage = 65535;

		// SN-2014-08-07: [[ Bug 13084 ]] Update the Windows structures to the Unicode ones
		if (PrintDlgW(&t_dlg) != 0)
			t_result = PRINTER_DIALOG_RESULT_OKAY, t_apply = true;
		else if (CommDlgExtendedError() == 0)
			t_result = PRINTER_DIALOG_RESULT_CANCEL;
		else
			t_result = PRINTER_DIALOG_RESULT_ERROR;

		if ((t_dlg . Flags & PD_SELECTION) != 0)
			t_range_count = PRINTER_PAGE_RANGE_SELECTION;
		else if ((t_dlg . Flags & PD_PAGENUMS) != 0)
		{
			t_range_count = 1;
			t_ranges[0] . nFromPage = t_dlg . nFromPage;
			t_ranges[0] . nToPage = t_dlg . nToPage;
		}
		else
			// OXT-Beyond: PD_ALLPAGES has no bit of its own, it is 0
			t_range_count = PRINTER_PAGE_RANGE_ALL;

		t_devmode_handle = t_dlg . hDevMode;
		t_devnames_handle = t_dlg . hDevNames;
	}

	if (t_apply)
	{
		MCInterval *t_page_ranges;
		t_page_ranges = NULL;
		int t_page_range_count;
		t_page_range_count = 0;
		for(int i = 0; i < t_range_count; ++i)
		{
			if (t_ranges[i] . nFromPage > t_ranges[i] . nToPage)
				continue;
			if (t_ranges[i] . nToPage < 1)
				continue;
			MCU_disjointrangeinclude(t_page_ranges, t_page_range_count, t_ranges[i] . nFromPage, t_ranges[i] . nToPage);
		}
		// MW-2010-10-18: [[ Bug 9102 ]] Wrong count passed to the method.
		// OXT-Beyond: the selection and the current page are counts too, below 0,
		// and became all pages here.
		SetJobRanges(t_range_count < 0 ? t_range_count : t_page_range_count, t_page_ranges);
		StoreDialogData(t_devmode_handle, t_devnames_handle);

		free(t_page_ranges);
	}
	else
		WindowsFreeDialogData(t_devmode_handle, t_devnames_handle);

	delete[] t_ranges;

	return t_result;
}

MCPrinterDialogResult MCWindowsPrinter::DoPageSetup(bool p_window_modal, Window p_owner)
{
	HGLOBAL t_devmode_handle, t_devnames_handle;
	if (!FetchDialogData(t_devmode_handle, t_devnames_handle))
		return PRINTER_DIALOG_RESULT_ERROR;

	// SN-2014-08-07: [[ Bug 13084 ]] Update the Windows structures to the Unicode ones
	MCPrinterDialogResult t_result;
	PAGESETUPDLGW t_dlg;
	memset(&t_dlg, 0, sizeof(PAGESETUPDLGW));
	t_dlg . lStructSize = sizeof(PAGESETUPDLGW);
	t_dlg . Flags = PSD_INTHOUSANDTHSOFINCHES | PSD_MARGINS | PSD_MINMARGINS;
	t_dlg . hDevMode = t_devmode_handle;
	t_dlg . hDevNames = t_devnames_handle;
	t_dlg . ptPaperSize . x = PointsToThousandthsInch(GetPageWidth());
	t_dlg . ptPaperSize . y = PointsToThousandthsInch(GetPageHeight());
	t_dlg . rtMargin . left = PointsToThousandthsInch(GetPageLeftMargin());
	t_dlg . rtMargin . top = PointsToThousandthsInch(GetPageTopMargin());
	t_dlg . rtMargin . right = PointsToThousandthsInch(GetPageRightMargin());
	t_dlg . rtMargin . bottom = PointsToThousandthsInch(GetPageBottomMargin());
	t_dlg . hwndOwner = p_owner != NULL ? (HWND)p_owner -> handle . window : NULL;
	
	bool t_apply;
	t_apply = false;
    
	// SN-2014-08-07: [[ Bug 13084 ]] Update the Windows structures to the Unicode ones
	if (PageSetupDlgW(&t_dlg) != 0)
		t_result = PRINTER_DIALOG_RESULT_OKAY, t_apply = true;
	else if (CommDlgExtendedError() == 0)
		t_result = PRINTER_DIALOG_RESULT_CANCEL;
	else
		t_result = PRINTER_DIALOG_RESULT_ERROR;

	t_devmode_handle = t_dlg . hDevMode;
	t_devnames_handle = t_dlg . hDevNames;

	if (t_apply)
	{
		SetPageSize(ThousandthsInchToPoints(t_dlg . ptPaperSize . x), ThousandthsInchToPoints(t_dlg . ptPaperSize . y));
		SetPageMargins(ThousandthsInchToPoints(t_dlg . rtMargin . left), ThousandthsInchToPoints(t_dlg . rtMargin . top), ThousandthsInchToPoints(t_dlg . rtMargin . right), ThousandthsInchToPoints(t_dlg . rtMargin . bottom));
		StoreDialogData(t_devmode_handle, t_devnames_handle);
	}
	else
		WindowsFreeDialogData(t_devmode_handle, t_devnames_handle);

	return t_result;
}

///////////////////////////////////////////////////////////////////////////////

MCPrinterResult MCWindowsPrinter::DoBeginPrint(MCStringRef p_document_name, MCPrinterDevice*& r_device)
{
	if (!m_valid)
		return PRINTER_RESULT_ERROR;

	HDC t_dc;
	t_dc = LockDC();
	if (t_dc == NULL)
		return PRINTER_RESULT_ERROR;

	MCWindowsPrinterDevice *t_device;
	t_device = new (nothrow) MCWindowsPrinterDevice;

	MCPrinterResult t_result;
    // SN-2014-12-22: [[ Bug 14278 ]] Updated to Unicode name and location
    MCAutoStringRefAsWString t_doc_name, t_output_file;
    /* UNCHECKED */ t_doc_name . Lock(p_document_name);
    
    MCAutoStringRef t_output_file_stringref;
	if (GetDeviceOutputLocation() != NULL)
	{
		/* UNCHECKED */ MCStringCreateWithBytes((byte_t*)GetDeviceOutputLocation(), strlen(GetDeviceOutputLocation()), kMCStringEncodingUTF8, false, &t_output_file_stringref);
		/* UNCHECKED */ t_output_file . Lock(*t_output_file_stringref);
	}
	else
		t_output_file . Lock(kMCEmptyString);

	// OXT-Beyond: "Print to file" in the print dialog names no file, and Windows
	// asks for one with this name. Without it, the printer printed the pages.
	bool t_ask_for_file;
	t_ask_for_file = GetDeviceOutputType() == PRINTER_OUTPUT_FILE && MCStringIsEmpty(*t_output_file_stringref);
    
	t_result = t_device -> Start(t_dc, *t_doc_name, t_ask_for_file ? L"FILE:" : *t_output_file);

	r_device = t_device;

	return t_result;
}

MCPrinterResult MCWindowsPrinter::DoEndPrint(MCPrinterDevice *p_device)
{
	MCPrinterResult t_result;
	t_result = static_cast<MCWindowsPrinterDevice *>(p_device) -> Finish();

	UnlockDC();

	delete p_device;

	return t_result;
}

///////////////////////////////////////////////////////////////////////////////

// This call synchronizes the printer properties with those contained
// within p_name and p_devmode.
//
// Ownership of p_name and p_devmode pass to this routine.
//
// OXT-Beyond: p_chosen says that p_devmode has what a script or the user has
// chosen, and is not what the printer starts with.
//
void MCWindowsPrinter::Reset(MCStringRef p_name, DEVMODEW *p_devmode, bool p_chosen)
{
	// MW-2008-10-15: [[ Bug ]] Changed routine to *not* modify the DEVMODEA structure.
	//   Doing this caused Windows to completely ignore settings on certain printers
	//   thus resulting in a mismatch between printPaperRect and printRect.

	SetDeviceOutput(PRINTER_OUTPUT_DEVICE, NULL);
	
	int32_t t_paper_width;
	t_paper_width = TenthMillimetresToPoints(p_devmode -> dmPaperWidth);

	int32_t t_paper_height;
	t_paper_height = TenthMillimetresToPoints(p_devmode -> dmPaperLength);

	// Work out the paper size if not specified explicitly
	if ((p_devmode -> dmFields & DM_PAPERSIZE) != 0 && p_devmode -> dmPaperSize != 0)
	{
		POINT t_paper_size;
		if (WindowsGetPrinterPaperSize(p_name, p_devmode, t_paper_size))
		{
			t_paper_width = TenthMillimetresToPoints(t_paper_size . x);
			t_paper_height = TenthMillimetresToPoints(t_paper_size . y);
		}
	}
	
	// Ensure that all relevant fields in the DEVMODE structure are filled in
	// with defaults if not already set.
	//
	if (t_paper_width == 0 && t_paper_height == 0)
	{
		// OXT-Beyond: in points, as all of them are here
		t_paper_width = PRINTER_DEFAULT_PAGE_WIDTH;
		t_paper_height = PRINTER_DEFAULT_PAGE_HEIGHT;
	}

	MCPrinterOrientation t_orientation;
	if ((p_devmode -> dmFields & DM_ORIENTATION) == 0)
		t_orientation = PRINTER_ORIENTATION_PORTRAIT;
	else
		t_orientation = p_devmode -> dmOrientation == DMORIENT_PORTRAIT ? PRINTER_ORIENTATION_PORTRAIT : PRINTER_ORIENTATION_LANDSCAPE;

	float64_t t_scale;
	if ((p_devmode -> dmFields & DM_SCALE) == 0)
		t_scale = 1.0;
	else
		t_scale = p_devmode -> dmScale / 100.0;

	uint32_t t_copies;
	if ((p_devmode -> dmFields & DM_COPIES) == 0)
		t_copies = 1;
	else
		t_copies = p_devmode -> dmCopies;

	bool t_color;
	if ((p_devmode -> dmFields & DM_COLOR) == 0)
		t_color = true;
	else
		t_color = p_devmode -> dmColor == DMCOLOR_COLOR;

	MCPrinterDuplexMode t_duplex;
	if ((p_devmode -> dmFields & DM_DUPLEX) == 0)
		t_duplex = PRINTER_DUPLEX_MODE_SIMPLEX;
	else
		t_duplex = p_devmode -> dmDuplex == DMDUP_SIMPLEX ? PRINTER_DUPLEX_MODE_SIMPLEX : (p_devmode -> dmDuplex == DMDUP_HORIZONTAL ? PRINTER_DUPLEX_MODE_SHORT_EDGE : PRINTER_DUPLEX_MODE_LONG_EDGE);

	// OXT-Beyond: a printer that can collate does, whatever it starts with. Without
	// p_chosen this was all there was, and "Collate" in the print dialog and in the
	// printerSettings counted for nothing.
	bool t_collate;
	if ((p_devmode -> dmFields & DM_COLLATE) != 0 && !p_chosen)
		t_collate = true;
	else
		t_collate = p_devmode -> dmCollate == DMCOLLATE_TRUE;

	SetDeviceFeatures(WindowsGetPrinterFeatures(p_name, p_devmode));
	SetDeviceRectangle(WindowsGetPrinterRectangle(p_name, p_devmode));
	SetPageSize(t_paper_width, t_paper_height);
	SetPageOrientation(t_orientation);
	SetPageScale(t_scale);
	SetJobCopies(t_copies);
	SetJobColor(t_color);
	SetJobDuplex(t_duplex);
	SetJobCollate(t_collate);

	MCValueAssign(m_name, p_name);

	free(m_devmode);

	m_devmode = p_devmode;

	m_valid = true;

	ChangeDC();
}

void MCWindowsPrinter::Synchronize(void)
{
	if (!m_valid)
		return;

	uint32_t t_index;
	if (WindowsGetPrinterPaperIndex(m_name, m_devmode, GetPageWidth(), GetPageHeight(), t_index))
	{
		m_devmode -> dmPaperSize = t_index;
		m_devmode -> dmFields |= DM_PAPERSIZE;
		m_devmode -> dmFields &= ~(DM_PAPERWIDTH | DM_PAPERLENGTH);
	}
	else
	{
		m_devmode -> dmPaperSize = 0;
		m_devmode -> dmFields |= DM_PAPERSIZE;

		m_devmode -> dmPaperWidth = PointsToTenthMillimetres(GetPageWidth());
		m_devmode -> dmFields |= DM_PAPERWIDTH;

		m_devmode -> dmPaperLength = PointsToTenthMillimetres(GetPageHeight());
		m_devmode -> dmFields |= DM_PAPERLENGTH;
	}

	m_devmode -> dmFields |= DM_ORIENTATION;
	if (GetPageOrientation() == PRINTER_ORIENTATION_PORTRAIT || GetPageOrientation() == PRINTER_ORIENTATION_REVERSE_PORTRAIT)
		m_devmode -> dmOrientation = DMORIENT_PORTRAIT;
	else
		m_devmode -> dmOrientation = DMORIENT_LANDSCAPE;

	// OXT-Beyond: the nearest. 1.15 became 114, since it is a little less than 115
	// times a hundredth.
	m_devmode -> dmFields |= DM_SCALE;
	m_devmode -> dmScale = (int32_t)floor(GetPageScale() * 100.0 + 0.5);

	m_devmode -> dmFields |= DM_COPIES;
	m_devmode -> dmCopies = GetJobCopies();

	m_devmode -> dmFields |= DM_DUPLEX;
	m_devmode -> dmDuplex = GetJobDuplex() == PRINTER_DUPLEX_MODE_SIMPLEX ? DMDUP_SIMPLEX : (GetJobDuplex() == PRINTER_DUPLEX_MODE_SHORT_EDGE ? DMDUP_HORIZONTAL : DMDUP_VERTICAL);

	m_devmode -> dmFields |= DM_COLLATE;
	m_devmode -> dmCollate = GetJobCollate() ? DMCOLLATE_TRUE : DMCOLLATE_FALSE;

	// OXT-Beyond: the printColors, which had no effect. What the printer has stays
	// as it is unless the script or the user has chosen the other one.
	if (GetJobColor() != ((m_devmode -> dmFields & DM_COLOR) == 0 || m_devmode -> dmColor == DMCOLOR_COLOR))
	{
		m_devmode -> dmFields |= DM_COLOR;
		m_devmode -> dmColor = GetJobColor() ? DMCOLOR_COLOR : DMCOLOR_MONOCHROME;
	}

	DEVMODEW *t_devmode;
	t_devmode = WindowsGetPrinterInfo(m_name, m_devmode);
	if (t_devmode != NULL)
	{
		free(m_devmode);
		m_devmode = t_devmode;

		SetDeviceFeatures(WindowsGetPrinterFeatures(m_name, t_devmode));
		SetDeviceRectangle(WindowsGetPrinterRectangle(m_name, t_devmode));
	}

	m_resync = false;
}

// Fetch global handles filled with the current printer settings suitable for
// use with a printer dialog.
//
bool MCWindowsPrinter::FetchDialogData(HGLOBAL& r_devmode_handle, HGLOBAL& r_devnames_handle)
{
	bool t_success;
	t_success = true;

	if (!m_valid)
		t_success = false;

	if (m_valid)
		Synchronize();

	// Allocate and store the DEVMODE structure into a Global memory block
	//
	HANDLE t_devmode_handle;
	t_devmode_handle = NULL;
	if (t_success)
	{
		int t_devmode_size;
		t_devmode_size = m_devmode -> dmSize + m_devmode -> dmDriverExtra;
		t_devmode_handle = GlobalAlloc(GMEM_MOVEABLE, t_devmode_size);
		if (t_devmode_handle != NULL)
		{
			memcpy(GlobalLock(t_devmode_handle), m_devmode, t_devmode_size);
			GlobalUnlock(t_devmode_handle);
		}
		else
			t_success = false;
	}

	// Allocate and store the DEVNAMES structure in a Global memory block
	// 
	// Here, we allocated the size of the header (DEVNAMES) + the printer name
	// + \0 + "FILE:" + \0;
	//
	HANDLE t_devnames_handle;
	t_devnames_handle = NULL;
	if (t_success)
	{
		MCAutoStringRef t_string;
		MCStringCreateMutable(0, &t_string);
		MCStringAppend(*t_string, m_name);
		MCStringAppendChar(*t_string, '\0');
		MCStringAppend(*t_string, MCSTR("FILE:"));
		MCStringAppendChar(*t_string, '\0');

		int t_devnames_size;
		// SN-2014-07-24: [[ Bug 12916 ]] Closing the Page Setup dialog causes a crash
		//  The size is indeed in unichars, not chars
		//t_devnames_size = sizeof(DEVNAMES) + strlen(t_string) + 7;
		t_devnames_size = sizeof(DEVNAMES) / sizeof(unichar_t) + MCStringGetLength(*t_string);
		t_devnames_handle = GlobalAlloc(GMEM_MOVEABLE, t_devnames_size * sizeof(unichar_t));
		if (t_devnames_handle != NULL)
		{
			DEVNAMES *t_devnames;
			t_devnames = (DEVNAMES *)GlobalLock(t_devnames_handle);
			t_devnames -> wDriverOffset = t_devnames_size -	1;
			t_devnames -> wOutputOffset = GetDeviceOutputType() == PRINTER_OUTPUT_FILE ? t_devnames_size - 6 : t_devnames_size - 1;
			t_devnames -> wDeviceOffset = sizeof(DEVNAMES) / sizeof(unichar_t);
			t_devnames -> wDefault = 0;

			// SN-2014-08-07: [[ Bug 13084 ]] The pointer arithmetic wasn't right
			MCStringGetChars(*t_string, MCRangeMake(0, MCStringGetLength(*t_string)), (unichar_t*)(t_devnames + 1));

			GlobalUnlock(t_devnames_handle);
		}
		else
			t_success = false;
	}

	if (t_success)
	{
		r_devmode_handle = t_devmode_handle;
		r_devnames_handle = t_devnames_handle;
	}
	else
	{
		if (t_devmode_handle != NULL)
			GlobalFree(t_devmode_handle);

		if (t_devnames_handle != NULL)
			GlobalFree(t_devnames_handle);
	}

	return t_success;
}

void MCWindowsPrinter::StoreDialogData(HGLOBAL p_devmode_handle, HGLOBAL p_devnames_handle)
{
	bool t_success;
	t_success = true;

	MCAutoStringRef t_output_file;
	MCAutoStringRef t_printer_name;
	
	if (t_success)
	{
		if (p_devnames_handle != NULL)
		{
			// SN-2014-07-08: [[ Bug 13084 ]] Update the Windows structures to the Unicode ones
			//  and make sure the pointer arithmetic is right
			DEVNAMES *t_devnames;
			t_devnames = (DEVNAMES *)GlobalLock(p_devnames_handle);

			wchar_t* t_chars;
			t_chars = (wchar_t *)t_devnames + t_devnames -> wDeviceOffset;
			/* UNCHECKED */ MCStringCreateWithChars(t_chars, lstrlenW(t_chars), &t_printer_name);
 
			// OXT-Beyond: the file that the script has named is still the one
			if (lstrcmpW((wchar_t *)t_devnames + t_devnames -> wOutputOffset, L"FILE:") == 0)
			{
				const char *t_location;
				t_location = GetDeviceOutputType() == PRINTER_OUTPUT_FILE ? GetDeviceOutputLocation() : NULL;
				if (t_location == NULL || !MCStringCreateWithBytes((const byte_t *)t_location, strlen(t_location), kMCStringEncodingUTF8, false, &t_output_file))
					t_output_file = kMCEmptyString;
			}

			GlobalUnlock(p_devnames_handle);
			GlobalFree(p_devnames_handle);
		}
		else
			WindowsGetDefaultPrinter(&t_printer_name);

		if (MCStringIsEmpty(*t_printer_name))
			t_success = false;
	}

	DEVMODEW *t_devmode;
	t_devmode = NULL;
	if (t_success)
	{
		if (p_devmode_handle != NULL)
		{
			DEVMODEW *t_devmode_ptr;
			t_devmode_ptr = (DEVMODEW *)GlobalLock(p_devmode_handle);
			t_devmode = (DEVMODEW *)memdup(t_devmode_ptr, t_devmode_ptr -> dmSize + t_devmode_ptr -> dmDriverExtra);
			GlobalUnlock(p_devmode_handle);
			GlobalFree(p_devmode_handle);
		}
		else
			t_devmode = WindowsGetPrinterInfo(*t_printer_name);

		if (t_devmode == NULL)
			t_success = false;
	}

	if (t_success)
	{
		if ((t_devmode -> dmFields & DM_SCALE) == 0)
		{
			t_devmode -> dmScale = (int32_t)floor(GetPageScale() * 100.0 + 0.5);
			t_devmode -> dmFields |= DM_SCALE;
		}

		Reset(*t_printer_name, t_devmode, true);
		if (*t_output_file != NULL)
			SetDeviceOutput(PRINTER_OUTPUT_FILE, *t_output_file);
	}
	else
	{
		free(t_devmode);
	}
}

// OXT-Beyond: the DEVMODE that is kept in the printerSettings, or NULL when that is none.
// Up to LiveCode 6 it was the one with a byte for each letter of its two names. It was
// taken for the other one, whose settings are at other places.
static DEVMODEW *WindowsCopyDevModeOfSettings(const MCString& p_settings)
{
	const char *t_bytes;
	t_bytes = p_settings . getstring();
	uint32_t t_length;
	t_length = p_settings . getlength();

	// (they may be anywhere in a script's string)
	DEVMODEW t_wide;
	memset(&t_wide, 0, sizeof(DEVMODEW));
	memcpy(&t_wide, t_bytes, MCU_min(t_length, (uint32_t)sizeof(DEVMODEW)));
	if (t_wide . dmSize >= offsetof(DEVMODEW, dmFields) + sizeof(DWORD) && t_wide . dmSize + t_wide . dmDriverExtra <= t_length)
		return (DEVMODEW *)memdup(t_bytes, t_wide . dmSize + t_wide . dmDriverExtra);

	DEVMODEA t_narrow;
	memset(&t_narrow, 0, sizeof(DEVMODEA));
	memcpy(&t_narrow, t_bytes, MCU_min(t_length, (uint32_t)sizeof(DEVMODEA)));
	if (t_narrow . dmSize < offsetof(DEVMODEA, dmFields) + sizeof(DWORD) || t_narrow . dmSize + t_narrow . dmDriverExtra > t_length)
		return NULL;

	// (in a shorter one, of an older Windows, what the driver has added comes sooner)
	uint32_t t_narrow_size;
	t_narrow_size = MCU_min((uint32_t)t_narrow . dmSize, (uint32_t)sizeof(DEVMODEA));
	memset((char *)&t_narrow + t_narrow_size, 0, sizeof(DEVMODEA) - t_narrow_size);

	DEVMODEW *t_devmode;
	t_devmode = (DEVMODEW *)calloc(1, sizeof(DEVMODEW) + t_narrow . dmDriverExtra);
	if (t_devmode == NULL)
		return NULL;

	MultiByteToWideChar(CP_ACP, 0, (const char *)t_narrow . dmDeviceName, CCHDEVICENAME, t_devmode -> dmDeviceName, CCHDEVICENAME);
	t_devmode -> dmSpecVersion = t_narrow . dmSpecVersion;
	t_devmode -> dmDriverVersion = t_narrow . dmDriverVersion;
	t_devmode -> dmSize = sizeof(DEVMODEW);
	t_devmode -> dmDriverExtra = t_narrow . dmDriverExtra;
	memcpy(&t_devmode -> dmFields, &t_narrow . dmFields, offsetof(DEVMODEA, dmFormName) - offsetof(DEVMODEA, dmFields));
	MultiByteToWideChar(CP_ACP, 0, (const char *)t_narrow . dmFormName, CCHFORMNAME, t_devmode -> dmFormName, CCHFORMNAME);
	memcpy(&t_devmode -> dmLogPixels, &t_narrow . dmLogPixels, sizeof(DEVMODEA) - offsetof(DEVMODEA, dmLogPixels));
	memcpy(t_devmode + 1, t_bytes + t_narrow . dmSize, t_narrow . dmDriverExtra);

	return t_devmode;
}

bool MCWindowsPrinter::DecodeSettings(MCDataRef p_settings, MCStringRef &r_name, DEVMODEW* &r_devmode)
{
	MCDictionary t_dictionary;
	if (!t_dictionary . Unpickle(MCDataGetBytePtr(p_settings), MCDataGetLength(p_settings)))
		return false;

	MCAutoStringRef t_name;
	if (!MCPrinterSettingsCopyName(t_dictionary, &t_name))
		return false;

	MCString t_devmode;
	if (!t_dictionary . Get('W32A', t_devmode))
		return false;

	DEVMODEW *t_saved_devmode;
	t_saved_devmode = WindowsCopyDevModeOfSettings(t_devmode);
	if (t_saved_devmode == NULL)
		return false;

	DEVMODEW *t_validated_devmode;
	t_validated_devmode = WindowsGetPrinterInfo(*t_name, t_saved_devmode);
	free(t_saved_devmode);
	if (t_validated_devmode == NULL)
		return false;

	r_name = MCValueRetain(*t_name);
	r_devmode = t_validated_devmode;

	return true;
}

void MCWindowsPrinter::EncodeSettings(MCStringRef p_name, DEVMODEW* p_devmode, MCDataRef &r_buffer)
{
	if (MCStringIsEmpty(p_name) || p_devmode == NULL)
	{
		r_buffer = MCValueRetain(kMCEmptyData);
		return;
	}

	MCDictionary t_dictionary;

	void *t_temp;
	uint4 t_len;
	/* UNCHECKED */ MCPrinterSettingsSetName(t_dictionary, p_name);
	t_dictionary . Set('W32A', MCString((char *)p_devmode, p_devmode -> dmSize + p_devmode -> dmDriverExtra));
	t_dictionary . Pickle(t_temp, t_len);

	/* UNCHECKED */ MCDataCreateWithBytesAndRelease((byte_t*)t_temp, t_len, r_buffer);
}

HDC MCWindowsPrinter::GetDC(bool p_synchronize)
{
	if ((p_synchronize || m_resync) && m_dc != NULL)
	{
		DeleteDC(m_dc);
		m_dc = NULL;
	}

	if (m_dc == NULL)
	{
		if (p_synchronize || m_resync)
			Synchronize();

		MCAutoStringRefAsWString t_name_wstr;
		/* UNCHECKED */ t_name_wstr.Lock(m_name);

		m_dc = CreateDCW(NULL, *t_name_wstr, NULL, m_devmode);

		// MW-2009-04-23: [[ Bug ]] Make sure we set up the standard printer co-ordinate mapping to ensure
		//   that fonts are measured correctly.
		SetMapMode(m_dc, MM_ANISOTROPIC);
		SetWindowExtEx(m_dc, 72, 72, NULL);
		SetViewportExtEx(m_dc, GetDeviceCaps(m_dc, LOGPIXELSX), GetDeviceCaps(m_dc, LOGPIXELSY), NULL);
	}

	return m_dc;
}

HDC MCWindowsPrinter::LockDC(void)
{
	m_dc_locked = true;
	return GetDC(true);
}

void MCWindowsPrinter::UnlockDC(void)
{
	m_dc_locked = false;
	if (m_dc_changed)
	{
		m_dc_changed = false;
		ChangeDC();
	}
}

void MCWindowsPrinter::ChangeDC(void)
{
	if (m_dc == NULL)
		return;

	if (m_dc_locked)
	{
		m_dc_changed = true;
		return;
	}

	DeleteDC(m_dc);
	m_dc = NULL;

	MCOpenStacksPurgeFonts();
}

///////////////////////////////////////////////////////////////////////////////
