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

#include "graphic.h"
#include "lockmessages.h"
#include "param.h"
#include "saveprops.h"
#include "scriptresult.h"
#include "util.h"

#include <functional>

// When messages are locked (lockmessages.h), with a control that counts what it is sent. What
// "lock messages" keeps back from scripts is in tests/lcs/core/engine/lock-messages.livecodescript.

namespace
{

class Counts : public OXTGraphic
{
public:
	Exec_stat handle(Handler_type, OXTNameRef, OXTParameter *, OXTObject *) override
	{
		m_count++;
		if (m_then)
			m_then();
		return ES_NORMAL;
	}

	int m_count = 0;

	// What its handler does
	std::function<void()> m_then;
};

class lockmessages : public EngineWithObjects
{
protected:
	OXTStack *m_stack = nil;
	Counts *m_control = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		{
			OXTMessagesLocked t_locked;
			m_stack = make_stack();
			OXTCard *t_card = make_card(m_stack, "a");
			m_stack -> appendcard(t_card);
			m_control = new Counts;
			m_control -> setparent(t_card);
			t_card -> newcontrol(m_control, False);
		}

		// (What sends a message empties it)
		ASSERT_TRUE(OXTScriptResultInitialize());
	}

	void TearDown() override
	{
		{
			OXTMessagesLocked t_locked;
			delete m_stack;
		}
		OXTScriptResultFinalize();
		EngineWithObjects::TearDown();
	}

	// Whether the control gets a message
	bool comes(void)
	{
		m_control -> m_count = 0;
		m_control -> message(OXTM_idle);
		return m_control -> m_count == 1;
	}
};

}

TEST_F(lockmessages, is_what_was_said_last)
{
	EXPECT_FALSE(OXTMessagesAreLocked());
	EXPECT_TRUE(comes());
	OXTMessagesSetLocked(true);
	OXTMessagesSetLocked(true);
	EXPECT_TRUE(OXTMessagesAreLocked());
	EXPECT_FALSE(comes());
	OXTMessagesSetLocked(false);
	EXPECT_FALSE(OXTMessagesAreLocked());
	EXPECT_TRUE(comes());
}

TEST_F(lockmessages, is_as_before_after_each_of_them)
{
	for (bool t_first : { false, true })
	{
		OXTMessagesSetLocked(t_first);
		{
			OXTMessagesLocked t_locked;
			EXPECT_FALSE(comes());
			{
				OXTMessagesUnlocked t_unlocked;
				EXPECT_TRUE(comes());
				{
					OXTMessagesLocked t_again;
					EXPECT_FALSE(comes());
				}
				EXPECT_TRUE(comes());
			}
			EXPECT_FALSE(comes());
		}
		EXPECT_EQ(OXTMessagesAreLocked(), t_first);
		{
			OXTMessagesUnlocked t_unlocked;
			EXPECT_TRUE(comes());
		}
		EXPECT_EQ(OXTMessagesAreLocked(), t_first);
	}
}

TEST_F(lockmessages, is_as_before_whatever_a_handler_says)
{
	for (bool t_first : { false, true })
		for (bool t_said : { false, true })
		{
			OXTMessagesSetLocked(t_first);
			m_control -> m_then = [=]() { OXTMessagesSetLocked(t_said); };
			{
				OXTMessagesUnlocked t_unlocked;
				EXPECT_TRUE(comes());
				EXPECT_EQ(OXTMessagesAreLocked(), t_said);
			}
			EXPECT_EQ(OXTMessagesAreLocked(), t_first);
		}
}

// What the engine does before it runs what has come while a script waits, and after that
TEST_F(lockmessages, is_off_for_what_comes_meanwhile)
{
	OXTMessagesSetLocked(true);
	OXTSaveprops t_props;
	OXTU_saveprops(t_props);
	OXTU_resetprops(False);
	EXPECT_FALSE(OXTMessagesAreLocked());
	EXPECT_TRUE(comes());
	OXTU_restoreprops(t_props);
	EXPECT_TRUE(OXTMessagesAreLocked());
	EXPECT_FALSE(comes());
}
