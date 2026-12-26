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

#include "dispatch.h"
#include "exec.h"
#include "field.h"
#include "globals.h"
#include "currentstacks.h"
#include "image.h"
#include "mcerror.h"
#include "player.h"
#include "sellst.h"
#include "stack.h"
#include "stacklst.h"
#include "toolstate.h"
#include "undolst.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

struct MCToolState
{
	Tool current = T_BROWSE;
	Tool remembered = T_BROWSE;

	// The tool that gave way to the select tool, or T_UNDEFINED
	Tool before_select = T_UNDEFINED;
};

static MCToolState s_tools;

void MCToolsInitialize(void)
{
	s_tools = MCToolState();
}

////////////////////////////////////////////////////////////////////////////////

Tool MCToolsGetCurrent(void)
{
	return s_tools . current;
}

static bool notify_tool_changed(MCStack *p_stack, void *p_context)
{
    p_stack -> notifyattachments(kMCStackAttachmentEventToolChanged);
    return true;
}

void MCToolsChoose(MCExecContext& ctxt, MCStringRef p_name, Tool p_tool)
{
	Tool t_new_tool;
	MCToolsRemember();
	MCAutoStringRef t_tool_name;
	if (p_tool != T_UNDEFINED)
	{
		t_new_tool = p_tool;
		MCStringCreateWithCString(MCtoolnames[t_new_tool], &t_tool_name);
	}
	else
	{
		t_tool_name = p_name;
		if (MCStringGetLength(*t_tool_name) < 3)
		{
			ctxt . LegacyThrow(EE_CHOOSE_BADTOOL);
			return;
		}
		uint2 i;
        MCRange t_range = MCRangeMake(0, 3);
		for (i = 0 ; i <= T_TEXT ; i++)
            if (MCStringSubstringIsEqualToSubstring(*t_tool_name, t_range, MCSTR(MCtoolnames[i]), t_range, kMCCompareExact))
            {
				t_new_tool = (Tool)i;
				break;
			}
		if (i > T_TEXT)
		{
			ctxt . LegacyThrow(EE_CHOOSE_BADTOOL);
			return;
		}
	}
	if (t_new_tool == s_tools . current)
		return;

	MCImage *t_edited = MCImage::getedited();
	if (t_edited != nil)
		t_edited -> canceldraw();

	s_tools . current = t_new_tool;

	MCUndoForget();
	if (s_tools . current != T_POINTER)
		MCSelectedObjectsClear(true);
	MCImage *t_active = MCImage::getactive();
	if (t_active != nil && s_tools . current != T_SELECT)
		t_active->endsel();
	MCImage::forgetedited();
	MCField *t_field = MCField::getactive();
	if (t_field != nil
	        && t_field->getstack()->gettool(t_field) != T_BROWSE)
		t_field->getstack()->kunfocus();
	ctxt . GetObject()->getstack()->resetcursor(True);
	if (s_tools . current == T_BROWSE)
		MCstacks->restartidle();
	if (MCTopStackGet() != nil)
		MCTopStackGet()->updatemenubar();
    
    MCStacknode *t_node, *t_first_node;
    t_node = t_first_node = MCstacks->topnode();
    while (t_node)
    {
        t_node->getstack()->toolchanged(s_tools . current);
        
        if (t_node->next() == t_first_node)
            t_node = nil;
        else
            t_node = t_node->next();
    }
    
    // MW-2014-04-24: [[ Bug 12249 ]] Prod each player to make sure its buffered correctly for the new tool.
    MCPlayer::SyncPlayers(nil, nil);
    
    MCdispatcher -> foreachstack(notify_tool_changed, nil);
    
	ctxt . GetObject()->message_with_valueref_args(MCM_new_tool, *t_tool_name);
}

////////////////////////////////////////////////////////////////////////////////

void MCToolsRemember(void)
{
	s_tools . remembered = s_tools . current;
}

void MCToolsGoBack(void)
{
	s_tools . current = s_tools . remembered;
}

////////////////////////////////////////////////////////////////////////////////

void MCToolsBorrowSelect(void)
{
	if (s_tools . current == T_SELECT)
		return;

	s_tools . before_select = s_tools . current;
	s_tools . current = T_SELECT;
}

bool MCToolsReturnSelect(void)
{
	if (s_tools . before_select == T_UNDEFINED)
		return false;

	s_tools . current = s_tools . before_select;
	return true;
}

void MCToolsKeepSelect(void)
{
	s_tools . before_select = T_UNDEFINED;
}

////////////////////////////////////////////////////////////////////////////////
