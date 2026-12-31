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

#ifndef __OXT_CONTROL_HOST__
#define __OXT_CONTROL_HOST__

// What all controls ask of the card and the stack that they are on, and of what the engine shows
// for them. (What an object of any kind asks is in object-host.h.) The engine's own is in
// control-host.cpp, and a test can have another.
class OXTControlHost
{
public:
	// A control that was deleted comes back to the card, at the layer that it had there, and into
	// the group with that id if that is still on the card (0 is for one that was in none)
	virtual void PutBack(OXTCard *p_card, OXTControl *p_control, uint2 p_layer, uint4 p_group) = 0;

	// The control goes to another layer of the card. False if it can't
	virtual bool Relayer(OXTCard *p_card, OXTControl *p_control, uint2 p_layer) = 0;

	// The pointer has hold of the control from here on, wherever it is on the card
	virtual void HoldPointer(OXTCard *p_card, OXTControl *p_control) = 0;

	// The control that gets the keys, in a stack that gets them now too. With nil it is only
	// the stack
	virtual void SetKeyFocus(OXTStack *p_stack, OXTControl *p_control) = 0;

	// A scrollbar like the templateScrollbar, for a field or a group to have
	virtual OXTScrollbar *CreateScrollbar(void) = 0;

	// What the control that the pointer is over has to say
	virtual void SetToolTip(OXTStringRef p_text) = 0;

protected:
	// (nobody deletes one)
	~OXTControlHost(void) = default;
};

void OXTControlSetHost(OXTControlHost *p_host);
OXTControlHost *OXTControlGetHost(void);

// The engine puts its own there. X_clear_globals calls this
void OXTEngineConnectControls(void);

#endif
