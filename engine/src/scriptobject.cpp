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

#include "scriptobject.h"

////////////////////////////////////////////////////////////////////////////////

static OXTScriptObjectHost *s_object_host = nil;

void OXTScriptObjectSetHost(OXTScriptObjectHost *p_host)
{
	s_object_host = p_host;
}

OXTObjectHandle OXTScriptObjectGetHandle(OXTObject *p_object)
{
	if (s_object_host == nil)
		return nil;
	return s_object_host -> GetHandle(p_object);
}

void OXTScriptObjectGetLongId(OXTExecContext& ctxt, OXTObject *p_object, OXTStringRef& r_long_id)
{
	if (s_object_host == nil)
	{
		r_long_id = OXTValueRetain(kOXTEmptyString);
		return;
	}
	s_object_host -> GetLongId(ctxt, p_object, r_long_id);
}

bool OXTScriptObjectIsHyperTalkCompatible(OXTObject *p_object)
{
	return s_object_host != nil && s_object_host -> IsHyperTalkCompatible(p_object);
}

OXTVarref *OXTScriptObjectGetIt(OXTObject *p_object)
{
	if (s_object_host == nil)
		return nil;
	return s_object_host -> GetIt(p_object);
}

////////////////////////////////////////////////////////////////////////////////

bool OXTScriptObjectIsBehavior(OXTObject *p_object, OXTHandlerlist *p_handlers)
{
	return s_object_host != nil && s_object_host -> IsBehavior(p_object, p_handlers);
}

void OXTScriptObjectKeepBehaviorVariables(OXTObject *p_behavior, uint32_t *p_map, OXTVariable *p_variables, OXTValueRef *p_initial_values, uint32_t p_count)
{
	if (s_object_host != nil)
		s_object_host -> KeepBehaviorVariables(p_behavior, p_map, p_variables, p_initial_values, p_count);
}

void OXTScriptObjectClearBehaviorVariables(OXTObject *p_behavior)
{
	if (s_object_host != nil)
		s_object_host -> ClearBehaviorVariables(p_behavior);
}

OXTVariable *OXTScriptObjectGetBehaviorVariable(OXTParentScriptUse *p_use, OXTObject *p_behavior, uint32_t p_index)
{
	if (s_object_host == nil)
		return nil;
	return s_object_host -> GetBehaviorVariable(p_use, p_behavior, p_index);
}

////////////////////////////////////////////////////////////////////////////////
