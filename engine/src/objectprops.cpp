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


#include "dispatch.h"
#include "stack.h"
#include "card.h"
#include "group.h"
#include "button.h"
#include "image.h"
#include "cdata.h"
#include "stacklst.h"
#include "sellst.h"
#include "undolst.h"
#include "hndlrlst.h"
#include "handler.h"
#include "scriptpt.h"
#include "mcerror.h"
#include "scriptcontexts.h"
#include "param.h"
#include "font.h"
#include "util.h"
#include "aclip.h"
#include "vclip.h"
#include "field.h"
#include "chunk.h"
#include "objectstream.h"
#include "parentscript.h"
#include "bitmapeffect.h"
#include "objectpropsets.h"
#include "exec.h"

#include "globals.h"
#include "scriptresult.h"
#include "currentstacks.h"
#include "lockmessages.h"
#include "inputstate.h"
#include "messagepath.h"
#include "mctheme.h"
#include "redraw.h"

#include "license.h"
#include "context.h"
#include "mode.h"

#include "platform.h"

////////////////////////////////////////////////////////////////////////////////

Exec_stat MCObject::sendgetprop(MCExecContext& ctxt, MCNameRef p_set_name, MCNameRef p_prop_name, MCValueRef& r_value)
{
	// If the set name is nil, then we send a 'getProp <propname>' otherwise we
	// send a 'getProp <setname> <propname>'.
	//
	MCNameRef t_getprop_name;
	MCNameRef t_param_name;
	if (MCNameIsEmpty(p_set_name))
		t_getprop_name = p_prop_name, t_param_name = kMCEmptyName;
	else
		t_getprop_name = p_set_name, t_param_name = p_prop_name;
    
	Exec_stat t_stat = ES_NOT_HANDLED;
	if (!MCMessagesAreLocked() && (ctxt . GetObject() != this || !ctxt . GetHandler() -> hasname(t_getprop_name)))
	{
		MCParameter p1;
		p1.setvalueref_argument(t_param_name);
        
        MCDefaultStackBefore t_default_before;
        MCDefaultStackSet(getstack());
        MCObjectHandle t_self(this);
        MCMessageTarget t_target(this);
		MCScriptContextsEntry t_entry(ctxt);
		t_stat = MCMessagePathHandleInFront(HT_GETPROP, t_getprop_name, &p1);
		if (t_stat == ES_NOT_HANDLED || t_stat == ES_PASS)
        {
            /* If the target object was deleted in the frontscript, prevent
             * normal message dispatch as if the frontscript did not pass the
             * message. */
            if (t_self.IsValid())
            {
                // MAY-DELETE: Handle the message - this might be unbound after this call
                // if it is deleted.
                t_stat = handle(HT_GETPROP, t_getprop_name, &p1, this);
            }
            else
            {
                t_stat = ES_NORMAL;
            }
        }
        
        t_default_before.giveback();
        t_target.giveback();

        // OXT-Beyond: a handler can delete the object and pass the message on:
        //   then there is no property of it to go on with
        if (!t_self.IsValid() && (t_stat == ES_PASS || t_stat == ES_NOT_HANDLED))
            t_stat = ES_NOT_FOUND;
	}
    
    if (t_stat == ES_NORMAL)
        t_stat = MCScriptResultCopy(r_value) ? ES_NORMAL : ES_ERROR;
    
	return t_stat;
}

