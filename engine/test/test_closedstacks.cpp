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

#include "closedstacks.h"
#include "lockmessages.h"

// The closed stacks that leave the memory when no script runs any more (closedstacks.h).
// tests/lcs/core/interface/destroystack.livecodescript is about when a script puts one there.

namespace
{

class closedstacks : public EngineWithObjects
{
protected:
	MCStack *m_one = nil;
	MCStack *m_two = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		// (which nothing deletes)
		make_main_stack();
		m_one = make_main_stack();
		m_two = make_main_stack();
	}

	void TearDown() override
	{
		MCClosedStacksFinalize();
		EngineWithObjects::TearDown();
	}

	// (A main stack is on the home stack)
	static MCStack *make_main_stack(void)
	{
		MCStack *t_stack = make_stack();
		t_stack -> setparent(MCdispatcher -> gethome());
		MCdispatcher -> appendstack(t_stack);
		return t_stack;
	}

	static bool is_there(const MCStackHandle& p_stack)
	{
		return p_stack . IsValid() && MCdispatcher -> ismainstack(p_stack);
	}
};

} // anonymous namespace

TEST_F(closedstacks, begins_with_none)
{
	EXPECT_FALSE(MCClosedStacksIsWaiting());
	MCClosedStacksDestroy();
	EXPECT_FALSE(MCClosedStacksIsWaiting());
	EXPECT_TRUE(is_there(m_one -> GetHandle()));
}

TEST_F(closedstacks, only_those_that_wait_go)
{
	MCStackHandle t_one = m_one -> GetHandle();
	MCStackHandle t_two = m_two -> GetHandle();
	MCClosedStacksAdd(m_two);
	EXPECT_TRUE(MCClosedStacksIsWaiting());
	EXPECT_TRUE(is_there(t_two));

	MCClosedStacksDestroy();
	EXPECT_FALSE(MCClosedStacksIsWaiting());
	EXPECT_TRUE(is_there(t_one));
	EXPECT_FALSE(is_there(t_two));
}

TEST_F(closedstacks, one_that_opens_again_stays)
{
	MCStackHandle t_one = m_one -> GetHandle();
	MCStackHandle t_two = m_two -> GetHandle();
	MCClosedStacksAdd(m_one);
	MCClosedStacksAdd(m_two);
	MCClosedStacksAdd(m_one);
	MCClosedStacksRemove(m_one);
	EXPECT_TRUE(MCClosedStacksIsWaiting());
	MCClosedStacksRemove(m_one);

	MCClosedStacksDestroy();
	EXPECT_TRUE(is_there(t_one));
	EXPECT_FALSE(is_there(t_two));
}

// A stack that a script deletes or reverts while it waits
TEST_F(closedstacks, one_that_is_deleted_waits_no_more)
{
	MCStackHandle t_one = m_one -> GetHandle();
	MCStackHandle t_two = m_two -> GetHandle();
	MCClosedStacksAdd(m_one);
	ASSERT_TRUE(m_one -> del(true));
	m_one -> scheduledelete();
	EXPECT_FALSE(MCClosedStacksIsWaiting());

	MCClosedStacksAdd(m_two);
	ASSERT_TRUE(m_two -> del(true));
	MCClosedStacksDestroy();
	EXPECT_FALSE(is_there(t_one));
	EXPECT_FALSE(is_there(t_two));
	m_two -> scheduledelete();
}

// As when a handler of it still runs
TEST_F(closedstacks, one_that_cannot_be_deleted_stays)
{
	MCStackHandle t_one = m_one -> GetHandle();
	m_one -> lockforexecution();
	MCClosedStacksAdd(m_one);
	MCClosedStacksDestroy();
	m_one -> unlockforexecution();
	EXPECT_TRUE(is_there(t_one));
	EXPECT_FALSE(MCClosedStacksIsWaiting());
}

TEST_F(closedstacks, messages_are_as_they_were)
{
	for (Boolean t_locked : { True, False })
	{
		MCMessagesSetLocked(t_locked);
		MCClosedStacksAdd(make_main_stack());
		MCClosedStacksDestroy();
		EXPECT_EQ(MCMessagesAreLocked(), t_locked);
	}
}
