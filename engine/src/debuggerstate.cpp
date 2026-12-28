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

static MCDebuggerState s_state;

MCDebuggerState& MCDebuggerGetState(void)
{
	return s_state;
}

MCStackHandle MCDebugger::s_trace_stack;
bool MCDebugger::s_trace_return = true;
Window MCDebugger::s_window = nil;

void MCDebugger::Initialize(void)
{
	Finalize();
	s_is_stepping = false;
	s_trace_return = true;
	s_state.trace_abort = false;
	s_state.trace_until = MAXUINT2;
	s_window = nil;
	s_state.in_trace_error = false;
}

void MCDebugger::Finalize(void)
{
	s_state.watched_variables.clear();
	s_watch_count = 0;
	s_state.breakpoints.clear();
	s_breakpoint_count = 0;
	s_trace_stack = nil;
	s_state.stopped_object = nil;
}

////////////////////////////////////////////////////////////////////////////////

MCStack *MCDebugger::GetTraceStack(void)
{
	return s_trace_stack.IsValid() ? s_trace_stack.Get() : nil;
}

void MCDebugger::SetTraceStack(MCStack *p_stack)
{
	s_trace_stack = p_stack;
}

bool MCDebugger::GetTraceAbort(void)
{
	return s_state.trace_abort;
}

void MCDebugger::SetTraceAbort(bool p_abort)
{
	s_state.trace_abort = p_abort;
}

uint4 MCDebugger::GetTraceUntil(void)
{
	return s_state.trace_until;
}

void MCDebugger::SetTraceUntil(uint4 p_until)
{
	s_state.trace_until = p_until;
}

void MCDebugger::LetGo(void)
{
	s_trace_stack = nil;
	s_state.trace_abort = true;
	s_trace_return = true;
}

void MCDebugger::ForgetWindow(Window p_window)
{
	if (s_window == p_window)
		s_window = nil;
}

////////////////////////////////////////////////////////////////////////////////

void MCDebugger::ForgetObject(MCObject *p_object)
{
	// (They stay in the list, with no object: as long as there is one there, the debugger
	// hears of what fails)
	for (MCBreakpoint& t_breakpoint : s_state.breakpoints)
	{
		if (!t_breakpoint.object || t_breakpoint.object == p_object)
		{
			t_breakpoint.object = nil;
			t_breakpoint.line = 0;
			t_breakpoint.info.Reset();
		}
	}
}

bool MCDebugger::CopyBreakpoints(MCStringRef& r_text)
{
	MCAutoListRef t_list;
	if (!MCListCreateMutable('\n', &t_list))
		return false;

	for (const MCBreakpoint& t_breakpoint : s_state.breakpoints)
	{
		// MW-2005-06-26: Fix breakpoint crash issue - ignore any breakpoints with NULL object
		if (!t_breakpoint.object)
			continue;

		MCAutoListRef t_items;
		MCAutoValueRef t_id;
		MCAutoStringRef t_line;
		if (!MCListCreateMutable(',', &t_items) ||
			!t_breakpoint.object->names(P_LONG_ID, &t_id) ||
			!MCListAppend(*t_items, *t_id) ||
			!MCStringFormat(&t_line, "%d", t_breakpoint.line) ||
			!MCListAppend(*t_items, *t_line) ||
			(!MCStringIsEmpty(*t_breakpoint.info) && !MCListAppend(*t_items, *t_breakpoint.info)) ||
			!MCListAppend(*t_list, *t_items))
			return false;
	}

	return MCListCopyAsString(*t_list, r_text);
}

bool MCDebugger::CopyWatchedVariables(MCStringRef& r_text)
{
	MCAutoListRef t_list;
	if (!MCListCreateMutable('\n', &t_list))
		return false;

	for (const MCWatchedVariable& t_watched : s_state.watched_variables)
	{
		MCAutoListRef t_items;
		MCAutoValueRef t_id;
		if (!MCListCreateMutable(',', &t_items) ||
			(t_watched.object && !t_watched.object->names(P_LONG_ID, &t_id)) ||
			!MCListAppend(*t_items, t_id.IsSet() ? *t_id : kMCEmptyString) ||
			!MCListAppend(*t_items, t_watched.handlername.IsSet() ? *t_watched.handlername : kMCEmptyName) ||
			!MCListAppend(*t_items, *t_watched.varname) ||
			// SN-2014-09-18: [[ Bug 13453 ]] A watched variable's expression is never nil
			!MCListAppend(*t_items, *t_watched.expression) ||
			!MCListAppend(*t_list, *t_items))
			return false;
	}

	return MCListCopyAsString(*t_list, r_text);
}

////////////////////////////////////////////////////////////////////////////////
