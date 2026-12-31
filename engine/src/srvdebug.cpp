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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "oxtio.h"


#include "scriptflow.h"
#include "debug.h"
#include "scriptcontexts.h"
#include "oxterror.h"
#include "osspec.h"

#include "srvcgi.h"
#include "srvscript.h"
#include "srvdebug.h"
#include "srvmain.h"

////////

extern bool IreviamDebuggerConnect(const char *p_site, const char *p_url);
extern void IreviamDebuggerDisconnect(void);
extern bool IreviamDebuggerUpdate(uint32_t p_until);
extern bool IreviamDebuggerRun(const char *p_reason, const char *p_file, uint32_t line, uint32_t pos);

extern void OXTVariableViewEnter(OXTExecContext &ctxt);
extern void OXTVariableViewLeave(void);

////////

enum OXTDebugActionTag
{
	kOXTDebugActionNone,
	kOXTDebugActionPause,
	kOXTDebugActionContinue,
	kOXTDebugActionStop,
	kOXTDebugActionStepInto,
	kOXTDebugActionStepOver,
	kOXTDebugActionStepOut,
	kOXTDebugActionBreak
};

static bool s_debugging = false;

#ifdef _IREVIAM
static uint32_t s_interrupts = 0;
#endif

static OXTDebugActionTag s_action = kOXTDebugActionNone;
static uint32_t s_current_context = 0;


////////////////////////////////////////////////////////////////////////
//
//  BREAKPOINT TABLE
//

struct OXTServerBreakpoint
{
	uint4 file;
	uint4 row;
};

static OXTServerBreakpoint *s_breakpoints = NULL;
static uint4 s_breakpoint_count = 0;

// Search for the given breakpoint, returning either its entry, or
// the one that would follow it were it to exist.
static uint4 BreakpointsSearch(uint4 p_file, uint4 p_row)
{
	uint4 t_low, t_high;
	t_low = 0;
	t_high = s_breakpoint_count;
	while(t_low < t_high)
	{
		// Find the mid point (always rounding down)
		uint4 t_mid;
		t_mid = (t_low + t_high) / 2;
		
		// Compare t_mid with breakpoint
		int d;
		d = s_breakpoints[t_mid] . file - p_file;
		if (d == 0)
			d = s_breakpoints[t_mid] . row - p_row;
		
		if (d > 0)
			t_high = t_mid;
		else if (d < 0)
			t_low = t_mid + 1;
		else
			return t_mid;
	}
	
	// t_low == t_high == entry after an exact match.
	return t_high;
}

////////////////////////////////////////////////////////////////////////
//
//  UTILITIES
//

static bool GetFileForContext(OXTExecContext &ctxt, OXTStringRef &r_file)
{
    OXTAutoStringRef t_file;
    if (OXTServerGetScript() -> GetFileForContext(ctxt, &t_file))
    {
        if (!OXTStringBeginsWith(*t_file, cgi_get_document_root(), kOXTStringOptionCompareExact))
            return OXTStringCopy(*t_file, r_file);
	
        return OXTStringCopySubstring(*t_file, OXTRangeMake(OXTStringGetLength(cgi_get_document_root()), UINDEX_MAX), r_file);
    }

    return false;
}

////////////////////////////////////////////////////////////////////////
//
//  INTERFACE TO ENGINE
//

bool OXTServerDebugConnect(OXTStringRef p_site, OXTStringRef p_url)
{
#ifdef _IREVIAM
	s_debugging = IreviamDebuggerConnect(OXTStringGetCString(p_site), OXTStringGetCString(p_url));
	if (s_debugging)
	{
		OXTS_set_errormode(kOXTSErrorModeDebugger);
		OXTDebugger::SetIsStepping(true);
	}
#endif
	
	return s_debugging;
}

void OXTServerDebugDisconnect(void)
{
#ifdef _IREVIAM
	if (s_debugging)
		IreviamDebuggerDisconnect();
#endif
}

void OXTServerDebugInterrupt(void)
{
#ifdef _IREVIAM
	if (!s_debugging)
		return;
	
	// If we get an 'interrupt' it means that the debugger needs to be serviced before
	// doing anything further. Therefore, we make sure that it steps, and set a flag
	// to ensure we do so.
	s_interrupts += 1;
#endif
}

