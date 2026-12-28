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
#include "mcio.h"


#include "hndlrlst.h"
#include "handler.h"
#include "param.h"
#include "mcerror.h"
#include "object.h"
#include "stack.h"
#include "card.h"
#include "field.h"
#include "util.h"
#include "saveprops.h"
#include "debug.h"
#include "debuggerstate.h"
#include "language-host.h"
#include "parentscript.h"
#include "chunk.h"
#include "scriptpt.h"
#include "dispatch.h"

#include "scriptflow.h"
#include "globals.h"
#include "scriptresult.h"
#include "scriptcontexts.h"
#include "currentstacks.h"
#include "lockmessages.h"
#include "startup.h"
#include "callstack.h"
#include "mode.h"
#include "exec.h"
#include "system.h"

////////////////////////////////////////////////////////////////////////////////

void MCDebugger::NoneRuns(void)
{
	if (!MCDebuggerGetState().stopped_object)
		return;

	MCDebuggerGetState().stopped_object->message(MCM_trace_done);
	MCDebuggerGetState().stopped_object = nil;
}

////////////////////////////////////////////////////////////////////////////////

namespace
{

// What the script language tells the debugger (scriptdebugger.h)
class EngineDebugger : public MCScriptDebuggerHost
{
public:
	void Trace(MCExecContext &ctxt, uint2 line, uint2 pos) override;
	void Break(MCExecContext &ctxt, uint2 line, uint2 pos) override;
	void VariableChanged(MCExecContext &ctxt, MCNameRef p_name, bool p_is_global, const MCExecValue& p_value) override;
	bool Error(MCExecContext &ctxt, uint2 line, uint2 pos, uint2 id) override;
	void SetMessageBox(MCExecContext &ctxt, MCStringRef p_string) override;
};

} // namespace

MCScriptDebuggerHost *MCEngineGetDebugger(void)
{
	static EngineDebugger s_debugger;
	return &s_debugger;
}

////////////////////////////////////////////////////////////////////////////////

#if defined(_SERVER)

#include "srvdebug.h"

void EngineDebugger::SetMessageBox(MCExecContext& ctxt, MCStringRef p_string)
{
	// At some point we will add the ability to manipulate/look at the 'message box' in a
	// remote debugging session.
}

void EngineDebugger::Trace(MCExecContext &ctxt, uint2 line, uint2 pos)
{
	MCServerDebugTrace(ctxt, line, pos);
}

void EngineDebugger::Break(MCExecContext &ctxt, uint2 line, uint2 pos)
{
	MCServerDebugBreak(ctxt, line, pos);
}

bool EngineDebugger::Error(MCExecContext &ctxt, uint2 line, uint2 pos, uint2 id)
{
	MCServerDebugError(ctxt, line, pos, id);
	
	// Increasing the error lock means that more MCB_error invocations won't occur as
	// we step back up the (script) call stack.
	MCErrorsLocked::StayLocked();

	return true;
}

static void MCB_done(MCExecContext &ctxt)
{
}

static void MCB_setvalue(MCExecContext &ctxt, const MCExecValue& p_value, MCNameRef name)
{
	MCServerDebugVariableChanged(ctxt, name);
}

#else

void EngineDebugger::SetMessageBox(MCExecContext &ctxt, MCStringRef p_string)
{
    Exec_stat t_stat = ES_NOT_HANDLED;
    
    MCObject *t_target = nil;
    if (ctxt.GetObject() != nil)
        t_target = ctxt.GetObject();
    else if (MCDefaultStackGet() != nil)
        t_target = MCDefaultStackGet();
    
    if (t_target != nil)
    {
		MCMessagesUnlocked t_unlocked;

        MCAutoStringRef t_handler;
        t_handler = MCNameGetString(ctxt.GetHandler()->getname());
        MCParameter t_handler_parameter;
        t_handler_parameter.setvalueref_argument(*t_handler);
        
        MCAutoNumberRef t_line;
        MCParameter t_line_parameter;
        if (MCNumberCreateWithUnsignedInteger(ctxt.GetLine(), &t_line))
        {
            t_line_parameter.setvalueref_argument(*t_line);
            t_handler_parameter.setnext(&t_line_parameter);
        }
        
        // (a context without an object has no place that a script could be told)
        if (ctxt.GetObject() != nil)
        {
            MCScriptContextsEntry t_entry(ctxt);
            t_stat = t_target -> message(MCM_msgchanged, &t_handler_parameter, True, True, False);
        }
        else
            t_stat = t_target -> message(MCM_msgchanged, &t_handler_parameter, True, True, False);
    }
    
    if (t_stat == ES_NOT_HANDLED || t_stat == ES_PASS)
    {
        if (!MCStartupHasUI())
        {
            MCAutoStringRefAsCString t_output;
            /* UNCHECKED */ t_output . Lock(p_string);
            MCS_write(*t_output, sizeof(char), strlen(*t_output), IO_stdout);
            uint4 length = MCStringGetLength(p_string);
            if (length && MCStringGetCharAtIndex(p_string, length - 1) != '\n')
                MCS_write("\n", sizeof(char), 1, IO_stdout);
            return;
        }
        else
        {
            MCsystem -> Debug(p_string);
        }
    }
    
}

