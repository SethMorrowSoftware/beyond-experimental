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
#include "image-host.h"
#include "stack.h"

////////////////////////////////////////////////////////////////////////////////

// The rest of the engine, as images know it (image-host.h)

namespace
{

class EngineImageHost : public MCImageHost
{
public:
	void SetLargestSize(MCExecContext& ctxt, MCStack *p_stack, uinteger_t p_width, uinteger_t p_height) override
	{
		p_stack -> SetMaxWidth(ctxt, p_width);
		p_stack -> SetMaxHeight(ctxt, p_height);
	}

	void OpenPalette(MCStack *p_stack, MCStack *p_beside) override
	{
		p_stack -> openrect(p_beside -> getrect(), WM_PALETTE, NULL, WP_DEFAULT, OP_NONE);
	}

	void DrawCard(MCCard *p_card, MCContext *p_context, const MCRectangle& p_part) override
	{
		p_card -> draw(p_context, p_part, false);
	}

	void ShareCursor(MCStack *p_stack, MCStack *p_other) override
	{
		p_stack -> setcursor(p_other -> getcursor(), True);
	}
};

} // namespace

void MCEngineConnectImages(void)
{
	static EngineImageHost s_images;
	MCImageSetHost(&s_images);
}

////////////////////////////////////////////////////////////////////////////////
