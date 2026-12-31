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

#ifndef __OXT_CLOSED_STACKS__
#define __OXT_CLOSED_STACKS__

// The main stacks that are closed and whose destroyStack is true. Each of them leaves the
// memory, without a message, when no script runs any more: a handler that has closed one
// can still use it, and it stays when it is open again by then.
//
// All of it is on the thread that scripts run on. A stack that something else deletes
// before is out of this without being told.

////////////////////////////////////////////////////////////////////////////////

void OXTClosedStacksInitialize(void);
void OXTClosedStacksFinalize(void);

// It has been closed (again), and is the last one to go
void OXTClosedStacksAdd(OXTStack *p_stack);
// It is open again
void OXTClosedStacksRemove(OXTStack *p_stack);

// Whether there are any
bool OXTClosedStacksIsWaiting(void);
// They go now. (No script may run, for a stack that runs one cannot go and stays)
void OXTClosedStacksDestroy(void);

////////////////////////////////////////////////////////////////////////////////

#endif
