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

#ifndef __OXT_FIBER__
#define __OXT_FIBER__

typedef struct OXTFiber *OXTFiberRef;
typedef void (*OXTFiberCallback)(void *);

// Convert the current thread to a fiber.
bool OXTFiberConvert(OXTFiberRef& r_fiber);

// Create a new fiber with the given stack size.
bool OXTFiberCreate(size_t stack_size, OXTFiberRef& r_fiber);

// Destroy the given fiber. This implicitly jumps to the fiber and
// waits for termination.
void OXTFiberDestroy(OXTFiberRef fiber);

// Get the fiber that is currently active.
OXTFiberRef OXTFiberGetCurrent(void);

// Switch to the given fiber, pausing the current one.
void OXTFiberMakeCurrent(OXTFiberRef fiber);

// Invoke the given routine on the given fiber and wait for return.
void OXTFiberCall(OXTFiberRef fiber, void (*callback)(void *), void *context);

// Returns true if the current fiber is currently running.
bool OXTFiberIsCurrentThread(OXTFiberRef fiber);

#endif
