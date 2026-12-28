/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "actions.h"
#include "clipboard-keys.h"
#include "language-host.h"
#include "newobj.h"
#include "object.h"
#include "osspec.h"
#include "parentscript.h"
#include "redraw.h"
#include "scriptcalls.h"
#include "scriptdebugger.h"
#include "scriptobject.h"
#include "stack.h"

#ifdef _SERVER
#include "srvscript.h"
#endif

////////////////////////////////////////////////////////////////////////////////

namespace
{

// What a statement has made necessary (actions.h)
class EngineActions : public MCActionsHost
{
public:
	void DrainDeletedObjects(void) override
	{
		MCDeletedObjectsDoDrain();
	}

	void UpdateScreen(void) override
	{
		MCRedrawDoUpdateScreen();
	}

	void AnswerEndSignal(void) override
	{
#if defined(_LINUX_DESKTOP) || defined(_LINUX_SERVER)
		MCS_answerendsignalafterstatement();
#endif
	}

	bool IsScreenUpdateDue(void) override
	{
		return MCRedrawIsScreenUpdateDue();
	}
};

// The object whose script runs, and its behavior (scriptobject.h)
class EngineScriptObjects : public MCScriptObjectHost
{
public:
	MCObjectHandle GetHandle(MCObject *p_object) override
	{
		return MCObjectHandle(p_object);
	}

	void GetLongId(MCExecContext& ctxt, MCObject *p_object, MCStringRef& r_long_id) override
	{
		p_object -> GetLongId(ctxt, 0, r_long_id);
	}

	bool IsHyperTalkCompatible(MCObject *p_object) override
	{
		if (p_object == nil)
			return false;
		MCStackHandle t_stack = p_object -> getstack();
		return t_stack . IsValid() && t_stack -> ishypertalkcompatible();
	}

	MCVarref *GetIt(MCObject *p_object) override
	{
#ifdef _SERVER
		return static_cast<MCServerScript *>(p_object) -> GetIt();
#else
		return nil;
#endif
	}

	bool IsBehavior(MCObject *p_object, MCHandlerlist *p_handlers) override
	{
		return p_object != nil && p_object -> gethandlers() == p_handlers && p_object -> getisparentscript();
	}

	void KeepBehaviorVariables(MCObject *p_behavior, uint32_t *p_map, MCVariable *p_variables, MCValueRef *p_initial_values, uint32_t p_count) override
	{
		MCParentScript::PreserveVars(p_behavior, p_map, p_variables, p_initial_values, p_count);
	}

	void ClearBehaviorVariables(MCObject *p_behavior) override
	{
		MCParentScript::ClearVars(p_behavior);
	}

	MCVariable *GetBehaviorVariable(MCParentScriptUse *p_use, MCObject *p_behavior, uint32_t p_index) override
	{
		return p_use -> GetVariable(p_behavior, p_index);
	}
};

} // namespace

void MCEngineConnectLanguage(void)
{
	static EngineActions s_actions;
	MCActionsSetHost(&s_actions);

	static EngineScriptObjects s_script_objects;
	MCScriptObjectSetHost(&s_script_objects);

	MCScriptDebuggerSetHost(MCEngineGetDebugger());
	MCSyntaxSetFactory(MCEngineGetSyntax());
	MCScriptCallSetHost(MCEngineGetScriptCalls());
	MCClipboardKeysSetHost(MCEngineGetClipboardKeys());
}

////////////////////////////////////////////////////////////////////////////////
