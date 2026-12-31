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

#include "messagepath.h"

// The object that a message was sent to (messagepath.h). What scripts get as "the target"
// is in the script tests (tests/lcs/core/engine/target.livecodescript).

namespace
{

class message_target : public EngineWithObjects
{
protected:
	OXTStack *m_stack = nil;
	OXTCard *m_card = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		m_stack = make_stack();
		m_card = make_card(m_stack, "a");
	}

	void TearDown() override
	{
		delete m_card;
		delete m_stack;
		EngineWithObjects::TearDown();
	}
};

} // namespace

TEST_F(message_target, there_is_none_at_the_start)
{
	EXPECT_FALSE(OXTMessagePathGetTarget().IsValid());
}

TEST_F(message_target, is_there_as_long_as_the_message)
{
	{
		OXTMessageTarget t_target((OXTObjectPartHandle(m_card)));
		EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_card));
		{
			OXTMessageTarget t_another((OXTObjectPartHandle(m_stack, 5)));
			EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_stack));
			EXPECT_EQ(5u, OXTMessagePathGetTarget().getPart());
		}
		EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_card));
		EXPECT_EQ(0u, OXTMessagePathGetTarget().getPart());
	}
	EXPECT_FALSE(OXTMessagePathGetTarget().IsValid());
}

TEST_F(message_target, is_given_back_once)
{
	OXTMessageTarget t_target((OXTObjectPartHandle(m_card)));
	OXTMessageTarget t_another((OXTObjectPartHandle(m_stack)));
	t_another.giveback();
	EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_card));
	t_another.giveback();
	EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_card));
}

// (A message that is no new one for scripts has the same one)
TEST_F(message_target, can_stay_the_same)
{
	OXTMessageTarget t_target((OXTObjectPartHandle(m_card)));
	{
		OXTMessageTarget t_same(OXTMessagePathGetTarget());
		EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_card));
	}
	EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_card));
	{
		OXTMessageTarget t_same(nullptr);
		EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_card));
		{
			OXTMessageTarget t_another(m_stack);
			EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_stack));
		}
		EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_card));
	}
	EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_card));
}

TEST_F(message_target, goes_with_the_object)
{
	OXTMessageTarget t_target((OXTObjectPartHandle(m_stack)));
	{
		OXTMessageTarget t_another((OXTObjectPartHandle(m_card)));
		delete m_card;
		m_card = nil;
		EXPECT_FALSE(OXTMessagePathGetTarget().IsValid());
	}
	EXPECT_TRUE(OXTMessagePathGetTarget().IsBoundTo(m_stack));
}
