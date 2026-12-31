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

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "screens.h"
#include "uidc.h"
#include "util.h"

////////////////////////////////////////////////////////////////////////////////

// The list of the computer's screens (screens.cpp), and when it is asked for anew
// (OXTUIDC::getdisplays)

namespace
{

OXTRectangle rect(int2 p_x, int2 p_y, uint2 p_width, uint2 p_height)
{
	return OXTU_make_rect(p_x, p_y, p_width, p_height);
}

// A screen with a bar of 40 at its bottom
void add(OXTDisplayList& x_list, const OXTRectangle& p_viewport, OXTGFloat p_scale = 1.0, bool p_is_main = false)
{
	OXTRectangle t_workarea = p_viewport;
	t_workarea . height -= 40;
	x_list . add(p_viewport, t_workarea, p_scale, p_is_main);
}

// The number of the screen that p_rect is on
int nearest(const OXTDisplayList& p_list, const OXTRectangle& p_rect)
{
	OXTDisplay t_display;
	return p_list . get_nearest(p_rect, t_display) ? int(t_display . index) : -1;
}

std::string text(const OXTRectangle& p_rect)
{
	return std::to_string(p_rect . x) + "," + std::to_string(p_rect . y) + " " + std::to_string(p_rect . width) + "x" + std::to_string(p_rect . height);
}

}

TEST(screens, main_one_comes_first)
{
	OXTDisplayList t_list;
	add(t_list, rect(-1280, 0, 1280, 1024));
	add(t_list, rect(0, 0, 1920, 1080), 2.0, true);
	add(t_list, rect(1920, 0, 800, 600));

	ASSERT_EQ(3u, t_list . get_count());
	EXPECT_EQ("0,0 1920x1080", text(t_list[0] . viewport));
	EXPECT_EQ("0,0 1920x1040", text(t_list[0] . workarea));
	EXPECT_EQ(OXTGFloat(2.0), t_list[0] . pixel_scale);
	EXPECT_EQ("-1280,0 1280x1024", text(t_list[1] . viewport));
	EXPECT_EQ("1920,0 800x600", text(t_list[2] . viewport));
	for (uindex_t i = 0; i < 3; i++)
		EXPECT_EQ(i, t_list[i] . index);
	EXPECT_EQ("0,0 1920x1080", text(t_list . get_main() . viewport));

	t_list . clear();
	EXPECT_EQ(0u, t_list . get_count());
}

TEST(screens, without_one_everything_is_empty)
// An engine without windows (-ui, the server) has no screen
{
	OXTDisplayList t_list;
	EXPECT_EQ("0,0 0x0", text(t_list . get_main() . viewport));
	EXPECT_EQ("0,0 0x0", text(t_list . get_main() . workarea));
	EXPECT_EQ(OXTGFloat(1.0), t_list . get_main() . pixel_scale);
	EXPECT_EQ(OXTGFloat(1.0), t_list . get_largest_scale());
	EXPECT_EQ("0,0 0x0", text(t_list . get_bounds()));

	OXTDisplay t_display;
	EXPECT_FALSE(t_list . get_nearest(rect(0, 0, 100, 100), t_display));
}

TEST(screens, a_rect_is_on_the_screen_that_has_the_most_of_it)
{
	OXTDisplayList t_list;
	add(t_list, rect(0, 0, 1280, 1024));
	add(t_list, rect(1280, 0, 1920, 1080));

	EXPECT_EQ(0, nearest(t_list, rect(100, 100, 200, 200)));
	EXPECT_EQ(1, nearest(t_list, rect(1400, 100, 200, 200)));
	// Across the border: the larger part counts, and the first one when both are the same
	EXPECT_EQ(0, nearest(t_list, rect(1150, 100, 200, 200)));
	EXPECT_EQ(1, nearest(t_list, rect(1230, 100, 200, 200)));
	EXPECT_EQ(0, nearest(t_list, rect(1180, 100, 200, 200)));
	// All of both
	EXPECT_EQ(1, nearest(t_list, rect(0, 0, 3200, 1080)));
	// A single place is on a screen too
	EXPECT_EQ(0, nearest(t_list, rect(1279, 0, 1, 1)));
	EXPECT_EQ(1, nearest(t_list, rect(1280, 0, 1, 1)));
}

TEST(screens, a_rect_on_no_screen_is_nearest_to_one)
// By the middles: what a minimized window on Windows has (-32000), a stack that was on a
// screen that is gone, and one under the system's own bars
{
	OXTDisplayList t_list;
	add(t_list, rect(0, 0, 1280, 1024));
	add(t_list, rect(1280, 0, 1920, 1080));

	EXPECT_EQ(0, nearest(t_list, rect(-32000, -32000, 160, 31)));
	EXPECT_EQ(1, nearest(t_list, rect(32000, 32000, 160, 31)));
	EXPECT_EQ(0, nearest(t_list, rect(-500, 300, 200, 200)));
	EXPECT_EQ(1, nearest(t_list, rect(5000, 300, 200, 200)));
	EXPECT_EQ(0, nearest(t_list, rect(100, 990, 100, 20)));
	EXPECT_EQ(1, nearest(t_list, rect(2000, 1050, 100, 20)));
	// Nothing is on a screen when it has no size
	EXPECT_EQ(1, nearest(t_list, rect(2000, 500, 0, 0)));
	EXPECT_EQ(0, nearest(t_list, rect(200, 500, 0, 0)));
	// As far as two places can be from each other
	EXPECT_EQ(0, nearest(t_list, rect(-32768, -32768, 1, 1)));
}