// Sends the debugger a message about the script of ctxt. If it has a handler for it, the
// script stands still until the debugger lets it go.
Exec_stat MCB_message(MCExecContext &ctxt, MCNameRef mess, MCParameter *p)
{
	Exec_stat t_stat = ES_NOT_HANDLED;

	bool exitall = MCExitToTop::IsAsked();
	MCSaveprops sp;
	MCU_saveprops(sp);
	MCU_resetprops(True);

	MCDebugger::SetIsStepping(false);
	if (MCDebugger::GetTraceStack() != nil)
		MCDebugger::s_window = MCDebugger::GetTraceStack()->getw();
	else
		MCDebugger::s_window = ctxt.GetObject()->getw();
	MCScriptResultKeeper t_result;
	MCDebugger::SetTraceReturn(false);
	MCDebuggerGetState().trace_abort = false;

	// OK-2008-05-19 : Bug 3915. If the object is disabled, message() will not send messages to it
	// unless the "send" parameter is specified.

	// OK-2008-11-28: [[Bug 7491]] - It seems that using the "send" parameter causes problems with the MetaCard debugger
	// So instead of doing that, I've added a new optional parameter to MCObject::send, called p_force, and used this instead.

	{
		// (the debugger can be asked for where the script it is to show is too deep)
		MCNoRecursionLimit t_no_limit;
		t_stat = ctxt.GetObject() -> message(mess, p, True, False, True);
	}
	if (t_stat == ES_NORMAL)
	{
		while (!MCDebugger::GetTraceReturn())
		{
			MCU_resetprops(True);
			MCscreen->wait(REFRESH_INTERVAL, True, True);
		}
		
		if (!MCDebuggerGetState().stopped_object)
			MCDebuggerGetState().stopped_object = ctxt.GetObject();

		if (MCDebuggerGetState().trace_abort)
		{
			MCDebuggerGetState().trace_abort = false;
			exitall = True;
		}
		else
			if (MCDebugger::GetTraceStack() != nil)
				MCDebugger::SetIsStepping(true);
	}
	MCDebugger::s_window = nil;
	MCU_restoreprops(sp);
	MCExitToTop::SetAsked(exitall);

	return t_stat;
}

static Exec_stat MCB_prepmessage(MCExecContext &ctxt, MCNameRef mess, uint2 line, uint2 pos, uint2 id, MCStringRef p_info = kMCEmptyString)
{
	Exec_stat t_stat = ES_NOT_HANDLED;

	MCScriptContextsEntry t_entry(ctxt, line, pos);
	MCParameter p1, p2, p3, p4;
	p1.setvalueref_argument(ctxt.GetHandler()->getname());
	p1.setnext(&p2);
	p2.setn_argument((real8)line);
	p2.setnext(&p3);
	p3.setn_argument((real8)pos);
	if (id != 0)
	{
		p3.setnext(&p4);
		MCeerror->add(id, line, pos);

		MCAutoValueRef t_val;
		ctxt.GetObject()->names(P_LONG_ID, &t_val);
		MCeerror->add(EE_OBJECT_NAME, 0, 0, *t_val);

		MCAutoStringRef t_error;
		MCeerror -> copyasstringref(&t_error);
		p4.setvalueref_argument(*t_error);
	}
	else if (!MCStringIsEmpty(p_info))
	{
		p3.setnext(&p4);
		p4.setvalueref_argument(p_info);
	}

	MCDeletedObjectsFreezePool();
	t_stat = MCB_message(ctxt, mess, &p1);
	MCDeletedObjectsThawPool();

	if (id != 0)
		MCeerror->clear();

	return t_stat;
}

