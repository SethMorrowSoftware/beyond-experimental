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
		ASSERT_TRUE(OXTInitialize());
		OXTEffectsInitialize();
	}

	void TearDown() override
	{
		OXTEffectsFinalize();
		OXTFinalize();
	}

	// An effect that is known by its type
	static OXTEffectList *make(Visual_effects p_type)
	{
		OXTEffectList *t_effect = new OXTEffectList;
		t_effect -> type = p_type;
		return t_effect;
	}

	static void remove(OXTEffectList *p_effects)
	{
		while (p_effects != nil)
		{
			OXTEffectList *t_effect = p_effects;
			p_effects = t_effect -> next;
			delete t_effect;
		}
	}
};

TEST_F(effects, wait_in_the_order_they_were_asked_for)
{
	EXPECT_FALSE(OXTEffectsAreWaiting());
	EXPECT_EQ(nullptr, OXTEffectsTake());

	OXTEffectsAdd(make(VE_WIPE));
	EXPECT_TRUE(OXTEffectsAreWaiting());
	OXTEffectsAdd(make(VE_DISSOLVE));
	OXTEffectsAdd(make(VE_PUSH));

	OXTEffectList *t_effects = OXTEffectsTake();
	ASSERT_NE(nullptr, t_effects);
	EXPECT_EQ(VE_WIPE, t_effects -> type);
	ASSERT_NE(nullptr, t_effects -> next);
	EXPECT_EQ(VE_DISSOLVE, t_effects -> next -> type);
	ASSERT_NE(nullptr, t_effects -> next -> next);
	EXPECT_EQ(VE_PUSH, t_effects -> next -> next -> type);
	EXPECT_EQ(nullptr, t_effects -> next -> next -> next);

	// What was taken no longer waits, and what is asked for meanwhile is apart from it
	EXPECT_FALSE(OXTEffectsAreWaiting());
	OXTEffectsAdd(make(VE_SCROLL));
	EXPECT_EQ(nullptr, t_effects -> next -> next -> next);
	remove(t_effects);

	t_effects = OXTEffectsTake();
	ASSERT_NE(nullptr, t_effects);
	EXPECT_EQ(VE_SCROLL, t_effects -> type);
	EXPECT_EQ(nullptr, t_effects -> next);
	remove(t_effects);
}

TEST_F(effects, are_deleted_when_they_are_forgotten)
{
	OXTAutoStringRef t_name;
	ASSERT_TRUE(OXTStringCreateMutable(0, &t_name));
	uindex_t t_count = OXTValueGetRetainCount(*t_name);

	for (int i = 0; i < 3; i++)
	{
		OXTEffectList *t_effect = make(VE_WIPE);
		t_effect -> name = OXTValueRetain(*t_name);
		t_effect -> sound = OXTValueRetain(*t_name);
		t_effect -> arguments = new OXTEffectArgument;
		t_effect -> arguments -> next = nil;
		t_effect -> arguments -> key = OXTValueRetain(*t_name);
		t_effect -> arguments -> value = OXTValueRetain(*t_name);
		OXTEffectsAdd(t_effect);
	}
	EXPECT_EQ(t_count + 12, OXTValueGetRetainCount(*t_name));

	OXTEffectsForget();
	EXPECT_FALSE(OXTEffectsAreWaiting());
	EXPECT_EQ(t_count, OXTValueGetRetainCount(*t_name));
	OXTEffectsForget();
	EXPECT_FALSE(OXTEffectsAreWaiting());
}

TEST_F(effects, are_shown_in_the_last_rect)
{
	OXTEffectsSetRect(OXTU_make_rect(10, 20, 30, 40));
	OXTRectangle t_rect = OXTEffectsGetRect();
	EXPECT_TRUE(OXTU_equal_rect(OXTU_make_rect(10, 20, 30, 40), t_rect));

	// (it stays when they were shown)
	OXTEffectsAdd(make(VE_WIPE));
	remove(OXTEffectsTake());
	EXPECT_TRUE(OXTU_equal_rect(OXTU_make_rect(10, 20, 30, 40), OXTEffectsGetRect()));
}

// An engine that starts where another has ended, as on Android, has none of its effects
TEST_F(effects, begin_again)
{
	OXTEffectsAdd(make(VE_WIPE));
	OXTEffectsSetRect(OXTU_make_rect(10, 20, 30, 40));

	OXTEffectsFinalize();
	EXPECT_FALSE(OXTEffectsAreWaiting());
	OXTEffectsInitialize();
	EXPECT_FALSE(OXTEffectsAreWaiting());
	EXPECT_TRUE(OXTU_equal_rect(OXTU_make_rect(0, 0, 0, 0), OXTEffectsGetRect()));
}

}
