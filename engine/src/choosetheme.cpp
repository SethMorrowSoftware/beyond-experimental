/* Copyright (C) 2003-2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026) and Emily-Elizabeth Howard (2026); its Git history and
   CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "mctheme.h"

////////////////////////////////////////////////////////////////////////////////

// Choosing the look of the controls, for which the theme of the system is made. mctheme.cpp keeps
// what has been chosen.

static MCThemeCreateCallback s_create = nil;

void MCThemeOpen(MCThemeCreateCallback p_create)
{
	s_create = p_create;

	MCTheme *t_theme;
	t_theme = s_create();
	if (t_theme == nil)
		return;

	if (t_theme -> load())
		MCThemeSetCurrent(t_theme, t_theme -> getthemefamilyid());
	else
	{
		// Fall back to the Win95 theme if the Windows theme failed to load
		if (t_theme -> getthemefamilyid() == LF_WIN95)
			MCThemeSetCurrent(MCThemeGetCurrent(), LF_WIN95);
		delete t_theme;
	}
}

static void MCThemeDelete(MCTheme *p_theme)
{
	if (p_theme != nil)
		p_theme -> unload();
	delete p_theme;
}

void MCThemeClose(void)
{
	MCThemeDelete(MCThemeGetCurrent());
	MCThemeSetCurrent(nil, MCThemeGetLook());
}

bool MCThemeSetLook(uint2 p_look)
{
	MCTheme *t_theme;
	t_theme = nil;
	if (p_look == LF_AM)
	{
		if (MCThemeGetCurrent() != nil)
			return false;

		// (The web engine has none, and one may fail to load)
		t_theme = s_create != nil ? s_create() : nil;
		if (t_theme == nil || !t_theme -> load())
		{
			delete t_theme;
			return false;
		}
		p_look = t_theme -> getthemefamilyid();
	}
	else if (MCThemeGetCurrent() == nil && MCThemeGetLook() == p_look)
		return false;

	MCTheme *t_old_theme;
	t_old_theme = MCThemeGetCurrent();
	MCThemeSetCurrent(t_theme, p_look);
	MCThemeDelete(t_old_theme);
	return true;
}

////////////////////////////////////////////////////////////////////////////////
