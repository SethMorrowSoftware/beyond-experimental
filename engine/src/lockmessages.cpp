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

#include "lockmessages.h"

////////////////////////////////////////////////////////////////////////////////

static bool s_locked = false;

////////////////////////////////////////////////////////////////////////////////

bool OXTMessagesAreLocked(void)
{
	return s_locked;
}

void OXTMessagesSetLocked(bool p_locked)
{
	s_locked = p_locked;
}

////////////////////////////////////////////////////////////////////////////////
