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

#include "card.h"
#include "exec.h"
#include "globals.h"
#include "lockmessages.h"
#include "stack.h"
#include "uidc.h"

////////////////////////////////////////////////////////////////////////////////

// What is different about the stacks of the development engine

MCPropertyInfo MCStack::kModeProperties[] =
{
    DEFINE_RW_OBJ_PROPERTY(P_IDE_OVERRIDE, Bool, MCStack, IdeOverride)
    DEFINE_RO_OBJ_PROPERTY(P_REFERRING_STACK, String, MCStack, ReferringStack)
    DEFINE_RO_OBJ_LIST_PROPERTY(P_UNPLACED_GROUP_IDS, LinesOfLooseUInt, MCStack, UnplacedGroupIds)
};

MCObjectPropertyTable MCStack::kModePropertyTable =
{
    &MCObject::kModePropertyTable,
	sizeof(kModeProperties) / sizeof(kModeProperties[0]),
	&kModeProperties[0],
    nil,
};

////////////////////////////////////////////////////////////////////////////////

void MCStack::mode_load(void)
{
	// We introduce the notion of an 'IDE' stack - such a stack is set by giving it
	// a custom property 'ideOverride' with value true.
	if (props != NULL)
	{
        MCMessagesLocked t_locked;
        MCExecValue t_value;
        MCExecContext ctxt(nil, nil, nil);
        getcustomprop(ctxt, kMCEmptyName, MCNAME("ideOverride"), nil, t_value);

		bool t_treat_as_ide;
        MCExecTypeConvertAndReleaseAlways(ctxt, t_value . type, &t_value, kMCExecValueTypeBool, &t_treat_as_ide);
        if (!ctxt . HasError() && t_treat_as_ide)
			m_is_ide_stack = true;
	}
}

void MCStack::mode_getrealrect(MCRectangle& r_rect)
{
	MCscreen->getwindowgeometry(window, r_rect);
}

void MCStack::mode_takefocus(void)
{
	MCscreen->setinputfocus(window);
}

void MCStack::mode_setcursor(void)
{
	MCscreen->setcursor(window, cursor);
}

////////////////////////////////////////////////////////////////////////////////

void MCStack::GetReferringStack(MCExecContext& ctxt, MCStringRef& r_id)
{
    r_id = MCValueRetain(kMCEmptyString);
}

void MCStack::GetUnplacedGroupIds(MCExecContext& ctxt, uindex_t& r_count, uinteger_t*& r_ids)
{
    if (controls == nil)
    {
        r_count = 0;
        return;
    }

    MCControl *t_control;
    t_control = controls;
    
    MCAutoArray<uinteger_t> t_ids;
    
    do
    {
        if (t_control -> gettype() == CT_GROUP && t_control -> getparent() != curcard)
            t_ids . Push(t_control -> getid());
        
        t_control = t_control -> next();
    }
    while(t_control != controls);
    
    t_ids . Take(r_ids, r_count);
}

void MCStack::GetIdeOverride(MCExecContext& ctxt, bool& r_value)
{
    r_value = m_is_ide_stack;
}

void MCStack::SetIdeOverride(MCExecContext& ctxt, bool p_value)
{
    m_is_ide_stack = p_value;
}

////////////////////////////////////////////////////////////////////////////////
