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

#ifndef __MC_ATTACHED_MENU__
#define __MC_ATTACHED_MENU__

// A stack that is open as the menu of an object that is no menu button ("popup stack", "pulldown
// stack", "go to card 1 of stack ... as popup"). While it is, CS_MENU_ATTACHED is set in the state
// of the object, which gets the events of the mouse and the keys and hands them to the menu.
//
// This is what an object asks its menu, so that object.cpp need not know the stacks and buttons
// that a menu is made of.
class MCAttachedMenu
{
public:
	virtual Boolean KeyDown(MCObject *p_object, MCStringRef p_string, KeySym p_key) = 0;
	virtual Boolean MouseMove(MCObject *p_object, int2 p_x, int2 p_y) = 0;
	virtual Boolean MouseDown(MCObject *p_object, uint2 p_which) = 0;
	virtual Boolean MouseUp(MCObject *p_object, uint2 p_which, bool p_release) = 0;
	virtual void Close(MCObject *p_object, Boolean p_kfocus, Boolean p_disarm) = 0;
	virtual bool IsStack(MCStack *p_stack) = 0;

protected:
	// (nobody deletes one)
	~MCAttachedMenu(void) = default;
};

// The stack is the menu of the object from here on. The caller opens it. False if another is one
Boolean MCAttachedMenuOpen(MCObject *p_object, MCStack *p_stack);

// When a stack that is open as the menu of an object is deleted: the object has no menu then.
// (nil is for one that has gone already)
void MCAttachedMenuIsDeleted(MCStack *p_stack);

#endif