void EngineDebugger::Trace(MCExecContext &ctxt, uint2 line, uint2 pos)
{
    // MW-2015-03-03: [[ Bug 13110 ]] If this is an internal handler as a result of do
    //   then *don't* debug it.
    if (ctxt . GetHandler() -> getname() == MCM_message)
        return;
	
	MCDebuggerState& t_state = MCDebuggerGetState();
    if (MCDebugger::IsStepping() && (t_state.trace_until == MAXUINT2 || MCScriptContexts::GetCount() == t_state.trace_until))
	{
		t_state.trace_until = MAXUINT2;
		MCB_prepmessage(ctxt, MCM_trace, line, pos, 0);
	}
	else
	{
		// MW-2009-01-28: [[ Inherited parentScripts ]]
		// If in parentScript context, we check against the parentScript's object
		// rather than the ep's object.
		// (The debugger can set other ones while the script stands still)
		for (size_t i = 0 ; i < t_state.breakpoints.size() ; i++)
			if (t_state.breakpoints[i].line == line)
			{
				bool t_is_parentscript;
				t_is_parentscript = ctxt . GetParentScript() != NULL;
				if (t_state.breakpoints[i].object == (t_is_parentscript ? ctxt.GetParentScriptObject() : ctxt.GetObject()))
                    MCB_prepmessage(ctxt, MCM_trace_break, line, pos, 0, *t_state.breakpoints[i].info);
			}
	}
}

void EngineDebugger::Break(MCExecContext &ctxt, uint2 line, uint2 pos)
{
    // We hit a breakpoint - end all modal loops
    MCscreen->breakModalLoops();
    
    MCB_prepmessage(ctxt, MCM_trace_break, line, pos, 0);
}

bool EngineDebugger::Error(MCExecContext &ctxt, uint2 line, uint2 pos, uint2 id)
{
	// An unhandled error has been thrown - end all modal loops
	MCscreen->breakModalLoops();

	// OK-2009-03-25: [[Bug 7517]] - The crash described in this bug report is probably caused by a stack overflow. This overflow is due to
	// errors being thrown in the IDE (or in this case GLX2) component of the debugger. This should prevent traceError from recursing.
	if (MCDebuggerGetState().in_trace_error)
		return false;


	// MCB_error should not be called again if 'traceError' was not handled
	bool t_handled;
	MCDebuggerGetState().in_trace_error = true;
	t_handled = MCB_prepmessage(ctxt, MCM_trace_error, line, pos, id) == ES_NORMAL;
	MCDebuggerGetState().in_trace_error = false;
	MCErrorsLocked::StayLocked(); // suppress errors as stack unwinds

	return t_handled;
}

static void MCB_done(MCExecContext &ctxt)
{
	MCB_message(ctxt, MCM_trace_done, NULL);
}

static void MCB_setvalue(MCExecContext &ctxt, const MCExecValue& p_value, MCNameRef name)
{
	MCScriptContextsEntry t_entry(ctxt);
    
	MCParameter p1, p2, p3;
    MCExecValue t_copy;
    p1.setn_argument(ctxt . GetLine());
	p1.setnext(&p2);
	p2.setvalueref_argument(name);
	p2.setnext(&p3);
    MCExecTypeCopy(p_value, t_copy);
	p3.give_exec_argument(t_copy);
	MCB_message(ctxt, MCM_update_var, &p1);
}

#endif

////////////////////////////////////////////////////////////////////////////////

Exec_stat MCDebugger::Run(MCHandler *p_handler, MCExecContext& ctxt, MCParameter *p_parameters)
{
	// (The stack of the object that has the message, wherever its behavior is)
	bool t_was_stepping = s_is_stepping;
	if (s_trace_stack == ctxt.GetObject()->getstack())
		s_is_stepping = true;

	Exec_stat t_stat = p_handler->exec(ctxt, p_parameters);

	if (s_is_stepping && !t_was_stepping)
	{
		MCB_done(ctxt);
		s_is_stepping = false;
	}
	return t_stat;
}

