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

// OXT-Beyond: how far below the pointer a tooltip opens (tooltip-placement.h).
// It used to open 16 pixels below the hot spot, under today's arrow.

#include "gtest/gtest.h"

#include "tooltip-placement.h"

TEST(tooltip_placement, unknown_cursor_keeps_the_old_distance)
// A platform that cannot say how large its cursor is (the default
// OXTUIDC::getcursorextentbelowhotspot answers 0) keeps the engine's 16.
{
	EXPECT_EQ(16, kOXTTooltipLegacyCursorClearance);
	EXPECT_EQ(16, OXTTooltipCursorClearance(0, 16));
	EXPECT_EQ(16, OXTTooltipCursorClearance(-5, 16));
	EXPECT_EQ(32, OXTTooltipCursorClearance(0, 32));
}

TEST(tooltip_placement, opens_just_below_the_cursor)
// The arrow as drawn by each system at its usual size.
{
	EXPECT_EQ(21, OXTTooltipCursorClearance(19, 16)); // macOS, 19 points
	EXPECT_EQ(22, OXTTooltipCursorClearance(20, 16)); // Windows at 100%
	EXPECT_EQ(26, OXTTooltipCursorClearance(24, 16)); // a Linux desktop
	EXPECT_EQ(22, OXTTooltipCursorClearance(20, 16)); // a browser
	EXPECT_EQ(78, OXTTooltipCursorClearance(76, 16)); // macOS, pointer size 4
}

TEST(tooltip_placement, never_closer_than_before)
// A small cursor, or a scaled stack whose 16 is already further, keeps the
// distance it had: no tooltip opens nearer the pointer than it did.
{
	EXPECT_EQ(16, OXTTooltipCursorClearance(5, 16));
	EXPECT_EQ(16, OXTTooltipCursorClearance(14, 16));
	EXPECT_EQ(32, OXTTooltipCursorClearance(20, 32));
	EXPECT_EQ(17, OXTTooltipCursorClearance(15, 16));
}

TEST(tooltip_placement, a_wild_size_is_not_believed)
{
	EXPECT_EQ(kOXTTooltipMaximumCursorExtent + kOXTTooltipCursorGap, OXTTooltipCursorClearance(100000, 16));
	EXPECT_EQ(258, OXTTooltipCursorClearance(256, 16));
}

TEST(tooltip_placement, extent_from_rows)
// Windows counts the rows of the cursor's image that show anything.
{
	// A 32-row image whose arrow fills rows 0 to 19, hot spot at row 0:
	// Windows' arrow at 100%.
	bool t_arrow[32] = {};
	for (int i = 0; i < 20; i++)
		t_arrow[i] = true;
	EXPECT_EQ(20, OXTTooltipCursorExtentFromRows(t_arrow, 32, 0));
	EXPECT_EQ(17, OXTTooltipCursorExtentFromRows(t_arrow, 32, 3));

	// A gap inside the image (an I-beam's thin waist) does not end it.
	bool t_gappy[32] = {};
	t_gappy[2] = true;
	t_gappy[24] = true;
	EXPECT_EQ(17, OXTTooltipCursorExtentFromRows(t_gappy, 32, 8));

	// Nothing shows: a hidden cursor, so the old distance is kept.
	bool t_hidden[32] = {};
	EXPECT_EQ(0, OXTTooltipCursorExtentFromRows(t_hidden, 32, 0));
	EXPECT_EQ(16, OXTTooltipCursorClearance(OXTTooltipCursorExtentFromRows(t_hidden, 32, 0), 16));

	// The hot spot at or below the last row that shows.
	EXPECT_EQ(0, OXTTooltipCursorExtentFromRows(t_arrow, 32, 20));
	EXPECT_EQ(0, OXTTooltipCursorExtentFromRows(t_arrow, 32, 31));

	// No rows at all.
	EXPECT_EQ(0, OXTTooltipCursorExtentFromRows(t_arrow, 0, 0));
}
