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

#include "attachedmenu.h"
#include "button.h"
#include "card.h"
#include "controldrag.h"
#include "dispatch.h"
#include "globals.h"
#include "inputstate.h"
#include "interface-settings.h"
#include "menustate.h"
#include "stack.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

// (It works on the state of the object that has it, as a friend of MCObject)
class MCAttachedMenuStack: public MCAttachedMenu
{
public:
	Boolean Open(MCObject *p_object, MCStack *p_stack);
	void IsDeleted(MCStack *p_stack);

	Boolean KeyDown(MCObject *p_object, MCStringRef p_string, KeySym p_key) override;
	Boolean MouseMove(MCObject *p_object, int2 p_x, int2 p_y) override;
	Boolean MouseDown(MCObject *p_object, uint2 p_which) override;
	Boolean MouseUp(MCObject *p_object, uint2 p_which, bool p_release) override;
	void Close(MCObject *p_object, Boolean p_kfocus, Boolean p_disarm) override;
	bool IsStack(MCStack *p_stack) override;

private:
	// The stack, and the object whose menu it is. A script may delete the stack
	MCStackHandle m_stack;
	MCObjectHandle m_object;
};

// There can be one at a time
static MCAttachedMenuStack s_menu;

////////////////////////////////////////////////////////////////////////////////

Boolean MCAttachedMenuOpen(MCObject *p_object, MCStack *p_stack)
{
	return s_menu . Open(p_object, p_stack);
}

void MCAttachedMenuIsDeleted(MCStack *p_stack)
{
	s_menu . IsDeleted(p_stack);
}

////////////////////////////////////////////////////////////////////////////////

Boolean MCAttachedMenuStack::Open(MCObject *p_object, MCStack *p_stack)
{
	if (m_stack.IsValid())
		return False;
	IsDeleted(nil);
	m_stack = p_stack->GetHandle();
	m_object = p_object->GetHandle();
	MCscreen->grabpointer(p_object->getw());
	MCdispatcher->addmenu(p_object);
	MCObject::s_attached_menu = this;
	p_object->state |= CS_MENU_ATTACHED;
	MCObject::menudepth++;
	MCMenusSetMenuObject(p_object);
	MCObject::startx = MCInputGetMouseX();
	MCObject::starty = MCInputGetMouseY();
	return True;
}

void MCAttachedMenuStack::IsDeleted(MCStack *p_stack)
{
	if (m_stack.IsValid() && m_stack.Get() != p_stack)
		return;
	if (m_object.IsValid())
		m_object->closemenu(False, True);
}

bool MCAttachedMenuStack::IsStack(MCStack *p_stack)
{
	return m_stack.IsBoundTo(p_stack);
}

////////////////////////////////////////////////////////////////////////////////

Boolean MCAttachedMenuStack::KeyDown(MCObject *p_object, MCStringRef p_string, KeySym p_key)
{
	if (!m_stack.IsValid())
		return False;

	// (It may be deleted when it closes)
	MCStackHandle oldmenu = m_stack;
	MCAutoStringRef t_pick;
	uint2 mh;
	switch (p_key)
	{
	case XK_Escape:
		p_object->closemenu(True, True);
		return True;
	case XK_space:
	case XK_Return:
	case XK_KP_Enter:
		p_object->closemenu(False, True);
		if (oldmenu.IsValid())
			oldmenu->menukdown(p_string, p_key, &t_pick, mh);
		p_object->message_with_args(MCM_mouse_up, Button1);
		return True;
	default:
		MCButton *mbptr = m_stack->findmnemonic(p_key);
		if (mbptr != NULL)
		{
			MCObjectKeeper t_item(mbptr);
			p_object->closemenu(False, True);
			if (oldmenu.IsValid())
				oldmenu->menukdown(p_string, p_key, &t_pick, mh);
			if (!mbptr->isdeleted())
				mbptr->activate(False, p_key);
			p_object->message_with_args(MCM_mouse_up, Button1);
			return True;
		}
	}
	return False;
}

Boolean MCAttachedMenuStack::MouseMove(MCObject *p_object, int2 p_x, int2 p_y)
{
	if (!m_stack.IsValid())
	{
		// (The menu was destroyed when a script closed it)
		p_object->closemenu(False, True);
		return False;
	}

	int2 tx = p_x;
	int2 ty = p_y;
	p_object->getstack()->translatecoords(m_stack, tx, ty);
	m_stack->mfocus(tx, ty);
	return True;
}

