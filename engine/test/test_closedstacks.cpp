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
	OXTStack *m_one = nil;
	OXTStack *m_two = nil;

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
		OXTClosedStacksFinalize();
		EngineWithObjects::TearDown();
	}

	// (A main stack is on the home stack)
	static OXTStack *make_main_stack(void)
	{
		OXTStack *t_stack = make_stack();
		t_stack -> setparent(OXTdispatcher -> gethome());
		OXTdispatcher -> appendstack(t_stack);
		return t_stack;
	}

	static bool is_there(const OXTStackHandle& p_stack)
	{
		return p_stack . IsValid() && OXTdispatcher -> ismainstack(p_stack);
	}
};

} // anonymous namespace

TEST_F(closedstacks, begins_with_none)
{
	EXPECT_FALSE(OXTClosedStacksIsWaiting());
	OXTClosedStacksDestroy();
	EXPECT_FALSE(OXTClosedStacksIsWaiting());
	EXPECT_TRUE(is_there(m_one -> GetHandle()));
}

TEST_F(closedstacks, only_those_that_wait_go)
{
	OXTStackHandle t_one = m_one -> GetHandle();
	OXTStackHandle t_two = m_two -> GetHandle();
	OXTClosedStacksAdd(m_two);
	EXPECT_TRUE(OXTClosedStacksIsWaiting());
	EXPECT_TRUE(is_there(t_two));

	OXTClosedStacksDestroy();
	EXPECT_FALSE(OXTClosedStacksIsWaiting());
	EXPECT_TRUE(is_there(t_one));
	EXPECT_FALSE(is_there(t_two));
}

TEST_F(closedstacks, one_that_opens_again_stays)
{
	OXTStackHandle t_one = m_one -> GetHandle();
	OXTStackHandle t_two = m_two -> GetHandle();
	OXTClosedStacksAdd(m_one);
	OXTClosedStacksAdd(m_two);
	OXTClosedStacksAdd(m_one);
	OXTClosedStacksRemove(m_one);
	EXPECT_TRUE(OXTClosedStacksIsWaiting());
	OXTClosedStacksRemove(m_one);

	OXTClosedStacksDestroy();
	EXPECT_TRUE(is_there(t_one));
	EXPECT_FALSE(is_there(t_two));
}

// A stack that a script deletes or reverts while it waits
TEST_F(closedstacks, one_that_is_deleted_waits_no_more)
{
	OXTStackHandle t_one = m_one -> GetHandle();
	OXTStackHandle t_two = m_two -> GetHandle();
	OXTClosedStacksAdd(m_one);
	ASSERT_TRUE(m_one -> del(true));
	m_one -> scheduledelete();
	EXPECT_FALSE(OXTClosedStacksIsWaiting());

	OXTClosedStacksAdd(m_two);
	ASSERT_TRUE(m_two -> del(true));
	OXTClosedStacksDestroy();
	EXPECT_FALSE(is_there(t_one));
	EXPECT_FALSE(is_there(t_two));
	m_two -> scheduledelete();
}

// As when a handler of it still runs
TEST_F(closedstacks, one_that_cannot_be_deleted_stays)
{
	OXTStackHandle t_one = m_one -> GetHandle();
	m_one -> lockforexecution();
	OXTClosedStacksAdd(m_one);
	OXTClosedStacksDestroy();
	m_one -> unlockforexecution();
	EXPECT_TRUE(is_there(t_one));
	EXPECT_FALSE(OXTClosedStacksIsWaiting());
}

TEST_F(closedstacks, messages_are_as_they_were)
{
	for (Boolean t_locked : { True, False })
	{
		OXTMessagesSetLocked(t_locked);
		OXTClosedStacksAdd(make_main_stack());
		OXTClosedStacksDestroy();
		EXPECT_EQ(OXTMessagesAreLocked(), t_locked);
	}
}
