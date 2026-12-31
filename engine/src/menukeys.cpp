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

#include "globals.h"
#include "menukeys.h"
#include "button.h"
#include "group.h"
#include "inputstate.h"
#include "menustate.h"
#include "redraw.h"
#include "stack.h"
#include "stacklst.h"
#include "util.h"

#include <vector>
#include <wctype.h>

////////////////////////////////////////////////////////////////////////////////

struct OXTMenuKey
{
	OXTButtonHandle button;
	OXTStackHandle stack;
	KeySym key;
	uint1 modifiers;
};

struct OXTMenuLetter
{
	OXTButtonHandle button;
	KeySym letter;
};

// In the order in which they were added. (The handle of a button or a stack that has been
// deleted is not valid any more)
static std::vector<OXTMenuKey> s_keys;
static std::vector<OXTMenuLetter> s_letters;

void OXTMenuKeysInitialize(void)
{
	s_keys . clear();
	s_letters . clear();
}

void OXTMenuKeysFinalize(void)
{
	s_keys . clear();
	s_letters . clear();
}

////////////////////////////////////////////////////////////////////////////////

void OXTMenuKeysAdd(OXTButton *p_button, OXTStack *p_stack, KeySym p_key, uint1 p_modifiers)
{
	// Those that are gone make room first
	for (size_t i = s_keys . size(); i > 0; i--)
		if (!s_keys[i - 1] . button . IsValid() || !s_keys[i - 1] . stack . IsValid())
			s_keys . erase(s_keys . begin() + (i - 1));

	OXTMenuKey t_key;
	t_key . button = p_button;
	t_key . stack = p_stack;
	t_key . key = p_key;
	t_key . modifiers = p_modifiers;
	s_keys . push_back(t_key);
}

void OXTMenuKeysChange(OXTButton *p_button, KeySym p_key, uint1 p_modifiers)
{
	for (OXTMenuKey& t_key : s_keys)
		if (t_key . button . IsBoundTo(p_button))
		{
			t_key . key = p_key;
			t_key . modifiers = p_modifiers;
			return;
		}

	OXTMenuKeysAdd(p_button, p_button -> getstack(), p_key, p_modifiers);
}

void OXTMenuKeysRemove(OXTButton *p_button, OXTStack *p_stack)
{
	for (size_t i = 0; i < s_keys . size(); i++)
		if (s_keys[i] . button . IsBoundTo(p_button) && s_keys[i] . stack . IsBoundTo(p_stack))
		{
			s_keys . erase(s_keys . begin() + i);
			return;
		}
}

void OXTMenuKeysRemoveAll(OXTButton *p_button)
{
	for (size_t i = s_keys . size(); i > 0; i--)
		if (s_keys[i - 1] . button . IsBoundTo(p_button))
			s_keys . erase(s_keys . begin() + (i - 1));
}

////////////////////////////////////////////////////////////////////////////////

// The number of the first shortcut that is this key with the modifier keys that are down,
// from p_from on, or how many there are
static size_t OXTMenuKeysFind(KeySym p_key, uint2 p_modifier_mask, size_t p_from)
{
	size_t i = p_from;
	while (i < s_keys . size() &&
	       !(s_keys[i] . key == p_key &&
	         (s_keys[i] . modifiers & p_modifier_mask) == (OXTInputGetModifiers() & p_modifier_mask) &&
	         s_keys[i] . button . IsValid() && s_keys[i] . stack . IsValid()))
		i++;
	return i;
}

// The same, of a menu of the menu bar that is in use
static size_t OXTMenuKeysFindInMenubar(KeySym p_key, uint2 p_modifier_mask, OXTGroup *p_menubar)
{
	size_t i = OXTMenuKeysFind(p_key, p_modifier_mask, 0);
	while (i < s_keys . size() && s_keys[i] . button -> getparent() != p_menubar)
		i = OXTMenuKeysFind(p_key, p_modifier_mask, i + 1);
	return i;
}

static void OXTMenuKeysActivate(size_t p_index, KeySym p_key, uint2 p_modifier_mask)
{
	OXTInputSetModifiers(OXTInputGetModifiers() & p_modifier_mask);
	s_keys[p_index] . button -> activate(True, p_key);
}

