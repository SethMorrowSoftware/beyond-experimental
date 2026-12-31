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

struct OXTCursorsState
{
	OXTCursorSupport support;
	OXTCursorRef standard[PI_NCURSORS] = {};

	OXTCursorRef script_cursor = nil;
	uint32_t script_id = 0;
	OXTCursorRef default_cursor = nil;
	uint32_t default_id = 0;

	bool locked = false;
	bool watch = false;
};

static OXTCursorsState s_cursors;

void OXTCursorsInitialize(void)
{
	s_cursors = OXTCursorsState();
}

void OXTCursorsFinalize(void)
{
	for (uindex_t i = 0; i < PI_NCURSORS; i++)
		OXTCursorsSetStandard(i, nil);
}

////////////////////////////////////////////////////////////////////////////////

const OXTCursorSupport& OXTCursorsGetSupport(void)
{
	return s_cursors . support;
}

void OXTCursorsSetSupport(const OXTCursorSupport& p_support)
{
	s_cursors . support = p_support;
}

////////////////////////////////////////////////////////////////////////////////

OXTCursorRef OXTCursorsGetStandard(uindex_t p_index)
{
	return s_cursors . standard[p_index];
}

void OXTCursorsSetStandard(uindex_t p_index, OXTCursorRef p_cursor)
{
	OXTscreen -> freecursor(s_cursors . standard[p_index]);
	s_cursors . standard[p_index] = p_cursor;
}

bool OXTCursorsIsStandard(OXTCursorRef p_cursor)
{
	for (uindex_t i = 0; i < PI_NCURSORS; i++)
		if (s_cursors . standard[i] == p_cursor)
			return true;
	return false;
}

////////////////////////////////////////////////////////////////////////////////

OXTCursorRef OXTCursorsChoose(OXTCursorRef p_cursor)
{
	if (s_cursors . watch)
		return s_cursors . standard[PI_WATCH];
	if (s_cursors . script_cursor != nil)
		return s_cursors . script_cursor;
	return p_cursor;
}

void OXTCursorsSetForScript(OXTCursorRef p_cursor, uint32_t p_id)
{
	s_cursors . script_cursor = p_cursor;
	s_cursors . script_id = p_id;
}

bool OXTCursorsGetForScript(uint32_t& r_id)
{
	if (s_cursors . script_cursor == nil)
		return false;
	r_id = s_cursors . script_id;
	return true;
}

void OXTCursorsSetDefault(OXTCursorRef p_cursor, uint32_t p_id)
{
	s_cursors . default_cursor = p_cursor;
	s_cursors . default_id = p_id;
}

OXTCursorRef OXTCursorsGetDefault(void)
{
	if (s_cursors . default_id != 0)
		return s_cursors . default_cursor;
	return s_cursors . standard[PI_HAND];
}

uint32_t OXTCursorsGetDefaultId(void)
{
	return s_cursors . default_id;
}

void OXTCursorsSetLocked(bool p_locked)
{
	s_cursors . locked = p_locked;
}

bool OXTCursorsAreLocked(void)
{
	return s_cursors . locked;
}

void OXTCursorsSetWatch(bool p_watch)
{
	s_cursors . watch = p_watch;
}

bool OXTCursorsIsWatch(void)
{
	return s_cursors . watch;
}

bool OXTCursorsEndScript(void)
{
	if (!s_cursors . watch && s_cursors . script_cursor == nil)
		return false;

	if (!s_cursors . locked)
		s_cursors . script_cursor = nil;
	s_cursors . watch = false;
	return true;
}

////////////////////////////////////////////////////////////////////////////////

void OXTCursorsForget(OXTCursorRef p_cursor)
{
	if (s_cursors . script_cursor == p_cursor)
		s_cursors . script_cursor = nil;
	if (s_cursors . default_cursor == p_cursor)
		s_cursors . default_cursor = nil;
}

void OXTCursorsForgetStandard(void)
{
	for (uindex_t i = 0; i < PI_NCURSORS; i++)
		OXTCursorsForget(s_cursors . standard[i]);
}

////////////////////////////////////////////////////////////////////////////////
