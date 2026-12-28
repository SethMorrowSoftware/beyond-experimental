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

// A printer that the engine drives itself (customprinter.h): its settings, its job and
// its pages. A PDF is made by one. What becomes of a drawing is in
// customprinter-context.cpp.

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "osspec.h"

#include "globals.h"
#include "exec.h"
#include "printer.h"
#include "customprinter.h"
#include "customprinter-context.h"
#include "textlayout.h"

////////////////////////////////////////////////////////////////////////////////

class MCCustomPrinterDevice: public MCPrinterDevice
{
public:
	MCCustomPrinterDevice(MCCustomPrintingDevice *device);
	~MCCustomPrinterDevice(void);

	const char *Error(void) const;

	MCPrinterResult Start(const char *p_title, const char *p_filename, MCArrayRef p_options);
	MCPrinterResult Finish(void);

	MCPrinterResult Cancel(void);
	MCPrinterResult Show(void);

	MCPrinterResult Begin(const MCPrinterRectangle& src_rect, const MCPrinterRectangle& dst_rect, MCContext*& r_context);
	MCPrinterResult End(MCContext *context);

	MCPrinterResult Anchor(const char *name, double x, double y);
	MCPrinterResult Link(const char *dest, const MCPrinterRectangle& area, MCPrinterLinkType type);
	MCPrinterResult Bookmark(const char *title, double x, double y, int depth, bool closed);

private:
	bool StartPage(void);

	bool m_cancelled;
	MCCustomPrintingDevice *m_device;

	bool m_page_started;

	MCPrinterRectangle m_page_rect;
	MCPrinterRectangle m_src_rect;
	MCPrinterRectangle m_dst_rect;
};

MCCustomPrinterDevice::MCCustomPrinterDevice(MCCustomPrintingDevice *p_device)
{
	m_cancelled = false;
	m_page_started = false;
	m_device = p_device;
}

MCCustomPrinterDevice::~MCCustomPrinterDevice(void)
{
	// Regardless of anything else having happened, make sure we clear out the
	// text layout system.
	MCTextLayoutFinalize();
}

const char *MCCustomPrinterDevice::Error(void) const
{
	return m_device -> GetError();
}

struct convert_options_array_t
{
	uindex_t index;
	char **option_keys;
	char **option_values;
};

static bool convert_options_array(void *p_context, MCArrayRef p_array, MCNameRef p_key, MCValueRef p_value)
{
	convert_options_array_t *ctxt;
	ctxt = (convert_options_array_t *)p_context;

	// OXT-Beyond: the texts are UTF-8. (They were native text, so that a title
	//   or an author in another alphabet became question marks.) The values are
	//   strings or names (MCPrintingExecOpenPrintingToDestination).
	if (!MCStringConvertToUTF8String(MCNameGetString(p_key), ctxt -> option_keys[ctxt -> index]))
		return false;
    
    // SN-2014-08-11: [[ Bug 13146 ]] Also allow NameRef to be passed as options.
	MCStringRef t_value;
    if (MCValueGetTypeCode(p_value) == kMCValueTypeCodeName)
        t_value = MCNameGetString((MCNameRef)p_value);
    else if (MCValueGetTypeCode(p_value) == kMCValueTypeCodeString)
        t_value = (MCStringRef)p_value;
    else
        return false;
	
	if (!MCStringConvertToUTF8String(t_value, ctxt -> option_values[ctxt -> index]))
		return false;
	
	ctxt -> index += 1;
	return true;
}

