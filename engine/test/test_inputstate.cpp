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

#include "eventqueue.h"
#include "inputstate.h"
#include "lockmessages.h"
#include "stacklst.h"
#include "tooltip.h"
#include "currentstacks.h"

// The mouse and the modifier keys as the objects are told of them (inputstate.cpp), and what
// the events of the engine's own queue make of them (eventqueue.cpp: the web and mobile
// engines). The stacks here have no window: no object is told of anything. That is in the
// script tests (tests/lcs/core/interface/mouse-and-keys.livecodescript).

namespace
{

class inputstate : public EngineWithObjects
{
protected:
	MCStack *m_one = nil;
	MCStack *m_two = nil;
	MCCard *m_card_one = nil;
	MCCard *m_card_two = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		MCMessagesSetLocked(true);
		// (Asked for the menu that has a key)
		MCOpenStacksInitialize();
		m_one = make_stack();
		m_card_one = make_card(m_one, "a");
		m_one -> appendcard(m_card_one);
		m_two = make_stack();
		m_card_two = make_card(m_two, "b");
		m_two -> appendcard(m_card_two);
		MCDefaultStackSet(m_one);
	}

	void TearDown() override
	{
		while (MCEventQueueDispatch())
			;
		MCDefaultStackSet(nil);
		if (m_one != nil)
			delete m_one;
		if (m_two != nil)
			delete m_two;
		MCOpenStacksFinalize();
		EngineWithObjects::TearDown();
	}

	static void dispatch_all(void)
	{
		while (MCEventQueueDispatch())
			;
	}

	static void expect_mouse(MCStack *p_stack, int p_x, int p_y)
	{
		EXPECT_EQ(p_stack, MCInputGetMouseStack());
		EXPECT_EQ(p_x, MCInputGetMouseX());
		EXPECT_EQ(p_y, MCInputGetMouseY());
	}

	static void expect_click(MCStack *p_stack, int p_x, int p_y)
	{
		EXPECT_EQ(p_stack, MCInputGetClickStack());
		EXPECT_EQ(p_x, MCInputGetClickX());
		EXPECT_EQ(p_y, MCInputGetClickY());
	}
};

} // namespace

TEST_F(inputstate, nothing_at_the_start)
{
	expect_mouse(nil, 0, 0);
	expect_click(nil, 0, 0);
	EXPECT_EQ(0, MCInputGetButtons());
	EXPECT_EQ(0, MCInputGetModifiers());
	EXPECT_EQ(0u, MCInputGetEventTime());

	MCInputSetMouseStack(m_one);
	MCInputSetMouseLoc(3, 4);
	MCInputSetClickStack(m_two);
	MCInputSetClickLoc(-5, 6);
	EXPECT_FALSE(MCInputIsTripleClick());
	MCInputSetTripleClick(true);
	EXPECT_TRUE(MCInputIsTripleClick());
	MCInputSetButtons(3);
	MCInputSetModifiers(MS_SHIFT | MS_CONTROL);
	MCInputSetEventTime(700);
	expect_mouse(m_one, 3, 4);
	expect_click(m_two, -5, 6);
	EXPECT_EQ(3, MCInputGetButtons());
	EXPECT_EQ(MS_SHIFT | MS_CONTROL, MCInputGetModifiers());
	EXPECT_EQ(700u, MCInputGetEventTime());

	// (Android starts the engine again in the same process)
	MCInputInitialize();
	expect_mouse(nil, 0, 0);
	expect_click(nil, 0, 0);
	EXPECT_FALSE(MCInputIsTripleClick());
	EXPECT_EQ(0, MCInputGetButtons());
	EXPECT_EQ(0, MCInputGetModifiers());
	EXPECT_EQ(0u, MCInputGetEventTime());
}

TEST_F(inputstate, buttons_go_down_and_up)
{
	MCInputAddButtons(1);
	MCInputAddButtons(4);
	EXPECT_EQ(5, MCInputGetButtons());
	MCInputAddButtons(4);
	EXPECT_EQ(5, MCInputGetButtons());
	MCInputRemoveButtons(1);
	EXPECT_EQ(4, MCInputGetButtons());
	MCInputRemoveButtons(2);
	EXPECT_EQ(4, MCInputGetButtons());
	MCInputSetButtons(2);
	EXPECT_EQ(2, MCInputGetButtons());
	MCInputRemoveButtons(2);
	EXPECT_EQ(0, MCInputGetButtons());
}

