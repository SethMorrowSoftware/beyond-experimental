/*                                                                     -*-c++-*-

Copyright (C) 2003-2015 LiveCode Ltd.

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

#include <libscript/script.h>

#include "globdefs.h"
#include "parsedef.h"
#include "scriptpt.h"
#include "globals.h"
#include "scriptresult.h"
#include "engine-settings.h"
#include "callstack.h"
#include "variable.h"
#include "stack.h"
#include "dispatch.h"
#include "exec.h"
#include "lockmessages.h"

#include "em-font.h"
#include "em-externals.h"

#include <unistd.h>

/* ================================================================
 * Emscripten engine start-up
 * ================================================================ */

static void
MCEmscriptenBootError(const char *p_message)
{
	MCLog("Startup error: %s", p_message);
	exit(99);
}

MC_DLLEXPORT_DEF int
platform_main(int argc, char *argv[], char *envp[])
{
	/* ---------- Core initialisation */
	/* Record the address of the bottom of the stack */
	{
		char magic_stack_base = 0;
		MCCallStackBegin(&magic_stack_base);
	}

	if (!MCInitialize())
	{
		MCEmscriptenBootError("Core initialisation");
	}
    if (!MCSInitialize())
    {
		MCEmscriptenBootError("Core System initialisation");
    }
	/* OXT-Beyond: the externals linked into the engine, which a standalone
	 * loads by name */
	MCEmscriptenRegisterExternals();
	if (!MCScriptInitialize())
	{
		MCEmscriptenBootError("LCB VM initialisation");
	}

	/* ---------- Process command-line arguments.
	 * Emscripten usually passes fairly meaningless values here. */

	MCStringRef *t_argv;
	if (!MCMemoryNewArray(argc, t_argv))
	{
		MCEmscriptenBootError("arguments");
	}
	for (int i = 0; i < argc; ++i)
	{
		MCLog("args: %i: %s", i, argv[i]);

		/* FIXME should probably be UTF-8 */
		if (!MCStringCreateWithSysString(argv[i], t_argv[i]))
		{
			MCEmscriptenBootError("argument import");
		}
	}

	/* ---------- Process the environment */
	/* Count env variables */
	int t_envc;
	for (t_envc = 0; envp != nil && envp[t_envc] != nil; ++t_envc);

	/* Import. Note that the envp array is null-terminated */
	MCStringRef *t_envp;
	if (!MCMemoryNewArray(t_envc + 1, t_envp))
	{
		MCEmscriptenBootError("environment");
	}

	for (int i = 0; i < t_envc; ++i)
	{
		MCLog("env: %s", envp[i]);

		/* FIXME should probably be UTF-8 */
		if (!MCStringCreateWithSysString(envp[i], t_envp[i]))
		{
			MCEmscriptenBootError("environment import");
		}
	}

	t_envp[t_envc] = nil; /* null-terminated */

	/* ---------- Engine boot */
    struct X_init_options t_options;
    t_options.argc = argc;
    t_options.argv = t_argv;
    t_options.envp = t_envp;
    t_options.app_code_path = nullptr;
    
	if (!X_init(t_options))
	{
		MCStringRef t_string = nil;
		MCExecContext ctxt(nil, nil, nil);
		MCAutoValueRef t_result;
		if (MCScriptResultCopy(&t_result))
			ctxt.ConvertToString(*t_result, t_string);

		MCAutoStringRefAsSysString t_message;
		if (nil != t_string &&
		    t_message.Lock(t_string))
		{
			MCEmscriptenBootError(*t_message);
		}
		else
		{
			MCEmscriptenBootError("unknown boot failure");
		}
	}

	/* ---------- Scan list of custom fonts */
	MCEmscriptenCustomFontsLoad();

	/* ---------- Clean up arguments & environment */
	for (int i = 0; i < argc; ++i)
	{
		MCValueRelease(t_argv[i]);
	}
	MCMemoryDeleteArray(t_argv);

	for (int i = 0; i < t_envc; ++i)
	{
		MCValueRelease(t_envp[i]);
	}
	MCMemoryDeleteArray(t_envp);

	/* ---------- Prepare to enter main loop */
	if (!MCEngineIsQuitting())
	{
		MCdispatcher->gethome()->open();
	}

	/* ---------- Main loop */
	while (X_main_loop_iteration());

	/* ---------- Shutdown */
	int t_exit_code = X_close();

	MCFinalize();

	exit(t_exit_code);
}

/* ================================================================
 * What the page asks of a stack
 * ================================================================ */

/* The page's JavaScript (em-system.js) finds a stack by its name, asks which
 * of its handlers it may call, and calls one. No code of the engine calls
 * these, so they have to be in a file that is in every web engine: the linker
 * takes the others for what the engine uses of them. */

