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
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "scriptflow.h"
#include "uidc.h"

////////////////////////////////////////////////////////////////////////////////

// Which screen the engine has (uidc.h). It is here by itself, as nearly all of the engine asks for
// it, and only OXTScreenOpen has to know what a screen is made of.

static OXTUIDC *s_screen = nil;
OXTUIDC *const& OXTscreen = s_screen;

void OXTScreenInitialize(void)
{
	s_screen = nil;
}

void OXTScreenReplace(OXTUIDC *p_screen)
{
	s_screen = p_screen;
}

void OXTScreenClose(void)
{
	s_screen->close(True);
}

void OXTScreenDelete(void)
{
	delete s_screen;
}

////////////////////////////////////////////////////////////////////////////////

// (scriptflow.h)
bool OXTScriptsAreStoppedByUser(void)
{
	return OXTscreen != nil && OXTscreen->abortkey();
}

////////////////////////////////////////////////////////////////////////////////
