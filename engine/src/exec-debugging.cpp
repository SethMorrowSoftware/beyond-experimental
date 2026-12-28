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

#include "globals.h"
#include "currentstacks.h"
#include "debug.h"
#include "debuggerstate.h"
#include "handler.h"

#include "exec.h"

#include "stack.h"
#include "util.h"
#include "parentscript.h"
#include "mcerror.h"
#include "param.h"

#include "chunk.h"
#include "scriptpt.h"
#include "scriptcontexts.h"
#include "messagepath.h"
#include "osspec.h"

////////////////////////////////////////////////////////////////////////////////

// "the traceDelay": how long the debugger is to wait from one statement to the next, in
// milliseconds. The engine only keeps it
static uint2 s_trace_delay;

// "the logMessage": the command that "log" stands for
static MCNewAutoNameRef s_log_message;

void MCDebuggingInitialize(void)
{
	s_trace_delay = 500;
	s_log_message.Reset(MCNAME("log"));
}

void MCDebuggingFinalize(void)
{
	s_log_message.Reset();
}

////////////////////////////////////////////////////////////////////////////////

void MCDebuggingExecDebugDo(MCExecContext& ctxt, MCStringRef p_script, uinteger_t p_line, uinteger_t p_pos)
{
	MCScriptContextsEntry t_entry(ctxt, p_line, p_pos);

	// (This handler itself, if the debugger looks at none)
	if (MCScriptContexts::GetDebugged() == nil)
		MCScriptContexts::SetDebugged(MCScriptContexts::GetCount() - 1);

	MCExecContext *t_ctxt_ptr;
	t_ctxt_ptr = MCScriptContexts::GetDebugged();

    // Do not permit script to be executed in an inaccessible context
    if (t_ctxt_ptr->GetObject()->getstack()->iskeyed())
        t_ctxt_ptr->doscript(*t_ctxt_ptr, p_script, p_line, p_pos);
    else
        ctxt.LegacyThrow(EE_STACK_NOKEY);
    
    // AL-2014-03-21: [[ Bug 11940 ]] Ensure the debug context is not permanently in a state of error.
    t_ctxt_ptr -> IgnoreLastError();
}

////////////////////////////////////////////////////////////////////////////////

void MCDebuggingExecBreakpoint(MCExecContext& ctxt, uinteger_t p_line, uinteger_t p_pos)
{
    // Ignore breakpoints in inaccessible stacks
    if (ctxt.GetObject()->getstack()->iskeyed())
        MCB_break(ctxt, p_line, p_pos);
}

////////////////////////////////////////////////////////////////////////////////

void MCDebuggingGetTraceAbort(MCExecContext& ctxtm, bool& r_value)
{
	r_value = MCDebugger::GetTraceAbort();
}

void MCDebuggingSetTraceAbort(MCExecContext& ctxtm, bool p_value)
{
	MCDebugger::SetTraceAbort(p_value);
}

void MCDebuggingGetTraceDelay(MCExecContext& ctxt, uinteger_t& r_value)
{
	r_value = s_trace_delay;
}

void MCDebuggingSetTraceDelay(MCExecContext& ctxt, uinteger_t p_value)
{
	s_trace_delay = p_value;
}

void MCDebuggingGetTraceReturn(MCExecContext& ctxtm, bool& r_value)
{
	r_value = MCDebugger::GetTraceReturn();
}

void MCDebuggingSetTraceReturn(MCExecContext& ctxtm, bool p_value)
{
	MCDebugger::SetTraceReturn(p_value);
}

void MCDebuggingGetTraceStack(MCExecContext& ctxt, MCStringRef& r_value)
{
	MCStack *t_stack = MCDebugger::GetTraceStack();
	if (t_stack == nil)
	{
		r_value = (MCStringRef)MCValueRetain(kMCEmptyString);
		return;
	}

	MCAutoValueRef t_value;
	if (t_stack -> names(P_NAME, &t_value))
		if (ctxt.ConvertToString(*t_value, r_value))
		return;

	ctxt . Throw();
}

void MCDebuggingSetTraceStack(MCExecContext& ctxt, MCStringRef p_value)
{
	if (MCStringGetLength(p_value) == 0)
	{
		MCDebugger::SetTraceStack(nil);
		return;
	}

	MCStack *sptr;
	sptr = MCDefaultStackGet()->findstackname_string(p_value);
	
	if (sptr == nil)
	{
		ctxt . LegacyThrow(EE_PROPERTY_NODEFAULTSTACK);
		return;
	}

	MCDebugger::SetTraceStack(sptr);
}

void MCDebuggingGetTraceUntil(MCExecContext& ctxt, uinteger_t& r_value)
{
	r_value = MCDebugger::GetTraceUntil();
}

void MCDebuggingSetTraceUntil(MCExecContext& ctxt, uinteger_t p_value)
{
	MCDebugger::SetTraceUntil(p_value);
}

