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
   Seth Morrow (2026), Emily-Elizabeth Howard (2026) and Tom Perry (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "dispatch.h"
#include "exec.h"
#include "globals.h"
#include "object.h"
#include "osspec.h"
#include "stack.h"

////////////////////////////////////////////////////////////////////////////////

// What an object is called: its name, and the names and ids that scripts get of it.

// Object names are always compared effectively.
bool MCObject::hasname(MCNameRef p_other_name)
{
	return MCNameIsEqualToCaseless(getname(), p_other_name);
}

void MCObject::setname(MCNameRef p_new_name)
{
	_name.Reset(p_new_name);
}

void MCObject::setname_cstring(const char *p_new_name)
{
	MCNewAutoNameRef t_name;
	/* UNCHECKED */ MCNameCreateWithNativeChars((const char_t*)p_new_name, strlen(p_new_name), &t_name);
	setname(*t_name);
}

////////////////////////////////////////////////////////////////////////////////

bool MCObject::getnameproperty(Properties which, uint32_t p_part_id, MCValueRef& r_name_val)
{
    MCStringRef &r_name = (MCStringRef&)r_name_val;
    
    const char *itypestring = gettypestring();
    MCAutoPointer<char[]> tmptypestring;
    if (parent && gettype() >= CT_BUTTON && getstack()->hcaddress())
    {
        tmptypestring.Reset(new (nothrow) char[strlen(itypestring) + 7]);
        if (!tmptypestring)
            return false;
        if (parent->gettype() == CT_GROUP)
            sprintf(*tmptypestring, "%s %s", "bkgnd", itypestring);
        else
            sprintf(*tmptypestring, "%s %s", "card", itypestring);
        itypestring = *tmptypestring;
    }
    switch (which)
    {
        case P_ID:
        case P_SHORT_ID:
            return MCStringFormat(r_name, "%u", obj_id);
        case P_ABBREV_ID:
            return MCStringFormat(r_name, "%s id %d", itypestring, obj_id);
            
        // The stack object has its own version of long * which we check for here. We
        // could make 'names()' virtual and do this that way, but since there shouldn't
        // really be an exception to how id is formatted (and there won't be for any
        // future object types) we handle it here.
        case P_LONG_NAME_NO_FILENAME:
        case P_LONG_NAME:
        case P_LONG_ID:
            if (gettype() == CT_STACK)
            {
                MCStack *t_this;
                t_this = static_cast<MCStack *>(this);
                
                MCStringRef t_filename;
                t_filename = t_this -> getfilename();
                
                /* If the property type is 'NO_FILENAME' then we resolve the name
                 * of the mainstack, and not its filename. */
                if (MCStringIsEmpty(t_filename) ||
                    which == P_LONG_NAME_NO_FILENAME)
                {
                    if (MCdispatcher->ismainstack(t_this))
                    {
                        if (!isunnamed())
                            return MCStringFormat(r_name, "stack \"%@\"", getname());
                        r_name = MCValueRetain(kMCEmptyString);
                        return true;
                    }
                    if (isunnamed())
                    {
                        r_name = MCValueRetain(kMCEmptyString);
                        return true;
                    }
                    which = P_LONG_NAME;
                }
                else
                    return MCStringFormat(r_name, "stack \"%@\"", t_filename);
            }
            
            // MW-2013-01-15: [[ Bug 2629 ]] If this control is unnamed, use the abbrev id form
            //   but *only* for this control (continue with names the rest of the way).
            Properties t_which_requested;
            t_which_requested = which;
            if ((which == P_LONG_NAME || which == P_LONG_NAME_NO_FILENAME) && isunnamed())
                which = P_LONG_ID;
            if (parent)
            {
                MCObject *t_parent_object;
//                if (parent -> gettype() == CT_CARD)
//                    t_parent_object = getcard(p_part_id);
//                else
                    t_parent_object = parent;
                
                MCAutoValueRef t_parent;
                if (!t_parent_object -> getnameproperty(t_which_requested, p_part_id, &t_parent))
                    return false;
                if (gettype() == CT_GROUP && t_parent_object->gettype() == CT_STACK)
                    itypestring = "bkgnd";
                if (which == P_LONG_ID)
                    return MCStringFormat(r_name, "%s id %d of %@", itypestring, obj_id, *t_parent);
                return MCStringFormat(r_name, "%s \"%@\" of %@", itypestring, getname(), *t_parent);
            }
            return MCStringFormat(r_name, "the template%c%s", MCS_toupper(itypestring[0]), itypestring + 1);
            
        case P_NAME:
        case P_ABBREV_NAME:
            if (isunnamed())
                return names(P_ABBREV_ID, r_name_val);
            return MCStringFormat(r_name, "%s \"%@\"", itypestring, getname());
        case P_SHORT_NAME:
            if (isunnamed())
                return names(P_ABBREV_ID, r_name_val);
            r_name = MCValueRetain(MCNameGetString(getname()));
            return true;
        default:
            break;
    }
    
    // Shouldn't actually get here, so just return false.
    return false;
}

bool MCObject::names(Properties which, MCValueRef& r_name_val)
{
    return getnameproperty(which, 0, r_name_val);
}

////////////////////////////////////////////////////////////////////////////////

void MCObject::GetAbbrevId(MCExecContext& ctxt, MCStringRef& r_abbrev_id)
{
	MCAutoValueRef t_abbrev_id;
	if (names(P_ABBREV_ID, &t_abbrev_id))
		if (ctxt.ConvertToString(*t_abbrev_id, r_abbrev_id))
			return;
	
	ctxt . Throw();
}

void MCObject::GetLongName(MCExecContext& ctxt, uint32_t p_part_id, MCStringRef& r_long_name)
{
	MCAutoValueRef t_long_name;
	if (getnameproperty(P_LONG_NAME, p_part_id, &t_long_name))
		if (ctxt.ConvertToString(*t_long_name, r_long_name))
			return;
	
	ctxt . Throw();
}

void MCObject::GetLongId(MCExecContext& ctxt, uint32_t p_part_id, MCStringRef& r_long_id)
{
	MCAutoValueRef t_long_id;
	if (getnameproperty(P_LONG_ID, p_part_id, &t_long_id))
		if (ctxt.ConvertToString(*t_long_id, r_long_id))
			return;
	
	ctxt . Throw();
}

void MCObject::GetName(MCExecContext& ctxt, MCStringRef& r_name)
{
	MCAutoValueRef t_name;
	if (names(P_NAME, &t_name))
		if (ctxt.ConvertToString(*t_name, r_name))
			return;
	
	ctxt . Throw();
}

void MCObject::GetAbbrevName(MCExecContext& ctxt, MCStringRef& r_abbrev_name)
{
	MCAutoValueRef t_abbrev_name;
	if (names(P_ABBREV_NAME, &t_abbrev_name))
		if (ctxt.ConvertToString(*t_abbrev_name, r_abbrev_name))
			return;
	
	ctxt . Throw();
}

void MCObject::GetShortName(MCExecContext& ctxt, MCStringRef& r_short_name)
{
	MCAutoValueRef t_short_name;
	if (names(P_SHORT_NAME, &t_short_name))
		if (ctxt.ConvertToString(*t_short_name, r_short_name))
			return;
	
	ctxt . Throw();
}

////////////////////////////////////////////////////////////////////////////////
