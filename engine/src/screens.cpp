/* Copyright (C) 2003-2015 LiveCode Ltd.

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

// The computer's screens: what is the same on every platform

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "screens.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

void MCDisplayList::add(const MCRectangle& p_viewport, const MCRectangle& p_workarea, MCGFloat p_pixel_scale, bool p_is_main)
{
	MCDisplay t_display;
	t_display . viewport = p_viewport;
	t_display . workarea = p_workarea;
	t_display . pixel_scale = p_pixel_scale;
	m_displays . insert(p_is_main ? m_displays . begin() : m_displays . end(), t_display);

	for (uindex_t i = 0; i < get_count(); i++)
		m_displays[i] . index = i;
}

bool MCDisplayList::get_nearest(const MCRectangle& p_rect, MCDisplay& r_display) const
{
	const MCDisplay *t_most = nullptr, *t_closest = nullptr;
	uint32_t t_most_area = 0;
	int64_t t_closest_distance = 0;
	for (const MCDisplay& t_display : m_displays)
	{
		const MCRectangle& t_workarea = t_display . workarea;

		MCRectangle t_intersection;
		t_intersection = MCU_intersect_rect(p_rect, t_workarea);
		uint32_t t_area;
		t_area = uint32_t(t_intersection . width) * t_intersection . height;
		if (t_area > t_most_area)
		{
			t_most_area = t_area;
			t_most = &t_display;
		}

		// (Whole units, as in all versions before)
		int64_t t_dx, t_dy, t_distance;
		t_dx = (t_workarea . x + t_workarea . width / 2) - (p_rect . x + p_rect . width / 2);
		t_dy = (t_workarea . y + t_workarea . height / 2) - (p_rect . y + p_rect . height / 2);
		t_distance = t_dx * t_dx + t_dy * t_dy;
		if (t_closest == nullptr || t_distance < t_closest_distance)
		{
			t_closest_distance = t_distance;
			t_closest = &t_display;
		}
	}

	const MCDisplay *t_nearest = t_most != nullptr ? t_most : t_closest;
	if (t_nearest == nullptr)
		return false;

	r_display = *t_nearest;
	return true;
}

// IM-2014-01-24: [[ HiDPI ]] Return the maximum pixel scale of all displays in use
MCGFloat MCDisplayList::get_largest_scale() const
{
	MCGFloat t_scale;
	t_scale = get_main() . pixel_scale;
	for (const MCDisplay& t_display : m_displays)
		t_scale = MCMax(t_scale, t_display . pixel_scale);
	return t_scale;
}

MCRectangle MCDisplayList::get_bounds() const
{
	MCRectangle t_bounds = {0, 0, 0, 0};
	for (const MCDisplay& t_display : m_displays)
		t_bounds = MCU_union_rect(t_bounds, t_display . viewport);
	return t_bounds;
}

bool MCDisplayList::operator == (const MCDisplayList& p_other) const
{
	if (get_count() != p_other . get_count())
		return false;

	for (uindex_t i = 0; i < get_count(); i++)
	{
		const MCDisplay &t_one = m_displays[i], &t_two = p_other . m_displays[i];
		if (!MCU_equal_rect(t_one . viewport, t_two . viewport) ||
			!MCU_equal_rect(t_one . workarea, t_two . workarea) ||
			t_one . pixel_scale != t_two . pixel_scale)
			return false;
	}
	return true;
}
