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
class OpenStack : public MCStack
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
		MCMessagesSetLocked(true);
		MCOpenStacksInitialize();
	}

	void TearDown() override
	{
		MCOpenStacksFinalize();
		MCCurrentStacksForgetAll();
		for (OpenStack *t_stack : m_stacks)
			delete t_stack;
		EngineWithObjects::TearDown();
	}

	OpenStack *open(Window_mode p_mode)
	{
		OpenStack *t_stack = new OpenStack(p_mode);
		t_stack -> setparent(MCdispatcher);
		m_stacks . push_back(t_stack);
		MCOpenStacksAdd(t_stack);
		return t_stack;
	}

	static void expect_order(std::vector<MCStack *> p_stacks)
	{
		ASSERT_EQ(p_stacks . size(), MCOpenStacksGetCount());
		for (uindex_t i = 0; i < p_stacks . size(); i++)
		{
			EXPECT_EQ(p_stacks[i], MCOpenStacksGet(i)) << i;
			EXPECT_TRUE(MCOpenStacksHas(p_stacks[i])) << i;
			EXPECT_EQ(p_stacks[i], MCOpenStacksGetAll()[i] . Get()) << i;
		}
		EXPECT_EQ(nullptr, MCOpenStacksGet(p_stacks . size()));
	}
};

} // anonymous namespace

TEST_F(openstacks, begins_with_none)
{
	expect_order({});
	EXPECT_EQ(nullptr, MCOpenStacksGetNumber(1));
	EXPECT_TRUE(MCOpenStacksIsActive());

	// (None of these needs one)
	MCOpenStacksTop(nil);
	MCOpenStacksRaisePalettes(nil);
	MCOpenStacksRestartIdle();
	MCOpenStacksPutOnBackdrop();
	MCOpenStacksPurgeFonts();
	MCOpenStacksReopenWindows();
	MCOpenStacksEnableForModal(nil, true);
	MCOpenStacksCloseAll();
}

TEST_F(openstacks, the_last_is_in_front)
{
	MCStack *t_one = open(WM_TOP_LEVEL);
	expect_order({t_one});
	MCStack *t_two = open(WM_TOP_LEVEL);
	MCStack *t_three = open(WM_TOP_LEVEL);
	expect_order({t_three, t_two, t_one});
	EXPECT_EQ(t_three, MCTopStackGet());

	MCOpenStacksTop(t_one);
	expect_order({t_one, t_three, t_two});
	EXPECT_EQ(t_one, MCTopStackGet());

	MCOpenStacksTop(t_one);
	expect_order({t_one, t_three, t_two});

	MCOpenStacksTop(t_three);
	expect_order({t_three, t_one, t_two});
}

TEST_F(openstacks, one_goes)
{
	MCStack *t_one = open(WM_TOP_LEVEL);
	MCStack *t_two = open(WM_TOP_LEVEL);
	MCStack *t_three = open(WM_TOP_LEVEL);

	MCOpenStacksRemove(t_two);
	expect_order({t_three, t_one});
	EXPECT_FALSE(MCOpenStacksHas(t_two));
	EXPECT_EQ(t_three, MCTopStackGet());

	MCOpenStacksRemove(t_three);
	expect_order({t_one});
	EXPECT_EQ(t_one, MCTopStackGet());

	// One that is not there changes nothing
	MCOpenStacksRemove(t_three);
	MCOpenStacksTop(t_two);
	expect_order({t_one});

	// The last one stays the top stack
	MCOpenStacksRemove(t_one);
	expect_order({});
	EXPECT_EQ(t_one, MCTopStackGet());
}

TEST_F(openstacks, top_stack_by_mode)
{
	MCStack *t_palette = open(WM_PALETTE);
	EXPECT_EQ(t_palette, MCTopStackGet());
	MCStack *t_modeless = open(WM_MODELESS);
	EXPECT_EQ(t_modeless, MCTopStackGet());
	MCStack *t_locked = open(WM_TOP_LEVEL_LOCKED);
	EXPECT_EQ(t_locked, MCTopStackGet());
	MCStack *t_open = open(WM_TOP_LEVEL);
	EXPECT_EQ(t_open, MCTopStackGet());

	MCOpenStacksTop(t_modeless);
	MCOpenStacksTop(t_palette);
	EXPECT_EQ(t_open, MCTopStackGet());

	MCOpenStacksRemove(t_open);
	EXPECT_EQ(t_locked, MCTopStackGet());
	MCOpenStacksRemove(t_locked);
	EXPECT_EQ(t_modeless, MCTopStackGet());
	MCOpenStacksRemove(t_modeless);
	EXPECT_EQ(t_palette, MCTopStackGet());
}

TEST_F(openstacks, numbers)
{
	MCStack *t_one = open(WM_TOP_LEVEL);
	MCStack *t_two = open(WM_TOP_LEVEL);
	EXPECT_EQ(t_two, MCOpenStacksGetNumber(1));
	EXPECT_EQ(t_one, MCOpenStacksGetNumber(2));
	EXPECT_EQ(nullptr, MCOpenStacksGetNumber(3));
	EXPECT_EQ(t_two, MCOpenStacksGetNumber(0));
}

TEST_F(openstacks, raised_palettes)
{
	MCStack *t_palette = open(WM_PALETTE);
	MCStack *t_one = open(WM_TOP_LEVEL);
	MCStack *t_other_palette = open(WM_PALETTE);
	MCStack *t_two = open(WM_TOP_LEVEL);
#ifdef _WINDOWS
	// (Palettes are in front of the others all the time)
	expect_order({t_other_palette, t_palette, t_two, t_one});
#else
	expect_order({t_two, t_other_palette, t_one, t_palette});
#endif

	MCOpenStacksRaisePalettes(t_two);
	expect_order({t_other_palette, t_palette, t_two, t_one});
	EXPECT_EQ(t_two, MCTopStackGet());

	// Not for one of them
	MCOpenStacksTop(t_one);
	MCOpenStacksTop(t_two);
	MCOpenStacksRaisePalettes(t_palette);
#ifndef _WINDOWS
	expect_order({t_two, t_one, t_other_palette, t_palette});
#endif

	MCOpenStacksRaisePalettes(nil);
	expect_order({t_other_palette, t_palette, t_two, t_one});
}

TEST_F(openstacks, raised_palettes_with_nothing_else)
{
	MCStack *t_one = open(WM_PALETTE);
	MCOpenStacksRaisePalettes(nil);
	expect_order({t_one});

	MCStack *t_two = open(WM_PALETTE);
	MCOpenStacksRaisePalettes(nil);
	expect_order({t_two, t_one});
}

TEST_F(openstacks, active)
{
	// (Without windows there is nothing to hide)
	MCOpenStacksSetActive(false);
	EXPECT_FALSE(MCOpenStacksIsActive());
	MCOpenStacksSetActive(true);
	EXPECT_TRUE(MCOpenStacksIsActive());
	MCOpenStacksSetActive(false);
	MCOpenStacksInitialize();
	EXPECT_TRUE(MCOpenStacksIsActive());
}
