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
	OXTStack *m_home = nil;
	OXTStack *m_one = nil;
	OXTStack *m_two = nil;
	OXTStack *m_three = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		OXTMessagesSetLocked(true);
		OXTOpenStacksInitialize();
		m_home = make_main_stack();
		m_one = make_main_stack();
		m_two = make_main_stack();
		m_three = make_main_stack();
	}

	void TearDown() override
	{
		// (So that no stack is looked for while they all go)
		OXTCurrentStacksForgetAll();
		OXTOpenStacksFinalize();
		EngineWithObjects::TearDown();
	}

	// (The first is the home stack, and all others are on that)
	static OXTStack *make_main_stack(void)
	{
		OXTStack *t_stack = make_stack();
		if (OXTdispatcher -> gethome() == nil)
			t_stack -> setparent(OXTdispatcher);
		else
			t_stack -> setparent(OXTdispatcher -> gethome());
		OXTdispatcher -> appendstack(t_stack);
		return t_stack;
	}

	static void expect_default(OXTStack *p_now, OXTStack *p_for_good)
	{
		EXPECT_EQ(p_now, OXTDefaultStackGet());
		OXTDefaultStackReset();
		EXPECT_EQ(p_for_good, OXTDefaultStackGet());
	}
};

} // anonymous namespace

TEST_F(currentstacks, begins_with_none)
{
	EXPECT_EQ(nullptr, OXTDefaultStackGet());
	EXPECT_EQ(nullptr, OXTTopStackGet());
	EXPECT_EQ(nullptr, OXTFocusedStackGet());
	OXTDefaultStackReset();
	EXPECT_EQ(nullptr, OXTDefaultStackGet());
}

TEST_F(currentstacks, default_for_now_and_for_good)
{
	OXTDefaultStackSetForGood(m_one);
	expect_default(m_one, m_one);

	OXTDefaultStackSet(m_two);
	expect_default(m_two, m_one);

	OXTDefaultStackSetForLater(m_three);
	expect_default(m_one, m_three);

	OXTDefaultStackSet(nil);
	expect_default(nil, m_three);

	OXTDefaultStackSetForGood(nil);
	expect_default(nil, nil);
}

TEST_F(currentstacks, default_is_given_back)
{
	OXTDefaultStackSetForGood(m_one);
	{
		OXTDefaultStackBefore t_before;
		OXTDefaultStackSet(m_two);
		EXPECT_EQ(m_two, OXTDefaultStackGet());
		// (A script)
		OXTDefaultStackSetForGood(m_three);
		t_before . giveback();
		expect_default(m_one, m_three);
	}

	// Not by itself
	{
		OXTDefaultStackBefore t_before;
		OXTDefaultStackSet(m_two);
	}
	expect_default(m_two, m_three);
}

TEST_F(currentstacks, default_that_a_script_sets_stays)
{
	OXTDefaultStackSetForGood(m_one);
	OXTDefaultStackBefore t_before;
	OXTDefaultStackSet(m_two);

	OXTDefaultStackBefore t_inner;
	OXTDefaultStackSet(m_three);
	t_inner . givebackfrom(m_three);
	EXPECT_EQ(m_two, OXTDefaultStackGet());

	// (A script)
	OXTDefaultStackSet(m_home);
	t_before . givebackfrom(m_two);
	EXPECT_EQ(m_home, OXTDefaultStackGet());

	OXTDefaultStackSet(m_two);
	t_before . givebackfrom(m_two);
	EXPECT_EQ(m_one, OXTDefaultStackGet());
}

TEST_F(currentstacks, one_that_is_gone_is_not_given_back)
{
	OXTDefaultStackSetForGood(m_one);
	OXTDefaultStackBefore t_before;
	OXTDefaultStackSetForGood(m_two);
	remove(m_one);
	t_before . giveback();
	expect_default(m_two, m_two);
	t_before . givebackfrom(m_two);
	expect_default(m_two, m_two);
}

TEST_F(currentstacks, home_follows_the_default_that_is_deleted)
{
	// For good as well as for now
	OXTDefaultStackSetForGood(m_one);
	remove(m_one);
	expect_default(m_home, m_home);

	// Only for now: it is the one that is there for good
	OXTDefaultStackSetForGood(m_two);
	OXTDefaultStackSet(m_three);
	remove(m_three);
	expect_default(m_two, m_two);

	// Only for good
	OXTDefaultStackSetForGood(m_two);
	OXTDefaultStackSet(m_home);
	remove(m_two);
	expect_default(m_home, m_home);

	// The home stack itself: there is no other
	remove(m_home);
	expect_default(nil, nil);
}

TEST_F(currentstacks, top_follows_the_default_that_is_deleted)
{
	OXTTopStackSet(m_two);
	OXTDefaultStackSetForGood(m_one);
	remove(m_one);
	expect_default(m_two, m_two);
	EXPECT_EQ(m_two, OXTTopStackGet());
}

TEST_F(currentstacks, top_that_is_deleted)
{
	// (No other is in the list of the open stacks. The script tests are about when there is one)
	OXTTopStackSet(m_one);
	OXTDefaultStackSetForGood(m_one);
	remove(m_one);
	EXPECT_EQ(nullptr, OXTTopStackGet());
	expect_default(m_home, m_home);
}

TEST_F(currentstacks, focused_that_is_deleted)
{
	OXTFocusedStackSet(m_one);
	EXPECT_EQ(m_one, OXTFocusedStackGet());
	remove(m_two);
	EXPECT_EQ(m_one, OXTFocusedStackGet());
	remove(m_one);
	EXPECT_EQ(nullptr, OXTFocusedStackGet());
}

TEST_F(currentstacks, all_are_forgotten)
{
	OXTDefaultStackSetForGood(m_one);
	OXTTopStackSet(m_two);
	OXTFocusedStackSet(m_three);
	OXTCurrentStacksForgetAll();
	expect_default(nil, nil);
	EXPECT_EQ(nullptr, OXTTopStackGet());
	EXPECT_EQ(nullptr, OXTFocusedStackGet());
}
