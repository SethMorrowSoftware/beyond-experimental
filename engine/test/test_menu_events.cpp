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
struct OXTMenuLog
{
	int told = 0;
	bool gone = false;
	bool kept_meanwhile = true;
};

// Is deleted by the first event that it gets
class OXTMenuThatGoes : public OXTButton
{
public:
	explicit OXTMenuThatGoes(OXTMenuLog& x_log) : m_log(x_log) {}
	~OXTMenuThatGoes(void) override { m_log . gone = true; }

	Boolean mfocus(int2 x, int2 y) override { return goes(); }
	Boolean mdown(uint2 which) override { return goes(); }
	Boolean mup(uint2 which, bool p_release) override { return goes(); }
	Boolean doubledown(uint2 which) override { return goes(); }
	Boolean doubleup(uint2 which) override { return goes(); }
	Boolean kdown(OXTStringRef p_string, KeySym key) override { return goes(); }
	Boolean kup(OXTStringRef p_string, KeySym key) override { return goes(); }
	void closemenu(Boolean kfocus, Boolean disarm) override { goes(); }

private:
	Boolean goes(void)
	{
		m_log . told += 1;
		if (!isdeleted())
		{
			OXTdispatcher -> removemenu();
			removereferences();
			scheduledelete(false);
		}
		OXTDeletedObjectsDoDrain();
		if (m_log . gone)
			m_log . kept_meanwhile = false;
		return True;
	}

	OXTMenuLog& m_log;
};

class menu_events : public EngineWithObjects
{
protected:
	OXTStack *m_stack = nil;
	OXTCard *m_card = nil;
	OXTMenuLog m_log;
	bool m_in_wait = false;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		OXTMessagesSetLocked(true);
		OXTOpenStacksInitialize();
		m_stack = make_stack();
		m_card = make_card(m_stack, "a");
		m_stack -> appendcard(m_card);
		OXTDefaultStackSet(m_stack);
	}

	void TearDown() override
	{
		while (OXTEventQueueDispatch())
			;
		OXTDefaultStackSet(nil);
		if (m_stack != nil)
			delete m_stack;
		OXTOpenStacksFinalize();
		EngineWithObjects::TearDown();
	}

	// The menu opens in the wait that the engine is in, as when its button is clicked
	void open_menu(void)
	{
		OXTDeletedObjectsEnterWait(true);
		m_in_wait = true;
		m_log = OXTMenuLog();
		OXTButton *t_button = new OXTMenuThatGoes(m_log);
		t_button -> setparent(m_card);
		OXTdispatcher -> addmenu(t_button);
	}

	// The events that are waiting. What was deleted while something kept it is freed when the
	// wait is over
	void dispatch_all(void)
	{
		while (OXTEventQueueDispatch())
			;
		if (m_in_wait)
			OXTDeletedObjectsLeaveWait(true);
		m_in_wait = false;
	}

	void expect_kept_and_then_gone(const char *p_what, int p_told)
	{
		EXPECT_EQ(p_told, m_log . told) << p_what;
		EXPECT_TRUE(m_log . kept_meanwhile) << p_what << ": it was freed while it got the event";
		EXPECT_TRUE(m_log . gone) << p_what << ": it is still in memory after it";
		EXPECT_EQ(nullptr, OXTdispatcher -> getmenu()) << p_what;
	}
};

} // namespace

TEST_F(menu_events, a_menu_that_its_mouse_events_delete)
{
	OXTEventQueuePostMouseFocus(m_stack, 10, true);
	dispatch_all();

	open_menu();
	OXTEventQueuePostMousePosition(m_stack, 11, 0, 30, 40);
	dispatch_all();
	expect_kept_and_then_gone("moved", 1);

	open_menu();
	OXTEventQueuePostMousePress(m_stack, 12, 0, kOXTMousePressStateDown, 0);
	dispatch_all();
	expect_kept_and_then_gone("pressed", 1);

	open_menu();
	OXTEventQueuePostMousePress(m_stack, 13, 0, kOXTMousePressStateUp, 0);
	dispatch_all();
	expect_kept_and_then_gone("let go", 1);

	open_menu();
	OXTEventQueuePostMousePress(m_stack, 14, 0, kOXTMousePressStateRelease, 0);
	dispatch_all();
	expect_kept_and_then_gone("cancelled", 1);
}

// The mouse comes into a stack while a menu is open
TEST_F(menu_events, a_menu_that_is_deleted_as_the_mouse_comes_into_a_stack)
{
	open_menu();
	OXTEventQueuePostMouseFocus(m_stack, 10, true);
	dispatch_all();
	expect_kept_and_then_gone("came in", 1);
	EXPECT_EQ(m_stack, OXTInputGetMouseStack());
}

