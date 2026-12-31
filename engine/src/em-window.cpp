/*                                                                     -*-c++-*-

Copyright (C) 2003-2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "em-dc.h"

#include "graphics_util.h"

/* ================================================================
 * Where the windows are
 * ================================================================ */

/* The window of a stack is an element of the page (em-dc.js) */

OXTRectangle OXTEmscriptenGetWindowRect(uint32_t p_window_id)
{
	uint32_t t_left, t_top, t_right, t_bottom;
	OXTEmscriptenGetWindowRect(p_window_id, &t_left, &t_top, &t_right, &t_bottom);
	
	return OXTRectangleMake(t_left, t_top, t_right - t_left, t_bottom - t_top);
}

void OXTEmscriptenSetWindowRect(uint32_t p_window_id, const OXTRectangle &p_rect)
{
	OXTEmscriptenSetWindowRect(p_window_id, p_rect.x, p_rect.y, p_rect.x + p_rect.width, p_rect.y + p_rect.height);
}

OXTRectangle OXTEmscriptenGetWindowFrameRect(uint32_t p_window_id)
{
	int32_t t_left, t_top, t_right, t_bottom;
	OXTEmscriptenGetWindowFrameRect(p_window_id, &t_left, &t_top, &t_right, &t_bottom);

	return OXTRectangleMake(t_left, t_top, t_right - t_left, t_bottom - t_top);
}
