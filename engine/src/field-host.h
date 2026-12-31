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

#ifndef __OXT_FIELD_HOST__
#define __OXT_FIELD_HOST__

// What a field asks of the rest of the engine, besides what all controls do (control-host.h) and
// all objects (object-host.h). The engine's own is in field-host.cpp, and a test can have another.
class OXTFieldHost
{
public:
	// What is on the clipboard goes to where the keyboard is, whatever it is, as with the paste
	// command
	virtual void Paste(void) = 0;

	// An image that stands in the text of the field: it tells the field when it changes, and
	// draws itself around a point
	virtual void KeepImage(OXTImage *p_image, OXTField *p_field) = 0;
	virtual void DrawImage(OXTImage *p_image, OXTDC *p_dc, int2 p_x, int2 p_y) = 0;

	// How the pointer looks in the window of the stack: another way for now, or as a beam for as
	// long as it is over text to edit
	virtual void SetCursor(OXTStack *p_stack, OXTCursorRef p_cursor) = 0;
	virtual void SetIBeam(OXTStack *p_stack, bool p_over_text) = 0;

	// The system's way to type letters that are not on the keys (an input method): on while a
	// field that can be edited has the keyboard. What it has begun can be given up
	virtual void SetInputMethod(OXTStack *p_stack, bool p_active) = 0;
	virtual void ClearInputMethod(OXTStack *p_stack) = 0;

	// No control of the card has the keyboard from here on
	virtual void ClearKeyFocus(OXTCard *p_card) = 0;

protected:
	// (nobody deletes one)
	~OXTFieldHost(void) = default;
};

void OXTFieldSetHost(OXTFieldHost *p_host);
OXTFieldHost *OXTFieldGetHost(void);

// The engine puts its own there. X_clear_globals calls this
void OXTEngineConnectFields(void);

#endif
