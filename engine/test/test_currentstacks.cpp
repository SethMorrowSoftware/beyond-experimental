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

#include "currentstacks.h"
#include "lockmessages.h"
#include "stacklst.h"

// The default stack, the top stack and the focused stack (currentstacks.h). What scripts get
// of them is in tests/lcs/core/engine/default-stack.livecodescript.

namespace
{

class currentstacks : public EngineWithObjects
{
protected:
	MCStack *m_home = nil;
	MCStack *m_one = nil;
	MCStack *m_two = nil;
	MCStack *m_three = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		MCMessagesSetLocked(true);
		MCstacks = new MCStacklist;
		m_home = make_main_stack();
		m_one = make_main_stack();
		m_two = make_main_stack();
		m_three = make_main_stack();
	}

	void TearDown() override
	{
		// (So that no stack is looked for while they all go)
		MCCurrentStacksForgetAll();
		delete MCstacks;
		MCstacks = nil;
		EngineWithObjects::TearDown();
	}

	// (The first is the home stack, and all others are on that)
	static MCStack *make_main_stack(void)
	{
		MCStack *t_stack = make_stack();
		if (MCdispatcher -> gethome() == nil)
			t_stack -> setparent(MCdispatcher);
		else
			t_stack -> setparent(MCdispatcher -> gethome());
		MCdispatcher -> appendstack(t_stack);
		return t_stack;
	}

	static void expect_default(MCStack *p_now, MCStack *p_for_good)
	{
		EXPECT_EQ(p_now, MCDefaultStackGet());
		MCDefaultStackReset();
		EXPECT_EQ(p_for_good, MCDefaultStackGet());
	}
};

} // anonymous namespace

TEST_F(currentstacks, begins_with_none)
{
	EXPECT_EQ(nullptr, MCDefaultStackGet());
	EXPECT_EQ(nullptr, MCTopStackGet());
	EXPECT_EQ(nullptr, MCFocusedStackGet());
	MCDefaultStackReset();
	EXPECT_EQ(nullptr, MCDefaultStackGet());
}

TEST_F(currentstacks, default_for_now_and_for_good)
{
	MCDefaultStackSetForGood(m_one);
	expect_default(m_one, m_one);

	MCDefaultStackSet(m_two);
	expect_default(m_two, m_one);

	MCDefaultStackSetForLater(m_three);
	expect_default(m_one, m_three);

	MCDefaultStackSet(nil);
	expect_default(nil, m_three);

	MCDefaultStackSetForGood(nil);
	expect_default(nil, nil);
}

TEST_F(currentstacks, default_is_given_back)
{
	MCDefaultStackSetForGood(m_one);
	{
		MCDefaultStackBefore t_before;
		MCDefaultStackSet(m_two);
		EXPECT_EQ(m_two, MCDefaultStackGet());
		// (A script)
		MCDefaultStackSetForGood(m_three);
		t_before . giveback();
		expect_default(m_one, m_three);
	}

	// Not by itself
	{
		MCDefaultStackBefore t_before;
		MCDefaultStackSet(m_two);
	}
	expect_default(m_two, m_three);
}

TEST_F(currentstacks, default_that_a_script_sets_stays)
{
	MCDefaultStackSetForGood(m_one);
	MCDefaultStackBefore t_before;
	MCDefaultStackSet(m_two);

	MCDefaultStackBefore t_inner;
	MCDefaultStackSet(m_three);
	t_inner . givebackfrom(m_three);
	EXPECT_EQ(m_two, MCDefaultStackGet());

	// (A script)
	MCDefaultStackSet(m_home);
	t_before . givebackfrom(m_two);
	EXPECT_EQ(m_home, MCDefaultStackGet());

	MCDefaultStackSet(m_two);
	t_before . givebackfrom(m_two);
	EXPECT_EQ(m_one, MCDefaultStackGet());
}

TEST_F(currentstacks, one_that_is_gone_is_not_given_back)
{
	MCDefaultStackSetForGood(m_one);
	MCDefaultStackBefore t_before;
	MCDefaultStackSetForGood(m_two);
	remove(m_one);
	t_before . giveback();
	expect_default(m_two, m_two);
	t_before . givebackfrom(m_two);
	expect_default(m_two, m_two);
}

TEST_F(currentstacks, home_follows_the_default_that_is_deleted)
{
	// For good as well as for now
	MCDefaultStackSetForGood(m_one);
	remove(m_one);
	expect_default(m_home, m_home);

	// Only for now: it is the one that is there for good
	MCDefaultStackSetForGood(m_two);
	MCDefaultStackSet(m_three);
	remove(m_three);
	expect_default(m_two, m_two);

	// Only for good
	MCDefaultStackSetForGood(m_two);
	MCDefaultStackSet(m_home);
	remove(m_two);
	expect_default(m_home, m_home);

	// The home stack itself: there is no other
	remove(m_home);
	expect_default(nil, nil);
}

TEST_F(currentstacks, top_follows_the_default_that_is_deleted)
{
	MCTopStackSet(m_two);
	MCDefaultStackSetForGood(m_one);
	remove(m_one);
	expect_default(m_two, m_two);
	EXPECT_EQ(m_two, MCTopStackGet());
}

TEST_F(currentstacks, top_that_is_deleted)
{
	// (No other is in the list of the open stacks. The script tests are about when there is one)
	MCTopStackSet(m_one);
	MCDefaultStackSetForGood(m_one);
	remove(m_one);
	EXPECT_EQ(nullptr, MCTopStackGet());
	expect_default(m_home, m_home);
}

TEST_F(currentstacks, focused_that_is_deleted)
{
	MCFocusedStackSet(m_one);
	EXPECT_EQ(m_one, MCFocusedStackGet());
	remove(m_two);
	EXPECT_EQ(m_one, MCFocusedStackGet());
	remove(m_one);
	EXPECT_EQ(nullptr, MCFocusedStackGet());
}

TEST_F(currentstacks, all_are_forgotten)
{
	MCDefaultStackSetForGood(m_one);
	MCTopStackSet(m_two);
	MCFocusedStackSet(m_three);
	MCCurrentStacksForgetAll();
	expect_default(nil, nil);
	EXPECT_EQ(nullptr, MCTopStackGet());
	EXPECT_EQ(nullptr, MCFocusedStackGet());
}
