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

#include "currentstacks.h"
#include "globals.h"
#include "usersignals.h"

#include <atomic>

////////////////////////////////////////////////////////////////////////////////

// How many of each have come and are not answered
static std::atomic<unsigned int> s_waiting[2];

void OXTUserSignalCame(int p_number)
{
	s_waiting[p_number - 1]++;
}

bool OXTUserSignalsAnswer(void)
{
	// (none before the first stack is there: they wait for it)
	if (OXTDefaultStackGet() == nil)
		return false;

	bool t_any = false;
	for (int i = 0; i < 2; i++)
	{
		while (s_waiting[i] != 0)
		{
			s_waiting[i]--;
			t_any = true;
			OXTDefaultStackGet() -> getcurcard() -> message_with_valueref_args(OXTM_signal, i == 0 ? OXTSTR("1") : OXTSTR("2"));
		}
	}
	return t_any;
}

////////////////////////////////////////////////////////////////////////////////
