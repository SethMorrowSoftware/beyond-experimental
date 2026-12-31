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

#include "engine-settings.h"
#include "scriptflow.h"
#include "mainloop.h"

////////////////////////////////////////////////////////////////////////////////

// (They are set before main begins, by an object of respring.cpp)
static Boolean (*s_respring_is_pending)(void) = nullptr;
static Boolean (*s_respring)(void) = nullptr;
static bool s_in_respring = false;

void OXTMainLoopSetRespring(Boolean (*p_is_pending)(void), Boolean (*p_respring)(void))
{
	s_respring_is_pending = p_is_pending;
	s_respring = p_respring;
}

bool OXTMainLoopRunRespring(void)
{
	if (s_respring_is_pending == nullptr || !s_respring_is_pending())
		return false;

	s_in_respring = true;
	s_respring();
	s_in_respring = false;

	OXTEngineCancelQuit();
	OXTExitToTop::SetAsked(false);
	return true;
}

bool OXTMainLoopIsInRespring(void)
{
	return s_in_respring;
}
