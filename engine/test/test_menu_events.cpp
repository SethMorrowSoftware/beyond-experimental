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

#include "attachedmenu.h"
#include "button.h"
#include "currentstacks.h"
#include "eventqueue.h"
#include "inputstate.h"
#include "lockmessages.h"
#include "menustate.h"
#include "stacklst.h"

// The events of the engine's own queue (eventqueue.cpp: the web and mobile engines) while a menu
// is open. One object gets them all then, the button of the menu, and a handler of what it is
// told can delete it. Menus with real handlers are in the script tests
// (tests/lcs/core/interface/menus-and-handlers.livecodescript).

namespace
{

// What an open menu's button is told, and what becomes of it
struct MCMenuLog
{
	int told = 0;
	bool gone = false;
	bool kept_meanwhile = true;
};

// Is deleted by the first event that it gets
class MCMenuThatGoes : public MCButton
{
public:
	explicit MCMenuThatGoes(MCMenuLog& x_log) : m_log(x_log) {}
	~MCMenuThatGoes(void) override { m_log . gone = true; }

	Boolean mfocus(int2 x, int2 y) override { return goes(); }
	Boolean mdown(uint2 which) override { return goes(); }
	Boolean mup(uint2 which, bool p_release) override { return goes(); }
	Boolean doubledown(uint2 which) override { return goes(); }
	Boolean doubleup(uint2 which) override { return goes(); }
	Boolean kdown(MCStringRef p_string, KeySym key) override { return goes(); }
	Boolean kup(MCStringRef p_string, KeySym key) override { return goes(); }
	void closemenu(Boolean kfocus, Boolean disarm) override { goes(); }

private:
	Boolean goes(void)
	{
		m_log . told += 1;
		if (!isdeleted())
		{
			MCdispatcher -> removemenu();
			removereferences();
			scheduledelete(false);
		}
		MCDeletedObjectsDoDrain();
		if (m_log . gone)
			m_log . kept_meanwhile = false;
		return True;
	}

	MCMenuLog& m_log;
};

class menu_events : public EngineWithObjects
{
protected:
	MCStack *m_stack = nil;
	MCCard *m_card = nil;
	MCMenuLog m_log;
	bool m_in_wait = false;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		MCMessagesSetLocked(true);
		MCOpenStacksInitialize();
		m_stack = make_stack();
		m_card = make_card(m_stack, "a");
		m_stack -> appendcard(m_card);
		MCDefaultStackSet(m_stack);
	}

	void TearDown() override
	{
		while (MCEventQueueDispatch())
			;
		MCDefaultStackSet(nil);
		if (m_stack != nil)
			delete m_stack;
		MCOpenStacksFinalize();
		EngineWithObjects::TearDown();
	}

	// The menu opens in the wait that the engine is in, as when its button is clicked
	void open_menu(void)
	{
		MCDeletedObjectsEnterWait(true);
		m_in_wait = true;
		m_log = MCMenuLog();
		MCButton *t_button = new MCMenuThatGoes(m_log);
		t_button -> setparent(m_card);
		MCdispatcher -> addmenu(t_button);
	}

	// The events that are waiting. What was deleted while something kept it is freed when the
	// wait is over
	void dispatch_all(void)
	{
		while (MCEventQueueDispatch())
			;
		if (m_in_wait)
			MCDeletedObjectsLeaveWait(true);
		m_in_wait = false;
	}

	void expect_kept_and_then_gone(const char *p_what, int p_told)
	{
		EXPECT_EQ(p_told, m_log . told) << p_what;
		EXPECT_TRUE(m_log . kept_meanwhile) << p_what << ": it was freed while it got the event";
		EXPECT_TRUE(m_log . gone) << p_what << ": it is still in memory after it";
		EXPECT_EQ(nullptr, MCdispatcher -> getmenu()) << p_what;
	}
};

} // namespace

TEST_F(menu_events, a_menu_that_its_mouse_events_delete)
{
	MCEventQueuePostMouseFocus(m_stack, 10, true);
	dispatch_all();

	open_menu();
	MCEventQueuePostMousePosition(m_stack, 11, 0, 30, 40);
	dispatch_all();
	expect_kept_and_then_gone("moved", 1);

	open_menu();
	MCEventQueuePostMousePress(m_stack, 12, 0, kMCMousePressStateDown, 0);
	dispatch_all();
	expect_kept_and_then_gone("pressed", 1);

	open_menu();
	MCEventQueuePostMousePress(m_stack, 13, 0, kMCMousePressStateUp, 0);
	dispatch_all();
	expect_kept_and_then_gone("let go", 1);

	open_menu();
	MCEventQueuePostMousePress(m_stack, 14, 0, kMCMousePressStateRelease, 0);
	dispatch_all();
	expect_kept_and_then_gone("cancelled", 1);
}

