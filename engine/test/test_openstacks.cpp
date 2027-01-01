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
#include "interface-settings.h"
#include "lockmessages.h"
#include "stacklst.h"

#include <vector>

// The list of the open stacks (stacklst.h). What scripts get of it is in
// tests/lcs/core/interface/open-stacks.livecodescript.

namespace
{

// One that is open, without a window
class OpenStack : public OXTStack
{
public:
	OpenStack(Window_mode p_mode)
	{
		opened = 1;
		mode = p_mode;
	}

	~OpenStack() override
	{
		opened = 0;
	}
};

class openstacks : public EngineWithObjects
{
protected:
	std::vector<OpenStack *> m_stacks;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		OXTMessagesSetLocked(true);
		OXTOpenStacksInitialize();
	}

	void TearDown() override
	{
		OXTOpenStacksFinalize();
		OXTCurrentStacksForgetAll();
		for (OpenStack *t_stack : m_stacks)
			delete t_stack;
		EngineWithObjects::TearDown();
	}

	OpenStack *open(Window_mode p_mode)
	{
		OpenStack *t_stack = new OpenStack(p_mode);
		t_stack -> setparent(OXTdispatcher);
		m_stacks . push_back(t_stack);
		OXTOpenStacksAdd(t_stack);
		return t_stack;
	}

	static void expect_order(std::vector<OXTStack *> p_stacks)
	{
		ASSERT_EQ(p_stacks . size(), OXTOpenStacksGetCount());
		for (uindex_t i = 0; i < p_stacks . size(); i++)
		{
			EXPECT_EQ(p_stacks[i], OXTOpenStacksGet(i)) << i;
			EXPECT_TRUE(OXTOpenStacksHas(p_stacks[i])) << i;
			EXPECT_EQ(p_stacks[i], OXTOpenStacksGetAll()[i] . Get()) << i;
		}
		EXPECT_EQ(nullptr, OXTOpenStacksGet((uindex_t)p_stacks . size()));
	}
};

} // anonymous namespace

TEST_F(openstacks, begins_with_none)
{
	expect_order({});
	EXPECT_EQ(nullptr, OXTOpenStacksGetNumber(1));
	EXPECT_TRUE(OXTOpenStacksIsActive());

	// (None of these needs one)
	OXTOpenStacksTop(nil);
	OXTOpenStacksRaisePalettes(nil);
	OXTOpenStacksRestartIdle();
	OXTOpenStacksPutOnBackdrop();
	OXTOpenStacksPurgeFonts();
	OXTOpenStacksReopenWindows();
	OXTOpenStacksEnableForModal(nil, true);
	OXTOpenStacksCloseAll();
}

TEST_F(openstacks, the_last_is_in_front)
{
	OXTStack *t_one = open(WM_TOP_LEVEL);
	expect_order({t_one});
	OXTStack *t_two = open(WM_TOP_LEVEL);
	OXTStack *t_three = open(WM_TOP_LEVEL);
	expect_order({t_three, t_two, t_one});
	EXPECT_EQ(t_three, OXTTopStackGet());

	OXTOpenStacksTop(t_one);
	expect_order({t_one, t_three, t_two});
	EXPECT_EQ(t_one, OXTTopStackGet());

	OXTOpenStacksTop(t_one);
	expect_order({t_one, t_three, t_two});

	OXTOpenStacksTop(t_three);
	expect_order({t_three, t_one, t_two});
}

TEST_F(openstacks, one_goes)
{
	OXTStack *t_one = open(WM_TOP_LEVEL);
	OXTStack *t_two = open(WM_TOP_LEVEL);
	OXTStack *t_three = open(WM_TOP_LEVEL);

	OXTOpenStacksRemove(t_two);
	expect_order({t_three, t_one});
	EXPECT_FALSE(OXTOpenStacksHas(t_two));
	EXPECT_EQ(t_three, OXTTopStackGet());

	OXTOpenStacksRemove(t_three);
	expect_order({t_one});
	EXPECT_EQ(t_one, OXTTopStackGet());

	// One that is not there changes nothing
	OXTOpenStacksRemove(t_three);
	OXTOpenStacksTop(t_two);
	expect_order({t_one});

	// The last one stays the top stack
	OXTOpenStacksRemove(t_one);
	expect_order({});
	EXPECT_EQ(t_one, OXTTopStackGet());
}

