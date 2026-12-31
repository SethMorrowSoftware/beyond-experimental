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

#ifndef __OXT_SAVE_PROPS__
#define __OXT_SAVE_PROPS__

#include "objecthandle.h"

// What a script sets for as long as it runs: "lock screen", "lock messages", the cursor and the
// like. It is there once, for all scripts.
//
// While a script waits, others run that know nothing of its locks. Whoever lets them run saves
// all this before, has it as it is when no script runs, and puts it back.

////////////////////////////////////////////////////////////////////////////////

typedef struct
{
	uint2 lockscreen;
	int errorlock;
	bool watchcursor;
	bool lockerrors;
	bool lockmessages;
	Boolean lockmoves;
	Boolean lockrecent;
	Boolean lockmenus;
	bool interrupt;
	uint2 dragspeed;
	// (What runs in between can delete any of these)
	OXTObjectProxy<OXTCard>::Handle dynamiccard;
	OXTObjectHandle errorptr;
	OXTObjectHandle errorlockptr;
	bool exitall;
}
OXTSaveprops;

// It is as when no script runs. update: what can be seen of it is shown too
extern void OXTU_resetprops(Boolean update);

// (The cursor is that of no script then)
extern void OXTU_saveprops(OXTSaveprops &sp);
extern void OXTU_restoreprops(OXTSaveprops &sp);

////////////////////////////////////////////////////////////////////////////////

#endif
