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


#ifndef __OXT_MAIN_LOOP__
#define __OXT_MAIN_LOOP__

// What the main loop of each desktop system (X_main_loop) does between two rounds, when no
// handler runs any more (mainloop.cpp).
//
// The IDE can start again in the engine that runs it ("respring", respring.cpp). A script asks for
// it, and it has to wait until all handlers have ended. Only the engine of the IDE has it: that
// one says here what there is to call.

void OXTMainLoopSetRespring(Boolean (*p_is_pending)(void), Boolean (*p_respring)(void));

// Runs the respring that a script has asked for. False if none did. The engine goes on after it,
// also when it was about to quit: what a respring closes makes it do that.
bool OXTMainLoopRunRespring(void);

// While one runs no stack is open for a moment, which does not end the engine
bool OXTMainLoopIsInRespring(void);

#endif