bool OXTMenuKeysDo(KeySym p_key)
{
	if (OXTOpenStacksGetCount() == 0)
		return false;

	// Ensure that the character is lowercase
	KeySym t_lowersym;
	t_lowersym = OXTKeySymToLower(p_key);

	// Convert from a keysym to a codepoint
	codepoint_t t_char = 0;
	if (t_lowersym < 0x7f)
		t_char = t_lowersym;
	else if ((t_lowersym & XK_Class_mask) == XK_Class_codepoint)
		t_char = t_lowersym & XK_Codepoint_mask;

	uint2 t_mod_mask = MS_CONTROL | MS_MAC_CONTROL | MS_MOD1;

	// The shift state is important for lower-case letters and special keys
	if (iswlower(t_char) || t_char == 0)
		t_mod_mask |= MS_SHIFT;

	// The menu bar that is in use comes first, and is told before one of its shortcuts is
	// used, so that a script can bring its menus up to date.
	OXTGroup *t_menubar;
	t_menubar = OXTMenusGetMenubarInUse();
	if (t_menubar != NULL)
	{
		// MW-2014-06-10: [[ Bug 12590 ]] Make sure we lock screen around the menu update message.
		OXTRedrawLockScreen();

		// OK-2008-03-20 : Bug 6153. Don't send a mouse button number if the mouseDown is due to
		// a menu accelerator.
		// MW-2008-08-27: [[ Bug 6995 ]] Slowdown caused by repeated invocation of mouseDown even if
		//   an accelerator is not present. To mitigate this we only mouseDown if we find the accelerator
		//   first.
		if (OXTMenuKeysFindInMenubar(t_lowersym, t_mod_mask, t_menubar) < s_keys . size())
		{
			// SN-2014-11-06: [[ Bug 13836 ]] mouseDown must be sent to the menubar group.
			// MW-2014-10-22: [[ Bug 13510 ]] Make sure we send the update message to the menu of menubar - not
			//   the menubar group.
			t_menubar -> message_with_valueref_args(OXTM_mouse_down, kOXTEmptyString);

			// We now need to re-search for the accelerator, since it could have gone/been deleted in the mouseDown
			size_t t_index;
			t_index = OXTMenuKeysFindInMenubar(t_lowersym, t_mod_mask, t_menubar);
			if (t_index < s_keys . size())
			{
				// TKD-2014-09-26: [[ Bug 13560 ]] Unlock the screen prior to triggering menu item. If code outside of
				//   the engine updates the window size the window isn't redrawn (e.g. [NSWindow toggleFullScreen:nil]).
				OXTRedrawUnlockScreen();
				OXTMenuKeysActivate(t_index, t_lowersym, t_mod_mask);
				return true;
			}
		}

		OXTRedrawUnlockScreen();
	}

	for (size_t i = OXTMenuKeysFind(t_lowersym, t_mod_mask, 0); i < s_keys . size();
	     i = OXTMenuKeysFind(t_lowersym, t_mod_mask, i + 1))
	{
		if (OXTOpenStacksHas(s_keys[i] . stack)
#ifdef _MACOSX
			&& s_keys[i] . stack -> getstate(CS_KFOCUSED)
#endif
			)
		{
			OXTMenuKeysActivate(i, t_lowersym, t_mod_mask);
			return true;
		}
	}

	return false;
}

////////////////////////////////////////////////////////////////////////////////

void OXTMenuLettersAdd(OXTButton *p_button, KeySym p_letter)
{
	OXTMenuLetter t_letter;
	t_letter . button = p_button;
	t_letter . letter = p_letter;
	s_letters . push_back(t_letter);
}

void OXTMenuLettersRemove(OXTButton *p_button)
{
	// (Those of buttons that are gone too)
	for (size_t i = s_letters . size(); i > 0; i--)
		if (!s_letters[i - 1] . button . IsValid() || s_letters[i - 1] . button . IsBoundTo(p_button))
			s_letters . erase(s_letters . begin() + (i - 1));
}

OXTButton *OXTMenuLettersFind(KeySym p_letter)
{
	for (uindex_t i = 0; i < OXTOpenStacksGetCount(); i++)
		for (const OXTMenuLetter& t_letter : s_letters)
			if (t_letter . letter == p_letter && t_letter . button . IsValid() &&
			    t_letter . button -> getstack() == OXTOpenStacksGet(i))
				return t_letter . button;

	return nil;
}
