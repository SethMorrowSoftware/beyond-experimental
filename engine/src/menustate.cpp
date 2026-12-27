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

#include "group.h"
#include "menustate.h"

////////////////////////////////////////////////////////////////////////////////

struct MCMenuState
{
	MCGroupHandle menubar;
	MCGroupHandle default_menubar;
	bool locked = false;

	MCObjectHandle menu_object;
	bool in_mouse_up = false;
};

static MCMenuState s_menus;

void MCMenusInitialize(void)
{
	s_menus = MCMenuState();
}

////////////////////////////////////////////////////////////////////////////////

MCGroup *MCMenusGetMenubar(void)
{
	return s_menus . menubar . IsValid() ? s_menus . menubar . Get() : nil;
}

void MCMenusSetMenubar(MCGroup *p_group)
{
	s_menus . menubar = p_group;
}

MCGroup *MCMenusGetDefaultMenubar(void)
{
	return s_menus . default_menubar . IsValid() ? s_menus . default_menubar . Get() : nil;
}

void MCMenusSetDefaultMenubar(MCGroup *p_group)
{
	s_menus . default_menubar = p_group;
}

MCGroup *MCMenusGetMenubarInUse(void)
{
	MCGroup *t_menubar;
	t_menubar = MCMenusGetMenubar();
	return t_menubar != nil ? t_menubar : MCMenusGetDefaultMenubar();
}

MCGroup *MCMenusTakeMenubarToShow(void)
{
	if (MCMenusGetDefaultMenubar() == nil)
		MCMenusSetDefaultMenubar(MCMenusGetMenubar());
	return MCMenusGetMenubarInUse();
}

bool MCMenusIsMenubar(MCGroup *p_group)
{
	return p_group != nil &&
	       (p_group == MCMenusGetMenubar() || p_group == MCMenusGetDefaultMenubar());
}

bool MCMenusAreLocked(void)
{
	return s_menus . locked;
}

void MCMenusSetLocked(bool p_locked)
{
	s_menus . locked = p_locked;
}

////////////////////////////////////////////////////////////////////////////////

MCObject *MCMenusGetMenuObject(void)
{
	return s_menus . menu_object . IsValid() ? s_menus . menu_object . Get() : nil;
}

void MCMenusSetMenuObject(MCObject *p_object)
{
	s_menus . menu_object = p_object;
}

void MCMenusForgetMenuObject(MCObject *p_object)
{
	if (MCMenusGetMenuObject() == p_object)
		s_menus . menu_object = nil;
}

////////////////////////////////////////////////////////////////////////////////

bool MCMenusAreInMouseUp(void)
{
	return s_menus . in_mouse_up;
}

void MCMenusSetInMouseUp(bool p_in_mouse_up)
{
	s_menus . in_mouse_up = p_in_mouse_up;
}
