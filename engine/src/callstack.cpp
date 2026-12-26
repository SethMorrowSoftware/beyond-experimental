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
#include "mcutility.h"

#include "callstack.h"

////////////////////////////////////////////////////////////////////////////////

static const uint32_t kRecursionLimit = 400000;
static const uint32_t kStackSize = 8 * 1024 * 1024;

// MW-2010-10-14: This constant is the amount of 'extra' stack space ensured to be present
//   after a recursionlimit check has failed.
static const uint32_t kLeftByLimit = 65536;

static const char *s_bottom = nil;
static uint32_t s_recursion_limit = kRecursionLimit;
static bool s_limited = true;

static uint32_t s_size = kStackSize;
static uint32_t s_next_size = kStackSize;

////////////////////////////////////////////////////////////////////////////////

void MCCallStackInitialize(void)
{
	s_recursion_limit = kRecursionLimit;
	s_limited = true;
}

void MCCallStackBegin(void *p_here)
{
	s_bottom = static_cast<const char *>(p_here);
}

uint32_t MCCallStackGetTaken(void *p_here)
{
	return MCU_abs(int4(s_bottom - static_cast<const char *>(p_here)));
}

bool MCHandlersAreTooDeep(void *p_here)
{
	if (!s_limited)
		return false;

	uint32_t t_taken = MCCallStackGetTaken(p_here);
	if (t_taken > s_recursion_limit)
		return true;
#if defined(__EMSCRIPTEN__)
	return MCEmscriptenIsCallStackFull(t_taken);
#else
	return false;
#endif
}

uint32_t MCCallStackGetRecursionLimit(void)
{
	return s_recursion_limit;
}

void MCCallStackSetRecursionLimit(uint32_t p_limit, void *p_here)
{
	// (three times what is taken where a script sets it)
	uint32_t t_least = MCCallStackGetTaken(p_here) * 3;
#ifdef _WINDOWS
	t_least = MCMax(t_least, kLeftByLimit);
	s_recursion_limit = MCMin(MCMax(p_limit, t_least), s_size - kLeftByLimit);
#else
	s_recursion_limit = MCMax(p_limit, t_least);
#endif
}

MCNoRecursionLimit::MCNoRecursionLimit(void)
	: m_was_limited(s_limited)
{
	s_limited = false;
}

MCNoRecursionLimit::~MCNoRecursionLimit(void)
{
	s_limited = m_was_limited;
}

////////////////////////////////////////////////////////////////////////////////

uint32_t MCCallStackGetSize(void)
{
	return s_size;
}

uint32_t MCCallStackGetNextSize(void)
{
	return s_next_size;
}

void MCCallStackSetNextSize(uint32_t p_size)
{
	s_next_size = p_size;
}

void MCCallStackSetSize(uint32_t p_size)
{
	s_size = s_next_size = p_size;
	s_recursion_limit = MCMin(s_recursion_limit, s_size - kLeftByLimit);
}

////////////////////////////////////////////////////////////////////////////////
