/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#include "prefix.h"

#include "clickcounter.h"

static uint32_t distance_between(int32_t p_first, int32_t p_second)
{
	return uint32_t(p_first < p_second ? p_second - p_first : p_first - p_second);
}

uint32_t OXTClickCounter::Press(uint32_t p_button, OXTPoint p_place, uint32_t p_time, uint32_t p_interval, uint32_t p_distance)
{
	// (the clock of an X server and that of Windows start again at 0 after 49 days,
	// which this difference does not notice)
	if (m_count != 0 && p_button == m_button && p_time - m_time < p_interval &&
		distance_between(p_place.x, m_place.x) < p_distance &&
		distance_between(p_place.y, m_place.y) < p_distance)
		m_count++;
	else
		m_count = 1;

	m_button = p_button;
	m_place = p_place;
	m_time = p_time;
	if (p_button < kButtons)
		m_counts[p_button] = m_count;
	return m_count;
}

void OXTClickCounter::Release(uint32_t p_button, uint32_t p_time)
{
	if (p_button == m_button)
		m_time = p_time;
}

void OXTClickCounter::Reset(void)
{
	m_count = 0;
}

uint32_t OXTClickCounter::GetCountOf(uint32_t p_button) const
{
	return p_button < kButtons ? m_counts[p_button] : 0;
}
