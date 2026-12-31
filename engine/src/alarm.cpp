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

#include "alarm.h"

#include <atomic>

////////////////////////////////////////////////////////////////////////////////

static std::atomic<bool> s_has_gone_off(false);

void OXTAlarmGoesOff(void)
{
	s_has_gone_off = true;
}

bool OXTAlarmHasGoneOff(void)
{
	// (it is asked before each message, and most often it has not)
	return s_has_gone_off && s_has_gone_off.exchange(false);
}

////////////////////////////////////////////////////////////////////////////////
