/* Copyright (C) 2015 LiveCode Ltd.
 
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

#include "prefix.h"
#include "uidc.h"

#include <libbrowser.h>

////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF bool OXTEngineRunloopWait();
extern "C" OXT_DLLEXPORT_DEF void OXTEngineRunloopBreakWait();
extern "C" OXT_DLLEXPORT_DEF bool OXTEngineAddRunloopAction(OXTRunloopActionCallback p_callback, void *p_context, OXTRunloopActionRef &r_action);
extern "C" OXT_DLLEXPORT_DEF void OXTEngineRemoveRunloopAction(OXTRunloopActionRef p_action);

static uinteger_t s_runloop_initialized = 0;
static OXTRunloopActionRef s_runloop_action = nil;

extern "C" bool OXTEngineBrowserLibrarySetupRunloop()
{
	bool t_success = true;
	
	if (s_runloop_initialized == 0)
	{
		if (t_success)
		{
			OXTBrowserLibrarySetWaitFunction(OXTEngineRunloopWait);
			OXTBrowserLibrarySetBreakWaitFunction(OXTEngineRunloopBreakWait);
		}
		
		OXTBrowserRunloopCallback t_callback;
		void *t_context;
		if (t_success)
			t_success = OXTBrowserLibraryGetRunloopCallback(t_callback, t_context);
		
		OXTRunloopActionRef t_action = nil;
		if (t_success)
			t_success = OXTEngineAddRunloopAction(t_callback, t_context, t_action);
		
		if (t_success)
			s_runloop_action = t_action;
	}
	
	if (t_success)
		s_runloop_initialized++;
	
	return t_success;
}

extern "C" void OXTEngineBrowserLibraryTeardownRunloop()
{
	if (s_runloop_initialized > 1)
	{
		s_runloop_initialized--;
		return;
	}

	OXTEngineRemoveRunloopAction(s_runloop_action);
	s_runloop_action = nil;
	s_runloop_initialized = 0;
}

////////////////////////////////////////////////////////////////////////////////

extern "C" bool com_livecode_extensions_libbrowser_Initialize()
{
	return OXTBrowserLibraryInitialize();
}

extern "C" void com_livecode_extensions_libbrowser_Finalize(void)
{
	OXTBrowserLibraryFinalize();
}

////////////////////////////////////////////////////////////////////////////////
