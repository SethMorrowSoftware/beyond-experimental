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
class EngineActions : public OXTActionsHost
{
public:
	void DrainDeletedObjects(void) override
	{
		OXTDeletedObjectsDoDrain();
	}

	void UpdateScreen(void) override
	{
		OXTRedrawDoUpdateScreen();
	}

	void AnswerEndSignal(void) override
	{
#if defined(_LINUX_DESKTOP) || defined(_LINUX_SERVER)
		OXTS_answerendsignalafterstatement();
#endif
	}

	bool IsScreenUpdateDue(void) override
	{
		return OXTRedrawIsScreenUpdateDue();
	}
};

// The object whose script runs, and its behavior (scriptobject.h)
class EngineScriptObjects : public OXTScriptObjectHost
{
public:
	OXTObjectHandle GetHandle(OXTObject *p_object) override
	{
		return OXTObjectHandle(p_object);
	}

	void GetLongId(OXTExecContext& ctxt, OXTObject *p_object, OXTStringRef& r_long_id) override
	{
		p_object -> GetLongId(ctxt, 0, r_long_id);
	}

	bool IsHyperTalkCompatible(OXTObject *p_object) override
	{
		if (p_object == nil)
			return false;
		OXTStackHandle t_stack = p_object -> getstack();
		return t_stack . IsValid() && t_stack -> ishypertalkcompatible();
	}

	OXTVarref *GetIt(OXTObject *p_object) override
	{
#ifdef _SERVER
		return static_cast<OXTServerScript *>(p_object) -> GetIt();
#else
		return nil;
#endif
	}

	bool IsBehavior(OXTObject *p_object, OXTHandlerlist *p_handlers) override
	{
		return p_object != nil && p_object -> gethandlers() == p_handlers && p_object -> getisparentscript();
	}

	void KeepBehaviorVariables(OXTObject *p_behavior, uint32_t *p_map, OXTVariable *p_variables, OXTValueRef *p_initial_values, uint32_t p_count) override
	{
		OXTParentScript::PreserveVars(p_behavior, p_map, p_variables, p_initial_values, p_count);
	}

	void ClearBehaviorVariables(OXTObject *p_behavior) override
	{
		OXTParentScript::ClearVars(p_behavior);
	}

	OXTVariable *GetBehaviorVariable(OXTParentScriptUse *p_use, OXTObject *p_behavior, uint32_t p_index) override
	{
		return p_use -> GetVariable(p_behavior, p_index);
	}
};

} // namespace

void OXTEngineConnectLanguage(void)
{
	static EngineActions s_actions;
	OXTActionsSetHost(&s_actions);

	static EngineScriptObjects s_script_objects;
	OXTScriptObjectSetHost(&s_script_objects);

	OXTScriptDebuggerSetHost(OXTEngineGetDebugger());
	OXTSyntaxSetFactory(OXTEngineGetSyntax());
	OXTScriptCallSetHost(OXTEngineGetScriptCalls());
	OXTClipboardKeysSetHost(OXTEngineGetClipboardKeys());
}

////////////////////////////////////////////////////////////////////////////////
