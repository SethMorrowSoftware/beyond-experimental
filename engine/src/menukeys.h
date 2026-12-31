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

#ifndef __OXT_MENU_KEYS__
#define __OXT_MENU_KEYS__

// What the keyboard can choose in menus and press: the shortcuts (the accelKey of a button,
// and those of the items of a menu) and the letters that are underlined in the names of
// menus (the mnemonic of a button).
//
// A button brings its own as it opens and takes them out as it closes. A script can give a
// shortcut to a button that is not open too, and it works at once. Those of a button or a
// stack that is deleted go with it.
//
// All of it is on the thread that scripts run on.

////////////////////////////////////////////////////////////////////////////////

void OXTMenuKeysInitialize(void);
void OXTMenuKeysFinalize(void);

////////////////////////////////////////////////////////////////////////////////

// A shortcut, for as long as this stack is open. Each item of a menu that has one adds it
// for the button of the menu, so a button can have several. The first that was added is the
// one that counts when two are the same.
void OXTMenuKeysAdd(OXTButton *p_button, OXTStack *p_stack, KeySym p_key, uint1 p_modifiers);

// The first shortcut of the button is this one from now on. (When it has none, this is one
// for the stack that the button is in)
void OXTMenuKeysChange(OXTButton *p_button, KeySym p_key, uint1 p_modifiers);

// Takes out the first shortcut that the button has in this stack, or all that it has
void OXTMenuKeysRemove(OXTButton *p_button, OXTStack *p_stack);
void OXTMenuKeysRemoveAll(OXTButton *p_button);

// Chooses the item or presses the button whose shortcut this is, with the modifier keys that
// are down. False if there is none.
bool OXTMenuKeysDo(KeySym p_key);

////////////////////////////////////////////////////////////////////////////////

// The letter of a menu
void OXTMenuLettersAdd(OXTButton *p_button, KeySym p_letter);
void OXTMenuLettersRemove(OXTButton *p_button);

// The menu that has this letter, in the stack that is the furthest in front, or nil
OXTButton *OXTMenuLettersFind(KeySym p_letter);

////////////////////////////////////////////////////////////////////////////////

#endif
