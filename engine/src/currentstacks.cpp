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
#include "currentstacks.h"
#include "dispatch.h"
#include "stacklst.h"

////////////////////////////////////////////////////////////////////////////////

static MCStackHandle s_default_stack;
static MCStackHandle s_default_stack_for_good;
static MCStackHandle s_top_stack;
static MCStackHandle s_focused_stack;

// (The handle of a stack that has been deleted has nil)
static MCStack *get(const MCStackHandle& p_stack)
{
	return static_cast<MCStack *>(static_cast<MCObject *>(p_stack . UnsafeGet()));
}

////////////////////////////////////////////////////////////////////////////////

MCStack *MCDefaultStackGet(void)
{
	return get(s_default_stack);
}

void MCDefaultStackSet(MCStack *p_stack)
{
	s_default_stack = p_stack;
}

void MCDefaultStackSetForGood(MCStack *p_stack)
{
	s_default_stack = p_stack;
	s_default_stack_for_good = p_stack;
}

void MCDefaultStackSetForLater(MCStack *p_stack)
{
	s_default_stack_for_good = p_stack;
}

void MCDefaultStackReset(void)
{
	s_default_stack = s_default_stack_for_good;
}

MCDefaultStackBefore::MCDefaultStackBefore(void)
	: m_stack(s_default_stack)
{
}

void MCDefaultStackBefore::giveback(void)
{
	if (m_stack . IsValid())
		s_default_stack = m_stack;
}

void MCDefaultStackBefore::givebackfrom(MCStack *p_stack)
{
	if (MCDefaultStackGet() == p_stack)
		giveback();
}

////////////////////////////////////////////////////////////////////////////////

MCStack *MCTopStackGet(void)
{
	return get(s_top_stack);
}

void MCTopStackSet(MCStack *p_stack)
{
	s_top_stack = p_stack;
}

MCStack *MCFocusedStackGet(void)
{
	return get(s_focused_stack);
}

void MCFocusedStackSet(MCStack *p_stack)
{
	s_focused_stack = p_stack;
}

////////////////////////////////////////////////////////////////////////////////

// When no window is open there is no top stack (an engine that runs with -ui, or a standalone
// that has closed all of its windows). There has to be a default stack all the same, as many
// statements use it without asking whether there is one
static MCStack *get_next_default_stack(MCStack *p_deleted)
{
	if (MCTopStackGet() != nil)
		return MCTopStackGet();

	MCStack *t_home;
	t_home = MCdispatcher != nil ? MCdispatcher -> gethome() : nil;
	return t_home != p_deleted ? t_home : nil;
}

void MCCurrentStacksForget(MCStack *p_stack)
{
	if (s_top_stack . IsBoundTo(p_stack))
	{
		s_top_stack = nil;
		MCOpenStacksTop(nil);
	}

	if (s_default_stack_for_good . IsBoundTo(p_stack))
		s_default_stack_for_good = get_next_default_stack(p_stack);
	if (s_default_stack . IsBoundTo(p_stack))
		s_default_stack = s_default_stack_for_good;
}

void MCCurrentStacksForgetAll(void)
{
	s_default_stack = nil;
	s_default_stack_for_good = nil;
	s_top_stack = nil;
	s_focused_stack = nil;
}
