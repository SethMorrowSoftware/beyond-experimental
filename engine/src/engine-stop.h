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

#ifndef __OXT_ENGINE_STOP__
#define __OXT_ENGINE_STOP__

// What ends the scripts that run, and what ends the engine. Whatever takes long asks here
// whether to go on: what waits, reads a file, or runs a program. It needs nothing of the
// rest of the engine.
//
// None of it is so when an engine starts, also in a process that had one before
// (OXTEngineInitializeStop).

////////////////////////////////////////////////////////////////////////////////

// Whatever script runs has to end, because of a signal, or for lack of memory. What
// waits, or reads a file, for a script gives up as well. It holds until the engine
// waits for the next event again. (The handler of a signal may call this.)
void OXTEngineAbortScripts(void);

bool OXTEngineAreScriptsAborted(void);
void OXTEngineEndAbort(void);

////////////////////////////////////////////////////////////////////////////////

// The engine ends: its main loop does not go on, nor does a wait of a script, which is
// an error to that script. What its end does then is X_close's. (The handler of a signal
// may call this.)
void OXTEngineQuit(void);

bool OXTEngineIsQuitting(void);

// The engine goes on after all, because it starts again: the IDE does so with its first
// stack, and in a respring.
void OXTEngineCancelQuit(void);

// What the process gives to the one that started it: 0, or the number in "quit 1"
void OXTEngineSetExitStatus(int32_t p_status);
int32_t OXTEngineGetExitStatus(void);

////////////////////////////////////////////////////////////////////////////////

void OXTEngineInitializeStop(void);

////////////////////////////////////////////////////////////////////////////////

#endif