TEST_F(inputstate, stack_that_is_deleted_is_no_stack)
{
	MCInputSetMouseStack(m_one);
	MCInputSetMouseLoc(3, 4);
	MCInputSetClickStack(m_one);
	MCInputSetClickLoc(5, 6);
	MCDefaultStackSet(m_two);
	delete m_one;
	m_one = nil;
	expect_mouse(nil, 3, 4);
	expect_click(nil, 5, 6);

	MCInputSetMouseStack(m_two);
	MCInputSetClickStack(m_two);
	expect_mouse(m_two, 3, 4);
	expect_click(m_two, 5, 6);
	MCInputSetMouseStack(nil);
	expect_mouse(nil, 3, 4);
	expect_click(m_two, 5, 6);
}

TEST_F(inputstate, events_of_the_queue)
{
	MCEventQueuePostMouseFocus(m_one, 10, true);
	MCEventQueuePostMousePosition(m_one, 11, MS_SHIFT, 30, 40);
	dispatch_all();
	expect_mouse(m_one, 30, 40);
	expect_click(nil, 0, 0);
	EXPECT_EQ(MS_SHIFT, MCInputGetModifiers());
	EXPECT_EQ(11u, MCInputGetEventTime());

	MCEventQueuePostMousePress(m_one, 12, MS_CONTROL, kMCMousePressStateDown, 0);
	MCEventQueuePostMousePress(m_one, 13, MS_CONTROL, kMCMousePressStateDown, 2);
	dispatch_all();
	expect_click(m_one, 30, 40);
	EXPECT_EQ(5, MCInputGetButtons());
	EXPECT_EQ(MS_CONTROL, MCInputGetModifiers());
	EXPECT_EQ(13u, MCInputGetEventTime());

	MCEventQueuePostMousePosition(m_one, 14, 0, 50, 60);
	MCEventQueuePostMousePress(m_one, 15, 0, kMCMousePressStateUp, 0);
	dispatch_all();
	expect_mouse(m_one, 50, 60);
	expect_click(m_one, 30, 40);
	EXPECT_EQ(4, MCInputGetButtons());
	EXPECT_EQ(0, MCInputGetModifiers());
	EXPECT_EQ(15u, MCInputGetEventTime());

	MCEventQueuePostMouseWheel(m_one, 16, MS_SHIFT, 0, 1);
	dispatch_all();
	EXPECT_EQ(MS_SHIFT, MCInputGetModifiers());
	EXPECT_EQ(16u, MCInputGetEventTime());

	MCEventQueuePostMouseFocus(m_one, 17, false);
	dispatch_all();
	expect_mouse(nil, 50, 60);
	expect_click(m_one, 30, 40);
}

// An event that is for another stack than the one with the mouse says nothing
TEST_F(inputstate, events_for_a_stack_without_the_mouse)
{
	MCEventQueuePostMouseFocus(m_one, 10, true);
	MCEventQueuePostMousePosition(m_one, 11, 0, 30, 40);
	MCEventQueuePostMousePosition(m_two, 12, MS_SHIFT, 1, 2);
	MCEventQueuePostMousePress(m_two, 13, MS_SHIFT, kMCMousePressStateDown, 0);
	MCEventQueuePostMouseWheel(m_two, 14, MS_SHIFT, 0, 1);
	MCEventQueuePostMouseFocus(m_two, 15, false);
	dispatch_all();
	expect_mouse(m_one, 30, 40);
	expect_click(nil, 0, 0);
	EXPECT_EQ(0, MCInputGetButtons());
	EXPECT_EQ(0, MCInputGetModifiers());
	EXPECT_EQ(11u, MCInputGetEventTime());

	MCEventQueuePostMouseFocus(m_two, 16, true);
	dispatch_all();
	expect_mouse(m_two, 30, 40);

	// The events of a stack that is deleted go with it
	MCEventQueuePostMouseFocus(m_one, 17, true);
	MCEventQueuePostMousePosition(m_one, 18, 0, 5, 6);
	MCDefaultStackSet(m_two);
	delete m_one;
	m_one = nil;
	dispatch_all();
	expect_mouse(m_two, 30, 40);
}