MCPrinterResult MCCustomPrinterDevice::Start(const char *p_title, const char *p_filename, MCArrayRef p_options)
{
	MCPrinterResult t_result;
	t_result = PRINTER_RESULT_SUCCESS;

	// Make sure the text system will initialize
	if (!MCTextLayoutInitialize())
		return PRINTER_RESULT_FAILURE;

	// Now begin the document.
	MCCustomPrinterDocument t_document;
	t_document . title = p_title;
	t_document . filename = p_filename;

	// Extract the option strings
	char **t_option_keys, **t_option_values;
	uint32_t t_option_count;
	t_option_keys = t_option_values = nil;
	t_option_count = 0;
	if (t_result == PRINTER_RESULT_SUCCESS && p_options != nil)
	{
		t_option_count = MCArrayGetCount(p_options);
		if (!MCMemoryNewArray(t_option_count, t_option_keys) ||
			!MCMemoryNewArray(t_option_count, t_option_values))
			t_result = PRINTER_RESULT_ERROR;
	}
	
	if (t_result == PRINTER_RESULT_SUCCESS)
	{
		convert_options_array_t ctxt;
		ctxt . index = 0;
		ctxt . option_keys = t_option_keys;
		ctxt . option_values = t_option_values;
        
        // FG-2014-05-23: [[ Bugfix 12502 ]] Don't try to convert empty options
        if (p_options != nil && !MCArrayIsEmpty(p_options))
        {
            if (!MCArrayApply(p_options, convert_options_array, &ctxt))
                t_result = PRINTER_RESULT_ERROR;
        }
	}

	if (t_result == PRINTER_RESULT_SUCCESS)
	{
		t_document . option_count = t_option_count;
		t_document . option_keys = t_option_keys;
		t_document . option_values = t_option_values;
		if (!m_device -> BeginDocument(t_document))
			t_result = PRINTER_RESULT_ERROR;
	}

	// OXT-Beyond: the strings are made with malloc, so they are freed with
	//   MCMemoryDeallocate, and whether or not the document could begin. (They
	//   were freed with delete, and not at all if an option's value could not
	//   be converted.)
	if (t_option_keys != nil && t_option_values != nil)
		for(uint32_t i = 0; i < t_option_count; i++)
		{
			MCMemoryDeallocate(t_option_keys[i]);
			MCMemoryDeallocate(t_option_values[i]);
		}

	MCMemoryDeleteArray(t_option_values);
	MCMemoryDeleteArray(t_option_keys);

	// No page has been started yet.
	m_page_started = false;

	return t_result;
}

