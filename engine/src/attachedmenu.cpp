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

// (It works on the state of the object that has it, as a friend of OXTObject)
class OXTAttachedMenuStack: public OXTAttachedMenu
{
public:
	Boolean Open(OXTObject *p_object, OXTStack *p_stack);
	void IsDeleted(OXTStack *p_stack);

	Boolean KeyDown(OXTObject *p_object, OXTStringRef p_string, KeySym p_key) override;
	Boolean MouseMove(OXTObject *p_object, int2 p_x, int2 p_y) override;
	Boolean MouseDown(OXTObject *p_object, uint2 p_which) override;
	Boolean MouseUp(OXTObject *p_object, uint2 p_which, bool p_release) override;
	void Close(OXTObject *p_object, Boolean p_kfocus, Boolean p_disarm) override;
	bool IsStack(OXTStack *p_stack) override;

private:
	// The stack, and the object whose menu it is. A script may delete the stack
	OXTStackHandle m_stack;
	OXTObjectHandle m_object;
};

// There can be one at a time
static OXTAttachedMenuStack s_menu;

////////////////////////////////////////////////////////////////////////////////

Boolean OXTAttachedMenuOpen(OXTObject *p_object, OXTStack *p_stack)
{
	return s_menu . Open(p_object, p_stack);
}

void OXTAttachedMenuIsDeleted(OXTStack *p_stack)
{
	s_menu . IsDeleted(p_stack);
}

////////////////////////////////////////////////////////////////////////////////

Boolean OXTAttachedMenuStack::Open(OXTObject *p_object, OXTStack *p_stack)
{
	if (m_stack.IsValid())
		return False;
	IsDeleted(nil);
	m_stack = p_stack->GetHandle();
	m_object = p_object->GetHandle();
	OXTscreen->grabpointer(p_object->getw());
	OXTdispatcher->addmenu(p_object);
	OXTObject::s_attached_menu = this;
	p_object->state |= CS_MENU_ATTACHED;
	OXTObject::menudepth++;
	OXTMenusSetMenuObject(p_object);
	OXTObject::startx = OXTInputGetMouseX();
	OXTObject::starty = OXTInputGetMouseY();
	return True;
}

void OXTAttachedMenuStack::IsDeleted(OXTStack *p_stack)
{
	if (m_stack.IsValid() && m_stack.Get() != p_stack)
		return;
	if (m_object.IsValid())
		m_object->closemenu(False, True);
}

bool OXTAttachedMenuStack::IsStack(OXTStack *p_stack)
{
	return m_stack.IsBoundTo(p_stack);
}

////////////////////////////////////////////////////////////////////////////////

Boolean OXTAttachedMenuStack::KeyDown(OXTObject *p_object, OXTStringRef p_string, KeySym p_key)
{
	if (!m_stack.IsValid())
		return False;

	// (It may be deleted when it closes)
	OXTStackHandle oldmenu = m_stack;
	OXTAutoStringRef t_pick;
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
		p_object->message_with_args(OXTM_mouse_up, Button1);
		return True;
	default:
		OXTButton *mbptr = m_stack->findmnemonic(p_key);
		if (mbptr != NULL)
		{
			OXTObjectKeeper t_item(mbptr);
			p_object->closemenu(False, True);
			if (oldmenu.IsValid())
				oldmenu->menukdown(p_string, p_key, &t_pick, mh);
			if (!mbptr->isdeleted())
				mbptr->activate(False, p_key);
			p_object->message_with_args(OXTM_mouse_up, Button1);
			return True;
		}
	}
	return False;
}

Boolean OXTAttachedMenuStack::MouseMove(OXTObject *p_object, int2 p_x, int2 p_y)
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