bool MCObject::getcustomprop(MCExecContext& ctxt, MCNameRef p_set_name, MCNameRef p_prop_name, MCProperListRef p_path, MCExecValue& r_value)
{
    if (p_path != nil)
        return false;
    
	assert(p_set_name != nil);
	assert(p_prop_name != nil);
    
	Exec_stat t_stat;
	t_stat = sendgetprop(ctxt, p_set_name, p_prop_name, r_value . valueref_value);
	if (t_stat == ES_NOT_FOUND)
	{
		r_value . stringref_value = MCValueRetain(kMCEmptyString);
		r_value . type = kMCExecValueTypeStringRef;
		return true;
	}
	if (t_stat == ES_NOT_HANDLED || t_stat == ES_PASS)
	{
        MCValueRef t_value;
		MCObjectPropertySet *p;
		if (!findpropset(p_set_name, false, p) ||
			!p -> fetchelement(ctxt, p_prop_name, t_value))
        {
            r_value . stringref_value = MCValueRetain(kMCEmptyString);
            r_value . type = kMCExecValueTypeStringRef;
            return true;
        }
        r_value . valueref_value = MCValueRetain(t_value);
		t_stat = ES_NORMAL;
	}
    
	if (t_stat == ES_NORMAL)
    {
        r_value . type = kMCExecValueTypeValueRef;
        return true;
    }
    
    return false;
}

////////////////////////////////////////////////////////////////////////////////

Exec_stat MCObject::sendsetprop(MCExecContext& ctxt, MCNameRef p_set_name, MCNameRef p_prop_name, MCValueRef p_value)
{
	// If the set name is nil, then we send a 'setProp <propname> <value>'
	// otherwise we send a 'setProp <setname>[<propname>] <value>'.
	MCNameRef t_setprop_name;
	MCNameRef t_param_name;
	if (MCNameIsEmpty(p_set_name))
		t_setprop_name = p_prop_name, t_param_name = kMCEmptyName;
	else
		t_setprop_name = p_set_name, t_param_name = p_prop_name;
    
	// Note that in either case (non-array or array setProp), the param list is
	// the same:
	//   setProp pPropName, pValue
	// The parameter list is auto-adjusted if it is of array type in MCHandler::exec.
    
	Exec_stat t_stat = ES_NOT_HANDLED;
	if (!MCMessagesAreLocked() && (ctxt . GetObject() != this || !ctxt . GetHandler()->hasname(t_setprop_name)))
	{
		MCParameter p1, p2;
		p1.setnext(&p2);
        
		p1.setvalueref_argument(t_param_name);
		p2.setvalueref_argument(p_value);
		
		MCDefaultStackBefore t_default_before;
		MCDefaultStackSet(getstack());
        MCObjectHandle t_self(this);
        MCMessageTarget t_target(this);
		MCScriptContextsEntry t_entry(ctxt);

		t_stat = MCMessagePathHandleInFront(HT_SETPROP, t_setprop_name, &p1);
		if (t_stat == ES_NOT_HANDLED || t_stat == ES_PASS)
        {
            /* If the target object was deleted in the frontscript, prevent
             * normal message dispatch as if the frontscript did not pass the
             * message. */
            if (t_self.IsValid())
            {
                // MAY-DELETE: Handle the message - this might be unbound after this call
                // if it is deleted.
                t_stat = handle(HT_SETPROP, t_setprop_name, &p1, this);
            }
            else
            {
                t_stat = ES_NORMAL;
            }
        }
        
        t_default_before.giveback();
        t_target.giveback();

        // OXT-Beyond: a handler can delete the object and pass the message on:
        //   then there is no property of it to go on with
        if (!t_self.IsValid() && (t_stat == ES_PASS || t_stat == ES_NOT_HANDLED))
            t_stat = ES_NOT_FOUND;
	}
    
	return t_stat;
}

bool MCObject::setcustomprop(MCExecContext& ctxt, MCNameRef p_set_name, MCNameRef p_prop_name, MCProperListRef p_path, MCExecValue p_value)
{
    if (p_path != nil)
        return false;
    
    MCAutoValueRef t_value;
    MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value , kMCExecValueTypeValueRef, &(&t_value));
    
	Exec_stat t_stat;
	t_stat = sendsetprop(ctxt, p_set_name, p_prop_name, *t_value);
    
	if (t_stat == ES_PASS || t_stat == ES_NOT_HANDLED)
	{
		MCObjectPropertySet *p;
		/* UNCHECKED */ ensurepropset(p_set_name, false, p);
		if (!p -> storeelement(ctxt, p_prop_name, *t_value))
			return false;
		return true;
	}
	return t_stat == ES_NORMAL || t_stat == ES_NOT_FOUND;
}

