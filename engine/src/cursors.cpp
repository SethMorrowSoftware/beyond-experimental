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
#include "cursors.h"
#include "uidc.h"

////////////////////////////////////////////////////////////////////////////////

struct MCCursorsState
{
	MCCursorSupport support;
	MCCursorRef standard[PI_NCURSORS] = {};

	MCCursorRef script_cursor = nil;
	uint32_t script_id = 0;
	MCCursorRef default_cursor = nil;
	uint32_t default_id = 0;

	bool locked = false;
	bool watch = false;
};

static MCCursorsState s_cursors;

void MCCursorsInitialize(void)
{
	s_cursors = MCCursorsState();
}

void MCCursorsFinalize(void)
{
	for (uindex_t i = 0; i < PI_NCURSORS; i++)
		MCCursorsSetStandard(i, nil);
}

////////////////////////////////////////////////////////////////////////////////

const MCCursorSupport& MCCursorsGetSupport(void)
{
	return s_cursors . support;
}

void MCCursorsSetSupport(const MCCursorSupport& p_support)
{
	s_cursors . support = p_support;
}

////////////////////////////////////////////////////////////////////////////////

MCCursorRef MCCursorsGetStandard(uindex_t p_index)
{
	return s_cursors . standard[p_index];
}

void MCCursorsSetStandard(uindex_t p_index, MCCursorRef p_cursor)
{
	MCscreen -> freecursor(s_cursors . standard[p_index]);
	s_cursors . standard[p_index] = p_cursor;
}

bool MCCursorsIsStandard(MCCursorRef p_cursor)
{
	for (uindex_t i = 0; i < PI_NCURSORS; i++)
		if (s_cursors . standard[i] == p_cursor)
			return true;
	return false;
}

////////////////////////////////////////////////////////////////////////////////

MCCursorRef MCCursorsChoose(MCCursorRef p_cursor)
{
	if (s_cursors . watch)
		return s_cursors . standard[PI_WATCH];
	if (s_cursors . script_cursor != nil)
		return s_cursors . script_cursor;
	return p_cursor;
}

void MCCursorsSetForScript(MCCursorRef p_cursor, uint32_t p_id)
{
	s_cursors . script_cursor = p_cursor;
	s_cursors . script_id = p_id;
}

bool MCCursorsGetForScript(uint32_t& r_id)
{
	if (s_cursors . script_cursor == nil)
		return false;
	r_id = s_cursors . script_id;
	return true;
}

void MCCursorsSetDefault(MCCursorRef p_cursor, uint32_t p_id)
{
	s_cursors . default_cursor = p_cursor;
	s_cursors . default_id = p_id;
}

MCCursorRef MCCursorsGetDefault(void)
{
	if (s_cursors . default_id != 0)
		return s_cursors . default_cursor;
	return s_cursors . standard[PI_HAND];
}

uint32_t MCCursorsGetDefaultId(void)
{
	return s_cursors . default_id;
}

void MCCursorsSetLocked(bool p_locked)
{
	s_cursors . locked = p_locked;
}

bool MCCursorsAreLocked(void)
{
	return s_cursors . locked;
}

void MCCursorsSetWatch(bool p_watch)
{
	s_cursors . watch = p_watch;
}

bool MCCursorsIsWatch(void)
{
	return s_cursors . watch;
}

bool MCCursorsEndScript(void)
{
	if (!s_cursors . watch && s_cursors . script_cursor == nil)
		return false;

	if (!s_cursors . locked)
		s_cursors . script_cursor = nil;
	s_cursors . watch = false;
	return true;
}

////////////////////////////////////////////////////////////////////////////////

void MCCursorsForget(MCCursorRef p_cursor)
{
	if (s_cursors . script_cursor == p_cursor)
		s_cursors . script_cursor = nil;
	if (s_cursors . default_cursor == p_cursor)
		s_cursors . default_cursor = nil;
}

void MCCursorsForgetStandard(void)
{
	for (uindex_t i = 0; i < PI_NCURSORS; i++)
		MCCursorsForget(s_cursors . standard[i]);
}

////////////////////////////////////////////////////////////////////////////////
