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

#include "engine_with_objects.h"

#include <type_traits>

// All of the engine reads these two, and none of it can put another one there
static_assert(std::is_const<std::remove_reference<decltype(MCscreen)>::type>::value,
              "MCscreen is only changed by uidc.cpp");
static_assert(std::is_const<std::remove_reference<decltype(MCdispatcher)>::type>::value,
              "MCdispatcher is only changed by dispatch.cpp");

class Screen : public EngineWithObjects
{
};

TEST_F(Screen, an_engine_without_windows_has_one_too)
{
	MCUIDC *t_before = MCscreen;
	ASSERT_TRUE(MCScreenOpen(false));
	EXPECT_NE(nullptr, MCscreen);
	EXPECT_NE(t_before, MCscreen);
	EXPECT_FALSE(MCscreen->hasmessages());

	MCScreenClose();
	MCScreenDelete();
	MCScreenReplace(t_before);
	EXPECT_EQ(t_before, MCscreen);
}

TEST_F(Screen, a_second_one_takes_its_place)
{
	// (A script on the command line does that, when the first has windows)
	MCUIDC *t_before = MCscreen;
	MCUIDC t_other;
	MCScreenReplace(&t_other);
	EXPECT_EQ(&t_other, MCscreen);
	MCScreenReplace(t_before);
	EXPECT_EQ(t_before, MCscreen);
}

TEST_F(Screen, the_next_start_begins_without_either)
{
	MCUIDC *t_screen = MCscreen;
	MCDispatch *t_dispatcher = MCdispatcher;
	MCScreenInitialize();
	MCDispatcherInitialize();
	EXPECT_EQ(nullptr, MCscreen);
	EXPECT_EQ(nullptr, MCdispatcher);

	MCDispatcherOpen();
	EXPECT_NE(nullptr, MCdispatcher);
	EXPECT_NE(t_dispatcher, MCdispatcher);
	EXPECT_EQ(nullptr, MCdispatcher->getstacks());

	// (The fixture deletes these two)
	delete t_dispatcher;
	MCScreenReplace(t_screen);
}
