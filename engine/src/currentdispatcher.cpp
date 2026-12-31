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

#include "dispatch.h"

////////////////////////////////////////////////////////////////////////////////

// Which dispatcher the engine has (dispatch.h). It is here by itself, as most of the engine asks
// for it, and only OXTDispatcherOpen has to know what one is made of.

static OXTDispatch *s_dispatcher = nil;
OXTDispatch *const& OXTdispatcher = s_dispatcher;

void OXTDispatcherInitialize(void)
{
	s_dispatcher = nil;
}

void OXTDispatcherReplace(OXTDispatch *p_dispatcher)
{
	s_dispatcher = p_dispatcher;
}

void OXTDispatcherDelete(void)
{
	delete s_dispatcher;
}

////////////////////////////////////////////////////////////////////////////////
