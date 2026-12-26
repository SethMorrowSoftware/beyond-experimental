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

// OXT-Beyond: the visual effects that wait for the screen (visual.h). What scripts see
// of them is in tests/lcs/core/interface/visual-effects.livecodescript.

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "util.h"
#include "visual.h"

namespace
{

class effects : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(MCInitialize());
		MCEffectsInitialize();
	}

	void TearDown() override
	{
		MCEffectsFinalize();
		MCFinalize();
	}

	// An effect that is known by its type
	static MCEffectList *make(Visual_effects p_type)
	{
		MCEffectList *t_effect = new MCEffectList;
		t_effect -> type = p_type;
		return t_effect;
	}

	static void remove(MCEffectList *p_effects)
	{
		while (p_effects != nil)
		{
			MCEffectList *t_effect = p_effects;
			p_effects = t_effect -> next;
			delete t_effect;
		}
	}
};

TEST_F(effects, wait_in_the_order_they_were_asked_for)
{
	EXPECT_FALSE(MCEffectsAreWaiting());
	EXPECT_EQ(nullptr, MCEffectsTake());

	MCEffectsAdd(make(VE_WIPE));
	EXPECT_TRUE(MCEffectsAreWaiting());
	MCEffectsAdd(make(VE_DISSOLVE));
	MCEffectsAdd(make(VE_PUSH));

	MCEffectList *t_effects = MCEffectsTake();
	ASSERT_NE(nullptr, t_effects);
	EXPECT_EQ(VE_WIPE, t_effects -> type);
	ASSERT_NE(nullptr, t_effects -> next);
	EXPECT_EQ(VE_DISSOLVE, t_effects -> next -> type);
	ASSERT_NE(nullptr, t_effects -> next -> next);
	EXPECT_EQ(VE_PUSH, t_effects -> next -> next -> type);
	EXPECT_EQ(nullptr, t_effects -> next -> next -> next);

	// What was taken no longer waits, and what is asked for meanwhile is apart from it
	EXPECT_FALSE(MCEffectsAreWaiting());
	MCEffectsAdd(make(VE_SCROLL));
	EXPECT_EQ(nullptr, t_effects -> next -> next -> next);
	remove(t_effects);

	t_effects = MCEffectsTake();
	ASSERT_NE(nullptr, t_effects);
	EXPECT_EQ(VE_SCROLL, t_effects -> type);
	EXPECT_EQ(nullptr, t_effects -> next);
	remove(t_effects);
}

TEST_F(effects, are_deleted_when_they_are_forgotten)
{
	MCAutoStringRef t_name;
	ASSERT_TRUE(MCStringCreateMutable(0, &t_name));
	uindex_t t_count = MCValueGetRetainCount(*t_name);

	for (int i = 0; i < 3; i++)
	{
		MCEffectList *t_effect = make(VE_WIPE);
		t_effect -> name = MCValueRetain(*t_name);
		t_effect -> sound = MCValueRetain(*t_name);
		t_effect -> arguments = new MCEffectArgument;
		t_effect -> arguments -> next = nil;
		t_effect -> arguments -> key = MCValueRetain(*t_name);
		t_effect -> arguments -> value = MCValueRetain(*t_name);
		MCEffectsAdd(t_effect);
	}
	EXPECT_EQ(t_count + 12, MCValueGetRetainCount(*t_name));

	MCEffectsForget();
	EXPECT_FALSE(MCEffectsAreWaiting());
	EXPECT_EQ(t_count, MCValueGetRetainCount(*t_name));
	MCEffectsForget();
	EXPECT_FALSE(MCEffectsAreWaiting());
}

TEST_F(effects, are_shown_in_the_last_rect)
{
	MCEffectsSetRect(MCU_make_rect(10, 20, 30, 40));
	MCRectangle t_rect = MCEffectsGetRect();
	EXPECT_TRUE(MCU_equal_rect(MCU_make_rect(10, 20, 30, 40), t_rect));

	// (it stays when they were shown)
	MCEffectsAdd(make(VE_WIPE));
	remove(MCEffectsTake());
	EXPECT_TRUE(MCU_equal_rect(MCU_make_rect(10, 20, 30, 40), MCEffectsGetRect()));
}

// An engine that starts where another has ended, as on Android, has none of its effects
TEST_F(effects, begin_again)
{
	MCEffectsAdd(make(VE_WIPE));
	MCEffectsSetRect(MCU_make_rect(10, 20, 30, 40));

	MCEffectsFinalize();
	EXPECT_FALSE(MCEffectsAreWaiting());
	MCEffectsInitialize();
	EXPECT_FALSE(MCEffectsAreWaiting());
	EXPECT_TRUE(MCU_equal_rect(MCU_make_rect(0, 0, 0, 0), MCEffectsGetRect()));
}

}
