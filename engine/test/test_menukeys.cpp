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

#include "button.h"
#include "currentstacks.h"
#include "inputstate.h"
#include "lockmessages.h"
#include "menukeys.h"
#include "scriptresult.h"
#include "stacklst.h"

#include <algorithm>
#include <vector>

// The shortcuts of buttons and menus, and the letters of menus (menukeys.h). What scripts
// get of them is in tests/lcs/core/interface/menu-keys.livecodescript.

namespace
{

// The buttons that were pressed
std::vector<OXTButton *> s_pressed;

// One that says so (and does not wait to show it)
class PressedButton : public OXTButton
{
public:
	PressedButton()
	{
		flags &= ~F_AUTO_HILITE;
	}

	void setdisabled(bool p_disabled)
	{
		setflag(p_disabled, F_DISABLED);
	}

	Exec_stat handle(Handler_type p_type, OXTNameRef p_name, OXTParameter *p_params, OXTObject *p_pass_from) override
	{
		s_pressed . push_back(this);
		return ES_NORMAL;
	}
};

class menukeys : public EngineWithObjects
{
protected:
	OXTStack *m_one = nil;
	OXTStack *m_two = nil;
	std::vector<OXTButton *> m_buttons;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		OXTMenuKeysInitialize();
		OXTOpenStacksInitialize();
		ASSERT_TRUE(OXTScriptResultInitialize());
		m_one = make_stack_with_the_keys();
		m_two = make_stack_with_the_keys();
		OXTOpenStacksAdd(m_two);
		OXTOpenStacksAdd(m_one);
		OXTDefaultStackSetForGood(m_one);
		OXTInputSetModifiers(MS_CONTROL);
		s_pressed . clear();
	}

	void TearDown() override
	{
		OXTInputSetModifiers(0);
		for (OXTButton *t_button : m_buttons)
			delete t_button;
		OXTOpenStacksFinalize();
		OXTMenuKeysFinalize();
		OXTCurrentStacksForgetAll();
		delete m_two;
		delete m_one;
		OXTScriptResultFinalize();
		EngineWithObjects::TearDown();
	}

	// (On a Mac only the stack that has the keyboard uses its shortcuts)
	OXTStack *make_stack_with_the_keys(void)
	{
		OXTStack *t_stack = make_stack();
		t_stack -> setparent(OXTdispatcher);
		t_stack -> setstate(True, CS_KFOCUSED);
		return t_stack;
	}

	PressedButton *make_button(OXTStack *p_stack)
	{
		PressedButton *t_button = new PressedButton;
		t_button -> setparent(p_stack);
		m_buttons . push_back(t_button);
		return t_button;
	}

	// As the delete command does, and then it is gone from the memory
	void remove_button(OXTButton *p_button)
	{
		p_button -> removereferences();
		m_buttons . erase(std::find(m_buttons . begin(), m_buttons . end(), p_button));
		delete p_button;
	}

	// The button that a key presses, or nil
	static OXTButton *press(KeySym p_key)
	{
		s_pressed . clear();
		bool t_done = OXTMenuKeysDo(p_key);
		EXPECT_EQ(t_done ? 1u : 0u, s_pressed . size());
		return s_pressed . empty() ? nil : s_pressed[0];
	}
};

} // anonymous namespace

TEST_F(menukeys, begins_with_none)
{
	EXPECT_FALSE(OXTMenuKeysDo('a'));
	EXPECT_EQ(nullptr, OXTMenuLettersFind('a'));
	OXTButton *t_button = make_button(m_one);
	OXTMenuKeysRemove(t_button, m_one);
	OXTMenuKeysRemoveAll(t_button);
	OXTMenuLettersRemove(t_button);
	EXPECT_FALSE(OXTMenuKeysDo(0));
}

TEST_F(menukeys, the_first_counts)
{
	OXTButton *t_one = make_button(m_one);
	OXTButton *t_two = make_button(m_one);
	OXTMenuKeysAdd(t_one, m_one, 'a', MS_CONTROL);
	OXTMenuKeysAdd(t_two, m_one, 'b', MS_CONTROL);
	OXTMenuKeysAdd(t_two, m_one, 'a', MS_CONTROL);
	EXPECT_EQ(t_one, press('a'));
	EXPECT_EQ(t_two, press('b'));
	EXPECT_EQ(nullptr, press('c'));

	OXTMenuKeysRemove(t_one, m_one);
	EXPECT_EQ(t_two, press('a'));
}