// The mouse comes into a stack while a menu is open
TEST_F(menu_events, a_menu_that_is_deleted_as_the_mouse_comes_into_a_stack)
{
	open_menu();
	MCEventQueuePostMouseFocus(m_stack, 10, true);
	dispatch_all();
	expect_kept_and_then_gone("came in", 1);
	EXPECT_EQ(m_stack, MCInputGetMouseStack());
}

// A key that goes down and up in one event is told twice, the second time when it is deleted
TEST_F(menu_events, a_menu_that_its_keys_delete)
{
	open_menu();
	MCEventQueuePostKeyPress(m_stack, 0, 'a', 'a', kMCEventKeyStateDown);
	dispatch_all();
	expect_kept_and_then_gone("down", 1);

	open_menu();
	MCEventQueuePostKeyPress(m_stack, 0, 'a', 'a', kMCEventKeyStateUp);
	dispatch_all();
	expect_kept_and_then_gone("up", 1);

	open_menu();
	MCEventQueuePostKeyPress(m_stack, 0, 'a', 'a', kMCEventKeyStatePressed);
	dispatch_all();
	expect_kept_and_then_gone("down and up", 2);
}

// The events for a stack go when it is deleted, also those that an open menu would have got
TEST_F(menu_events, a_key_for_a_stack_that_is_deleted_since)
{
	open_menu();
	MCStack *t_other = make_stack();
	MCEventQueuePostKeyPress(t_other, MS_SHIFT, 'a', 'a', kMCEventKeyStatePressed);
	MCEventQueuePostMousePosition(t_other, 10, MS_SHIFT, 30, 40);
	delete t_other;
	dispatch_all();
	EXPECT_EQ(0, MCInputGetModifiers());
	EXPECT_EQ(0, m_log . told);
	EXPECT_FALSE(m_log . gone);

	MCObject *t_menu = MCdispatcher -> getmenu();
	MCdispatcher -> removemenu();
	delete t_menu;
}

// The menu that is open goes with a stack that is deleted when its button is in that stack, or
// when the stack is the menu. Any other stack leaves it as it is
TEST_F(menu_events, a_stack_that_is_deleted_while_a_menu_is_open)
{
	// (The first is the home stack, which can't be deleted)
	MCStack *t_stacks[4];
	for (MCStack*& r_stack : t_stacks)
	{
		r_stack = make_stack();
		if (MCdispatcher -> gethome() == nil)
			r_stack -> setparent(MCdispatcher);
		else
			r_stack -> setparent(MCdispatcher -> gethome());
		r_stack -> appendcard(make_card(r_stack, "b"));
		MCdispatcher -> appendstack(r_stack);
	}
	MCButton *t_button = new MCButton;
	t_button -> setparent(t_stacks[1] -> getcards());
	MCdispatcher -> addmenu(t_button);

	ASSERT_TRUE(t_stacks[2] -> del(false));
	EXPECT_EQ(t_button, MCdispatcher -> getmenu()) << "it has nothing to do with the menu";

	// (This one is the menu, as after "popup stack")
	MCdispatcher -> removemenu();
	ASSERT_TRUE(MCAttachedMenuOpen(t_button, t_stacks[3]));
	EXPECT_EQ(t_button, MCdispatcher -> getmenu());
	EXPECT_EQ(t_button, MCMenusGetMenuObject());
	ASSERT_TRUE(t_stacks[3] -> del(false));
	EXPECT_EQ(nullptr, MCdispatcher -> getmenu());
	EXPECT_EQ(nullptr, MCMenusGetMenuObject());
	EXPECT_FALSE(t_button -> getstate(CS_MENU_ATTACHED));

	// (And this one has the button)
	MCdispatcher -> addmenu(t_button);
	ASSERT_TRUE(t_stacks[1] -> del(false));
	EXPECT_EQ(nullptr, MCdispatcher -> getmenu());

	delete t_button;
	for (int i = 1; i < 4; i++)
		t_stacks[i] -> scheduledelete(false);
}

// All menus close when the window that they are over does: the button of the open one is told so
TEST_F(menu_events, a_menu_that_its_closing_deletes)
{
	open_menu();
	MCMenusSetMenuObject(MCdispatcher -> getmenu());
	MCdispatcher -> closemenus();
	dispatch_all();
	expect_kept_and_then_gone("closed", 1);
	EXPECT_EQ(nullptr, MCMenusGetMenuObject());

	// With no menu open there is nothing to close
	MCdispatcher -> closemenus();
	EXPECT_EQ(1, m_log . told);
}

// Quitting deletes all, also the button of a menu that is open. The menus of the other
// buttons ask for that one as they go
TEST_F(menu_events, a_button_that_is_gone_has_no_menu)
{
	MCButton *t_button = new MCButton;
	t_button -> setparent(m_card);
	MCdispatcher -> addmenu(t_button);
	EXPECT_EQ(t_button, MCdispatcher -> getmenu());
	delete t_button;
	EXPECT_EQ(nullptr, MCdispatcher -> getmenu());
}
