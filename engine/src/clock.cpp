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
#include "filedefs.h"
#include "osspec.h"

#include "clock.h"

////////////////////////////////////////////////////////////////////////////////

double OXTSystemClock::Now(void)
{
	return OXTS_time();
}

bool OXTSystemClock::Wait(double p_duration, int p_descriptor)
{
	return OXTS_poll(p_duration, p_descriptor);
}

////////////////////////////////////////////////////////////////////////////////

static bool s_low_resolution_timers = false;

bool OXTClockUsesLowResolutionTimers(void)
{
	return s_low_resolution_timers;
}

void OXTClockSetUsesLowResolutionTimers(bool p_value)
{
	s_low_resolution_timers = p_value;
}

////////////////////////////////////////////////////////////////////////////////
