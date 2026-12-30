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
   Seth Morrow (2026), Tom Perry (2026) and docmeth02 (2026); its Git
   history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "dispatch.h"
#include "stack.h"
#include "uidc.h"

////////////////////////////////////////////////////////////////////////////////

// The lists of stacks that the dispatcher keeps: the main stacks that are in memory, the first of
// which is the home stack, the panels, and the windows that a control opens for a while (as the
// tooltip is one).

void MCDispatch::appendstack(MCStack *sptr)
{
	sptr->appendto(stacks);
	
	// MW-2013-03-20: [[ MainStacksChanged ]]
	m_mainstacks_changed = true;
}

void MCDispatch::removestack(MCStack *sptr)
{
	sptr->remove(stacks);
	
	// MW-2013-03-20: [[ MainStacksChanged ]]
	m_mainstacks_changed = true;
}

MCStack *MCDispatch::gethome()
{
	return stacks;
}

void MCDispatch::changehome(MCStack *stack)
{
	MCStack *t_stack;
	t_stack = stacks;
	do
	{
		if (t_stack -> getparent() == stacks)
			t_stack -> setparent(stack);
		t_stack = t_stack -> next();
	}
	while(t_stack != stacks -> prev());

	stack -> setparent(this);
	stack -> totop(stacks);
}

Boolean MCDispatch::ismainstack(MCStack *sptr)
{
	if (stacks != NULL)
	{
		MCStack *tstk = stacks;
		do
		{
			if (tstk == sptr)
				return True;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}
	return False;
}

////////////////////////////////////////////////////////////////////////////////

void MCDispatch::appendpanel(MCStack *sptr)
{
	sptr->appendto(panels);
}

void MCDispatch::removepanel(MCStack *sptr)
{
	sptr->remove(panels);
}

////////////////////////////////////////////////////////////////////////////////

bool MCDispatch::is_transient_stack(MCStack *sptr)
{
	if (m_transient_stacks != NULL)
	{
		MCStack *tstk = m_transient_stacks;
		do
		{
			if (tstk == sptr)
				return true;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != m_transient_stacks);
	}
	return false;
}

void MCDispatch::add_transient_stack(MCStack *sptr)
{
	sptr->appendto(m_transient_stacks);
}

void MCDispatch::remove_transient_stack(MCStack *sptr)
{
    
	sptr->remove(m_transient_stacks);
}

////////////////////////////////////////////////////////////////////////////////

// Which of them a window belongs to

MCStack *MCStack::findstackwindowid(uintptr_t p_win_id)
{
	if (p_win_id == 0)
		return NULL;
	if (MCscreen->dtouint((Drawable)window) == p_win_id)
		return this;
	if (substacks != NULL)
	{
		MCStack *tptr = substacks;
		do
		{
			if (MCscreen->dtouint((Drawable)tptr->window) == p_win_id)
				return tptr;
			tptr = (MCStack *)tptr->next();
		}
		while (tptr != substacks);
	}
	return NULL;
}

MCStack *MCDispatch::findstackwindowid(uintptr_t p_win_id)
{
	if (p_win_id == 0)
		return NULL;
	
	if (stacks != NULL)
	{
		MCStack *tstk = stacks;
		do
		{
			MCStack *foundstk;
			if ((foundstk = tstk->findstackwindowid(p_win_id)) != NULL)
				return foundstk;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != stacks);
	}
	if (panels != NULL)
	{
		MCStack *tstk = panels;
		do
		{
			MCStack *foundstk;
			if ((foundstk = tstk->findstackwindowid(p_win_id)) != NULL)
				return foundstk;
			tstk = (MCStack *)tstk->next();
		}
		while (tstk != panels);
	}

	if (m_transient_stacks != nil)
    {
        MCStack *tstk = m_transient_stacks;
        do
        {
            MCStack *foundstk;
            if ((foundstk = tstk -> findstackwindowid(p_win_id)) != NULL)
                return foundstk;
			tstk = (MCStack *)tstk->next();
        }
        while(tstk != m_transient_stacks);
    }
    
    return NULL;
}

MCStack *MCDispatch::findstackd(Window w)
{
	// IM-2014-07-09: [[ Bug 12225 ]] Use window ID to find stack
	return findstackwindowid(MCscreen->dtouint((Drawable)w));
}

////////////////////////////////////////////////////////////////////////////////

// Each of the stacks in turn, until one says that it is enough

bool MCStack::foreachstack(MCStackForEachCallback p_callback, void *p_context)
{
    if (!p_callback(this, p_context))
        return false;
    
	bool t_continue;
	t_continue = true;
    
	if (substacks != NULL)
	{
		MCStack *t_stack = substacks;
		do
		{
            		t_continue = p_callback(t_stack, p_context);
			t_stack = (MCStack *)t_stack->next();
		}
		while (t_continue && t_stack != substacks);
	}
	
	return t_continue;
}

bool MCStack::foreachchildstack(MCStackForEachCallback p_callback, void *p_context)
{
	bool t_continue;
	t_continue = true;
	
	if (substacks != NULL)
	{
		MCStack *t_stack = substacks;
		do
		{
			if (t_stack->getparentstack() == this)
				t_continue = p_callback(t_stack, p_context);

			t_stack = (MCStack *)t_stack->next();
		}
		while (t_continue && t_stack != substacks);
	}
	
	return t_continue;
}

bool MCDispatch::foreachstack(MCStackForEachCallback p_callback, void *p_context)
{
	bool t_continue;
	t_continue = true;
	
	if (stacks)
	{
		MCStack *t_stack;
		t_stack = stacks;
		
		do
		{
			t_continue = t_stack->foreachstack(p_callback, p_context);
			
			t_stack = (MCStack*)t_stack->next();
		}
		while (t_continue && t_stack != stacks);
	}
	
	return t_continue;
}

bool MCDispatch::foreachchildstack(MCStack *p_stack, MCStackForEachCallback p_callback, void *p_context)
{
	bool t_continue;
	t_continue = true;
	
	if (stacks)
	{
		MCStack *t_stack;
		t_stack = stacks;
		
		do
		{
			t_continue = t_stack->foreachchildstack(p_callback, p_context);
			
			t_stack = (MCStack*)t_stack->next();
		}
		while (t_continue && t_stack != stacks);
	}
	
	return t_continue;
}

bool MCDispatch::getmainstacknames(MCListRef& r_list)
{
	MCAutoListRef t_list;
	if (!MCListCreateMutable('\n', &t_list))
		return false;

	MCStack *tstk = stacks;
	do
	{
		MCAutoValueRef t_string;
		if (!tstk->names(P_SHORT_NAME, &t_string))
			return false;
		if (!MCListAppend(*t_list, (MCStringRef)*t_string))
			return false;
		tstk = (MCStack *)tstk->next();
	}
	while (tstk != stacks);

	return MCListCopy(*t_list, r_list);
}