////////////////////////////////////////////////////////////////////////////////

// OXT-Beyond: a property was found by walking its object's table from the
// start, then its parent's (a field's: the field's, the control's, the
// object's, over 500 entries in all), on every get and set, and "the width
// of field 1" spent most of its time there. Each table now has an index,
// made the first time it is asked: for each property, its first entry, and
// for each entry, the next one of the same property, in the table's order.
// Walking those entries with the same test finds the same entry the walk
// from the start would have found first, so every property resolves as it
// did. The tables never change while the engine runs, and the engine looks
// properties up on its one script thread.
struct MCObjectPropertyIndex
{
	// One more than the largest property in the table
	uindex_t limit;
	// For each property below limit, one more than the index of its first
	// entry; 0 if the table has none
	uindex_t *first;
	// For each entry, one more than the index of the next entry of the same
	// property; 0 if it is the last
	uindex_t *next;
};

static MCObjectPropertyIndex *MCObjectPropertyIndexMake(const MCPropertyInfo *p_entries, uindex_t p_size)
{
	uindex_t t_limit = 0;
	for (uindex_t i = 0; i < p_size; i++)
		if (uindex_t(p_entries[i] . property) + 1 > t_limit)
			t_limit = uindex_t(p_entries[i] . property) + 1;
	
	MCObjectPropertyIndex *t_index = nil;
	if (!MCMemoryNew(t_index))
		return nil;
	
	if (!MCMemoryNewArray(t_limit, t_index -> first) ||
		!MCMemoryNewArray(p_size, t_index -> next))
	{
		MCMemoryDeleteArray(t_index -> first);
		MCMemoryDeleteArray(t_index -> next);
		MCMemoryDelete(t_index);
		return nil;
	}
	t_index -> limit = t_limit;
	
	// From the last entry back, so that each property's chain runs in the
	// table's order
	for (uindex_t i = p_size; i > 0; i--)
	{
		uindex_t t_property = uindex_t(p_entries[i - 1] . property);
		t_index -> next[i - 1] = t_index -> first[t_property];
		t_index -> first[t_property] = i;
	}
	
	return t_index;
}

static inline bool MCObjectPropertyMatches(const MCPropertyInfo& p_entry, Properties p_which, bool p_effective, bool p_array_prop, MCPropertyInfoChunkType p_chunk_type)
{
	return p_entry . property == p_which && (!p_entry . has_effective || p_entry . effective == p_effective) &&
		(p_array_prop == p_entry . is_array_prop) &&
		(p_chunk_type == p_entry . chunk_type);
}

MCPropertyInfo *MCObjectLookupProperty(const MCObjectPropertyTable *p_table, Properties p_which, bool p_effective, bool p_array_prop, MCPropertyInfoChunkType p_chunk_type)
{
	for (; p_table != nil; p_table = p_table -> parent)
	{
		if (p_table -> index == nil)
			const_cast<MCObjectPropertyTable *>(p_table) -> index = MCObjectPropertyIndexMake(p_table -> table, p_table -> size);
		
		const MCObjectPropertyIndex *t_index = p_table -> index;
		if (t_index == nil)
		{
			// No memory for the index: the walk from the start
			for (uindex_t i = 0; i < p_table -> size; i++)
				if (MCObjectPropertyMatches(p_table -> table[i], p_which, p_effective, p_array_prop, p_chunk_type))
					return &p_table -> table[i];
			continue;
		}
		
		if (uindex_t(p_which) >= t_index -> limit)
			continue;
		
		for (uindex_t i = t_index -> first[p_which]; i != 0; i = t_index -> next[i - 1])
			if (MCObjectPropertyMatches(p_table -> table[i - 1], p_which, p_effective, p_array_prop, p_chunk_type))
				return &p_table -> table[i - 1];
	}
	
	return nil;
}