// A key that goes down and up in one event is told twice, the second time when it is deleted
TEST_F(menu_events, a_menu_that_its_keys_delete)
{
	open_menu();
	OXTEventQueuePostKeyPress(m_stack, 0, 'a', 'a', kOXTEventKeyStateDown);
	dispatch_all();
	expect_kept_and_then_gone("down", 1);

	open_menu();
	OXTEventQueuePostKeyPress(m_stack, 0, 'a', 'a', kOXTEventKeyStateUp);
	dispatch_all();
	expect_kept_and_then_gone("up", 1);

	open_menu();
	OXTEventQueuePostKeyPress(m_stack, 0, 'a', 'a', kOXTEventKeyStatePressed);
	dispatch_all();
	expect_kept_and_then_gone("down and up", 2);
}

// The events for a stack go when it is deleted, also those that an open menu would have got
TEST_F(menu_events, a_key_for_a_stack_that_is_deleted_since)
{
	open_menu();
	OXTStack *t_other = make_stack();
	OXTEventQueuePostKeyPress(t_other, MS_SHIFT, 'a', 'a', kOXTEventKeyStatePressed);
	OXTEventQueuePostMousePosition(t_other, 10, MS_SHIFT, 30, 40);
	delete t_other;
	dispatch_all();
	EXPECT_EQ(0, OXTInputGetModifiers());
	EXPECT_EQ(0, m_log . told);
	EXPECT_FALSE(m_log . gone);

	OXTObject *t_menu = OXTdispatcher -> getmenu();
	OXTdispatcher -> removemenu();
	delete t_menu;
}

// The menu that is open goes with a stack that is deleted when its button is in that stack, or
// when the stack is the menu. Any other stack leaves it as it is
TEST_F(menu_events, a_stack_that_is_deleted_while_a_menu_is_open)
{
	// (The first is the home stack, which can't be deleted)
	OXTStack *t_stacks[4];
	for (OXTStack*& r_stack : t_stacks)
	{
		r_stack = make_stack();
		if (OXTdispatcher -> gethome() == nil)
			r_stack -> setparent(OXTdispatcher);
		else
			r_stack -> setparent(OXTdispatcher -> gethome());
		r_stack -> appendcard(make_card(r_stack, "b"));
		OXTdispatcher -> appendstack(r_stack);
	}
	OXTButton *t_button = new OXTButton;
	t_button -> setparent(t_stacks[1] -> getcards());
	OXTdispatcher -> addmenu(t_button);

	ASSERT_TRUE(t_stacks[2] -> del(false));
	EXPECT_EQ(t_button, OXTdispatcher -> getmenu()) << "it has nothing to do with the menu";

	// (This one is the menu, as after "popup stack")
	OXTdispatcher -> removemenu();
	ASSERT_TRUE(OXTAttachedMenuOpen(t_button, t_stacks[3]));
	EXPECT_EQ(t_button, OXTdispatcher -> getmenu());
	EXPECT_EQ(t_button, OXTMenusGetMenuObject());
	ASSERT_TRUE(t_stacks[3] -> del(false));
	EXPECT_EQ(nullptr, OXTdispatcher -> getmenu());
	EXPECT_EQ(nullptr, OXTMenusGetMenuObject());
	EXPECT_FALSE(t_button -> getstate(CS_MENU_ATTACHED));

	// (And this one has the button)
	OXTdispatcher -> addmenu(t_button);
	ASSERT_TRUE(t_stacks[1] -> del(false));
	EXPECT_EQ(nullptr, OXTdispatcher -> getmenu());

	delete t_button;
	for (int i = 1; i < 4; i++)
		t_stacks[i] -> scheduledelete(false);
}

// All menus close when the window that they are over does: the button of the open one is told so
TEST_F(menu_events, a_menu_that_its_closing_deletes)
{
	open_menu();
	OXTMenusSetMenuObject(OXTdispatcher -> getmenu());
	OXTdispatcher -> closemenus();
	dispatch_all();
	expect_kept_and_then_gone("closed", 1);
	EXPECT_EQ(nullptr, OXTMenusGetMenuObject());

	// With no menu open there is nothing to close
	OXTdispatcher -> closemenus();
	EXPECT_EQ(1, m_log . told);
}

// Quitting deletes all, also the button of a menu that is open. The menus of the other
// buttons ask for that one as they go
TEST_F(menu_events, a_button_that_is_gone_has_no_menu)
{
	OXTButton *t_button = new OXTButton;
	t_button -> setparent(m_card);
	OXTdispatcher -> addmenu(t_button);
	EXPECT_EQ(t_button, OXTdispatcher -> getmenu());
	delete t_button;
	EXPECT_EQ(nullptr, OXTdispatcher -> getmenu());
}
