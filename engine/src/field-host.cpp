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

class EngineFieldHost : public OXTFieldHost
{
public:
	void Paste(void) override
	{
		OXTObject *t_pasted;
		OXTdispatcher -> dopaste(t_pasted);
	}

	void KeepImage(OXTImage *p_image, OXTField *p_field) override
	{
		p_image -> addneed(p_field);
	}

	void DrawImage(OXTImage *p_image, OXTDC *p_dc, int2 p_x, int2 p_y) override
	{
		p_image -> drawcentered(p_dc, p_x, p_y, False);
	}

	void SetCursor(OXTStack *p_stack, OXTCursorRef p_cursor) override
	{
		p_stack -> setcursor(p_cursor, False);
	}

	void SetIBeam(OXTStack *p_stack, bool p_over_text) override
	{
		if (p_over_text)
			p_stack -> setibeam();
		else
			p_stack -> clearibeam();
	}

	void SetInputMethod(OXTStack *p_stack, bool p_active) override
	{
		OXTModeActivateIme(p_stack, p_active);
	}

	void ClearInputMethod(OXTStack *p_stack) override
	{
		OXTModeConfigureIme(p_stack, false, 0, 0);
	}

	void ClearKeyFocus(OXTCard *p_card) override
	{
		p_card -> kfocusset(NULL);
	}
};

} // namespace

void OXTEngineConnectFields(void)
{
	static EngineFieldHost s_fields;
	OXTFieldSetHost(&s_fields);
}

////////////////////////////////////////////////////////////////////////////////
