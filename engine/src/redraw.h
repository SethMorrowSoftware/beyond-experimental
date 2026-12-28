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

#ifndef __MC_REDRAW__
#define __MC_REDRAW__

// Called by X_clear_globals: the screen is not locked
void MCRedrawInitialize(void);

bool MCRedrawIsScreenLocked(void);
void MCRedrawSaveLockScreen(uint2& r_lock);
void MCRedrawRestoreLockScreen(uint2 lock);

void MCRedrawLockScreen(void);
void MCRedrawUnlockScreen(void);
void MCRedrawUnlockScreenWithEffects(void);
void MCRedrawForceUnlockScreen(void);

bool MCRedrawIsScreenDirty(void);
void MCRedrawDirtyScreen(void);

void MCRedrawScheduleUpdateForStack(MCStack *stack);
void MCRedrawDoUpdateScreen(void);

bool MCRedrawIsScreenUpdateEnabled(void);
void MCRedrawDisableScreenUpdates(void);
void MCRedrawEnableScreenUpdates(void);

void MCRedrawDoUpdateScreen(void);

// (What redraw.cpp, which draws, does with what screenlock.cpp keeps)
// Takes one lock away. Unlike MCRedrawUnlockScreen, this schedules nothing
void MCRedrawTakeLock(void);
// Has the screen drawn soon, if there is something to draw and nothing against it
void MCRedrawScheduleUpdate(void);
// Everything has been drawn
void MCRedrawScreenIsDrawn(void);

// OXT-Beyond: on the Mac a screen update after a statement can be left for
// later (MCRedrawIsScreenUpdateDue, redraw.cpp). A wait's update is made at
// once, and the next few after statements are too; catching up makes an
// update that was left, as if each statement had made its own.
void MCRedrawUpdateScreenForWait(void);
void MCRedrawCatchUpScreen(void);
bool MCRedrawIsScreenUpdateDue(void);

#endif
