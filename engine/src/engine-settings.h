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

#include "engine-stop.h"

// What scripts set for the scripts themselves, and what a person who wants to stop one
// gets. exec-engine.cpp keeps it, with the functions of these global properties: the rest
// of the engine reads it, and changes it, through what is here. All of it is on the
// thread that scripts run on.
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

////////////////////////////////////////////////////////////////////////////////

// "quit" in a script, and wherever else the engine is told to quit: it does what
// MCEngineQuit does (engine-stop.h), and every handler that runs ends where it is as
// well, and so does the debugger's work.
void MCEngineQuitAndExitHandlers(void);

////////////////////////////////////////////////////////////////////////////////

#endif
