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

#ifndef __MC_ENGINE_SETTINGS__
#define __MC_ENGINE_SETTINGS__

// What scripts set for the scripts themselves, what stops one that runs, and what ends
// the engine. exec-engine.cpp keeps it, with the functions of these global properties:
// the rest of the engine reads it, and changes it, through what is here. All of it is on
// the thread that scripts run on.
//
// It begins as it says here, and does so again when an engine starts in a process
// that had one before (MCEngineInitializeSettings).

////////////////////////////////////////////////////////////////////////////////

struct MCScriptSettings
{
	// The explicitVariables: whether every variable has to be declared, and every
	// string has to have its quotes
	bool explicit_variables = false;
	// The preserveVariables: whether an object's script locals keep their values when
	// its script is set
	bool preserve_variables = false;
	// The allowInterrupts: whether a person can stop a script (see below)
	bool allow_interrupts = true;
};

const MCScriptSettings& MCEngineScriptSettings(void);

// For "do", whose script needs to declare nothing
void MCEngineChangeExplicitVariables(bool p_value);

// An app's scripts cannot be stopped unless they say so, those of the IDE can. The
// engine decides it once its first stack is there.
void MCEngineChangeAllowInterrupts(bool p_value);

////////////////////////////////////////////////////////////////////////////////

// A person has pressed the keys that stop a script: Control-period, Control-Break or,
// on a Mac, Command-period. Says whether the script has to end. That is so when the
// allowInterrupts is true and the default stack's cantAbort is false. When it need
// not, the interrupt function is true from then on, until the next message.
bool MCEngineInterruptScript(void);

bool MCEngineIsInterrupted(void);
void MCEngineSetIsInterrupted(bool p_value);

// Whatever script runs has to end, because of a signal, or for lack of memory. What
// waits, or reads a file, for a script gives up as well. It holds until the engine
// waits for the next event again. (The handler of a signal may call this.)
void MCEngineAbortScripts(void);

bool MCEngineAreScriptsAborted(void);
void MCEngineEndAbort(void);

////////////////////////////////////////////////////////////////////////////////

// The engine ends: its main loop does not go on, nor does a wait of a script, which is
// an error to that script. What its end does then is X_close's. (The handler of a signal
// may call this.)
void MCEngineQuit(void);

// The same for "quit" in a script, and wherever else the engine is told to quit: every
// handler that runs ends where it is as well, and so does the debugger's work.
void MCEngineQuitAndExitHandlers(void);

bool MCEngineIsQuitting(void);

// The engine goes on after all, because it starts again: the IDE does so with its first
// stack, and in a respring.
void MCEngineCancelQuit(void);

// What the process gives to the one that started it: 0, or the number in "quit 1"
void MCEngineSetExitStatus(int32_t p_status);
int32_t MCEngineGetExitStatus(void);

////////////////////////////////////////////////////////////////////////////////

#endif