// A stack can have properties in one product of the engine that it does not have in another (the
// mode_*.cpp files). No other object has any
MCObjectPropertyTable MCObject::kModePropertyTable =
{
	nil,
	0,
	nil,
	nil,
};

static MCPropertyInfo *lookup_object_property(const MCObjectPropertyTable *p_table, Properties p_which, bool p_effective, bool p_array_prop, MCPropertyInfoChunkType p_chunk_type)
{
	return MCObjectLookupProperty(p_table, p_which, p_effective, p_array_prop, p_chunk_type);
}

bool MCObject::getprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, MCNameRef p_index, Boolean p_effective, MCExecValue& r_value)
{
	bool t_is_array_prop;
	// MW-2011-11-23: [[ Array Chunk Props ]] If index is nil or empty, then its just a normal
	//   prop, else its an array prop.
	t_is_array_prop = (p_index != nil && !MCNameIsEmpty(p_index));
	
	MCPropertyInfo *t_info;
	t_info = lookup_object_property(getpropertytable(), p_which, p_effective == True, t_is_array_prop, kMCPropertyInfoChunkTypeNone);
	if (t_info == nil)
		t_info = lookup_object_property(getmodepropertytable(), p_which, p_effective == True, t_is_array_prop, kMCPropertyInfoChunkTypeNone);
	
	if (t_info == nil || t_info -> getter == nil)
	{
		MCeerror -> add(EE_OBJECT_GETNOPROP, 0, 0);
		return false;
	}
	
	if (t_is_array_prop)
	{
		MCObjectIndexPtr t_object;
		t_object . object = this;
		t_object . part_id = p_part_id;
		t_object . index = p_index;
		
		MCExecFetchProperty(ctxt, t_info, &t_object, r_value);
	}
	else
	{
		MCObjectPtr t_object;
		t_object . object = this;
		t_object . part_id = p_part_id;
		
		MCExecFetchProperty(ctxt, t_info, &t_object, r_value);
	}
	
    return (!ctxt . HasError());
}

bool MCObject::setprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, MCNameRef p_index, Boolean p_effective, MCExecValue p_value)
{
	bool t_is_array_prop;
	// MW-2011-11-23: [[ Array Chunk Props ]] If index is nil or empty, then its just a normal
	//   prop, else its an array prop.
	t_is_array_prop = (p_index != nil && !MCNameIsEmpty(p_index));
	
	MCPropertyInfo *t_info;
	t_info = lookup_object_property(getpropertytable(), p_which, p_effective == True, t_is_array_prop, kMCPropertyInfoChunkTypeNone);
	if (t_info == nil)
		t_info = lookup_object_property(getmodepropertytable(), p_which, p_effective == True, t_is_array_prop, kMCPropertyInfoChunkTypeNone);
	
	if (t_info == nil || t_info -> setter == nil)
	{
		MCeerror -> add(EE_OBJECT_SETNOPROP, 0, 0);
		return false;
	}
	
	if (t_is_array_prop)
	{
		
		MCObjectIndexPtr t_object;
		t_object . object = this;
		t_object . part_id = p_part_id;
		t_object . index = p_index;
		
		MCExecStoreProperty(ctxt, t_info, &t_object, p_value);
	}
	else
	{
		MCObjectPtr t_object;
		t_object . object = this;
		t_object . part_id = p_part_id;
		
		MCExecStoreProperty(ctxt, t_info, &t_object, p_value);
	}
	
    return (!ctxt . HasError());
}

////////////////////////////////////////////////////////////////////////////////

void MCObject::getboolprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, bool& r_value)
{
    MCExecValue t_value;
	if (getprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
        MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value , kMCExecValueTypeBool, &r_value);
}

