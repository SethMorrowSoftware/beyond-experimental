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

#ifndef __OXT_DEBUGGER_STATE__
#define __OXT_DEBUGGER_STATE__

#include "objecthandle.h"

#include <vector>

// What the debugger keeps (debuggerstate.cpp). This is only for the debugger itself (debug.cpp),
// which is what it does: everything else asks OXTDebugger (debug.h).

// MW-2009-11-03: Add an 'info' field to the breakpoints
// "button 1, 3, some info"
struct OXTBreakpoint
{
	// (none if that object has been deleted)
	OXTObjectHandle object;
	uint4 line = 0;
	OXTAutoStringRef info;
};

// "button 1, somehandler, somevar, someexp"
struct OXTWatchedVariable
{
	// (none for a global variable, which is watched in all scripts)
	OXTObjectHandle object;
	// (none if it is watched in the whole script of the object)
	OXTNewAutoNameRef handlername;
	OXTNewAutoNameRef varname;
	OXTAutoStringRef expression;
};

struct OXTDebuggerState
{
	std::vector<OXTBreakpoint> breakpoints;
	std::vector<OXTWatchedVariable> watched_variables;

	bool trace_abort = false;
	uint4 trace_until = MAXUINT2;

	// The object whose script has stood still last. It hears that it is over when nothing runs
	OXTObjectHandle stopped_object;

	// While the debugger is told of an error: one in its own scripts is not told to it
	bool in_trace_error = false;
};

OXTDebuggerState& OXTDebuggerGetState(void);

#endif
