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

#include "prefix.h"

#include "globdefs.h"

#include "engine-settings.h"

////////////////////////////////////////////////////////////////////////////////

static MCScriptSettings s_scripts;

// Whether a person has asked to stop a script that need not end
static bool s_interrupted = false;

void MCEngineInitializeSettings(void)
{
	s_scripts = MCScriptSettings();
	s_interrupted = false;
	MCEngineInitializeStop();
}

////////////////////////////////////////////////////////////////////////////////

const MCScriptSettings& MCEngineScriptSettings(void)
{
	return s_scripts;
}

void MCEngineChangeExplicitVariables(bool p_value)
{
	s_scripts . explicit_variables = p_value;
}

void MCEngineChangePreserveVariables(bool p_value)
{
	s_scripts . preserve_variables = p_value;
}

void MCEngineChangeAllowInterrupts(bool p_value)
{
	s_scripts . allow_interrupts = p_value;
}

////////////////////////////////////////////////////////////////////////////////

bool MCEngineIsInterrupted(void)
{
	return s_interrupted;
}

void MCEngineSetIsInterrupted(bool p_value)
{
	s_interrupted = p_value;
}

////////////////////////////////////////////////////////////////////////////////
