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

#ifndef __MC_CONTROLDRAG__
#define __MC_CONTROLDRAG__

#include "mccontrol.h"

// What the pointer has hold of: the control that it moves, sizes or draws, from the press on
// it until the button comes up. There is one pointer, and so one such control. The control
// itself knows what is done to it (CS_MOVE, CS_SIZE and CS_CREATE). This is for the others,
// as a handler can come between the two at any time: it may take the pointer away from the
// control, or wait until the button is up.

// The pointer has hold of this control from here on
void MCControlDragStart(MCControl *p_control);
// Whether the button is still down since the pointer took hold of something, which may be gone
bool MCControlDragIsOn(void);

// Where the pointer is on the card of what it has hold of, or was as the button came up
void MCControlDragSetPointer(MCCard *p_card, int2 p_x, int2 p_y);
MCPoint MCControlDragGetPointer(void);

// Copies are made, which the pointer drags then. What it has hold of does not move meanwhile
void MCControlDragPause(int2 p_x, int2 p_y);
// The pointer has hold of this copy from here on, or of nothing when that is gone. If the
// button has come up meanwhile, the copy still moves until MCControlDragFinish()
void MCControlDragCopy(const MCControlHandle& p_copy);

// The button comes up. Gives what the pointer had hold of, or nil when that is gone
MCControlHandle MCControlDragEnd(void);
// Ends what the pointer did to a control if that has not been told that the button is up
void MCControlDragFinish(const MCControlHandle& p_control, bool p_send_mouse_up, bool p_release);
// The button comes up, and a menu gets that. This ends what the pointer did when the menu opened
void MCControlDragLetGo(uint2 p_which, bool p_release);

// A script presses the button and lets it go (click, drag), perhaps in the middle of a drag.
// The pointer has hold of the same as before then
class MCControlDragByScript
{
public:
	MCControlDragByScript(void);
	~MCControlDragByScript(void);

private:
	MCControlHandle m_held;
	MCPoint m_pointer;
};

#endif