TEST_F(menukeys, keys_that_are_down)
{
	OXTButton *t_control = make_button(m_one);
	OXTButton *t_shift = make_button(m_one);
	OXTMenuKeysAdd(t_control, m_one, 'a', MS_CONTROL);
	OXTMenuKeysAdd(t_shift, m_one, 'a', MS_CONTROL | MS_SHIFT);
	EXPECT_EQ(t_control, press('a'));
	EXPECT_EQ(t_control, press('A'));
	OXTInputSetModifiers(MS_CONTROL | MS_SHIFT);
	EXPECT_EQ(t_shift, press('A'));
	OXTInputSetModifiers(0);
	EXPECT_EQ(nullptr, press('a'));
	// Caps lock is no key of a shortcut
	OXTInputSetModifiers(MS_CONTROL | MS_CAPS_LOCK);
	EXPECT_EQ(t_control, press('a'));

	// The shift key does not count for a sign: another key gives it on each keyboard
	OXTMenuKeysAdd(t_control, m_one, '/', MS_CONTROL);
	OXTInputSetModifiers(MS_CONTROL | MS_SHIFT);
	EXPECT_EQ(t_control, press('/'));
}

TEST_F(menukeys, change)
{
	OXTButton *t_one = make_button(m_one);
	OXTButton *t_two = make_button(m_one);

	// It has none: this is one for its stack
	OXTMenuKeysChange(t_one, 'a', MS_CONTROL);
	EXPECT_EQ(t_one, press('a'));

	OXTMenuKeysAdd(t_two, m_one, 'b', MS_CONTROL);
	OXTMenuKeysAdd(t_one, m_one, 'c', MS_CONTROL);
	OXTMenuKeysChange(t_one, 'b', MS_CONTROL);
	EXPECT_EQ(nullptr, press('a'));
	EXPECT_EQ(t_one, press('b'));
	EXPECT_EQ(t_one, press('c'));

	OXTMenuKeysChange(t_one, 0, 0);
	EXPECT_EQ(t_two, press('b'));
	EXPECT_EQ(t_one, press('c'));
}

TEST_F(menukeys, of_a_stack)
{
	// (A button of a shared group has one in each stack that is open)
	OXTButton *t_button = make_button(m_one);
	OXTMenuKeysAdd(t_button, m_one, 'a', MS_CONTROL);
	OXTMenuKeysAdd(t_button, m_two, 'a', MS_CONTROL);
	OXTMenuKeysAdd(t_button, m_two, 'b', MS_CONTROL);

	// Not while the stack is closed
	OXTOpenStacksRemove(m_two);
	EXPECT_EQ(t_button, press('a'));
	EXPECT_EQ(nullptr, press('b'));
	OXTOpenStacksAdd(m_two);
	EXPECT_EQ(t_button, press('b'));

	// The first of this stack goes
	OXTMenuKeysRemove(t_button, m_two);
	EXPECT_EQ(t_button, press('b'));
	EXPECT_EQ(t_button, press('a'));
	OXTMenuKeysRemove(t_button, m_two);
	EXPECT_EQ(nullptr, press('b'));
	EXPECT_EQ(t_button, press('a'));
	OXTMenuKeysRemove(t_button, m_two);
	EXPECT_EQ(t_button, press('a'));

	OXTMenuKeysAdd(t_button, m_two, 'b', MS_CONTROL);
	OXTMenuKeysRemoveAll(t_button);
	EXPECT_EQ(nullptr, press('a'));
	EXPECT_EQ(nullptr, press('b'));
}

TEST_F(menukeys, no_stack_is_open)
{
	OXTButton *t_button = make_button(m_one);
	OXTMenuKeysAdd(t_button, m_one, 'a', MS_CONTROL);
	OXTOpenStacksRemove(m_one);
	OXTOpenStacksRemove(m_two);
	EXPECT_EQ(nullptr, press('a'));
}

