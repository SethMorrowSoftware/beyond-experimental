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

#include "globals.h"
#include "cursors.h"
#include "uidc.h"

#include <vector>

// Which cursor is shown over a stack (cursors.cpp). The cursors here are only addresses:
// nothing draws one, and this screen writes down which of them it is asked to free.

namespace
{

static char s_cursors_memory[8];

static MCCursorRef cursor(int p_index)
{
	return reinterpret_cast<MCCursorRef>(&s_cursors_memory[p_index]);
}

class TestScreen : public MCUIDC
{
public:
	std::vector<MCCursorRef> freed;

	void freecursor(MCCursorRef p_cursor) override
	{
		if (p_cursor != nil)
			freed . push_back(p_cursor);
	}
};

class cursors : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(MCInitialize());
		m_screen = new TestScreen;
		MCScreenReplace(m_screen);
		MCCursorsInitialize();
	}

	void TearDown() override
	{
		MCCursorsInitialize();
		delete m_screen;
		MCScreenReplace(nil);
		MCFinalize();
	}

	TestScreen *m_screen;
};

}

TEST_F(cursors, begin_with_none)
{
	for (uindex_t i = 0; i < PI_NCURSORS; i++)
		EXPECT_EQ(nullptr, MCCursorsGetStandard(i));
	EXPECT_EQ(cursor(0), MCCursorsChoose(cursor(0)));

	uint32_t t_id = 17;
	EXPECT_FALSE(MCCursorsGetForScript(t_id));
	EXPECT_EQ(17u, t_id);
	EXPECT_EQ(0u, MCCursorsGetDefaultId());
	EXPECT_FALSE(MCCursorsAreLocked());
	EXPECT_FALSE(MCCursorsIsWatch());
	EXPECT_FALSE(MCCursorsEndScript());

	// What a screen without a word about it has
	EXPECT_EQ(32, MCCursorsGetSupport() . largest);
	EXPECT_FALSE(MCCursorsGetSupport() . alpha);
	EXPECT_FALSE(MCCursorsGetSupport() . color);
	EXPECT_TRUE(MCCursorsGetSupport() . black_and_white);
}

TEST_F(cursors, the_watch_is_before_the_scripts_and_that_before_the_stacks)
{
	MCCursorsSetStandard(PI_WATCH, cursor(1));
	EXPECT_EQ(cursor(0), MCCursorsChoose(cursor(0)));
	EXPECT_EQ(nullptr, MCCursorsChoose(nil));

	MCCursorsSetForScript(cursor(2), 1234);
	EXPECT_EQ(cursor(2), MCCursorsChoose(cursor(0)));
	uint32_t t_id = 0;
	EXPECT_TRUE(MCCursorsGetForScript(t_id));
	EXPECT_EQ(1234u, t_id);

	MCCursorsSetWatch(true);
	EXPECT_EQ(cursor(1), MCCursorsChoose(cursor(0)));
	MCCursorsSetWatch(false);
	EXPECT_EQ(cursor(2), MCCursorsChoose(cursor(0)));
}

TEST_F(cursors, the_scripts_cursor_lasts_as_long_as_scripts_run)
{
	MCCursorsSetForScript(cursor(2), 1234);
	EXPECT_TRUE(MCCursorsEndScript());
	EXPECT_EQ(cursor(0), MCCursorsChoose(cursor(0)));
	EXPECT_FALSE(MCCursorsEndScript());

	// Or longer, when it is locked. The watch goes in any case
	MCCursorsSetLocked(true);
	MCCursorsSetForScript(cursor(2), 1234);
	MCCursorsSetWatch(true);
	EXPECT_TRUE(MCCursorsEndScript());
	EXPECT_FALSE(MCCursorsIsWatch());
	EXPECT_EQ(cursor(2), MCCursorsChoose(cursor(0)));
	MCCursorsSetLocked(false);
	EXPECT_EQ(cursor(2), MCCursorsChoose(cursor(0)));
	EXPECT_TRUE(MCCursorsEndScript());
	EXPECT_EQ(cursor(0), MCCursorsChoose(cursor(0)));
}

TEST_F(cursors, the_default_cursor)
{
	// The hand, until a script has another
	MCCursorsSetStandard(PI_HAND, cursor(3));
	EXPECT_EQ(cursor(3), MCCursorsGetDefault());
	MCCursorsSetDefault(cursor(4), 1234);
	EXPECT_EQ(cursor(4), MCCursorsGetDefault());
	EXPECT_EQ(1234u, MCCursorsGetDefaultId());

	// The number 0 is the hand again
	MCCursorsSetDefault(cursor(5), 0);
	EXPECT_EQ(cursor(3), MCCursorsGetDefault());
	EXPECT_EQ(0u, MCCursorsGetDefaultId());

	// And an image with no picture is no cursor at all
	MCCursorsSetDefault(nil, 1234);
	EXPECT_EQ(nullptr, MCCursorsGetDefault());
}

TEST_F(cursors, one_that_is_freed_is_shown_no_more)
{
	MCCursorsSetForScript(cursor(2), 1234);
	MCCursorsSetDefault(cursor(4), 1235);
	MCCursorsForget(cursor(5));
	EXPECT_EQ(cursor(2), MCCursorsChoose(cursor(0)));
	EXPECT_EQ(cursor(4), MCCursorsGetDefault());

	MCCursorsForget(cursor(4));
	EXPECT_EQ(cursor(2), MCCursorsChoose(cursor(0)));
	EXPECT_EQ(nullptr, MCCursorsGetDefault());
	EXPECT_EQ(1235u, MCCursorsGetDefaultId());

	MCCursorsForget(cursor(2));
	EXPECT_EQ(cursor(0), MCCursorsChoose(cursor(0)));
	uint32_t t_id;
	EXPECT_FALSE(MCCursorsGetForScript(t_id));

	// All standard cursors at once, as "reset cursors" does before it makes them anew
	MCCursorsSetStandard(PI_CROSS, cursor(6));
	EXPECT_TRUE(MCCursorsIsStandard(cursor(6)));
	EXPECT_FALSE(MCCursorsIsStandard(cursor(7)));
	MCCursorsSetForScript(cursor(6), PI_CROSS);
	MCCursorsSetDefault(cursor(7), 1236);
	MCCursorsForgetStandard();
	EXPECT_EQ(cursor(0), MCCursorsChoose(cursor(0)));
	EXPECT_EQ(cursor(7), MCCursorsGetDefault());
}

TEST_F(cursors, a_standard_cursor_is_freed_when_another_takes_its_place)
{
	MCCursorsSetStandard(PI_BRUSH, cursor(1));
	EXPECT_TRUE(m_screen -> freed . empty());
	MCCursorsSetStandard(PI_BRUSH, cursor(2));
	EXPECT_EQ(std::vector<MCCursorRef>{cursor(1)}, m_screen -> freed);
	MCCursorsSetStandard(PI_ERASER, cursor(3));

	// And at the end, all of them, once
	MCCursorsFinalize();
	EXPECT_EQ((std::vector<MCCursorRef>{cursor(1), cursor(2), cursor(3)}), m_screen -> freed);
	EXPECT_EQ(nullptr, MCCursorsGetStandard(PI_BRUSH));
	MCCursorsFinalize();
	EXPECT_EQ(3u, m_screen -> freed . size());
}
