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

class MCNullPrinter: public MCPrinter
{
protected:
	void DoInitialize(void) {}
	void DoFinalize(void) {}

	bool DoReset(MCStringRef p_name) {return false;}
	bool DoResetSettings(MCDataRef p_settings) {return false;}

	bool DoFetchName(MCStringRef& r_name) {return MCStringCopy(kMCEmptyString, r_name);}
	void DoFetchSettings(void*& r_buffer, uint4& r_length) {r_buffer = NULL; r_length = 0;}

	void DoResync(void) {}

	MCPrinterDialogResult DoPrinterSetup(bool p_window_modal, Window p_owner) {return PRINTER_DIALOG_RESULT_ERROR;}
	MCPrinterDialogResult DoPageSetup(bool p_window_modal, Window p_owner) {return PRINTER_DIALOG_RESULT_ERROR;}

	MCPrinterResult DoBeginPrint(MCStringRef p_document, MCPrinterDevice*& r_device) {return PRINTER_RESULT_ERROR;}
	MCPrinterResult DoEndPrint(MCPrinterDevice* p_device) {return PRINTER_RESULT_ERROR;}
};

namespace
{

class EngineScreenHost : public MCScreenHost
{
public:
	bool DispatchEvent(void) override
	{
		return MCEventQueueDispatch();
	}

	void QueueEvents(void) override
	{
		MCModeQueueEvents();
	}

	MCPrinter *CreateNullPrinter(void) override
	{
		return new MCNullPrinter;
	}
};

}

void MCEngineConnectScreen(void)
{
	static EngineScreenHost s_screen_host;
	MCScreenSetHost(&s_screen_host);
}
