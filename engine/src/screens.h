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

#ifndef __MC_SCREENS__
#define __MC_SCREENS__

#include "sysdefs.h"
#include "graphics.h"

#include <vector>

////////////////////////////////////////////////////////////////////////////////

// One of the computer's screens. Its places and sizes are the ones that scripts see.
struct MCDisplay
{
	// Its place in the list
	uint4 index = 0;

	// All of it, and what the system's own bars leave of it
	MCRectangle viewport = {0, 0, 0, 0};
	MCRectangle workarea = {0, 0, 0, 0};

	// How many of its pixels there are to one of the units above
	MCGFloat pixel_scale = 1.0;
};

// The computer's screens, the main one first. An engine without windows (-ui, the server) has
// none.
class MCDisplayList
{
public:
	uindex_t get_count() const { return uindex_t(m_displays . size()); }
	const MCDisplay& operator [] (uindex_t p_index) const { return m_displays[p_index]; }

	void clear() { m_displays . clear(); }

	// Adds a screen: the main one before all others, any other after them
	void add(const MCRectangle& p_viewport, const MCRectangle& p_workarea, MCGFloat p_pixel_scale, bool p_is_main = false);

	// The main screen. When there is none its rects are empty, and its scale is 1
	MCDisplay get_main() const { return m_displays . empty() ? MCDisplay() : m_displays[0]; }

	// The screen that the most of a rect is on. For one that is on none, or only under the
	// bars of the system, it is the screen whose middle is nearest to its own. False when
	// there is no screen
	bool get_nearest(const MCRectangle& p_rect, MCDisplay& r_display) const;

	// The largest scale of them, 1 when there is none
	MCGFloat get_largest_scale() const;

	// All of them in one rect
	MCRectangle get_bounds() const;

	bool operator == (const MCDisplayList& p_other) const;
	bool operator != (const MCDisplayList& p_other) const { return !(*this == p_other); }

private:
	std::vector<MCDisplay> m_displays;
};

////////////////////////////////////////////////////////////////////////////////

#endif
