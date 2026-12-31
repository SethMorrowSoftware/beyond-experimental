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

struct OXTMenuState
{
	OXTGroupHandle menubar;
	OXTGroupHandle default_menubar;
	bool locked = false;

	OXTObjectHandle menu_object;
	bool in_mouse_up = false;
};

static OXTMenuState s_menus;

void OXTMenusInitialize(void)
{
	s_menus = OXTMenuState();
}

////////////////////////////////////////////////////////////////////////////////

OXTGroup *OXTMenusGetMenubar(void)
{
	return s_menus . menubar . IsValid() ? s_menus . menubar . Get() : nil;
}

void OXTMenusSetMenubar(OXTGroup *p_group)
{
	s_menus . menubar = p_group;
}

OXTGroup *OXTMenusGetDefaultMenubar(void)
{
	return s_menus . default_menubar . IsValid() ? s_menus . default_menubar . Get() : nil;
}

void OXTMenusSetDefaultMenubar(OXTGroup *p_group)
{
	s_menus . default_menubar = p_group;
}

OXTGroup *OXTMenusGetMenubarInUse(void)
{
	OXTGroup *t_menubar;
	t_menubar = OXTMenusGetMenubar();
	return t_menubar != nil ? t_menubar : OXTMenusGetDefaultMenubar();
}

OXTGroup *OXTMenusTakeMenubarToShow(void)
{
	if (OXTMenusGetDefaultMenubar() == nil)
		OXTMenusSetDefaultMenubar(OXTMenusGetMenubar());
	return OXTMenusGetMenubarInUse();
}

bool OXTMenusIsMenubar(OXTGroup *p_group)
{
	return p_group != nil &&
	       (p_group == OXTMenusGetMenubar() || p_group == OXTMenusGetDefaultMenubar());
}

bool OXTMenusAreLocked(void)
{
	return s_menus . locked;
}

void OXTMenusSetLocked(bool p_locked)
{
	s_menus . locked = p_locked;
}

////////////////////////////////////////////////////////////////////////////////

OXTObject *OXTMenusGetMenuObject(void)
{
	return s_menus . menu_object . IsValid() ? s_menus . menu_object . Get() : nil;
}

void OXTMenusSetMenuObject(OXTObject *p_object)
{
	s_menus . menu_object = p_object;
}

void OXTMenusForgetMenuObject(OXTObject *p_object)
{
	if (OXTMenusGetMenuObject() == p_object)
		s_menus . menu_object = nil;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTMenusAreInMouseUp(void)
{
	return s_menus . in_mouse_up;
}

void OXTMenusSetInMouseUp(bool p_in_mouse_up)
{
	s_menus . in_mouse_up = p_in_mouse_up;
}
