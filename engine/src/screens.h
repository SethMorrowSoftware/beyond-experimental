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

#ifndef __OXT_SCREENS__
#define __OXT_SCREENS__

#include "sysdefs.h"
#include "graphics.h"

#include <vector>

////////////////////////////////////////////////////////////////////////////////

// One of the computer's screens. Its places and sizes are the ones that scripts see.
struct OXTDisplay
{
	// Its place in the list
	uint4 index = 0;

	// All of it, and what the system's own bars leave of it
	OXTRectangle viewport = {0, 0, 0, 0};
	OXTRectangle workarea = {0, 0, 0, 0};

	// How many of its pixels there are to one of the units above
	OXTGFloat pixel_scale = 1.0;
};

// The computer's screens, the main one first. An engine without windows (-ui, the server) has
// none.
class OXTDisplayList
{
public:
	uindex_t get_count() const { return uindex_t(m_displays . size()); }
	const OXTDisplay& operator [] (uindex_t p_index) const { return m_displays[p_index]; }

	void clear() { m_displays . clear(); }

	// Adds a screen: the main one before all others, any other after them
	void add(const OXTRectangle& p_viewport, const OXTRectangle& p_workarea, OXTGFloat p_pixel_scale, bool p_is_main = false);

	// The main screen. When there is none its rects are empty, and its scale is 1
	OXTDisplay get_main() const { return m_displays . empty() ? OXTDisplay() : m_displays[0]; }

	// The screen that the most of a rect is on. For one that is on none, or only under the
	// bars of the system, it is the screen whose middle is nearest to its own. False when
	// there is no screen
	bool get_nearest(const OXTRectangle& p_rect, OXTDisplay& r_display) const;

	// The largest scale of them, 1 when there is none
	OXTGFloat get_largest_scale() const;

	// All of them in one rect
	OXTRectangle get_bounds() const;

	bool operator == (const OXTDisplayList& p_other) const;
	bool operator != (const OXTDisplayList& p_other) const { return !(*this == p_other); }

private:
	std::vector<OXTDisplay> m_displays;
};

////////////////////////////////////////////////////////////////////////////////

#endif
