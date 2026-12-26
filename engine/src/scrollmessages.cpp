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
#include "objdefs.h"
#include "parsedef.h"

#include "globals.h"
#include "lockmessages.h"
#include "mccontrol.h"

#include "scrollmessages.h"

#include <vector>

////////////////////////////////////////////////////////////////////////////////

struct MCScrolled
{
	MCControlHandle control;
	int4 where;
};

// How many are at work that the messages wait for
static uindex_t s_waits;
static std::vector<MCScrolled> s_scrolled;

////////////////////////////////////////////////////////////////////////////////

Exec_stat MCScrollMessagesScrolled(MCControl *p_control, int4 p_where)
{
	if (s_waits == 0)
		return p_control -> message_with_args(MCM_scrollbar_drag, p_where);

	// (One that would not be sent now is not sent later)
	if (!MCMessagesAreLocked() && !p_control -> getstate(CS_NO_MESSAGES))
	{
		MCScrolled t_scrolled = { p_control -> GetHandle(), p_where };
		s_scrolled . push_back(t_scrolled);
	}
	return ES_NORMAL;
}

bool MCScrollMessagesAreWaiting(void)
{
	return !s_scrolled . empty();
}

void MCScrollMessagesSend(void)
{
	// (What a handler scrolls comes before the next of these, as it always has)
	std::vector<MCScrolled> t_scrolled;
	t_scrolled . swap(s_scrolled);
	for (size_t i = 0; i < t_scrolled . size(); i++)
		if (t_scrolled[i] . control . IsValid())
			t_scrolled[i] . control -> message_with_args(MCM_scrollbar_drag, t_scrolled[i] . where);
}

////////////////////////////////////////////////////////////////////////////////

MCScrollMessagesWait::MCScrollMessagesWait(void)
{
	s_waits++;
}

MCScrollMessagesWait::~MCScrollMessagesWait(void)
{
	if (--s_waits == 0 && MCScrollMessagesAreWaiting())
		MCScrollMessagesSend();
}

MCScrollMessagesDoNotWait::MCScrollMessagesDoNotWait(void)
	: m_waits(s_waits)
{
	s_waits = 0;
}

MCScrollMessagesDoNotWait::~MCScrollMessagesDoNotWait(void)
{
	s_waits = m_waits;
}

////////////////////////////////////////////////////////////////////////////////