////////////////////////////////////////////////////////////////////////////////

void MCDebugger::SetBreakpoints(MCExecContext& ctxt, MCStringRef p_input)
{
	MCDebuggerGetState().breakpoints.clear();
	s_breakpoint_count = 0;

	uindex_t t_return_offset = 0;
	uindex_t t_last_offset = 0;
	uindex_t t_input_length;

	t_input_length = MCStringGetLength(p_input);
	
	bool t_found;
	t_found = true;
	
	bool t_success;
	t_success = true;

	while (t_found && t_success)
	{
		uindex_t t_length;
		MCAutoStringRef t_break;
		t_found = MCStringFirstIndexOfChar(p_input, '\n', t_last_offset, kMCCompareExact, t_return_offset);

		if (!t_found) //last line
			t_length = t_input_length - t_last_offset;
		else
			t_length = t_return_offset - t_last_offset;

		t_success = MCStringCopySubstring(p_input, MCRangeMake(t_last_offset, t_length), &t_break);

		bool t_in_quotes;
		t_in_quotes = false;
		uindex_t t_offset;

		if (t_success)
		{
			for (t_offset = 0; t_offset < t_length; t_offset++)
			{
				if (!t_in_quotes && MCStringGetCharAtIndex(*t_break, t_offset) == ',')
					break;

				if (MCStringGetCharAtIndex(*t_break, t_offset) == '"')
					t_in_quotes = !t_in_quotes;
			}
		}

		if (t_success && t_offset < t_length)
		{
			MCAutoStringRef t_head;
			MCAutoStringRef t_tail;
			MCObjectPtr t_object;		

			if (t_success)
				t_success = MCStringDivideAtIndex(*t_break, t_offset, &t_head, &t_tail);

			MCAutoStringRef t_line_string;
			MCAutoStringRef t_info;

			if (t_success)
				t_success = MCStringDivideAtChar(*t_tail, ',', kMCCompareExact, &t_line_string, &t_info);
			
            // AL-2015-07-31: [[ Bug 15822 ]] Don't abort parsing if a given line is not correctly formatted
            bool t_valid_break;
            t_valid_break = t_success;
            
            if (t_valid_break)
                t_valid_break = MCInterfaceTryToResolveObject(ctxt, *t_head, t_object);
            
			int32_t t_line;
            t_line = 0;
            
			if (t_valid_break)
                t_valid_break = MCU_strtol(*t_line_string, t_line) && t_line > 0;
            
            if (t_valid_break)
			{
				MCBreakpoint t_breakpoint;
				t_breakpoint.object = t_object.object;
				t_breakpoint.line = t_line;
				t_breakpoint.info.Reset(*t_info);
				MCDebuggerGetState().breakpoints.push_back(t_breakpoint);
				s_breakpoint_count = MCDebuggerGetState().breakpoints.size();
			}
		}
		t_last_offset = t_return_offset + 1;
	}
}

////////////////////////////////////////////////////////////////////////////////

