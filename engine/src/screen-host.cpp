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
   Seth Morrow (2026), Tom Perry (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "eventqueue.h"
#include "mode.h"
#include "printer.h"
#include "screen-host.h"

////////////////////////////////////////////////////////////////////////////////

// The rest of the engine, as a screen knows it (screen-host.h)

class OXTNullPrinter: public OXTPrinter
{
protected:
	void DoInitialize(void) {}
	void DoFinalize(void) {}

	bool DoReset(OXTStringRef p_name) {return false;}
	bool DoResetSettings(OXTDataRef p_settings) {return false;}

	bool DoFetchName(OXTStringRef& r_name) {return OXTStringCopy(kOXTEmptyString, r_name);}
	void DoFetchSettings(void*& r_buffer, uint4& r_length) {r_buffer = NULL; r_length = 0;}

	void DoResync(void) {}

	OXTPrinterDialogResult DoPrinterSetup(bool p_window_modal, Window p_owner) {return PRINTER_DIALOG_RESULT_ERROR;}
	OXTPrinterDialogResult DoPageSetup(bool p_window_modal, Window p_owner) {return PRINTER_DIALOG_RESULT_ERROR;}

	OXTPrinterResult DoBeginPrint(OXTStringRef p_document, OXTPrinterDevice*& r_device) {return PRINTER_RESULT_ERROR;}
	OXTPrinterResult DoEndPrint(OXTPrinterDevice* p_device) {return PRINTER_RESULT_ERROR;}
};

namespace
{

class EngineScreenHost : public OXTScreenHost
{
public:
	bool DispatchEvent(void) override
	{
		return OXTEventQueueDispatch();
	}

	void QueueEvents(void) override
	{
		OXTModeQueueEvents();
	}

	OXTPrinter *CreateNullPrinter(void) override
	{
		return new OXTNullPrinter;
	}
};

}

void OXTEngineConnectScreen(void)
{
	static EngineScreenHost s_screen_host;
	OXTScreenSetHost(&s_screen_host);
}
