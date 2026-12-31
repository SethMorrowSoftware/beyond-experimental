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

static OXTScriptSettings s_scripts;

// Whether a person has asked to stop a script that need not end
static bool s_interrupted = false;

void OXTEngineInitializeSettings(void)
{
	s_scripts = OXTScriptSettings();
	s_interrupted = false;
	OXTEngineInitializeStop();
}

////////////////////////////////////////////////////////////////////////////////

const OXTScriptSettings& OXTEngineScriptSettings(void)
{
	return s_scripts;
}

void OXTEngineChangeExplicitVariables(bool p_value)
{
	s_scripts . explicit_variables = p_value;
}

void OXTEngineChangePreserveVariables(bool p_value)
{
	s_scripts . preserve_variables = p_value;
}

void OXTEngineChangeAllowInterrupts(bool p_value)
{
	s_scripts . allow_interrupts = p_value;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTEngineIsInterrupted(void)
{
	return s_interrupted;
}

void OXTEngineSetIsInterrupted(bool p_value)
{
	s_interrupted = p_value;
}

////////////////////////////////////////////////////////////////////////////////
