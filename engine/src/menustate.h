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

#ifndef __MC_MENU_STATE__
#define __MC_MENU_STATE__

// Which menu bar is in use, whether a script holds the menus back, and whose menu is open
// (menustate.cpp).
//
// A menu bar is a group of menu buttons. On the Mac the system shows the one in use at the top
// of the screen; elsewhere it stays in its window. On every system it is where a menu is looked
// for: by the key of a menu item, by the word menu in a script and by "create menu".
//
// All of it is on the thread that scripts run on. A script can delete a group or a button in
// each message that it gets: each of these can be nil at any time.

////////////////////////////////////////////////////////////////////////////////

void MCMenusInitialize(void);

////////////////////////////////////////////////////////////////////////////////

// The menu bar of the stack that has the keyboard (the menubar). It is nil where that stack has
// none, and where its own is edited in the window.
MCGroup *MCMenusGetMenubar(void);
void MCMenusSetMenubar(MCGroup *p_group);

// The one for the stacks that have none (the defaultMenubar)
MCGroup *MCMenusGetDefaultMenubar(void);
void MCMenusSetDefaultMenubar(MCGroup *p_group);

// The one in use: that of the stack with the keyboard, or else the default one
MCGroup *MCMenusGetMenubarInUse(void);

// The same, for a screen that is about to show it: where there is no default one yet, the first
// that a stack brings becomes it
MCGroup *MCMenusTakeMenubarToShow(void);

// Whether the group is one of the two
bool MCMenusIsMenubar(MCGroup *p_group);

// While they are locked, no change of a menu, or of the stack that has the keyboard, changes the
// menu bar (the lockMenus). The end of all handlers unlocks them.
bool MCMenusAreLocked(void);
void MCMenusSetLocked(bool p_locked);

////////////////////////////////////////////////////////////////////////////////

// The object whose menu is open (the menuObject): the first one, where that menu opens others.
// It stays so for the message that says what was picked, which is sent once the menu has closed
// (MCButton::MenuObjectKeeper). It cannot be deleted meanwhile.
MCObject *MCMenusGetMenuObject(void);
void MCMenusSetMenuObject(MCObject *p_object);

// The menu of the object is closed: does nothing where another object is the one
void MCMenusForgetMenuObject(MCObject *p_object);

// Whether an open menu is being told that the mouse went up. A button in it hears of it then
// (its mouseUp), though the mouse was not pressed on it but on what opened the menu.
bool MCMenusAreInMouseUp(void);
void MCMenusSetInMouseUp(bool p_in_mouse_up);

////////////////////////////////////////////////////////////////////////////////

#endif
