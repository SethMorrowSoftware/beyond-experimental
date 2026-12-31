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

#include "actions.h"
#include "redraw.h"

////////////////////////////////////////////////////////////////////////////////

// Whether there is something to draw, and whether that can be drawn now: a script can lock the
// screen. redraw.cpp draws.

static bool s_screen_is_dirty = false;
static bool s_screen_updates_disabled = false;

// OXT-Beyond: how many locks of the screen there are ("lock screen"): what has changed is
// drawn once there are none
static uint2 s_screen_locks = 0;

void OXTRedrawInitialize(void)
{
	s_screen_locks = 0;
}

bool OXTRedrawIsScreenLocked(void)
{
	return s_screen_locks != 0;
}

void OXTRedrawSaveLockScreen(uint2& r_lock)
{
	r_lock = s_screen_locks;
}

void OXTRedrawRestoreLockScreen(uint2 p_lock)
{
	s_screen_locks = p_lock;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        OXTActionsSchedule(kOXTActionsUpdateScreen);
}

void OXTRedrawLockScreen(void)
{
	s_screen_locks++;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        OXTActionsSchedule(kOXTActionsUpdateScreen);
}

void OXTRedrawUnlockScreen(void)
{
	if (s_screen_locks == 0)
		return;

	s_screen_locks--;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        OXTActionsSchedule(kOXTActionsUpdateScreen);
}

void OXTRedrawForceUnlockScreen(void)
{
	s_screen_locks = 0;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        OXTActionsSchedule(kOXTActionsUpdateScreen);
}

////////////////////////////////////////////////////////////////////////////////

bool OXTRedrawIsScreenDirty(void)
{
	return s_screen_is_dirty;
}

void OXTRedrawScheduleUpdateForStack(OXTStack *stack)
{
	s_screen_is_dirty = true;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        OXTActionsSchedule(kOXTActionsUpdateScreen);
}

bool OXTRedrawIsScreenUpdateEnabled(void)
{
	return !s_screen_updates_disabled;
}

void OXTRedrawDisableScreenUpdates(void)
{
	s_screen_updates_disabled = true;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        OXTActionsSchedule(kOXTActionsUpdateScreen);
}

void OXTRedrawEnableScreenUpdates(void)
{
	s_screen_updates_disabled = false;
	
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        OXTActionsSchedule(kOXTActionsUpdateScreen);
}

void OXTRedrawTakeLock(void)
{
	s_screen_locks--;
}

void OXTRedrawScheduleUpdate(void)
{
	if (s_screen_locks == 0 && s_screen_is_dirty && !s_screen_updates_disabled)
        OXTActionsSchedule(kOXTActionsUpdateScreen);
}

void OXTRedrawScreenIsDrawn(void)
{
	s_screen_is_dirty = false;
}

////////////////////////////////////////////////////////////////////////////////