Boolean MCAttachedMenuStack::MouseDown(MCObject *p_object, uint2 p_which)
{
	// (A menu that its own script has deleted is closed by the next click)
	if (!m_stack.IsValid())
	{
		p_object->closemenu(False, True);
		p_object->state &= ~CS_MFOCUSED;
		return False;
	}

	int2 tx = MCInputGetMouseX();
	int2 ty = MCInputGetMouseY();
	p_object->getstack()->translatecoords(m_stack, tx, ty);
	if (!MCU_point_in_rect(m_stack->getcard()->getrect(),
	                       tx - 1, ty - 1))
	{
		MCButton *focused = (MCButton *)m_stack->getcurcard()->getmfocused();

		while (focused != NULL && focused->gettype() == CT_BUTTON
		        && focused->getmenumode() == WM_CASCADE && focused->getmenu() != NULL)
		{
			tx = MCInputGetMouseX();
			ty = MCInputGetMouseY();
			p_object->getstack()->translatecoords(focused->getmenu(), tx, ty);
			if (MCU_point_in_rect(focused->getmenu()->getcurcard()->getrect(),
			                      tx - 1, ty - 1))
			{
				p_object->state |= CS_MFOCUSED;
				return True;
			}
			focused = (MCButton *)focused->getmenu()->getcurcard()->getmfocused();
		}
		p_object->closemenu(False, True);
		p_object->state &= ~CS_MFOCUSED;
		return False;
	}

	p_object->state |= CS_MFOCUSED;
	m_stack->mdown(p_which);
	return True;
}

Boolean MCAttachedMenuStack::MouseUp(MCObject *p_object, uint2 p_which, bool p_release)
{
	MCControlDragLetGo(p_which, p_release);
	if (MCU_abs(MCInputGetMouseX() - MCObject::startx) < MCInterfacePointerSettings() . double_delta
	        && MCU_abs(MCInputGetMouseY() - MCObject::starty) < MCInterfacePointerSettings() . double_delta)
		return True;
	p_object->state &= ~CS_MFOCUSED;
	MCButton *focused = NULL;
	if (m_stack.IsValid())
		focused = (MCButton *)m_stack->getcurcard()->getmfocused();
	if (focused != NULL && focused->gettype() == CT_BUTTON
	        && focused->getmenumode() == WM_CASCADE)
	{
		MCKeptControl(focused)->mup(p_which, p_release); // send mup directly to cascade button
		p_object->closemenu(True, True);
	}
	else
	{
		MCAutoStringRef t_pick;
		uint2 menuhistory;
		MCMenusSetInMouseUp(true);
		if (m_stack.IsValid())
			m_stack->menumup(p_which, &t_pick, menuhistory);
		MCMenusSetInMouseUp(false);
		p_object->closemenu(True, True);
	}
	return True;
}

void MCAttachedMenuStack::Close(MCObject *p_object, Boolean p_kfocus, Boolean p_disarm)
{
	MCscreen->ungrabpointer();
	p_object->state &= ~CS_MENU_ATTACHED;
	m_object = nil;
	MCdispatcher->removemenu();
	// MW-2011-08-18: [[ Layers ]] Invalidate the whole object.
	if (p_object->gettype() >= CT_GROUP)
		static_cast<MCControl *>(p_object) -> layer_redrawall();

	// (A handler of what it is sent when it closes may delete it)
	if (p_kfocus && !(p_object->state & CS_MFOCUSED) && m_stack.IsValid())
	{
		m_stack->setstate(True, CS_KFOCUSED); // override state
		m_stack->kunfocus();
	}
	MCButton *focused = NULL;
	if (m_stack.IsValid())
		focused = (MCButton *)m_stack->getcurcard()->getmfocused();
	if (focused != NULL && focused->gettype() == CT_BUTTON
	        && focused->getmenumode() == WM_CASCADE)
		MCKeptControl(focused)->closemenu(p_kfocus, p_disarm);
	if (m_stack.IsValid())
		m_stack->close();
	m_stack = nil;
	MCObject::menudepth--;
	MCMenusForgetMenuObject(p_object);
}

////////////////////////////////////////////////////////////////////////////////