MCPrinterResult MCCustomPrinterDevice::Finish(void)
{
	// If we are cancelled, do nothing
	if (m_cancelled)
		return PRINTER_RESULT_CANCEL;

	// If we are in an error state, do nothing
	if (m_device -> GetError() != nil)
		return PRINTER_RESULT_ERROR;

	// Finish the current page, if we are inside one
	if (m_page_started &&
		!m_device -> EndPage())
		return PRINTER_RESULT_ERROR;

	// Now finish the document
	if (!m_device -> EndDocument())
		return PRINTER_RESULT_ERROR;

	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCCustomPrinterDevice::Cancel(void)
{
	// If we are cancelled, do nothing
	if (m_cancelled)
		return PRINTER_RESULT_CANCEL;

	// If we are in an error state, do nothing
	if (m_device -> GetError() != nil)
		return PRINTER_RESULT_ERROR;

	m_device -> AbortDocument();

	// Make sure don't call any more methods on the device
	m_cancelled = true;

	return PRINTER_RESULT_CANCEL;
}

MCPrinterResult MCCustomPrinterDevice::Show(void)
{
	// If we are cancelled, do nothing
	if (m_cancelled)
		return PRINTER_RESULT_CANCEL;

	// If we are in an error state, do nothing
	if (m_device -> GetError() != nil)
		return PRINTER_RESULT_ERROR;

	// If we aren't currently in a page, start one
	if (!m_page_started &&
		!StartPage())
		return PRINTER_RESULT_ERROR;

	// End the current page.
	if (!m_device -> EndPage())
		return PRINTER_RESULT_ERROR;

	m_page_started = false;

	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCCustomPrinterDevice::Begin(const MCPrinterRectangle& p_src_rect, const MCPrinterRectangle& p_dst_rect, MCContext*& r_context)
{
	// If we are cancelled, do nothing
	if (m_cancelled)
		return PRINTER_RESULT_CANCEL;

	// If we are in an error state, do nothing
	if (m_device -> GetError() != nil)
		return PRINTER_RESULT_ERROR;

	// Start a page if we aren't already in one
	if (!m_page_started)
		if (!StartPage())
			return PRINTER_RESULT_ERROR;

    // MW-2014-07-30: [[ Bug 12804 ]] Make sure we get left / top round the right way else clipping
    //   is wrong.
	// Calculate the convex integer hull of the source rectangle.
	MCRectangle t_src_rect_hull;
	t_src_rect_hull . x = (int2)floor(p_src_rect . left);
	t_src_rect_hull . y = (int2)floor(p_src_rect . top);
	t_src_rect_hull . width = (uint2)(ceil(p_src_rect . right) - floor(p_src_rect . left));
	t_src_rect_hull . height = (uint2)(ceil(p_src_rect . bottom) - floor(p_src_rect . top));

	// Now create a custom meta context, targeting our device
	MCCustomMetaContext *t_context;
	t_context = new (nothrow) MCCustomMetaContext(t_src_rect_hull);
	if (t_context == nil)
		return PRINTER_RESULT_ERROR;

	m_src_rect = p_src_rect;
	m_dst_rect = p_dst_rect;

	// MW-2010-09-27: [[ Bug 8999 ]] Make sure we use the correct rectangle.
	MCRectangle t_page_rect;
	t_page_rect = MCPrintingGetPrinter() -> GetPageRectangle();
	m_page_rect . left = t_page_rect . x;
	m_page_rect . top = t_page_rect . y;
	m_page_rect . right = t_page_rect . x + t_page_rect . width;
	m_page_rect . bottom = t_page_rect . y + t_page_rect . height;

	r_context = t_context;

	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCCustomPrinterDevice::End(MCContext *p_raw_context)
{
	MCCustomMetaContext *t_context;
	t_context = static_cast<MCCustomMetaContext *>(p_raw_context);

	MCPrinterResult t_result;
	t_result = PRINTER_RESULT_SUCCESS;

	// If we are in an error state, do nothing
	if (t_result == PRINTER_RESULT_SUCCESS &&
		m_cancelled)
		t_result = PRINTER_RESULT_CANCEL;

	if (t_result == PRINTER_RESULT_SUCCESS &&
		m_device -> GetError() != nil)
		t_result = PRINTER_RESULT_ERROR;

	// Attempt to render the meta surface
	if (t_result == PRINTER_RESULT_SUCCESS &&
		!t_context -> render(m_device, m_src_rect, m_dst_rect, m_page_rect))
		t_result = PRINTER_RESULT_ERROR;

	// Delete the context (since we 'own' it by virtue of creating it
	// in ::Begin)
	delete t_context;

	// Return the result
	return t_result;
}

MCPrinterResult MCCustomPrinterDevice::Anchor(const char *p_name, double p_x, double p_y)
{
	// If we are cancelled, do nothing
	if (m_cancelled)
		return PRINTER_RESULT_CANCEL;

	// If we are in an error state, do nothing
	if (m_device -> GetError() != nil)
		return PRINTER_RESULT_ERROR;

	// Start a page if we aren't already in one
	if (!m_page_started)
		if (!StartPage())
			return PRINTER_RESULT_ERROR;

	MCCustomPrinterPoint t_location;
	t_location . x = p_x;
	t_location . y = p_y;
	if (!m_device -> MakeAnchor(t_location, p_name))
		return PRINTER_RESULT_ERROR;

	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCCustomPrinterDevice::Link(const char *p_dest, const MCPrinterRectangle& p_area, MCPrinterLinkType p_type)
{
	// If we are cancelled, do nothing
	if (m_cancelled)
		return PRINTER_RESULT_CANCEL;

	// If we are in an error state, do nothing
	if (m_device -> GetError() != nil)
		return PRINTER_RESULT_ERROR;

	// Start a page if we aren't already in one
	if (!m_page_started)
		if (!StartPage())
			return PRINTER_RESULT_ERROR;

	MCCustomPrinterRectangle t_rect;
	t_rect . left = p_area . left;
	t_rect . top = p_area . top;
	t_rect . right = p_area . right;
	t_rect . bottom = p_area . bottom;
	if (!m_device -> MakeLink(t_rect, p_dest, (MCCustomPrinterLinkType)p_type))
		return PRINTER_RESULT_ERROR;

	return PRINTER_RESULT_SUCCESS;
}

MCPrinterResult MCCustomPrinterDevice::Bookmark(const char *p_title, double p_x, double p_y, int p_depth, bool p_closed)
{
	// If we are cancelled, do nothing
	if (m_cancelled)
		return PRINTER_RESULT_CANCEL;

	// If we are in an error state, do nothing
	if (m_device -> GetError() != nil)
		return PRINTER_RESULT_ERROR;

	// Start a page if we aren't already in one
	if (!m_page_started)
		if (!StartPage())
			return PRINTER_RESULT_ERROR;

	MCCustomPrinterPoint t_location;
	t_location . x = p_x;
	t_location . y = p_y;
	if (!m_device -> MakeBookmark(t_location, p_title, p_depth, p_closed))
		return PRINTER_RESULT_ERROR;

	return PRINTER_RESULT_SUCCESS;
}

bool MCCustomPrinterDevice::StartPage(void)
{
	MCCustomPrinterPage t_page;

	// MW-2010-06-07: [[ Bug 8662 ]] If the page is meant to be landscape, switch
	//   the width and height appropriately.
	if (MCPrintingGetPrinter() -> GetPageOrientation() == PRINTER_ORIENTATION_LANDSCAPE ||
		MCPrintingGetPrinter() -> GetPageOrientation() == PRINTER_ORIENTATION_REVERSE_LANDSCAPE)
	{
		t_page . width = MCPrintingGetPrinter() -> GetPageHeight();
		t_page . height = MCPrintingGetPrinter() -> GetPageWidth();
	}
	else
	{
		t_page . width = MCPrintingGetPrinter() -> GetPageWidth();
		t_page . height = MCPrintingGetPrinter() -> GetPageHeight();
	}

	t_page . scale = MCPrintingGetPrinter() -> GetPageScale();
	
	if (!m_device -> BeginPage(t_page))
		return false;

	m_page_started = true;

	return true;
}

////////////////////////////////////////////////////////////////////////////////

MCCustomPrinter::MCCustomPrinter(MCStringRef p_name, MCCustomPrintingDevice *p_device)
{
	m_device_options = nil;
	m_device_name = MCValueRetain(p_name);
	m_device = p_device;
}

MCCustomPrinter::~MCCustomPrinter(void)
{
	m_device -> Destroy();

	// We do this here since the MCCustomPrinter instance has a limited lifetime - the
	// scope of a single print loop.
	Finalize();

	MCValueRelease(m_device_name);
	MCValueRelease(m_device_options);
}

void MCCustomPrinter::SetDeviceOptions(MCArrayRef p_options)
{
	MCValueRelease(m_device_options);
	m_device_options = nil;

	if (p_options != nil)
		/* UNCHECKED */ MCArrayCopy(p_options, m_device_options);
}

void MCCustomPrinter::DoInitialize(void)
{
}

void MCCustomPrinter::DoFinalize(void)
{
}

bool MCCustomPrinter::DoReset(MCStringRef p_name)
{
	return MCStringIsEqualTo(p_name, m_device_name, kMCStringOptionCompareCaseless);
}

bool MCCustomPrinter::DoResetSettings(MCDataRef p_settings)
{
	return MCDataIsEmpty(p_settings);
}

bool MCCustomPrinter::DoFetchName(MCStringRef& r_name)
{
    return MCStringCopy(m_device_name, r_name);
}

void MCCustomPrinter::DoResync(void)
{
}

void MCCustomPrinter::DoFetchSettings(void*& r_buffer, uint4& r_length)
{
	r_buffer = nil;
	r_length = 0;
}

MCPrinterDialogResult MCCustomPrinter::DoPrinterSetup(bool p_window_modal, Window p_owner)
{
	return PRINTER_DIALOG_RESULT_ERROR;
}

MCPrinterDialogResult MCCustomPrinter::DoPageSetup(bool p_window_modal, Window p_owner)
{
	return PRINTER_DIALOG_RESULT_ERROR;
}

MCPrinterResult MCCustomPrinter::DoBeginPrint(MCStringRef p_document, MCPrinterDevice*& r_device)
{
	MCPrinterResult t_result;
	t_result = PRINTER_RESULT_SUCCESS;

	MCCustomPrinterDevice *t_printer_device;
	t_printer_device = nil;
	if (t_result == PRINTER_RESULT_SUCCESS)
	{
		t_printer_device = new (nothrow) MCCustomPrinterDevice(m_device);
		if (t_printer_device == nil)
			t_result = PRINTER_RESULT_ERROR;
	}
	
	if (t_result == PRINTER_RESULT_SUCCESS)
    {
        MCAutoStringRefAsUTF8String t_doc;
        /* UNCHECKED */ t_doc . Lock(p_document);
        // OXT-Beyond: the file is this printer's own. (It was that of the script's
        //   printer, which is another when Linux's has its pages made by this one)
        t_result = t_printer_device -> Start(*t_doc, GetDeviceOutputLocation(), m_device_options);
    }

	if (t_result == PRINTER_RESULT_SUCCESS)
		r_device = t_printer_device;
	else
		delete t_printer_device;

	return t_result;
}

MCPrinterResult MCCustomPrinter::DoEndPrint(MCPrinterDevice* p_device)
{
	MCCustomPrinterDevice *t_device;
	t_device = static_cast<MCCustomPrinterDevice *>(p_device);

	MCPrinterResult t_result;
	t_result = t_device -> Finish();

	delete t_device;

	return t_result;
}

////////////////////////////////////////////////////////////////////////////////

typedef MCCustomPrintingDevice *(*MCCustomPrinterCreateProc)(void);

bool MCCustomPrinterCreate(MCStringRef p_destination, MCStringRef p_filename, MCArrayRef p_options, MCCustomPrinter*& r_printer)
{
	MCCustomPrintingDevice *t_device;
	t_device = nil;
	if (MCStringIsEqualToCString(p_destination, "pdf", kMCCompareCaseless))
	{
		// To generalize/improve in the future if we open up the custom printing
		// device interface :o)
		static MCCustomPrinterCreateProc s_revpdfprinter_create = nil;
        
        static MCSAutoLibraryRef s_revpdfprinter;
		if (!s_revpdfprinter.IsSet())
		{
            &s_revpdfprinter = MCU_library_load(MCSTR("./revpdfprinter"));
            
			if (s_revpdfprinter.IsSet())
			{
				s_revpdfprinter_create = (MCCustomPrinterCreateProc)MCU_library_lookup(*s_revpdfprinter,
                                                                                       MCSTR("MCCustomPrinterCreate"));
			}
		}

		if (s_revpdfprinter_create != nil)
			t_device = s_revpdfprinter_create();
		else
			t_device = nil;
	}

	if (t_device == nil)
    {
        return false;
    }

	// OXT-Beyond: the file's path is resolved as an opened file's is
	// (MCS_open), so that "~" names the home folder on Linux and macOS:
	// "open printing to pdf" took it for a folder named "~" in the default
	// folder, and printing to "~/Documents/x.pdf" failed. A relative path
	// names the file it did, in the default folder, and an empty one is
	// left empty (resolved, it would name the default folder itself)
	MCAutoStringRef t_resolved_path, t_native_path;
	if (p_filename != nil)
	{
		if (MCStringIsEmpty(p_filename) ||
			!MCS_resolvepath(p_filename, &t_resolved_path))
			t_resolved_path = p_filename;
		/* UNCHECKED */ MCS_pathtonative(*t_resolved_path, &t_native_path);
	}

	MCCustomPrinter *t_printer;
	t_printer = new (nothrow) MCCustomPrinter(p_destination, t_device);
	t_printer -> Initialize();
	t_printer -> SetDeviceName(p_destination);
	t_printer -> SetDeviceOutput(PRINTER_OUTPUT_FILE, *t_native_path);
	t_printer -> SetDeviceOptions(p_options);

	// (the pages are as they are set for the printer)
	MCPrinter *t_current;
	t_current = MCPrintingGetPrinter();
	t_printer -> SetPageSize(t_current -> GetPageWidth(), t_current -> GetPageHeight());
	t_printer -> SetPageOrientation(t_current -> GetPageOrientation());
	t_printer -> SetPageMargins(t_current -> GetPageLeftMargin(), t_current -> GetPageTopMargin(), t_current -> GetPageRightMargin(), t_current -> GetPageBottomMargin());
	t_printer -> SetPageScale(t_current -> GetPageScale());
	t_printer -> SetLayoutShowBorders(t_current -> GetLayoutShowBorders());
	t_printer -> SetLayoutSpacing(t_current -> GetLayoutRowSpacing(), t_current -> GetLayoutColumnSpacing());
	t_printer -> SetLayoutRowsFirst(t_current -> GetLayoutRowsFirst());
	t_printer -> SetLayoutScale(t_current -> GetLayoutScale());
	
	// MW-2010-09-27: [[ Bug 8999 ]] Make sure the device rectangle reflects the page rectangle.
	t_printer -> SetDeviceRectangle(t_printer -> GetPageRectangle());

	r_printer = t_printer;

	return true;
}
