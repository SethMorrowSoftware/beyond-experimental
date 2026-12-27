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

// A stack that notes when it has gone from the memory
class NotingStack : public MCStack
{
public:
	NotingStack(bool *p_has_gone) : m_has_gone(p_has_gone) {}
	~NotingStack() override { *m_has_gone = true; }

private:
	bool *m_has_gone;
};

TEST_F(Screen, the_dispatcher_goes_after_what_was_deleted)
{
	// Deleted while an outer wait may still use it, as by a handler that quits
	bool t_has_gone = false;
	MCStack *t_stack = new NotingStack(&t_has_gone);
	t_stack->setparent(MCdispatcher);
	// (A stack that is not in this list is taken for another one's substack)
	MCdispatcher->appendstack(t_stack);
	MCDeletedObjectsEnterWait(true);
	remove(t_stack);
	MCDeletedObjectsDoDrain();
	EXPECT_FALSE(t_has_gone);

	// The end of the engine: the lists of the dispatcher are there until the stack has gone,
	// and the pool of the deleted objects is until the dispatcher has
	MCDispatcherClose();
	EXPECT_FALSE(t_has_gone);
	EXPECT_EQ(nullptr, MCdispatcher->getstacks());
	MCDeletedObjectsDrainAll();
	EXPECT_TRUE(t_has_gone);
	MCDispatcherDelete();

	// (The fixture deletes another one, and the pool)
	MCDispatcherOpen();
}