Boolean OXTAttachedMenuStack::MouseDown(OXTObject *p_object, uint2 p_which)
{
	// (A menu that its own script has deleted is closed by the next click)
	if (!m_stack.IsValid())
	{
		p_object->closemenu(False, True);
		p_object->state &= ~CS_MFOCUSED;
		return False;
	}

	int2 tx = OXTInputGetMouseX();
	int2 ty = OXTInputGetMouseY();
	p_object->getstack()->translatecoords(m_stack, tx, ty);
	if (!OXTU_point_in_rect(m_stack->getcard()->getrect(),
	                       tx - 1, ty - 1))
	{
		OXTButton *focused = (OXTButton *)m_stack->getcurcard()->getmfocused();

		while (focused != NULL && focused->gettype() == CT_BUTTON
		        && focused->getmenumode() == WM_CASCADE && focused->getmenu() != NULL)
		{
			tx = OXTInputGetMouseX();
			ty = OXTInputGetMouseY();
			p_object->getstack()->translatecoords(focused->getmenu(), tx, ty);
			if (OXTU_point_in_rect(focused->getmenu()->getcurcard()->getrect(),
			                      tx - 1, ty - 1))
			{
				p_object->state |= CS_MFOCUSED;
				return True;
			}
			focused = (OXTButton *)focused->getmenu()->getcurcard()->getmfocused();
		}
		p_object->closemenu(False, True);
		p_object->state &= ~CS_MFOCUSED;
		return False;
	}

	p_object->state |= CS_MFOCUSED;
	m_stack->mdown(p_which);
	return True;
}

Boolean OXTAttachedMenuStack::MouseUp(OXTObject *p_object, uint2 p_which, bool p_release)
{
	OXTControlDragLetGo(p_which, p_release);
	if (OXTU_abs(OXTInputGetMouseX() - OXTObject::startx) < OXTInterfacePointerSettings() . double_delta
	        && OXTU_abs(OXTInputGetMouseY() - OXTObject::starty) < OXTInterfacePointerSettings() . double_delta)
		return True;
	p_object->state &= ~CS_MFOCUSED;
	OXTButton *focused = NULL;
	if (m_stack.IsValid())
		focused = (OXTButton *)m_stack->getcurcard()->getmfocused();
	if (focused != NULL && focused->gettype() == CT_BUTTON
	        && focused->getmenumode() == WM_CASCADE)
	{
		OXTKeptControl(focused)->mup(p_which, p_release); // send mup directly to cascade button
		p_object->closemenu(True, True);
	}
	else
	{
		OXTAutoStringRef t_pick;
		uint2 menuhistory;
		OXTMenusSetInMouseUp(true);
		if (m_stack.IsValid())
			m_stack->menumup(p_which, &t_pick, menuhistory);
		OXTMenusSetInMouseUp(false);
		p_object->closemenu(True, True);
	}
	return True;
}

void OXTAttachedMenuStack::Close(OXTObject *p_object, Boolean p_kfocus, Boolean p_disarm)
{
	OXTscreen->ungrabpointer();
	p_object->state &= ~CS_MENU_ATTACHED;
	m_object = nil;
	OXTdispatcher->removemenu();
	// MW-2011-08-18: [[ Layers ]] Invalidate the whole object.
	if (p_object->gettype() >= CT_GROUP)
		static_cast<OXTControl *>(p_object) -> layer_redrawall();

	// (A handler of what it is sent when it closes may delete it)
	if (p_kfocus && !(p_object->state & CS_MFOCUSED) && m_stack.IsValid())
	{
		m_stack->setstate(True, CS_KFOCUSED); // override state
		m_stack->kunfocus();
	}
	OXTButton *focused = NULL;
	if (m_stack.IsValid())
		focused = (OXTButton *)m_stack->getcurcard()->getmfocused();
	if (focused != NULL && focused->gettype() == CT_BUTTON
	        && focused->getmenumode() == WM_CASCADE)
		OXTKeptControl(focused)->closemenu(p_kfocus, p_disarm);
	if (m_stack.IsValid())
		m_stack->close();
	m_stack = nil;
	OXTObject::menudepth--;
	OXTMenusForgetMenuObject(p_object);
}

////////////////////////////////////////////////////////////////////////////////
