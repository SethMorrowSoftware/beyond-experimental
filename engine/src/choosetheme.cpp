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

#include "oxttheme.h"

////////////////////////////////////////////////////////////////////////////////

// Choosing the look of the controls, for which the theme of the system is made. oxttheme.cpp keeps
// what has been chosen.

static OXTThemeCreateCallback s_create = nil;

void OXTThemeOpen(OXTThemeCreateCallback p_create)
{
	s_create = p_create;

	OXTTheme *t_theme;
	t_theme = s_create();
	if (t_theme == nil)
		return;

	if (t_theme -> load())
		OXTThemeSetCurrent(t_theme, t_theme -> getthemefamilyid());
	else
	{
		// Fall back to the Win95 theme if the Windows theme failed to load
		if (t_theme -> getthemefamilyid() == LF_WIN95)
			OXTThemeSetCurrent(OXTThemeGetCurrent(), LF_WIN95);
		delete t_theme;
	}
}

static void OXTThemeDelete(OXTTheme *p_theme)
{
	if (p_theme != nil)
		p_theme -> unload();
	delete p_theme;
}

void OXTThemeClose(void)
{
	OXTThemeDelete(OXTThemeGetCurrent());
	OXTThemeSetCurrent(nil, OXTThemeGetLook());
}

bool OXTThemeSetLook(uint2 p_look)
{
	OXTTheme *t_theme;
	t_theme = nil;
	if (p_look == LF_AM)
	{
		if (OXTThemeGetCurrent() != nil)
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
	else if (OXTThemeGetCurrent() == nil && OXTThemeGetLook() == p_look)
		return false;

	OXTTheme *t_old_theme;
	t_old_theme = OXTThemeGetCurrent();
	OXTThemeSetCurrent(t_theme, p_look);
	OXTThemeDelete(t_old_theme);
	return true;
}

////////////////////////////////////////////////////////////////////////////////
