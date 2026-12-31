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

#include "button.h"
#include "card.h"
#include "card-host.h"
#include "group.h"
#include "native-layer.h"
#include "stack.h"
#include "tooltip.h"

////////////////////////////////////////////////////////////////////////////////

// The rest of the engine, as cards and what is on them know it (card-host.h)

namespace
{

class EngineCardHost : public OXTCardHost
{
public:
	void GoTo(OXTStack *p_stack, OXTCard *p_card) override
	{
		p_stack -> setcard(p_card, True, False);
	}

	void StopEditing(OXTStack *p_stack) override
	{
		p_stack -> stopedit();
	}

	void OpenMenu(OXTStack *p_menu, const OXTRectangle& p_button, Window_mode p_mode) override
	{
		p_menu -> openrect(p_button, p_mode, NULL, WP_DEFAULT, OP_NONE);
	}

	bool CreateNativeContainer(OXTGroup *p_group) override
	{
		void *t_view;
		if (!OXTNativeLayer::CreateNativeContainer(p_group, t_view))
			return false;
		if (!p_group -> SetNativeView(t_view))
		{
			OXTNativeLayer::ReleaseNativeView(t_view);
			return false;
		}
		return true;
	}

#ifdef _MAC_DESKTOP
	// (desktop-menu.cpp)
	bool FindSystemMenu(OXTButton *p_button, bool p_just_for_accel) override
	{
		return p_button -> macfindmenu(p_just_for_accel);
	}

	void OpenSystemMenu(OXTButton *p_button) override
	{
		p_button -> macopenmenu();
	}

	void FreeSystemMenu(OXTButton *p_button) override
	{
		p_button -> macfreemenu();
	}
#endif

	void PointerMoved(OXTCard *p_card, int2 p_x, int2 p_y) override
	{
		OXTTooltipPointerMoved(p_x, p_y, p_card);
	}

	void ClearToolTip(void) override
	{
		OXTTooltipClear();
	}

	void CloseToolTip(void) override
	{
		OXTTooltipClose();
	}

	void ForgetCard(OXTCard *p_card) override
	{
		OXTTooltipForgetCard(p_card);
	}
};

} // namespace

void OXTEngineConnectCards(void)
{
	static EngineCardHost s_cards;
	OXTCardSetHost(&s_cards);
}

////////////////////////////////////////////////////////////////////////////////
