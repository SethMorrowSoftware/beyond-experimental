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

#include "alarm.h"
#include "currentstacks.h"
#include "lockmessages.h"
#include "usersignals.h"

// What a signal's handler, or a thread of the timer's, leaves for the engine to deal with.
// The messages that a script gets are in tests/lcs/core/engine/user-signals.livecodescript.

TEST(alarm, is_asked_for_once)
{
	EXPECT_FALSE(OXTAlarmHasGoneOff());
	OXTAlarmGoesOff();
	OXTAlarmGoesOff();
	EXPECT_TRUE(OXTAlarmHasGoneOff());
	EXPECT_FALSE(OXTAlarmHasGoneOff());
}

namespace
{

class user_signals : public EngineWithObjects
{
protected:
	OXTStack *m_stack = nil;
	OXTCard *m_card = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		// (There is no script here to hear of them)
		OXTMessagesSetLocked(true);
		m_stack = make_stack();
		m_card = make_card(m_stack, "a");
		m_stack -> appendcard(m_card);
	}

	void TearDown() override
	{
		OXTCurrentStacksForgetAll();
		delete m_stack;
		OXTMessagesSetLocked(false);
		EngineWithObjects::TearDown();
	}
};

} // namespace

TEST_F(user_signals, are_answered_once)
{
	OXTDefaultStackSet(m_stack);
	EXPECT_FALSE(OXTUserSignalsAnswer());
	OXTUserSignalCame(1);
	OXTUserSignalCame(2);
	OXTUserSignalCame(1);
	EXPECT_TRUE(OXTUserSignalsAnswer());
	EXPECT_FALSE(OXTUserSignalsAnswer());
}

// The engine starts: a script has no card yet that could hear of it
TEST_F(user_signals, wait_for_the_first_stack)
{
	OXTUserSignalCame(2);
	EXPECT_FALSE(OXTUserSignalsAnswer());
	EXPECT_FALSE(OXTUserSignalsAnswer());
	OXTDefaultStackSet(m_stack);
	EXPECT_TRUE(OXTUserSignalsAnswer());
	EXPECT_FALSE(OXTUserSignalsAnswer());
}
