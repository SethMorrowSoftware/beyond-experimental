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

class EngineCardHost : public MCCardHost
{
public:
	void GoTo(MCStack *p_stack, MCCard *p_card) override
	{
		p_stack -> setcard(p_card, True, False);
	}

	void StopEditing(MCStack *p_stack) override
	{
		p_stack -> stopedit();
	}

	void OpenMenu(MCStack *p_menu, const MCRectangle& p_button, Window_mode p_mode) override
	{
		p_menu -> openrect(p_button, p_mode, NULL, WP_DEFAULT, OP_NONE);
	}

	bool CreateNativeContainer(MCGroup *p_group) override
	{
		void *t_view;
		if (!MCNativeLayer::CreateNativeContainer(p_group, t_view))
			return false;
		if (!p_group -> SetNativeView(t_view))
		{
			MCNativeLayer::ReleaseNativeView(t_view);
			return false;
		}
		return true;
	}

#ifdef _MAC_DESKTOP
	// (desktop-menu.cpp)
	bool FindSystemMenu(MCButton *p_button, bool p_just_for_accel) override
	{
		return p_button -> macfindmenu(p_just_for_accel);
	}

	void OpenSystemMenu(MCButton *p_button) override
	{
		p_button -> macopenmenu();
	}

	void FreeSystemMenu(MCButton *p_button) override
	{
		p_button -> macfreemenu();
	}
#endif

	void PointerMoved(MCCard *p_card, int2 p_x, int2 p_y) override
	{
		MCTooltipPointerMoved(p_x, p_y, p_card);
	}

	void ClearToolTip(void) override
	{
		MCTooltipClear();
	}

	void CloseToolTip(void) override
	{
		MCTooltipClose();
	}

	void ForgetCard(MCCard *p_card) override
	{
		MCTooltipForgetCard(p_card);
	}
};

} // namespace

void MCEngineConnectCards(void)
{
	static EngineCardHost s_cards;
	MCCardSetHost(&s_cards);
}

////////////////////////////////////////////////////////////////////////////////
