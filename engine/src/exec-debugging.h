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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_DEBUGGING__
#define __OXT_EXEC_DEBUGGING__

// Breakpoints, and what the debugger is told.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

// (an engine can start in a process that had one before)
void OXTDebuggingInitialize(void);
void OXTDebuggingFinalize(void);

// The command that "log" stands for: "the logMessage"
OXTNameRef OXTDebuggingGetLogMessageName(void);

void OXTDebuggingExecBreakpoint(OXTExecContext& ctxt, uinteger_t p_line, uinteger_t p_pos);
void OXTDebuggingExecDebugDo(OXTExecContext& ctxt, OXTStringRef p_script, uinteger_t p_line, uinteger_t p_pos);
void OXTDebuggingExecAssert(OXTExecContext& ctxt, int type, bool p_eval_success, bool p_result);

void OXTDebuggingGetTraceAbort(OXTExecContext& ctxtm, bool& r_value);
void OXTDebuggingSetTraceAbort(OXTExecContext& ctxtm, bool p_value);
void OXTDebuggingGetTraceDelay(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTDebuggingSetTraceDelay(OXTExecContext& ctxt, uinteger_t p_value);
void OXTDebuggingGetTraceReturn(OXTExecContext& ctxtm, bool& r_value);
void OXTDebuggingSetTraceReturn(OXTExecContext& ctxtm, bool p_value);
void OXTDebuggingGetTraceStack(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTDebuggingSetTraceStack(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTDebuggingGetTraceUntil(OXTExecContext& ctxt, uinteger_t& r_value);
void OXTDebuggingSetTraceUntil(OXTExecContext& ctxt, uinteger_t p_value);
void OXTDebuggingGetMessageMessages(OXTExecContext& ctxtm, bool& r_value);
void OXTDebuggingSetMessageMessages(OXTExecContext& ctxtm, bool p_value);

void OXTDebuggingGetBreakpoints(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTDebuggingSetBreakpoints(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTDebuggingGetDebugContext(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTDebuggingSetDebugContext(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTDebuggingGetExecutionContexts(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTDebuggingGetWatchedVariables(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTDebuggingSetWatchedVariables(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTDebuggingExecPutIntoMessage(OXTExecContext& ctxt, OXTStringRef value, int where);
void OXTDebuggingGetLogMessage(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTDebuggingSetLogMessage(OXTExecContext& ctxt, OXTStringRef p_value);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_DEBUGGING__
