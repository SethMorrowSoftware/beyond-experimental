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

#ifndef __OXT_REDRAW__
#define __OXT_REDRAW__

// Called by X_clear_globals: the screen is not locked
void OXTRedrawInitialize(void);

bool OXTRedrawIsScreenLocked(void);
void OXTRedrawSaveLockScreen(uint2& r_lock);
void OXTRedrawRestoreLockScreen(uint2 lock);

void OXTRedrawLockScreen(void);
void OXTRedrawUnlockScreen(void);
void OXTRedrawUnlockScreenWithEffects(void);
void OXTRedrawForceUnlockScreen(void);

bool OXTRedrawIsScreenDirty(void);
void OXTRedrawDirtyScreen(void);

void OXTRedrawScheduleUpdateForStack(OXTStack *stack);
void OXTRedrawDoUpdateScreen(void);

bool OXTRedrawIsScreenUpdateEnabled(void);
void OXTRedrawDisableScreenUpdates(void);
void OXTRedrawEnableScreenUpdates(void);

void OXTRedrawDoUpdateScreen(void);

// (What redraw.cpp, which draws, does with what screenlock.cpp keeps)
// Takes one lock away. Unlike OXTRedrawUnlockScreen, this schedules nothing
void OXTRedrawTakeLock(void);
// Has the screen drawn soon, if there is something to draw and nothing against it
void OXTRedrawScheduleUpdate(void);
// Everything has been drawn
void OXTRedrawScreenIsDrawn(void);

// OXT-Beyond: on the Mac a screen update after a statement can be left for
// later (OXTRedrawIsScreenUpdateDue, redraw.cpp). A wait's update is made at
// once, and the next few after statements are too; catching up makes an
// update that was left, as if each statement had made its own.
void OXTRedrawUpdateScreenForWait(void);
void OXTRedrawCatchUpScreen(void);
bool OXTRedrawIsScreenUpdateDue(void);

#endif
