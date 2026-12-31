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

#ifndef __OXT_WIN32PRINTER__
#define __OXT_WIN32PRINTER__

#ifndef __OXT_PRINTER__
#include "printer.h"
#endif

class OXTWindowsPrinterDevice: public OXTPrinterDevice
{
public:
	OXTWindowsPrinterDevice(void);
	~OXTWindowsPrinterDevice(void);

	//

	OXTPrinterResult Start(HDC p_dc, const wchar_t *p_document_name, const wchar_t *p_output_file);
	OXTPrinterResult Finish(void);

	//

	const char *Error(void) const;

	OXTPrinterResult Cancel(void);

	OXTPrinterResult Show(void);

	OXTPrinterResult Begin(const OXTPrinterRectangle& p_src_rect, const OXTPrinterRectangle& p_dst_rect, OXTContext*& r_context);
	OXTPrinterResult End(OXTContext *p_context);

	OXTPrinterResult Anchor(const char *name, double x, double y);
	OXTPrinterResult Link(const char *dest, const OXTPrinterRectangle& area, OXTPrinterLinkType type);
	OXTPrinterResult Bookmark(const char *title, double x, double y, int depth, bool closed);

private:
	void Default(void);
	void SetError(const char *p_message);

	HDC m_dc;
	char *m_error;
	int m_page_started;

	OXTPrinterRectangle m_src_rect, m_dst_rect;
};

class OXTWindowsPrinter: public OXTPrinter
{
public:
	HDC GetDC(bool p_synchronize = false);

	OXTWindowsPrinter()
	{
		m_name = OXTValueRetain(kOXTEmptyString);
	}

	~OXTWindowsPrinter()
	{
		OXTValueRelease(m_name);
	}

protected:
	void DoInitialize(void);
	void DoFinalize(void);

	bool DoReset(OXTStringRef p_name);
	bool DoResetSettings(OXTDataRef p_settings);

	void DoFetchSettings(void*& r_buffer, uint4& r_length);
	bool DoFetchName(OXTStringRef& r_name);

	void DoResync(void);

	OXTPrinterDialogResult DoPrinterSetup(bool p_window_modal, Window p_owner);
	OXTPrinterDialogResult DoPageSetup(bool p_window_modal, Window p_owner);

	OXTPrinterResult DoBeginPrint(OXTStringRef p_document_name, OXTPrinterDevice*& r_device);
	OXTPrinterResult DoEndPrint(OXTPrinterDevice* p_device);

private:
	void Synchronize(void);
	void Reset(OXTStringRef p_name, DEVMODEW *p_devmode, bool p_chosen = false);
	
	bool FetchDialogData(HGLOBAL& r_devmode_handle, HGLOBAL& r_devnames_handle);
	void StoreDialogData(HGLOBAL p_devmode_handle, HGLOBAL p_devnames_handle);

	bool DecodeSettings(OXTDataRef p_settings, OXTStringRef &r_name, DEVMODEW* &r_devmode);
	void EncodeSettings(OXTStringRef p_name, DEVMODEW* p_devmode, OXTDataRef &r_buffer);

	HDC LockDC(void);
	void UnlockDC(void);
	void ChangeDC(void);

	bool m_valid;
	OXTStringRef m_name;
	DEVMODEW *m_devmode;

	HDC m_dc;
	bool m_dc_locked;
	bool m_dc_changed;
};

#endif
