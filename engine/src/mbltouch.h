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

#ifndef __OXT_MOBILE_TOUCH__
#define __OXT_MOBILE_TOUCH__

#include "eventqueue.h"

// The fingers that are down on a phone's screen, each with the object that it came down on,
// which gets the messages about it until it is lifted.

// What happened to one of them, at a place in the stack's window
void OXTTouchHandle(OXTStack *stack, OXTEventTouchPhase phase, uint32_t ident, uint32_t taps, int32_t x, int32_t y);

// None of them is down any more
void OXTTouchForgetAll(void);

#endif
