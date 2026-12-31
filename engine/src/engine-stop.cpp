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

#include "engine-stop.h"

#include <signal.h>

////////////////////////////////////////////////////////////////////////////////

// (the handler of a signal sets the first two)
static volatile sig_atomic_t s_aborted = 0;
static volatile sig_atomic_t s_quitting = 0;
static int32_t s_exit_status = 0;

void OXTEngineInitializeStop(void)
{
	s_aborted = 0;
	s_quitting = 0;
	s_exit_status = 0;
}

////////////////////////////////////////////////////////////////////////////////

void OXTEngineAbortScripts(void)
{
	s_aborted = 1;
}

bool OXTEngineAreScriptsAborted(void)
{
	return s_aborted != 0;
}

void OXTEngineEndAbort(void)
{
	s_aborted = 0;
}

////////////////////////////////////////////////////////////////////////////////

void OXTEngineQuit(void)
{
	s_quitting = 1;
}

bool OXTEngineIsQuitting(void)
{
	return s_quitting != 0;
}

void OXTEngineCancelQuit(void)
{
	s_quitting = 0;
}

void OXTEngineSetExitStatus(int32_t p_status)
{
	s_exit_status = p_status;
}

int32_t OXTEngineGetExitStatus(void)
{
	return s_exit_status;
}

////////////////////////////////////////////////////////////////////////////////
