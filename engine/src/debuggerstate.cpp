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

#include "debug.h"
#include "debuggerstate.h"
#include "object.h"
#include "stack.h"

////////////////////////////////////////////////////////////////////////////////

// What the debugger keeps: the breakpoints, the watched variables, and how it goes through a
// script. What it does with them is in debug.cpp. Everything that is deleted or closed tells the
// debugger to forget it, and needs no more than this.

static OXTDebuggerState s_state;

OXTDebuggerState& OXTDebuggerGetState(void)
{
	return s_state;
}

OXTStackHandle OXTDebugger::s_trace_stack;
bool OXTDebugger::s_trace_return = true;
Window OXTDebugger::s_window = nil;

void OXTDebugger::Initialize(void)
{
	Finalize();
	s_is_stepping = false;
	s_trace_return = true;
	s_state.trace_abort = false;
	s_state.trace_until = MAXUINT2;
	s_window = nil;
	s_state.in_trace_error = false;
}

void OXTDebugger::Finalize(void)
{
	s_state.watched_variables.clear();
	s_watch_count = 0;
	s_state.breakpoints.clear();
	s_breakpoint_count = 0;
	s_trace_stack = nil;
	s_state.stopped_object = nil;
}

////////////////////////////////////////////////////////////////////////////////

OXTStack *OXTDebugger::GetTraceStack(void)
{
	return s_trace_stack.IsValid() ? s_trace_stack.Get() : nil;
}

void OXTDebugger::SetTraceStack(OXTStack *p_stack)
{
	s_trace_stack = p_stack;
}

bool OXTDebugger::GetTraceAbort(void)
{
	return s_state.trace_abort;
}

void OXTDebugger::SetTraceAbort(bool p_abort)
{
	s_state.trace_abort = p_abort;
}

uint4 OXTDebugger::GetTraceUntil(void)
{
	return s_state.trace_until;
}

void OXTDebugger::SetTraceUntil(uint4 p_until)
{
	s_state.trace_until = p_until;
}

void OXTDebugger::LetGo(void)
{
	s_trace_stack = nil;
	s_state.trace_abort = true;
	s_trace_return = true;
}

void OXTDebugger::ForgetWindow(Window p_window)
{
	if (s_window == p_window)
		s_window = nil;
}

////////////////////////////////////////////////////////////////////////////////

void OXTDebugger::ForgetObject(OXTObject *p_object)
{
	// (They stay in the list, with no object: as long as there is one there, the debugger
	// hears of what fails)
	for (OXTBreakpoint& t_breakpoint : s_state.breakpoints)
	{
		if (!t_breakpoint.object || t_breakpoint.object == p_object)
		{
			t_breakpoint.object = nil;
			t_breakpoint.line = 0;
			t_breakpoint.info.Reset();
		}
	}
}

bool OXTDebugger::CopyBreakpoints(OXTStringRef& r_text)
{
	OXTAutoListRef t_list;
	if (!OXTListCreateMutable('\n', &t_list))
		return false;

	for (const OXTBreakpoint& t_breakpoint : s_state.breakpoints)
	{
		// MW-2005-06-26: Fix breakpoint crash issue - ignore any breakpoints with NULL object
		if (!t_breakpoint.object)
			continue;

		OXTAutoListRef t_items;
		OXTAutoValueRef t_id;
		OXTAutoStringRef t_line;
		if (!OXTListCreateMutable(',', &t_items) ||
			!t_breakpoint.object->names(P_LONG_ID, &t_id) ||
			!OXTListAppend(*t_items, *t_id) ||
			!OXTStringFormat(&t_line, "%d", t_breakpoint.line) ||
			!OXTListAppend(*t_items, *t_line) ||
			(!OXTStringIsEmpty(*t_breakpoint.info) && !OXTListAppend(*t_items, *t_breakpoint.info)) ||
			!OXTListAppend(*t_list, *t_items))
			return false;
	}

	return OXTListCopyAsString(*t_list, r_text);
}

bool OXTDebugger::CopyWatchedVariables(OXTStringRef& r_text)
{
	OXTAutoListRef t_list;
	if (!OXTListCreateMutable('\n', &t_list))
		return false;

	for (const OXTWatchedVariable& t_watched : s_state.watched_variables)
	{
		OXTAutoListRef t_items;
		OXTAutoValueRef t_id;
		if (!OXTListCreateMutable(',', &t_items) ||
			(t_watched.object && !t_watched.object->names(P_LONG_ID, &t_id)) ||
			!OXTListAppend(*t_items, t_id.IsSet() ? *t_id : kOXTEmptyString) ||
			!OXTListAppend(*t_items, t_watched.handlername.IsSet() ? *t_watched.handlername : kOXTEmptyName) ||
			!OXTListAppend(*t_items, *t_watched.varname) ||
			// SN-2014-09-18: [[ Bug 13453 ]] A watched variable's expression is never nil
			!OXTListAppend(*t_items, *t_watched.expression) ||
			!OXTListAppend(*t_list, *t_items))
			return false;
	}

	return OXTListCopyAsString(*t_list, r_text);
}

////////////////////////////////////////////////////////////////////////////////