// One that is disabled is found, and does nothing
TEST_F(menukeys, disabled_button)
{
	PressedButton *t_button = make_button(m_one);
	OXTMenuKeysAdd(t_button, m_one, 'a', MS_CONTROL);
	OXTMenuKeysAdd(make_button(m_one), m_one, 'a', MS_CONTROL);
	t_button -> setdisabled(true);
	EXPECT_TRUE(OXTMenuKeysDo('a'));
	EXPECT_TRUE(s_pressed . empty());
	t_button -> setdisabled(false);
	EXPECT_EQ(t_button, press('a'));
}

// What was left of a button that is gone was taken for one of the button that had its place in
// the memory then
TEST_F(menukeys, button_that_is_gone)
{
	OXTButton *t_other = make_button(m_one);
	for (int i = 0; i < 20; i++)
	{
		OXTButton *t_gone = make_button(m_two);
		OXTMenuKeysAdd(t_gone, m_two, 'a', MS_CONTROL);
		OXTMenuKeysChange(t_gone, 0, 0);
		remove_button(t_gone);
		EXPECT_EQ(nullptr, press('a'));

		OXTButton *t_new = make_button(m_one);
		OXTMenuKeysChange(t_new, 'a', MS_CONTROL);
		OXTOpenStacksRemove(m_two);
		EXPECT_EQ(t_new, press('a'));
		OXTOpenStacksAdd(m_two);
		OXTMenuKeysAdd(t_other, m_one, 'b', MS_CONTROL);
		EXPECT_EQ(t_other, press('b'));
		remove_button(t_new);
	}
}

TEST_F(menukeys, stack_that_is_gone)
{
	OXTStack *t_stack = make_stack_with_the_keys();
	OXTButton *t_button = make_button(m_one);
	OXTMenuKeysAdd(t_button, t_stack, 'a', MS_CONTROL);
	OXTMenuKeysAdd(t_button, m_one, 'b', MS_CONTROL);
	OXTOpenStacksAdd(t_stack);
	EXPECT_EQ(t_button, press('a'));
	OXTOpenStacksRemove(t_stack);
	delete t_stack;
	EXPECT_EQ(nullptr, press('a'));
	EXPECT_EQ(t_button, press('b'));

	// The place is free for another then
	OXTMenuKeysAdd(t_button, m_one, 'c', MS_CONTROL);
	EXPECT_EQ(t_button, press('b'));
	EXPECT_EQ(t_button, press('c'));
}

TEST_F(menukeys, letters)
{
	OXTButton *t_one = make_button(m_one);
	OXTButton *t_two = make_button(m_two);
	OXTMenuLettersAdd(t_two, 'f');
	EXPECT_EQ(t_two, OXTMenuLettersFind('f'));
	EXPECT_EQ(nullptr, OXTMenuLettersFind('g'));

	// That of the stack that is the furthest in front
	OXTMenuLettersAdd(t_one, 'f');
	EXPECT_EQ(t_one, OXTMenuLettersFind('f'));
	OXTOpenStacksTop(m_two);
	EXPECT_EQ(t_two, OXTMenuLettersFind('f'));

	// Not of a stack that is closed
	OXTOpenStacksRemove(m_two);
	EXPECT_EQ(t_one, OXTMenuLettersFind('f'));

	// Of one stack, the first
	OXTButton *t_three = make_button(m_one);
	OXTMenuLettersAdd(t_three, 'f');
	EXPECT_EQ(t_one, OXTMenuLettersFind('f'));

	// Nor of a button that is gone
	remove_button(t_one);
	EXPECT_EQ(t_three, OXTMenuLettersFind('f'));
	OXTMenuLettersRemove(t_three);
	EXPECT_EQ(nullptr, OXTMenuLettersFind('f'));
	OXTOpenStacksAdd(m_two);
	EXPECT_EQ(t_two, OXTMenuLettersFind('f'));
	OXTMenuLettersRemove(t_two);
	EXPECT_EQ(nullptr, OXTMenuLettersFind('f'));
}