TEST(screens, the_largest_scale)
{
	OXTDisplayList t_list;
	add(t_list, rect(0, 0, 1280, 1024), 1.0);
	EXPECT_EQ(OXTGFloat(1.0), t_list . get_largest_scale());
	add(t_list, rect(1280, 0, 1280, 1024), 2.0);
	add(t_list, rect(2560, 0, 1280, 1024), 1.5);
	EXPECT_EQ(OXTGFloat(2.0), t_list . get_largest_scale());

	// One can be less than 1 (a web page that is zoomed out)
	OXTDisplayList t_page;
	add(t_page, rect(0, 0, 1280, 1024), 0.5);
	EXPECT_EQ(OXTGFloat(0.5), t_page . get_largest_scale());
}

TEST(screens, all_of_them_in_one_rect)
{
	OXTDisplayList t_list;
	add(t_list, rect(0, 0, 1280, 1024));
	EXPECT_EQ("0,0 1280x1024", text(t_list . get_bounds()));
	add(t_list, rect(-1920, -56, 1920, 1080));
	EXPECT_EQ("-1920,-56 3200x1080", text(t_list . get_bounds()));
}

TEST(screens, two_lists_are_the_same_when_all_screens_are)
{
	OXTDisplayList t_one, t_two;
	EXPECT_TRUE(t_one == t_two);
	add(t_one, rect(0, 0, 1280, 1024));
	EXPECT_FALSE(t_one == t_two);
	add(t_two, rect(0, 0, 1280, 1024));
	EXPECT_TRUE(t_one == t_two);

	add(t_one, rect(1280, 0, 800, 600));
	EXPECT_TRUE(t_one != t_two);
	add(t_two, rect(1280, 0, 800, 600), 2.0);
	EXPECT_TRUE(t_one != t_two);

	// The bar of the system alone went to another edge
	OXTDisplayList t_bottom, t_top;
	t_bottom . add(rect(0, 0, 1280, 1024), rect(0, 0, 1280, 984), 1.0);
	t_top . add(rect(0, 0, 1280, 1024), rect(0, 40, 1280, 984), 1.0);
	EXPECT_TRUE(t_bottom != t_top);
}

////////////////////////////////////////////////////////////////////////////////

namespace
{

// A system with screens that a test sets, and that says or doesn't say when they change
class Screens : public OXTUIDC
{
public:
	virtual bool platform_getdisplays(bool p_effective, OXTDisplayList& x_displays)
	{
		m_asked += 1;
		EXPECT_EQ(0u, x_displays . get_count());
		if (m_width == 0)
			return false;
		OXTRectangle t_viewport = rect(0, 0, m_width, 1024);
		x_displays . add(t_viewport, p_effective ? rect(0, 0, m_width, 500) : t_viewport, 1.0);
		return true;
	}
	virtual bool platform_displayinfocacheable(void) { return m_says_changes; }

	uint2 m_width = 1280;
	bool m_says_changes = true;
	int m_asked = 0;
};

}

TEST(screens, are_asked_for_once)
{
	Screens t_screens;
	EXPECT_EQ(1280, t_screens . getdisplays() . get_main() . viewport . width);
	EXPECT_EQ(1280, t_screens . getdisplays() . get_main() . viewport . width);
	EXPECT_EQ(1, t_screens . m_asked);

	// What the engine isn't told it doesn't see
	t_screens . m_width = 800;
	EXPECT_EQ(1280, t_screens . getdisplays() . get_main() . viewport . width);

	bool t_changed = false;
	t_screens . updatedisplayinfo(t_changed);
	EXPECT_TRUE(t_changed);
	EXPECT_EQ(800, t_screens . getdisplays() . get_main() . viewport . width);
	t_screens . updatedisplayinfo(t_changed);
	EXPECT_FALSE(t_changed);

	t_screens . m_width = 640;
	t_screens . cleardisplayinfocache();
	EXPECT_EQ(640, t_screens . getdisplays() . get_main() . viewport . width);
}

TEST(screens, are_asked_for_each_time_where_nothing_says_that_they_change)
{
	Screens t_screens;
	t_screens . m_says_changes = false;
	EXPECT_EQ(1280, t_screens . getdisplays() . get_main() . viewport . width);
	t_screens . m_width = 800;
	EXPECT_EQ(800, t_screens . getdisplays() . get_main() . viewport . width);

	// A screen that was asked for stays what it was: the list is another one with the next
	// question
	OXTDisplay t_display;
	ASSERT_TRUE(t_screens . getnearestdisplay(rect(0, 0, 10, 10), t_display));
	t_screens . m_width = 640;
	EXPECT_EQ(640, t_screens . getdisplays() . get_main() . viewport . width);
	EXPECT_EQ(800, t_display . viewport . width);
}

TEST(screens, effective_ones_are_others)
// (On Android: what the keyboard leaves)
{
	Screens t_screens;
	EXPECT_EQ(1024, t_screens . getdisplays() . get_main() . workarea . height);
	EXPECT_EQ(500, t_screens . getdisplays(true) . get_main() . workarea . height);
	// Whether they changed is asked of the same kind
	bool t_changed = true;
	t_screens . updatedisplayinfo(t_changed);
	EXPECT_FALSE(t_changed);
	EXPECT_EQ(1024, t_screens . getdisplays(false) . get_main() . workarea . height);
}

TEST(screens, a_system_that_had_none_is_asked_again)
{
	Screens t_screens;
	t_screens . m_width = 0;
	EXPECT_EQ(0u, t_screens . getdisplays() . get_count());
	OXTDisplay t_display;
	EXPECT_FALSE(t_screens . getnearestdisplay(rect(0, 0, 10, 10), t_display));
	t_screens . m_width = 1280;
	EXPECT_EQ(1u, t_screens . getdisplays() . get_count());
	EXPECT_TRUE(t_screens . getnearestdisplay(rect(0, 0, 10, 10), t_display));
}
