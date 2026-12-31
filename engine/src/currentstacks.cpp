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

////////////////////////////////////////////////////////////////////////////////

static OXTStackHandle s_default_stack;
static OXTStackHandle s_default_stack_for_good;
static OXTStackHandle s_top_stack;
static OXTStackHandle s_focused_stack;

// (The handle of a stack that has been deleted has nil)
static OXTStack *get(const OXTStackHandle& p_stack)
{
	return static_cast<OXTStack *>(static_cast<OXTObject *>(p_stack . UnsafeGet()));
}

////////////////////////////////////////////////////////////////////////////////

OXTStack *OXTDefaultStackGet(void)
{
	return get(s_default_stack);
}

void OXTDefaultStackSet(OXTStack *p_stack)
{
	s_default_stack = p_stack;
}

void OXTDefaultStackSetForGood(OXTStack *p_stack)
{
	s_default_stack = p_stack;
	s_default_stack_for_good = p_stack;
}

void OXTDefaultStackSetForLater(OXTStack *p_stack)
{
	s_default_stack_for_good = p_stack;
}

void OXTDefaultStackReset(void)
{
	s_default_stack = s_default_stack_for_good;
}

OXTDefaultStackBefore::OXTDefaultStackBefore(void)
	: m_stack(s_default_stack)
{
}

void OXTDefaultStackBefore::giveback(void)
{
	if (m_stack . IsValid())
		s_default_stack = m_stack;
}

void OXTDefaultStackBefore::givebackfrom(OXTStack *p_stack)
{
	if (OXTDefaultStackGet() == p_stack)
		giveback();
}

////////////////////////////////////////////////////////////////////////////////

OXTStack *OXTTopStackGet(void)
{
	return get(s_top_stack);
}

void OXTTopStackSet(OXTStack *p_stack)
{
	s_top_stack = p_stack;
}

OXTStack *OXTFocusedStackGet(void)
{
	return get(s_focused_stack);
}

void OXTFocusedStackSet(OXTStack *p_stack)
{
	s_focused_stack = p_stack;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTTopStackForget(OXTStack *p_stack)
{
	if (!s_top_stack . IsBoundTo(p_stack))
		return false;
	s_top_stack = nil;
	return true;
}

void OXTDefaultStackForget(OXTStack *p_stack, OXTStack *(*p_get_next)(OXTStack *p_deleted))
{
	if (s_default_stack_for_good . IsBoundTo(p_stack))
		s_default_stack_for_good = p_get_next(p_stack);
	if (s_default_stack . IsBoundTo(p_stack))
		s_default_stack = s_default_stack_for_good;
}

void OXTCurrentStacksForgetAll(void)
{
	s_default_stack = nil;
	s_default_stack_for_good = nil;
	s_top_stack = nil;
	s_focused_stack = nil;
}
