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

#include "actions.h"
#include "mcerror.h"
#include "scriptflow.h"
#include "statemnt.h"

#include "scriptdebugger.h"

////////////////////////////////////////////////////////////////////////////////

bool MCScriptDebugger::s_is_stepping = false;
uindex_t MCScriptDebugger::s_breakpoint_count = 0;
uindex_t MCScriptDebugger::s_watch_count = 0;

static MCScriptDebuggerHost *s_debugger_host = nil;

void MCScriptDebuggerSetHost(MCScriptDebuggerHost *p_host)
{
	s_debugger_host = p_host;
}

////////////////////////////////////////////////////////////////////////////////

void MCB_trace(MCExecContext &ctxt, uint2 line, uint2 pos)
{
	if (s_debugger_host != nil)
		s_debugger_host -> Trace(ctxt, line, pos);
}

void MCB_break(MCExecContext &ctxt, uint2 line, uint2 pos)
{
	if (s_debugger_host != nil)
		s_debugger_host -> Break(ctxt, line, pos);
}

void MCB_variablechanged(MCExecContext &ctxt, MCNameRef p_name, bool p_is_global, const MCExecValue& p_value)
{
	if (s_debugger_host != nil)
		s_debugger_host -> VariableChanged(ctxt, p_name, p_is_global, p_value);
}

bool MCB_error(MCExecContext &ctxt, uint2 line, uint2 pos, uint2 id)
{
	return s_debugger_host != nil && s_debugger_host -> Error(ctxt, line, pos, id);
}

void MCB_setmsg(MCExecContext &ctxt, MCStringRef p_string)
{
	if (s_debugger_host != nil)
		s_debugger_host -> SetMessageBox(ctxt, p_string);
}

////////////////////////////////////////////////////////////////////////////////

bool MCB_wantserror(uint2 p_own_try)
{
	return MCScriptDebugger::IsFollowing() &&
		MCOpenTry::Count() == p_own_try && !MCErrorDialogsAreLocked() && !MCExitToTop::IsAsked();
}

bool MCB_retry(MCExecContext &ctxt, uint2 line, uint2 pos, uint2 id, uint2 p_own_try)
{
	if (!MCB_wantserror(p_own_try))
		return false;

	// The debugger looks at the script's variables with debugDo, which runs in
	// this context: in a state of error, not even the first of them would.
	ctxt . IgnoreLastError();

	// (Whether it steps on from there is up to the debugger)
	return MCB_error(ctxt, line, pos, id) && MCScriptDebugger::IsStepping();
}

Exec_stat MCB_retrystatement(MCExecContext &ctxt, MCStatement *p_statement, uint2 id, uint2 p_own_try)
{
	Exec_stat t_stat;
	t_stat = ES_ERROR;
	while (t_stat == ES_ERROR &&
		   MCB_retry(ctxt, p_statement -> getline(), p_statement -> getpos(), id, p_own_try))
	{
		p_statement -> exec_ctxt(ctxt);
		t_stat = ctxt . GetExecStat();
		ctxt . IgnoreLastError();

		MCActionsRunAfterStatement();
	}

	return t_stat;
}

////////////////////////////////////////////////////////////////////////////////