// the mouseClick takes a click from the queue, with all that comes before it
TEST_F(inputstate, click_from_the_queue)
{
	EXPECT_FALSE(MCEventQueueGetMouseClick(0));
	MCEventQueuePostMouseFocus(m_one, 10, true);
	MCEventQueuePostMousePosition(m_one, 11, 0, 30, 40);
	dispatch_all();

	MCEventQueuePostMousePress(m_one, 12, 0, kMCMousePressStateDown, 0);
	EXPECT_FALSE(MCEventQueueGetMouseClick(0));
	MCEventQueuePostMousePress(m_one, 13, MS_SHIFT, kMCMousePressStateUp, 0);
	EXPECT_TRUE(MCEventQueueGetMouseClick(0));
	EXPECT_FALSE(MCEventQueueGetMouseClick(0));
	expect_click(m_one, 30, 40);
	EXPECT_EQ(MS_SHIFT, MCInputGetModifiers());

	// The mouse has moved before the click: it was clicked there
	MCEventQueuePostMousePosition(m_one, 14, 0, 70, 80);
	MCEventQueuePostMousePress(m_one, 15, 0, kMCMousePressStateDown, 0);
	MCEventQueuePostMousePress(m_one, 16, 0, kMCMousePressStateUp, 0);
	EXPECT_TRUE(MCEventQueueGetMouseClick(0));
	expect_click(m_one, 70, 80);
	expect_mouse(m_one, 30, 40);
	EXPECT_FALSE(MCEventQueueDispatch());
}

// A script that only waits for the mouseClick is told of no event: the one that says that the
// mouse has come into the stack is in the queue still
TEST_F(inputstate, click_from_the_queue_before_the_mouse_is_in_a_stack)
{
	MCEventQueuePostMouseFocus(m_two, 10, true);
	MCEventQueuePostMousePosition(m_two, 11, 0, 30, 40);
	MCEventQueuePostMousePress(m_two, 12, 0, kMCMousePressStateDown, 0);
	MCEventQueuePostMousePress(m_two, 13, 0, kMCMousePressStateUp, 0);
	EXPECT_TRUE(MCEventQueueGetMouseClick(0));
	expect_click(m_two, 30, 40);
	EXPECT_EQ(nullptr, MCInputGetMouseStack());
}

// A field selects by lines after the third of three quick clicks
TEST_F(inputstate, third_click_of_a_quick_three)
{
	// (the queue counts on: what comes after the third is no third one)
	const bool t_expected[] = { false, false, true, false, false, false };
	const uint4 t_long_ago = 100000;

	MCEventQueuePostMouseFocus(m_one, t_long_ago, true);
	MCEventQueuePostMousePosition(m_one, t_long_ago, 0, 30, 40);
	for (uint4 i = 0; i < 6; i++)
	{
		MCEventQueuePostMousePress(m_one, t_long_ago + 1 + i * 20, 0, kMCMousePressStateDown, 0);
		dispatch_all();
		EXPECT_EQ(t_expected[i], MCInputIsTripleClick()) << "click " << i + 1;
		MCEventQueuePostMousePress(m_one, t_long_ago + 11 + i * 20, 0, kMCMousePressStateUp, 0);
		dispatch_all();
		EXPECT_EQ(t_expected[i], MCInputIsTripleClick()) << "after click " << i + 1;
	}

	// One that comes late is a first one
	MCEventQueuePostMousePress(m_one, t_long_ago + 50000, 0, kMCMousePressStateDown, 0);
	dispatch_all();
	EXPECT_FALSE(MCInputIsTripleClick());
	MCEventQueuePostMousePress(m_one, t_long_ago + 50001, 0, kMCMousePressStateUp, 0);
	dispatch_all();
}
