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

#include "clock.h"
#include "interface-settings.h"
#include "lockmessages.h"
#include "tooltip.h"

// The engine's one tooltip (tooltip.h): when it waits to open, and when it does not. That it
// opens, and where, is seen on a screen.

namespace
{

// A wait takes no time, and is over at the end of it
class PassingClock : public OXTClock
{
public:
	double Now(void) override
	{
		return m_now;
	}

	bool Wait(double p_duration, int) override
	{
		m_now += p_duration;
		return false;
	}

private:
	double m_now = 1700000000.0;
};

class tooltip : public EngineWithObjects
{
protected:
	PassingClock m_clock;
	OXTStack *m_stack = nil;
	OXTCard *m_card = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		OXTMessagesSetLocked(true);
		OXTscreen -> setclock(&m_clock);
		m_stack = make_stack();
		m_card = make_card(m_stack, "a");
		m_stack -> appendcard(m_card);
	}

	void TearDown() override
	{
		OXTTooltipFinalize();
		delete m_stack;
		EngineWithObjects::TearDown();
	}

	// Whether it waits for the pointer to be still for long enough. (Nothing else has the
	// engine's timers here)
	static bool waits(void)
	{
		return OXTscreen -> hasmessages();
	}

	static void wait_for_it(void)
	{
		OXTscreen -> wait(0.001 * OXTInterfaceRateSettings() . tool_tip_delay + 0.05, True, False);
	}
};

TEST_F(tooltip, waits_for_the_pointer_with_something_to_say)
{
	OXTTooltipInitialize();
	OXTTooltipPointerMoved(10, 10, m_card);
	EXPECT_FALSE(waits());
	OXTTooltipSetText(OXTSTR("what it does"));
	EXPECT_TRUE(waits());
	OXTTooltipSetText(kOXTEmptyString);
	EXPECT_FALSE(waits());
}

TEST_F(tooltip, a_key_or_a_button_closes_it_until_the_pointer_moves)
{
	OXTTooltipInitialize();
	OXTTooltipSetText(OXTSTR("what it does"));
	OXTTooltipClose();
	EXPECT_FALSE(waits());
	// (The pointer is still over the same control)
	OXTTooltipSetText(OXTSTR("what it does"));
	EXPECT_FALSE(waits());
	OXTTooltipPointerMoved(11, 10, m_card);
	EXPECT_TRUE(waits());
}

TEST_F(tooltip, the_pointer_leaves_what_has_one)
{
	OXTTooltipInitialize();
	OXTTooltipSetText(OXTSTR("what it does"));
	OXTTooltipClear();
	EXPECT_FALSE(waits());
	OXTTooltipPointerMoved(11, 10, m_card);
	EXPECT_FALSE(waits());
	OXTTooltipSetText(OXTSTR("what it does"));
	EXPECT_TRUE(waits());
}

TEST_F(tooltip, the_card_closes)
{
	OXTTooltipInitialize();
	OXTTooltipPointerMoved(10, 10, m_card);
	OXTTooltipSetText(OXTSTR("what it does"));
	EXPECT_TRUE(waits());
	OXTTooltipForgetCard(m_card);
	EXPECT_FALSE(waits());
}

TEST_F(tooltip, another_card_closes)
{
	OXTCard *t_card = make_card(m_stack, "b");
	m_stack -> appendcard(t_card);
	OXTTooltipInitialize();
	OXTTooltipPointerMoved(10, 10, m_card);
	OXTTooltipSetText(OXTSTR("what it does"));
	OXTTooltipForgetCard(t_card);
	EXPECT_TRUE(waits());
	wait_for_it();
	EXPECT_FALSE(waits());
}

// (As the engine quits)
TEST_F(tooltip, goes_while_it_waits)
{
	OXTTooltipInitialize();
	OXTTooltipPointerMoved(10, 10, m_card);
	OXTTooltipSetText(OXTSTR("what it does"));
	OXTTooltipFinalize();
	wait_for_it();
	EXPECT_FALSE(waits());
}

TEST_F(tooltip, there_is_none)
{
	OXTTooltipSetText(OXTSTR("what it does"));
	OXTTooltipPointerMoved(10, 10, m_card);
	OXTTooltipClear();
	OXTTooltipClose();
	OXTTooltipForgetCard(m_card);
	OXTTooltipFinalize();
	EXPECT_FALSE(waits());
}

} // namespace
