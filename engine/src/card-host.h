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

#ifndef __MC_CARD_HOST__
#define __MC_CARD_HOST__

#include "uidc.h"

// What cards, and the groups and buttons on them, ask of the stack that they are in and of its
// window. (What every control asks is in control-host.h, and what an object of any kind asks in
// object-host.h.) The engine's own is in card-host.cpp, and a test can have another.
class MCCardHost
{
public:
	// The stack goes to one of its cards, with the messages of that, and "go back" finds the one
	// that it comes from
	virtual void GoTo(MCStack *p_stack, MCCard *p_card) = 0;

	// The group that is edited in the stack is not any more, and the stack shows its own cards.
	// A handler of what this sends may begin to edit one again
	virtual void StopEditing(MCStack *p_stack) = 0;

	// A stack opens as the menu of a button, which is at that place of the screen. The mode says
	// where the menu goes from there
	virtual void OpenMenu(MCStack *p_menu, const MCRectangle& p_button, Window_mode p_mode) = 0;

	// The group gets a view of the system's own, which holds those that the controls in it have
	// (a browser), and the layer that keeps it. False if there cannot be one
	virtual bool CreateNativeContainer(MCGroup *p_group) = 0;

#ifdef _MAC_DESKTOP
	// The menu of a button that macOS shows itself: that there is one, made from the lines of the
	// button (not if it is only asked for a key), that it opens, which lasts until something is
	// chosen from it, and that it goes
	virtual bool FindSystemMenu(MCButton *p_button, bool p_just_for_accel) = 0;
	virtual void OpenSystemMenu(MCButton *p_button) = 0;
	virtual void FreeSystemMenu(MCButton *p_button) = 0;
#endif

	// The tooltip: where the pointer is on a card, that it is over nothing that has one, that a
	// key or a button of the mouse goes down, and that the card is not open any more
	virtual void PointerMoved(MCCard *p_card, int2 p_x, int2 p_y) = 0;
	virtual void ClearToolTip(void) = 0;
	virtual void CloseToolTip(void) = 0;
	virtual void ForgetCard(MCCard *p_card) = 0;

protected:
	// (nobody deletes one)
	~MCCardHost(void) = default;
};

void MCCardSetHost(MCCardHost *p_host);
MCCardHost *MCCardGetHost(void);

// The engine puts its own there. X_clear_globals calls this
void MCEngineConnectCards(void);

#endif
