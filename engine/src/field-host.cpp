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

#include "card.h"
#include "dispatch.h"
#include "field.h"
#include "field-host.h"
#include "globals.h"
#include "image.h"
#include "mode.h"
#include "stack.h"

////////////////////////////////////////////////////////////////////////////////

// The rest of the engine, as fields know it (field-host.h)

namespace
{

class EngineFieldHost : public MCFieldHost
{
public:
	void Paste(void) override
	{
		MCObject *t_pasted;
		MCdispatcher -> dopaste(t_pasted);
	}

	void KeepImage(MCImage *p_image, MCField *p_field) override
	{
		p_image -> addneed(p_field);
	}

	void DrawImage(MCImage *p_image, MCDC *p_dc, int2 p_x, int2 p_y) override
	{
		p_image -> drawcentered(p_dc, p_x, p_y, False);
	}

	void SetCursor(MCStack *p_stack, MCCursorRef p_cursor) override
	{
		p_stack -> setcursor(p_cursor, False);
	}

	void SetIBeam(MCStack *p_stack, bool p_over_text) override
	{
		if (p_over_text)
			p_stack -> setibeam();
		else
			p_stack -> clearibeam();
	}

	void SetInputMethod(MCStack *p_stack, bool p_active) override
	{
		MCModeActivateIme(p_stack, p_active);
	}

	void ClearInputMethod(MCStack *p_stack) override
	{
		MCModeConfigureIme(p_stack, false, 0, 0);
	}

	void ClearKeyFocus(MCCard *p_card) override
	{
		p_card -> kfocusset(NULL);
	}
};

} // namespace

void MCEngineConnectFields(void)
{
	static EngineFieldHost s_fields;
	MCFieldSetHost(&s_fields);
}

////////////////////////////////////////////////////////////////////////////////
