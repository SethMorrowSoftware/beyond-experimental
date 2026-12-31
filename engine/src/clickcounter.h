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

#ifndef __OXT_CLICK_COUNTER__
#define __OXT_CLICK_COUNTER__

#include "graphics.h"

// Which presses of a mouse button belong together: two of them in time and at one
// place are a double click, and three a triple click. It counts for Linux, macOS, the
// phones and the web; Windows says itself which press is the second one.
//
// A press belongs to the one before it if it is of the same button, less than the
// interval later and less than the distance away. What a script gets for the fourth
// and the fifth is a matter of the platform, and is not the same on all of them.
class OXTClickCounter
{
public:
	// The interval is in milliseconds, the distance in points: the doubleClickInterval
	// and the doubleClickDelta, which a script can set
	uint32_t Press(uint32_t p_button, OXTPoint p_place, uint32_t p_time, uint32_t p_interval, uint32_t p_distance);

	// The interval to the next press of this button is from now, not from its last
	// press. (For the platforms that count from when a button is let go.)
	void Release(uint32_t p_button, uint32_t p_time);

	// The next press is a first one
	void Reset(void);

	// The number of the last press: 1 for a first one. 0 when there was none
	uint32_t GetCount(void) const
	{
		return m_count;
	}

	// The number of the last press of this button: with two of them down at once, what
	// one of them did says nothing about the other when it is let go
	uint32_t GetCountOf(uint32_t p_button) const;

private:
	// (X numbers the buttons of a mouse from 1 on, macOS from 0 to 31)
	enum
	{
		kButtons = 32
	};

	uint32_t m_count = 0;
	uint32_t m_counts[kButtons] = {};
	uint32_t m_button = 0;
	uint32_t m_time = 0;
	OXTPoint m_place = {0, 0};
};

#endif