void MCObject::setboolprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, bool p_value)
{
    MCExecValue t_value;
    t_value . bool_value = p_value;
    t_value . type = kMCExecValueTypeBool;
	if (setprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
		return;
	
	ctxt . Throw();
}

//////////

void MCObject::getintprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, integer_t& r_value)
{
    MCExecValue t_value;
	if (getprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
        MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value , kMCExecValueTypeInt, &r_value);
}

//////////

void MCObject::getuintprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, uinteger_t& r_value)
{
    MCExecValue t_value;
	if (getprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
        MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value , kMCExecValueTypeUInt, &r_value);
}

void MCObject::setuintprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, uinteger_t p_value)
{
    MCExecValue t_value;
    t_value . uint_value = p_value;
    t_value . type = kMCExecValueTypeUInt;
	if (setprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
		return;
	
	ctxt . Throw();
}

void MCObject::setintprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, integer_t p_value)
{
    MCExecValue t_value;
    t_value . int_value = p_value;
    t_value . type = kMCExecValueTypeInt;
	if (setprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
		return;
	
	ctxt . Throw();
}
//////////

void MCObject::getdoubleprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, double& r_value)
{
    MCExecValue t_value;
	if (getprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
        MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value , kMCExecValueTypeDouble, &r_value);
}

void MCObject::getnumberprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, MCNumberRef& r_value)
{
    MCExecValue t_value;
	if (getprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
        MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value , kMCExecValueTypeNumberRef, &r_value);
}

/////////

void MCObject::getstringprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, MCStringRef& r_value)
{
    MCExecValue t_value;
	if (getprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
        MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value , kMCExecValueTypeStringRef, &r_value);
	else
		// (it can be a property that the object does not have: getprop says so
		// in the error, but not to the context)
		ctxt . Throw();
}

void MCObject::setstringprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, MCStringRef p_value)
{
    MCExecValue t_value;
    t_value . stringref_value = MCValueRetain(p_value);
    t_value . type = kMCExecValueTypeStringRef;
	if (setprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
		return;
	
	ctxt . Throw();
}

/////////

void MCObject::getarrayprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, MCArrayRef& r_value)
{
    MCExecValue t_value;
	if (getprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
        MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value , kMCExecValueTypeArrayRef, &r_value);
}

/////////

void MCObject::getvariantprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, MCValueRef& r_value)
{
    MCExecValue t_value;
	if (getprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
        MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value , kMCExecValueTypeValueRef, &r_value);
}

void MCObject::setvariantprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, MCValueRef p_value)
{
    MCExecValue t_value;
    t_value . valueref_value = MCValueRetain(p_value);
    t_value . type = kMCExecValueTypeValueRef;
    if (setprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
        return;
    
    ctxt . Throw();
}

/////////

void MCObject::setdataprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, MCDataRef p_value)
{
    MCExecValue t_value;
    t_value . dataref_value = MCValueRetain(p_value);
    t_value . type = kMCExecValueTypeDataRef;
	if (setprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
		return;
	
    ctxt . Throw();
}

//////////

void MCObject::getpointprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, MCPoint &r_point)
{
    MCExecValue t_value;
	if (getprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
        MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value , kMCExecValueTypePoint, &r_point);
}

void MCObject::setpointprop(MCExecContext& ctxt, uint32_t p_part_id, Properties p_which, Boolean p_effective, const MCPoint &p_point)
{
    MCExecValue t_value;
    MCPoint t_point;
    t_point . x = p_point . x;
    t_point . y = p_point . y;
    t_value . point_value = t_point;
    t_value . type = kMCExecValueTypePoint;
	if (setprop(ctxt, p_part_id, p_which, nil, p_effective, t_value))
		return;
	
    ctxt.Throw();
}

////////////////////////////////////////////////////////////////////////////////


#include "props.cpp"
