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

#ifndef __MC_SCRIPT_OBJECT__
#define __MC_SCRIPT_OBJECT__

#include "objecthandle.h"

class MCExecContext;
class MCHandlerlist;
class MCParentScriptUse;
class MCVariable;
class MCVarref;

// What the script language asks the object that a script belongs to.
//
// To the language an object is only what has a script. What else it is, and which stack it is
// in, the rest of the engine knows, and answers here (MCScriptObjectHost, below). It is not
// much: what a script does with objects, such as reading a field, are commands and chunks, and
// those are not the language's.

////////////////////////////////////////////////////////////////////////////////

// To remember an object, which a script may delete meanwhile. (nil: none)
MCObjectHandle MCScriptObjectGetHandle(MCObject *p_object);

// Its long id
void MCScriptObjectGetLongId(MCExecContext& ctxt, MCObject *p_object, MCStringRef& r_long_id);

// Whether it is in a stack whose hyperTalkCompatible is true: numbers are HyperCard's there,
// and a script may have a handler for doMenu. (Not if there is no object, or no stack)
bool MCScriptObjectIsHyperTalkCompatible(MCObject *p_object);

// The "it" of what is in no handler, the text between the tags of a server page. nil if the
// object is no such page
MCVarref *MCScriptObjectGetIt(MCObject *p_object);

////////////////////////////////////////////////////////////////////////////////

// Behaviors. The script is that of one object, and each object that has it as its behavior has
// the script local variables for itself.

// Whether p_handlers is the script of p_object, and that is a behavior. (A statement that is
// sent to a behavior is compiled for it too, and is not its script)
bool MCScriptObjectIsBehavior(MCObject *p_object, MCHandlerlist *p_handlers);

// The script of p_behavior has other script local variables now. What each object has in the old
// ones goes to the new ones: p_map has the place of each old one among them
void MCScriptObjectKeepBehaviorVariables(MCObject *p_behavior, uint32_t *p_map, MCVariable *p_variables, MCValueRef *p_initial_values, uint32_t p_count);
// or it is lost
void MCScriptObjectClearBehaviorVariables(MCObject *p_behavior);

// The script local variable at this place, of the object that p_use is about
// (MCExecContext::GetParentScript) as it runs the script of p_behavior
MCVariable *MCScriptObjectGetBehaviorVariable(MCParentScriptUse *p_use, MCObject *p_behavior, uint32_t p_index);

////////////////////////////////////////////////////////////////////////////////

// Who answers: the same questions as above. The engine's own is in language-host.cpp, and a
// test can have another.
class MCScriptObjectHost
{
public:
	virtual MCObjectHandle GetHandle(MCObject *p_object) = 0;
	virtual void GetLongId(MCExecContext& ctxt, MCObject *p_object, MCStringRef& r_long_id) = 0;
	virtual bool IsHyperTalkCompatible(MCObject *p_object) = 0;
	virtual MCVarref *GetIt(MCObject *p_object) = 0;

	virtual bool IsBehavior(MCObject *p_object, MCHandlerlist *p_handlers) = 0;
	virtual void KeepBehaviorVariables(MCObject *p_behavior, uint32_t *p_map, MCVariable *p_variables, MCValueRef *p_initial_values, uint32_t p_count) = 0;
	virtual void ClearBehaviorVariables(MCObject *p_behavior) = 0;
	virtual MCVariable *GetBehaviorVariable(MCParentScriptUse *p_use, MCObject *p_behavior, uint32_t p_index) = 0;

protected:
	// (nobody deletes one)
	~MCScriptObjectHost(void) = default;
};

// As long as there is none, no object is known: none has a name, and none is a behavior
void MCScriptObjectSetHost(MCScriptObjectHost *p_host);

////////////////////////////////////////////////////////////////////////////////

#endif