MCStack* _emscripten_get_stack(void *p_stack_ptr)
{
	MCStack *t_stacks = MCdispatcher->getstacks();
	
	MCStack *t_stack = t_stacks;
	do
	{
		if (t_stack == p_stack_ptr)
			return t_stack;
		
		t_stack = t_stack->next();
	}
	while (t_stack != t_stacks);
	
	return nil;
}

extern "C" MC_DLLEXPORT_DEF
MCProperListRef MCEmscriptenSystemGetJavascriptHandlersOfStack(void *p_stack)
{
	MCStackHandle t_stack(_emscripten_get_stack(p_stack));

	// Ensure stack pointer is valid
	if (!t_stack.IsValid())
		return MCValueRetain(kMCEmptyProperList);
	
	bool t_success = true;
	
	// get javascripthandlers property
	MCExecValue t_value;
	MCExecContext ctxt(nil, nil, nil);
	{
		MCMessagesLocked t_locked;
		t_success = t_stack->getcustomprop(ctxt, t_stack->getdefaultpropsetname(), MCNAME("cjavascripthandlers"), nil, t_value);
	}
	
	MCAutoStringRef t_prop_string;
	if (t_success)
	{
		MCExecTypeConvertAndReleaseAlways(ctxt, t_value.type, &t_value, kMCExecValueTypeStringRef, &(&t_prop_string));
		t_success = *t_prop_string != nil;
	}

	MCAutoProperListRef t_list;
	if (t_success)
		t_success = MCStringSplitByDelimiter(*t_prop_string, kMCLineEndString, kMCStringOptionCompareExact, &t_list);
	
	if (!t_success)
		return MCValueRetain(kMCEmptyProperList);
	
	return t_list.Take();
}

extern void MCEngineFreeScriptParameters(MCParameter* p_params);
extern bool MCEngineConvertToScriptParameters(MCExecContext& ctxt, MCProperListRef p_arguments, MCParameter*& r_script_params);

extern Exec_stat _MCEngineExecDoDispatch(MCExecContext &ctxt, int p_handler_type, MCNameRef p_message, MCObjectPtr *p_target, MCParameter *p_parameters);

extern "C" MC_DLLEXPORT_DEF
MCValueRef MCEmscriptenSystemCallStackHandler(void *p_stack, MCStringRef p_handler, MCProperListRef p_params)
{
	bool t_success = true;
	
	// Ensure stack pointer is valid
	MCStackHandle t_stack;
	
	if (t_success)
	{
		t_stack = _emscripten_get_stack(p_stack);
		t_success = t_stack.IsValid();
	}
	
	// Ensure handler is allowed to be called from JavaScript
	if (t_success)
	{
		MCAutoProperListRef t_handler_list;
		t_handler_list.Give(MCEmscriptenSystemGetJavascriptHandlersOfStack(p_stack));
		bool t_found = false;
		for (uint32_t i = 0; !t_found && i < MCProperListGetLength(*t_handler_list); i++)
		{
			MCStringRef t_handler = static_cast<MCStringRef>(MCProperListFetchElementAtIndex(*t_handler_list, i));
			t_found = MCStringIsEqualTo(t_handler, p_handler, kMCStringOptionCompareCaseless);
		}
		
		t_success = t_found;
	}
	
	MCNewAutoNameRef t_handler_name;
	if (t_success)
		t_success = MCNameCreate(p_handler, &t_handler_name);
	
	MCExecContext ctxt;
	MCAutoCustomPointer<MCParameter, MCEngineFreeScriptParameters> t_params;
	if (t_success)
		t_success = MCEngineConvertToScriptParameters(ctxt, p_params, &t_params);

	if (t_success)
	{
		MCObjectPtr t_stack_obj(t_stack, 0);
		MCScriptResultClear();
		
		Exec_stat t_stat;
		// try to dispatch handler as message
		t_stat = _MCEngineExecDoDispatch(ctxt, HT_MESSAGE, *t_handler_name, &t_stack_obj, *t_params);
		t_success = t_stat != ES_ERROR;
		
		if (t_success && t_stat != ES_NORMAL)
		{
			// not handled as message, try as function
			t_stat = _MCEngineExecDoDispatch(ctxt, HT_FUNCTION, *t_handler_name, &t_stack_obj, *t_params);
			t_success = t_stat != ES_ERROR;
		}
	}
	
	// fetch result (as string)
	MCAutoValueRef t_result;
	if (t_success)
		t_success = MCScriptResultCopy(&t_result);
	
	if (!t_success)
		return nil;
	
	return t_result.Take();
}

// Return the named stack, or NULL if not found
extern "C" MC_DLLEXPORT_DEF
MCStack *MCEmscriptenResolveStack(MCStringRef p_name)
{
	MCNewAutoNameRef t_name;
	if (!MCNameCreate(p_name, &t_name))
		return nil;
	
	return MCdispatcher->findstackname(*t_name);
}
