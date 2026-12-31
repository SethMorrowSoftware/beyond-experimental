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

static OXTCursorRef cursor(int p_index)
{
	return reinterpret_cast<OXTCursorRef>(&s_cursors_memory[p_index]);
}

class TestScreen : public OXTUIDC
{
public:
	std::vector<OXTCursorRef> freed;

	void freecursor(OXTCursorRef p_cursor) override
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
		ASSERT_TRUE(OXTInitialize());
		m_screen = new TestScreen;
		OXTScreenReplace(m_screen);
		OXTCursorsInitialize();
	}

	void TearDown() override
	{
		OXTCursorsInitialize();
		delete m_screen;
		OXTScreenReplace(nil);
		OXTFinalize();
	}

	TestScreen *m_screen;
};

}

TEST_F(cursors, begin_with_none)
{
	for (uindex_t i = 0; i < PI_NCURSORS; i++)
		EXPECT_EQ(nullptr, OXTCursorsGetStandard(i));
	EXPECT_EQ(cursor(0), OXTCursorsChoose(cursor(0)));

	uint32_t t_id = 17;
	EXPECT_FALSE(OXTCursorsGetForScript(t_id));
	EXPECT_EQ(17u, t_id);
	EXPECT_EQ(0u, OXTCursorsGetDefaultId());
	EXPECT_FALSE(OXTCursorsAreLocked());
	EXPECT_FALSE(OXTCursorsIsWatch());
	EXPECT_FALSE(OXTCursorsEndScript());

	// What a screen without a word about it has
	EXPECT_EQ(32, OXTCursorsGetSupport() . largest);
	EXPECT_FALSE(OXTCursorsGetSupport() . alpha);
	EXPECT_FALSE(OXTCursorsGetSupport() . color);
	EXPECT_TRUE(OXTCursorsGetSupport() . black_and_white);
}

TEST_F(cursors, the_watch_is_before_the_scripts_and_that_before_the_stacks)
{
	OXTCursorsSetStandard(PI_WATCH, cursor(1));
	EXPECT_EQ(cursor(0), OXTCursorsChoose(cursor(0)));
	EXPECT_EQ(nullptr, OXTCursorsChoose(nil));

	OXTCursorsSetForScript(cursor(2), 1234);
	EXPECT_EQ(cursor(2), OXTCursorsChoose(cursor(0)));
	uint32_t t_id = 0;
	EXPECT_TRUE(OXTCursorsGetForScript(t_id));
	EXPECT_EQ(1234u, t_id);

	OXTCursorsSetWatch(true);
	EXPECT_EQ(cursor(1), OXTCursorsChoose(cursor(0)));
	OXTCursorsSetWatch(false);
	EXPECT_EQ(cursor(2), OXTCursorsChoose(cursor(0)));
}

TEST_F(cursors, the_scripts_cursor_lasts_as_long_as_scripts_run)
{
	OXTCursorsSetForScript(cursor(2), 1234);
	EXPECT_TRUE(OXTCursorsEndScript());
	EXPECT_EQ(cursor(0), OXTCursorsChoose(cursor(0)));
	EXPECT_FALSE(OXTCursorsEndScript());

	// Or longer, when it is locked. The watch goes in any case
	OXTCursorsSetLocked(true);
	OXTCursorsSetForScript(cursor(2), 1234);
	OXTCursorsSetWatch(true);
	EXPECT_TRUE(OXTCursorsEndScript());
	EXPECT_FALSE(OXTCursorsIsWatch());
	EXPECT_EQ(cursor(2), OXTCursorsChoose(cursor(0)));
	OXTCursorsSetLocked(false);
	EXPECT_EQ(cursor(2), OXTCursorsChoose(cursor(0)));
	EXPECT_TRUE(OXTCursorsEndScript());
	EXPECT_EQ(cursor(0), OXTCursorsChoose(cursor(0)));
}

TEST_F(cursors, the_default_cursor)
{
	// The hand, until a script has another
	OXTCursorsSetStandard(PI_HAND, cursor(3));
	EXPECT_EQ(cursor(3), OXTCursorsGetDefault());
	OXTCursorsSetDefault(cursor(4), 1234);
	EXPECT_EQ(cursor(4), OXTCursorsGetDefault());
	EXPECT_EQ(1234u, OXTCursorsGetDefaultId());

	// The number 0 is the hand again
	OXTCursorsSetDefault(cursor(5), 0);
	EXPECT_EQ(cursor(3), OXTCursorsGetDefault());
	EXPECT_EQ(0u, OXTCursorsGetDefaultId());

	// And an image with no picture is no cursor at all
	OXTCursorsSetDefault(nil, 1234);
	EXPECT_EQ(nullptr, OXTCursorsGetDefault());
}

TEST_F(cursors, one_that_is_freed_is_shown_no_more)
{
	OXTCursorsSetForScript(cursor(2), 1234);
	OXTCursorsSetDefault(cursor(4), 1235);
	OXTCursorsForget(cursor(5));
	EXPECT_EQ(cursor(2), OXTCursorsChoose(cursor(0)));
	EXPECT_EQ(cursor(4), OXTCursorsGetDefault());

	OXTCursorsForget(cursor(4));
	EXPECT_EQ(cursor(2), OXTCursorsChoose(cursor(0)));
	EXPECT_EQ(nullptr, OXTCursorsGetDefault());
	EXPECT_EQ(1235u, OXTCursorsGetDefaultId());

	OXTCursorsForget(cursor(2));
	EXPECT_EQ(cursor(0), OXTCursorsChoose(cursor(0)));
	uint32_t t_id;
	EXPECT_FALSE(OXTCursorsGetForScript(t_id));

	// All standard cursors at once, as "reset cursors" does before it makes them anew
	OXTCursorsSetStandard(PI_CROSS, cursor(6));
	EXPECT_TRUE(OXTCursorsIsStandard(cursor(6)));
	EXPECT_FALSE(OXTCursorsIsStandard(cursor(7)));
	OXTCursorsSetForScript(cursor(6), PI_CROSS);
	OXTCursorsSetDefault(cursor(7), 1236);
	OXTCursorsForgetStandard();
	EXPECT_EQ(cursor(0), OXTCursorsChoose(cursor(0)));
	EXPECT_EQ(cursor(7), OXTCursorsGetDefault());
}

TEST_F(cursors, a_standard_cursor_is_freed_when_another_takes_its_place)
{
	OXTCursorsSetStandard(PI_BRUSH, cursor(1));
	EXPECT_TRUE(m_screen -> freed . empty());
	OXTCursorsSetStandard(PI_BRUSH, cursor(2));
	EXPECT_EQ(std::vector<OXTCursorRef>{cursor(1)}, m_screen -> freed);
	OXTCursorsSetStandard(PI_ERASER, cursor(3));

	// And at the end, all of them, once
	OXTCursorsFinalize();
	EXPECT_EQ((std::vector<OXTCursorRef>{cursor(1), cursor(2), cursor(3)}), m_screen -> freed);
	EXPECT_EQ(nullptr, OXTCursorsGetStandard(PI_BRUSH));
	OXTCursorsFinalize();
	EXPECT_EQ(3u, m_screen -> freed . size());
}