void MCDebugger::SetWatchedVariables(MCExecContext& ctxt, MCStringRef p_input)
{
	MCDebuggerGetState().watched_variables.clear();
	s_watch_count = 0;

	uindex_t t_return_offset = 0;
	uindex_t t_last_offset = 0;
	uindex_t t_input_length;

	t_input_length = MCStringGetLength(p_input);
	
	if (t_input_length == 0)
		return;
	
	bool t_found;
	t_found = true;

	bool t_success;
	t_success = true;

	while (t_found && t_success)
	{
		uindex_t t_length;
		MCAutoStringRef t_watch;
		t_found = MCStringFirstIndexOfChar(p_input, '\n', t_last_offset, kMCCompareExact, t_return_offset);

		if (!t_found) //last line
			t_length = t_input_length - t_last_offset;
		else
			t_length = t_return_offset - t_last_offset;

		t_success = MCStringCopySubstring(p_input, MCRangeMake(t_last_offset, t_length), &t_watch);

		MCAutoStringRef t_obj;
		MCAutoStringRef t_obj_tail;

		if (t_success)
			t_success = MCStringDivideAtChar(*t_watch, ',', kMCCompareExact, &t_obj, &t_obj_tail);

        // SN-2014-09-18: [[ Bug 13453 ]] The input is object, handler, variable, condition
		MCAutoStringRef t_hname;
		MCAutoStringRef t_hname_tail;

		if (t_success)
			t_success = MCStringDivideAtChar(*t_obj_tail, ',', kMCCompareExact, &t_hname, &t_hname_tail);

		MCAutoStringRef t_vname;
		MCAutoStringRef t_express;

		if (t_success)
			t_success = MCStringDivideAtChar(*t_hname_tail, ',', kMCCompareExact, &t_vname, &t_express);

        MCObjectPtr t_object;
		bool t_resolved_object;
		if (t_success)
			t_resolved_object = MCInterfaceTryToResolveObject(ctxt, *t_obj, t_object);
        
        if (t_success)
        {
			// OK-2010-01-14: [[Bug 6506]] - Allow globals in watchedVariables
			//   If the object and handler are empty we assume its a global, otherwise
			//   do the previous behavior.

			if ((MCStringIsEmpty(*t_obj) && MCStringIsEmpty(*t_hname)) ||
				t_object . object != nil)
			{
				MCWatchedVariable t_watched;
				if (t_resolved_object)
					t_watched.object = t_object.object;
				if (!MCStringIsEmpty(*t_hname))
					/* UNCHECKED */ MCNameCreate(*t_hname, &t_watched.handlername);
				/* UNCHECKED */ MCNameCreate(*t_vname, &t_watched.varname);
				t_watched.expression.Reset(*t_express);
				MCDebuggerGetState().watched_variables.push_back(t_watched);
				s_watch_count = MCDebuggerGetState().watched_variables.size();
			}
		}
		t_last_offset = t_return_offset + 1;
	}
}

// Whether this is the variable p_name of the handler that ctxt runs
static bool MCB_iswatched(const MCWatchedVariable& p_watched, MCExecContext& ctxt, MCNameRef p_name, bool p_is_global)
{
	if (!MCNameIsEqualToCaseless(p_name, *p_watched.varname))
		return false;

	if (!p_watched.object.IsBound())
		return p_is_global;

	// (it may have been deleted since)
	if (!p_watched.object.IsValid())
		return false;

	// The script is that of the object, or of its behavior
	if (!p_watched.object.IsBoundTo(ctxt.GetObject())
		&& !(ctxt.GetParentScript() != nil && p_watched.object.IsBoundTo(ctxt.GetParentScriptObject())))
		return false;

	return !p_watched.handlername.IsSet()
		|| (ctxt.GetHandler() != nil && ctxt.GetHandler()->hasname(*p_watched.handlername));
}

// Whether a condition is true in the handler that ctxt runs. It is not if there is something
// wrong with it: that is no error of the script, which goes on
static bool MCB_conditionistrue(MCExecContext& ctxt, MCStringRef p_condition)
{
	MCExecContext t_ctxt(ctxt);
	MCScriptResultKeeper t_result;
	MCObjectHandle t_error_object(MCErrorsGetObject());
	MCErrorsLocked t_locked;
	MCOpenTry t_try;

	MCAutoValueRef t_value;
	MCAutoBooleanRef t_is_true;
	t_ctxt.eval(t_ctxt, p_condition, &t_value);
	bool t_success = !t_ctxt.HasError() && t_ctxt.ConvertToBoolean(*t_value, &t_is_true);

	MCErrorsSetObject(t_error_object);
	return t_success && *t_is_true == kMCTrue;
}

void EngineDebugger::VariableChanged(MCExecContext &ctxt, MCNameRef p_name, bool p_is_global, const MCExecValue& p_value)
{
	// (The first that there is for it counts)
	for (const MCWatchedVariable& t_watched : MCDebuggerGetState().watched_variables)
	{
		if (!MCB_iswatched(t_watched, ctxt, p_name, p_is_global))
			continue;

		// (What the condition calls, and the debugger, can watch other ones: t_watched may be
		// gone after this)
		MCAutoStringRef t_condition;
		t_condition.Reset(*t_watched.expression);
		if (MCStringIsEmpty(*t_condition) || MCB_conditionistrue(ctxt, *t_condition))
			MCB_setvalue(ctxt, p_value, p_name);
		return;
	}
}