void MCDebuggingGetMessageMessages(MCExecContext& ctxtm, bool& r_value)
{
	r_value = MCMessageWatcher::IsTold();
}

void MCDebuggingSetMessageMessages(MCExecContext& ctxtm, bool p_value)
{
	MCMessageWatcher::SetIsTold(p_value);
}

////////////////////////////////////////////////////////////////////////////////

// The two lists of the debugger (debug.h), from a text that names each object as a script does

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

////////////////////////////////////////////////////////////////////////////////

void MCDebuggingGetBreakpoints(MCExecContext& ctxt, MCStringRef& r_value)
{
	if (MCDebugger::CopyBreakpoints(r_value))
		return;

	r_value = MCValueRetain(kMCEmptyString);
}

void MCDebuggingSetBreakpoints(MCExecContext& ctxt, MCStringRef p_value)
{
	MCDebugger::SetBreakpoints(ctxt, p_value);
}

void MCDebuggingGetDebugContext(MCExecContext& ctxt, MCStringRef& r_value)
{
	// (After a debugDo it can be this handler, which is noted only while it waits)
	MCScriptContextsEntry t_entry(ctxt);

	MCExecContext *t_debugged = MCScriptContexts::GetDebugged();
	if (t_debugged == nil)
	{
		r_value = MCValueRetain(kMCEmptyString);
		return;
	}

	bool t_success;
	t_success = true;

	MCAutoListRef t_list;

	if (t_success)
		t_success = MCListCreateMutable(',', &t_list);

	if (t_success)
	{
		MCAutoValueRef t_context_id;
		t_success = t_debugged->GetObject()->names(P_LONG_ID, &t_context_id) &&
					MCListAppend(*t_list, *t_context_id);
	}
	
    // Don't display the handler name if the stack script is not available
    if (t_debugged->GetObject()->getstack()->iskeyed())
    {
        // (A page of the server's has no handler)
        if (t_success && t_debugged->GetHandler() != nil)
            t_success = MCListAppend(*t_list, t_debugged->GetHandler()->getname());

        if (t_success)
            t_success = MCListAppendInteger(*t_list, t_debugged -> GetLine());
    }
    else
    {
        if (t_success)
            t_success = MCListAppend(*t_list, MCNAME("<protected>")) && MCListAppendInteger(*t_list, 0);
    }
	
	if (t_success)
		t_success = MCListCopyAsString(*t_list, r_value);
	
	if (t_success)
		return;
	
	ctxt . Throw();
}

void MCDebuggingSetDebugContext(MCExecContext& ctxt, MCStringRef p_value)
{
	uindex_t t_length = MCStringGetLength(p_value);
	uindex_t t_offset;

	if (MCStringLastIndexOfChar(p_value, ',', t_length, kMCStringOptionCompareExact, t_offset))
	{
		MCAutoStringRef t_head;
		MCAutoStringRef t_tail;
		int4 t_line;
		MCObjectPtr t_object;		

		if (MCStringDivideAtIndex(p_value, t_offset, &t_head, &t_tail) &&
			MCInterfaceTryToResolveObject(ctxt, *t_head, t_object) &&
			MCU_strtol(*t_tail, t_line))
		{
            // If this object isn't debuggable, fail
            if (!t_object.object->getstack()->iskeyed())
            {
                ctxt.LegacyThrow(EE_STACK_NOKEY);
                return;
            }
            
			for (uindex_t i = 0; i < MCScriptContexts::GetCount(); i++)
			{
				MCExecContext *t_context = MCScriptContexts::Get(i);
				if (t_context -> GetObject() == t_object . object &&
					t_context -> GetLine() == t_line)
				{
					MCScriptContexts::SetDebugged(i);
					break;
				}
			}
			return;
		}
	}
	else
	{
		int4 i;
		if (MCU_strtol(p_value, i) && i >= 1 && uindex_t(i) <= MCScriptContexts::GetCount())
			MCScriptContexts::SetDebugged(i - 1);
		else
			MCScriptContexts::SetNoneDebugged();
		return;
	}

	ctxt . Throw();
}