void OXTServerDebugTrace(OXTExecContext &ctxt, uint2 p_row, uint2 p_col)
{
#ifdef _IREVIAM
	if (!s_debugging)
		return;
	
	// If we were interrupted, make sure we service the debugger.
	s_debugging = IreviamDebuggerUpdate(s_interrupts);
	
	// Check that we are still debugging, if not terminate
	if (!s_debugging)
	{
		s_action = kOXTDebugActionNone;
		OXTExitToTop::SetAsked(true);
		OXTDebugger::SetIsStepping(false);
		return;
	}
		
	// Check that we are in something we can debug
	uint4 t_file_index;
	t_file_index = OXTServerGetScript() -> GetFileIndexForContext(ep);
	if (t_file_index == 0)
		return;
	
	// If there is no action, or we are stepping over or out, check breakpoint
	// list. (The other cases all run the debugger regardless).
	if (s_action == kOXTDebugActionNone || s_action == kOXTDebugActionStepOver || s_action == kOXTDebugActionStepOut)
	{
		// Look for a matching entry
		uint4 t_index;
		t_index = BreakpointsSearch(t_file_index, p_row);
		
		// If the returned index *is* what we are looking for, change the action to 'break'
		if (t_index < s_breakpoint_count &&
			s_breakpoints[t_index] . file == t_file_index && s_breakpoints[t_index] . row == p_row)
			s_action = kOXTDebugActionBreak;
	}
	
	// Do the appropriate thing based on the current action.
	switch(s_action)
	{
		case kOXTDebugActionNone:
			// Nothing to check for, so just carry on with execution
			break;
			
		case kOXTDebugActionPause:
			// Make sure the debug action is none.
			s_action = kOXTDebugActionNone;
			
			// We are pausing, so run the debugger
			OXTS_flush(IO_stdout);
			
			OXTVariableViewEnter(ctxt);
			s_debugging = IreviamDebuggerRun("pause", GetFileForContext(ctxt), p_row, p_col);
			OXTVariableViewLeave();
			break;
			
		case kOXTDebugActionStepInto:
			// Stepping into is easy - we just pause!
			s_action = kOXTDebugActionNone;
			OXTS_flush(IO_stdout);
			
			OXTVariableViewEnter(ctxt);
			s_debugging = IreviamDebuggerRun("step", GetFileForContext(ctxt), p_row, p_col);
			OXTVariableViewLeave();
			break;
			
		case kOXTDebugActionStepOver:
			// For stepping over, we run until we reach the same context again.
			if (OXTScriptContexts::GetCount() == s_current_context)
			{
				s_action = kOXTDebugActionNone;
				OXTS_flush(IO_stdout);

				OXTVariableViewEnter(ctxt);
				s_debugging = IreviamDebuggerRun("step", GetFileForContext(ctxt), p_row, p_col);
				OXTVariableViewLeave();
			}
			break;
			
		case kOXTDebugActionStepOut:
			// For stepping out, we run until we are an earlier context
			if (OXTScriptContexts::GetCount() < s_current_context)
			{
				s_action = kOXTDebugActionNone;
				OXTS_flush(IO_stdout);
				
				OXTVariableViewEnter(ctxt);
				s_debugging = IreviamDebuggerRun("step", GetFileForContext(ctxt), p_row, p_col);
				OXTVariableViewLeave();
			}
			break;
			
		case kOXTDebugActionBreak:
			// We hit an implicit breakpoint
			s_action = kOXTDebugActionNone;
			OXTS_flush(IO_stdout);
			
			OXTVariableViewEnter(&ep);
			s_debugging = IreviamDebuggerRun("break", GetFileForContext(ctxt), p_row, p_col);
			OXTVariableViewLeave();
			break;
	}
	
	// Now handle 'stop' - we do this here, because any of the non-trivial
	// other actions could result in a stop request.
	// Note we also terminate if debugging stops.
	if (s_action == kOXTDebugActionStop && s_debugging || !s_debugging)
	{
		s_action = kOXTDebugActionNone;
		OXTDebugger::SetIsStepping(false);
		OXTExitToTop::SetAsked(true);
	}
#endif
}

void OXTServerDebugBreak(OXTExecContext &ctxt, uint2 p_row, uint2 p_col)
{
#ifdef _IREVIAM
	if (!s_debugging)
		return;
	
	// Check that we are in something we can debug
	const char *t_file;
	t_file = GetFileForContext(ctxt);
	if (t_file == NULL)
		return;

	// Reset the debug action to none.
	s_action = kOXTDebugActionNone;
	
	// Run the debugger with due to a 'break'
	OXTS_flush(IO_stdout);
	
	OXTVariableViewEnter(ctxt);
	s_debugging = IreviamDebuggerRun("break", t_file, p_row, p_col);
	OXTVariableViewLeave();

	// Check for stop
	// Note we also terminate if debugging stops.
	if (s_action == kOXTDebugActionStop && s_debugging || !s_debugging)
	{
		s_action = kOXTDebugActionNone;
		OXTDebugger::SetIsStepping(false);
		OXTExitToTop::SetAsked(true);
	}
#endif
}

