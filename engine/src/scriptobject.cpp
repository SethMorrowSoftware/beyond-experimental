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

#include "object.h"
#include "stack.h"
#include "parentscript.h"

#ifdef _SERVER
#include "srvscript.h"
#endif

#include "scriptobject.h"

////////////////////////////////////////////////////////////////////////////////

MCObjectHandle MCScriptObjectGetHandle(MCObject *p_object)
{
	return MCObjectHandle(p_object);
}

void MCScriptObjectGetLongId(MCExecContext& ctxt, MCObject *p_object, MCStringRef& r_long_id)
{
	p_object -> GetLongId(ctxt, 0, r_long_id);
}

bool MCScriptObjectIsHyperTalkCompatible(MCObject *p_object)
{
	if (p_object == nil)
		return false;
	MCStackHandle t_stack = p_object -> getstack();
	return t_stack . IsValid() && t_stack -> ishypertalkcompatible();
}

MCVarref *MCScriptObjectGetIt(MCObject *p_object)
{
#ifdef _SERVER
	return static_cast<MCServerScript *>(p_object) -> GetIt();
#else
	return nil;
#endif
}

////////////////////////////////////////////////////////////////////////////////

bool MCScriptObjectIsBehavior(MCObject *p_object, MCHandlerlist *p_handlers)
{
	return p_object != nil && p_object -> gethandlers() == p_handlers && p_object -> getisparentscript();
}

void MCScriptObjectKeepBehaviorVariables(MCObject *p_behavior, uint32_t *p_map, MCVariable *p_variables, MCValueRef *p_initial_values, uint32_t p_count)
{
	MCParentScript::PreserveVars(p_behavior, p_map, p_variables, p_initial_values, p_count);
}

void MCScriptObjectClearBehaviorVariables(MCObject *p_behavior)
{
	MCParentScript::ClearVars(p_behavior);
}

MCVariable *MCScriptObjectGetBehaviorVariable(MCParentScriptUse *p_use, MCObject *p_behavior, uint32_t p_index)
{
	return p_use -> GetVariable(p_behavior, p_index);
}

////////////////////////////////////////////////////////////////////////////////