void MCDebuggingGetExecutionContexts(MCExecContext& ctxt, MCStringRef& r_value)
{
	MCScriptContextsEntry t_entry(ctxt);

	bool t_success;
	t_success = true;

	MCAutoListRef t_context_list;
	if (t_success)
		t_success = MCListCreateMutable('\n', &t_context_list);

	if (t_success)
	{
		for (uindex_t i = 0; i < MCScriptContexts::GetCount(); i++)
		{
			MCExecContext *t_waiting = MCScriptContexts::Get(i);
			MCAutoListRef t_context;
			t_success = MCListCreateMutable(',', &t_context);
			
            // Don't display context information when not available
            if (t_waiting->GetObject()->getstack()->iskeyed())
            {
                if (t_success)
                {
                    MCAutoValueRef t_context_id;
                    t_success = t_waiting->GetObject()->names(P_LONG_ID, &t_context_id) &&
                                MCListAppend(*t_context, *t_context_id);
                }
                
                // PM-2014-04-14: [[Bug 12125]] Do this check to avoid a crash in LC server
                if (t_success && t_waiting->GetHandler() != NULL)
                    t_success = MCListAppend(*t_context, t_waiting->GetHandler()->getname());
                
                if (t_success)
                {
                    MCAutoStringRef t_line;
                    t_success = MCStringFormat(&t_line, "%d", t_waiting -> GetLine()) &&
                                MCListAppend(*t_context, *t_line);
                }
                
                if (t_success && t_waiting -> GetParentScript() != NULL)
                {
                    MCAutoValueRef t_parent;
                    t_success = t_waiting -> GetParentScriptObject() -> names(P_LONG_ID, &t_parent) &&
                                MCListAppend(*t_context, *t_parent);
                }
            }
            else
            {
                if (t_success)
                {
                    MCAutoValueRef t_context_id;
                    t_success = t_waiting->GetObject()->names(P_LONG_ID, &t_context_id)
                                && MCListAppend(*t_context, *t_context_id)
                                && MCListAppend(*t_context, MCNAME("<protected>"))
                                && MCListAppendInteger(*t_context, 0);
                }
 
            }

			if (t_success)
				t_success = MCListAppend(*t_context_list, *t_context);
		}
	}
	
	if (t_success)
		t_success = MCListCopyAsString(*t_context_list, r_value);

	if (!t_success)
		r_value = MCValueRetain(kMCEmptyString);

}

void MCDebuggingGetWatchedVariables(MCExecContext& ctxt, MCStringRef& r_value)
{
	if (MCDebugger::CopyWatchedVariables(r_value))
		return;

	r_value = MCValueRetain(kMCEmptyString);
}

void MCDebuggingSetWatchedVariables(MCExecContext& ctxt, MCStringRef p_value)
{
	MCDebugger::SetWatchedVariables(ctxt, p_value);
}

////////////////////////////////////////////////////////////////////////////////

void MCDebuggingGetLogMessage(MCExecContext& ctxt, MCStringRef& r_value)
{
    r_value = MCValueRetain(MCNameGetString(*s_log_message));
}

void MCDebuggingSetLogMessage(MCExecContext& ctxt, MCStringRef p_value)
{
    MCNewAutoNameRef t_logmessage;
    if (!MCNameCreate(p_value, &t_logmessage))
    {
        ctxt.Throw();
        return;
    }
    
    s_log_message.Reset(*t_logmessage);
}

MCNameRef MCDebuggingGetLogMessageName(void)
{
	return *s_log_message;
}

////////////////////////////////////////////////////////////////////////////////

void MCDebuggingExecAssert(MCExecContext& ctxt, int type, bool p_eval_success, bool p_result)
{
    switch(type)
	{
		case ASSERT_TYPE_NONE:
		case ASSERT_TYPE_TRUE:
			// If the expression threw an error, then just throw.
			if (!p_eval_success)
            {
                ctxt . Throw();
                return;
            }
			
			// If the expression is true, we are done.
			if (p_result)
				return;
            break;
            
		case ASSERT_TYPE_FALSE:
			// If the expression threw an error, then just throw.
			if (!p_eval_success)
            {
                ctxt . Throw();
                return;
            }
			
			// If the expression is not true, we are done. (this uses the same logic as if).
			if (!p_result)
				return;
            break;
            
		case ASSERT_TYPE_SUCCESS:
			if (p_eval_success)
				return;
			break;
            
		case ASSERT_TYPE_FAILURE:
			if (!p_eval_success)
				return;
			break;
			
		default:
			assert(false);
			break;
	}
	
	// Clear the execution error.
	MCeerror -> clear();
	
	// Dispatch 'assertError <handler>, <line>, <pos>, <object>'
	MCParameter t_handler, t_line, t_pos, t_object;
	if (ctxt . GetHandler() != NULL) {
		t_handler.setvalueref_argument(ctxt . GetHandler() -> getname());
	}
	t_handler.setnext(&t_line);
	t_line.setn_argument((real8)ctxt . GetLine());
	t_line.setnext(&t_pos);
	t_pos.setn_argument((real8)ctxt . GetPos());
	t_pos.setnext(&t_object);
    MCAutoValueRef t_long_id;
	ctxt . GetObject() -> getvariantprop(ctxt, 0, P_LONG_ID, False, &t_long_id);
	t_object.setvalueref_argument(*t_long_id);
	
	ctxt . GetObject() -> message(MCM_assert_error, &t_handler);
}

////////////////////////////////////////////////////////////////////////////////

void MCDebuggingExecPutIntoMessage(MCExecContext& ctxt, MCStringRef p_value, int p_where)
{
	if (!MCS_put(ctxt, p_where == PT_INTO ? kMCSPutIntoMessage : (p_where == PT_BEFORE ? kMCSPutBeforeMessage : kMCSPutAfterMessage), p_value))
		ctxt . LegacyThrow(EE_PUT_CANTSETINTO);
}