TEST_F(openstacks, top_stack_by_mode)
{
	OXTStack *t_palette = open(WM_PALETTE);
	EXPECT_EQ(t_palette, OXTTopStackGet());
	OXTStack *t_modeless = open(WM_MODELESS);
	EXPECT_EQ(t_modeless, OXTTopStackGet());
	OXTStack *t_locked = open(WM_TOP_LEVEL_LOCKED);
	EXPECT_EQ(t_locked, OXTTopStackGet());
	OXTStack *t_open = open(WM_TOP_LEVEL);
	EXPECT_EQ(t_open, OXTTopStackGet());

	OXTOpenStacksTop(t_modeless);
	OXTOpenStacksTop(t_palette);
	EXPECT_EQ(t_open, OXTTopStackGet());

	OXTOpenStacksRemove(t_open);
	EXPECT_EQ(t_locked, OXTTopStackGet());
	OXTOpenStacksRemove(t_locked);
	EXPECT_EQ(t_modeless, OXTTopStackGet());
	OXTOpenStacksRemove(t_modeless);
	EXPECT_EQ(t_palette, OXTTopStackGet());
}

TEST_F(openstacks, numbers)
{
	OXTStack *t_one = open(WM_TOP_LEVEL);
	OXTStack *t_two = open(WM_TOP_LEVEL);
	EXPECT_EQ(t_two, OXTOpenStacksGetNumber(1));
	EXPECT_EQ(t_one, OXTOpenStacksGetNumber(2));
	EXPECT_EQ(nullptr, OXTOpenStacksGetNumber(3));
	EXPECT_EQ(t_two, OXTOpenStacksGetNumber(0));
}

TEST_F(openstacks, raised_palettes)
{
	OXTStack *t_palette = open(WM_PALETTE);
	OXTStack *t_one = open(WM_TOP_LEVEL);
	OXTStack *t_other_palette = open(WM_PALETTE);
	OXTStack *t_two = open(WM_TOP_LEVEL);
#ifdef _WINDOWS
	// (Palettes are in front of the others all the time)
	expect_order({t_other_palette, t_palette, t_two, t_one});
#else
	expect_order({t_two, t_other_palette, t_one, t_palette});
#endif

	OXTOpenStacksRaisePalettes(t_two);
	expect_order({t_other_palette, t_palette, t_two, t_one});
	EXPECT_EQ(t_two, OXTTopStackGet());

	// Not for one of them
	OXTOpenStacksTop(t_one);
	OXTOpenStacksTop(t_two);
	OXTOpenStacksRaisePalettes(t_palette);
#ifndef _WINDOWS
	expect_order({t_two, t_one, t_other_palette, t_palette});
#endif

	OXTOpenStacksRaisePalettes(nil);
	expect_order({t_other_palette, t_palette, t_two, t_one});
}

TEST_F(openstacks, raised_palettes_with_nothing_else)
{
	OXTStack *t_one = open(WM_PALETTE);
	OXTOpenStacksRaisePalettes(nil);
	expect_order({t_one});

	OXTStack *t_two = open(WM_PALETTE);
	OXTOpenStacksRaisePalettes(nil);
	expect_order({t_two, t_one});
}

TEST_F(openstacks, active)
{
	// (Without windows there is nothing to hide)
	OXTOpenStacksSetActive(false);
	EXPECT_FALSE(OXTOpenStacksIsActive());
	OXTOpenStacksSetActive(true);
	EXPECT_TRUE(OXTOpenStacksIsActive());
	OXTOpenStacksSetActive(false);
	OXTOpenStacksInitialize();
	EXPECT_TRUE(OXTOpenStacksIsActive());
}