void OXTServerDebugError(OXTExecContext& ctxt, uint2 p_row, uint2 p_col, uint2 p_id)
{
#ifdef _IREVIAM
	if (!s_debugging)
		return;
	
	// Check that we are in something we can debug
	const char *t_file;
	t_file = GetFileForContext(ctxt);
	if (t_file == NULL)
		return;
	
	// Run the debugger due to an error
	OXTS_flush(IO_stdout);
	
	OXTVariableViewEnter(ctxt);
	s_debugging = IreviamDebuggerRun("error", t_file, p_row, p_col);
	OXTVariableViewLeave();
	
	// Exit all
	s_action = kOXTDebugActionNone;
	OXTDebugger::SetIsStepping(false);
	OXTExitToTop::SetAsked(true);
#endif
}

void OXTServerDebugVariableChanged(OXTExecContext& ctxt, OXTNameRef p_name)
{
}

////////////////////////////////////////////////////////////////////////////////
//
//  INTERFACE TO DEBUGGER
//

typedef bool (*OXTServerDebugListVariablesCallback)(void *p_context, uint32_t p_index, uint32_t p_depth, bool p_array, bool p_expanded, const char *p_name, const char *p_value);

void OXTServerDebugAction(OXTStringRef p_action)
{
	if (OXTStringIsEqualToCString(p_action, "stop", kOXTCompareExact))
		s_action = kOXTDebugActionStop;
	else if (OXTStringIsEqualToCString(p_action, "pause", kOXTCompareExact))
		s_action = kOXTDebugActionPause;
	else if (OXTStringIsEqualToCString(p_action, "step over", kOXTCompareExact))
	{
		s_action = kOXTDebugActionStepOver;
		s_current_context = OXTScriptContexts::GetCount();
	}
	else if (OXTStringIsEqualToCString(p_action, "step into", kOXTCompareExact))
	{
		s_action = kOXTDebugActionStepInto;
		s_current_context = OXTScriptContexts::GetCount();
	}
	else if (OXTStringIsEqualToCString(p_action, "step out", kOXTCompareExact))
	{
		s_action = kOXTDebugActionStepOut;
		s_current_context = OXTScriptContexts::GetCount();
	}
}

void OXTServerDebugBreakpoint(OXTStringRef p_action, OXTStringRef p_file, uint32_t p_row, uint32_t p_column)
{
	bool t_add;
	t_add = OXTStringIsEqualToCString(p_action, "add", kOXTCompareExact);
	
	// Construct the absolute file path.
	OXTAutoStringRef t_filename;
    
	if (OXTStringGetNativeCharAtIndex(p_file, 0) != '/')
        /* UNCHECKED */ OXTStringFormat(&t_filename, "%@/%@", cgi_get_document_root(), p_file);
    else
        /* UNCHECKED */ t_filename = p_file;
		
	// Lookup the file's index - creating an entry if we are 'adding' a breakpoint.
	uint4 t_file;
	t_file = OXTServerGetScript() -> FindFileIndex(*t_filename, t_add);
	
	// If we didn't find an entry there can't be a breakpoint on it so exit.
	if (t_file == 0)
		return;
	
	// Find the entry matching the breakpoint, or the one that would follow it were it to exist.
	uint4 t_entry;
	t_entry = BreakpointsSearch(t_file, p_row);
	
	bool t_matches;
	t_matches = t_entry < s_breakpoint_count &&
				s_breakpoints[t_entry] . file == t_file &&
				s_breakpoints[t_entry] . row == p_row;
	
	if (!t_add)
	{
		// If we are removing and it doesn't exist, exit
		if (!t_matches)
			return;
		
		// Otherwise delete it
		memmove(s_breakpoints + t_entry, s_breakpoints + t_entry + 1, s_breakpoint_count - t_entry - 1);
		s_breakpoint_count -= 1;
	}
	else
	{
		// If we are adding and it exists, exit
		if (t_matches)
			return;
		
		// Otherwise insert it
		s_breakpoints = static_cast<OXTServerBreakpoint *>(realloc(s_breakpoints, sizeof(OXTServerBreakpoint) * (s_breakpoint_count + 1)));
		memmove(s_breakpoints + t_entry + 1, s_breakpoints + t_entry, s_breakpoint_count - t_entry);
		s_breakpoints[t_entry] . file = t_file;
		s_breakpoints[t_entry] . row = p_row;
		s_breakpoint_count += 1;
	}
	
}

void OXTServerDebugGet(OXTStringRef p_property, OXTStringRef& r_result)
{
    OXTStringRef t_error;
	
	if (OXTStringIsEqualToCString(p_property, "execution error", kOXTCompareExact))
        /* UNCHECKED */ OXTeerror -> copyasstringref(t_error);
	else if (OXTStringIsEqualToCString(p_property, "parse error", kOXTCompareExact))
        OXTperror -> copyasstringref(t_error);
    else if (OXTStringIsEqualToCString(p_property, "files", kOXTCompareExact))
        t_error = OXTValueRetain(kOXTEmptyString);
	else
		t_error = OXTValueRetain(kOXTEmptyString);

    r_result = t_error;
}

void OXTServerDebugPut(OXTStringRef p_property, OXTStringRef p_value)
{
}
