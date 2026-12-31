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
#include "closedstacks.h"
#include "oxterror.h"
#include "stack.h"

#include <vector>

////////////////////////////////////////////////////////////////////////////////

// The one that was closed last is at the end. (The handle of a stack that has been
// deleted is not valid any more)
static std::vector<OXTStackHandle> s_stacks;

void OXTClosedStacksInitialize(void)
{
	s_stacks . clear();
}

void OXTClosedStacksFinalize(void)
{
	s_stacks . clear();
}

////////////////////////////////////////////////////////////////////////////////

// Takes out those that are gone, and this one
static void forget(OXTStack *p_stack)
{
	for (size_t i = s_stacks . size(); i > 0; i--)
		if (!s_stacks[i - 1] . IsValid() || s_stacks[i - 1] . Get() == p_stack)
			s_stacks . erase(s_stacks . begin() + (i - 1));
}

void OXTClosedStacksAdd(OXTStack *p_stack)
{
	forget(p_stack);
	s_stacks . push_back(p_stack -> GetHandle());
}

void OXTClosedStacksRemove(OXTStack *p_stack)
{
	forget(p_stack);
}

bool OXTClosedStacksIsWaiting(void)
{
	forget(nil);
	return !s_stacks . empty();
}

void OXTClosedStacksDestroy(void)
{
	if (!OXTClosedStacksIsWaiting())
		return;

	OXTMessagesLocked t_locked;
	OXTErrorsLocked t_errors_locked;

	while (!s_stacks . empty())
	{
		OXTStackHandle t_stack = s_stacks . front();
		s_stacks . erase(s_stacks . begin());

		// (One before it can have been its main stack)
		if (!t_stack . IsValid())
			continue;

		OXTStack *t_object = t_stack . Get();
		if (t_object -> del(false))
			t_object -> scheduledelete();
	}

}

////////////////////////////////////////////////////////////////////////////////
