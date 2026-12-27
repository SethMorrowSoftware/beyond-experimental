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
#include "group.h"
#include "menustate.h"

// Which menu bar is in use, and whose menu is open (menustate.cpp). What stacks, menus and the
// keyboard make of it is in the script tests (tests/lcs/core/interface/menus.livecodescript).

namespace
{

class menustate : public EngineWithObjects
{
protected:
	MCGroup *m_one = nil;
	MCGroup *m_two = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		m_one = new MCGroup;
		m_two = new MCGroup;
	}

	void TearDown() override
	{
		if (m_one != nil)
			delete m_one;
		if (m_two != nil)
			delete m_two;
		EngineWithObjects::TearDown();
	}

	static void expect_menubars(MCGroup *p_menubar, MCGroup *p_default, MCGroup *p_in_use)
	{
		EXPECT_EQ(p_menubar, MCMenusGetMenubar());
		EXPECT_EQ(p_default, MCMenusGetDefaultMenubar());
		EXPECT_EQ(p_in_use, MCMenusGetMenubarInUse());
	}
};

} // namespace

TEST_F(menustate, nothing_at_the_start)
{
	expect_menubars(nil, nil, nil);
	EXPECT_FALSE(MCMenusAreLocked());
	EXPECT_EQ(nullptr, MCMenusGetMenuObject());

	MCMenusSetMenubar(m_one);
	MCMenusSetDefaultMenubar(m_two);
	MCMenusSetLocked(true);
	MCMenusSetMenuObject(m_one);
	expect_menubars(m_one, m_two, m_one);
	EXPECT_TRUE(MCMenusAreLocked());
	EXPECT_EQ(m_one, MCMenusGetMenuObject());

	// (Android starts the engine again in the same process)
	MCMenusInitialize();
	expect_menubars(nil, nil, nil);
	EXPECT_FALSE(MCMenusAreLocked());
	EXPECT_EQ(nullptr, MCMenusGetMenuObject());
}

TEST_F(menustate, menubar_in_use)
{
	EXPECT_FALSE(MCMenusIsMenubar(nil));
	EXPECT_FALSE(MCMenusIsMenubar(m_one));

	MCMenusSetDefaultMenubar(m_two);
	expect_menubars(nil, m_two, m_two);
	EXPECT_FALSE(MCMenusIsMenubar(nil));
	EXPECT_FALSE(MCMenusIsMenubar(m_one));
	EXPECT_TRUE(MCMenusIsMenubar(m_two));

	MCMenusSetMenubar(m_one);
	expect_menubars(m_one, m_two, m_one);
	EXPECT_TRUE(MCMenusIsMenubar(m_one));
	EXPECT_TRUE(MCMenusIsMenubar(m_two));

	MCMenusSetDefaultMenubar(nil);
	expect_menubars(m_one, nil, m_one);
	EXPECT_FALSE(MCMenusIsMenubar(nil));
}

TEST_F(menustate, first_one_becomes_the_default_one)
{
	EXPECT_EQ(nullptr, MCMenusTakeMenubarToShow());
	expect_menubars(nil, nil, nil);

	// (it only does when it is shown)
	MCMenusSetMenubar(m_one);
	expect_menubars(m_one, nil, m_one);
	EXPECT_EQ(m_one, MCMenusTakeMenubarToShow());
	expect_menubars(m_one, m_one, m_one);

	MCMenusSetMenubar(m_two);
	EXPECT_EQ(m_two, MCMenusTakeMenubarToShow());
	expect_menubars(m_two, m_one, m_two);

	MCMenusSetMenubar(nil);
	EXPECT_EQ(m_one, MCMenusTakeMenubarToShow());
	expect_menubars(nil, m_one, m_one);
}

TEST_F(menustate, group_that_is_deleted_is_no_menubar)
{
	MCMenusSetMenubar(m_one);
	MCMenusSetDefaultMenubar(m_two);
	delete m_one;
	m_one = nil;
	expect_menubars(nil, m_two, m_two);
	delete m_two;
	m_two = nil;
	expect_menubars(nil, nil, nil);
	EXPECT_EQ(nullptr, MCMenusTakeMenubarToShow());
}

// As the delete command does: the groups tell of it themselves
TEST_F(menustate, group_that_is_removed_is_no_menubar)
{
	MCMenusSetMenubar(m_one);
	MCMenusSetDefaultMenubar(m_one);
	m_two -> removereferences();
	expect_menubars(m_one, m_one, m_one);
	m_one -> removereferences();
	expect_menubars(nil, nil, nil);
}

// A button can be deleted in the message that comes before its menu opens. A menu made for it
// then would stay in the list of all menus, which is gone before the button is.
TEST_F(menustate, deleted_button_has_no_menu)
{
	MCExecContext ctxt;
	MCStack *t_stack = make_stack();
	MCButton *t_button = new MCButton;
	t_button -> setparent(t_stack);
	t_button -> SetText(ctxt, MCSTR("First\nSecond"));
	t_button -> SetStyle(ctxt, F_MENU);
	t_button -> setmenumode(WM_POPUP);
	remove(t_button);
	EXPECT_FALSE(t_button -> findmenu());
	EXPECT_EQ(nullptr, t_button -> getmenu());
	delete t_stack;
}

TEST_F(menustate, menu_object)
{
	MCButton *t_button = new MCButton;
	MCMenusSetMenuObject(t_button);
	EXPECT_EQ(t_button, MCMenusGetMenuObject());
	MCMenusForgetMenuObject(m_one);
	EXPECT_EQ(t_button, MCMenusGetMenuObject());
	MCMenusForgetMenuObject(t_button);
	EXPECT_EQ(nullptr, MCMenusGetMenuObject());

	MCMenusSetMenuObject(t_button);
	delete t_button;
	EXPECT_EQ(nullptr, MCMenusGetMenuObject());
	MCMenusSetMenuObject(m_one);
	EXPECT_EQ(m_one, MCMenusGetMenuObject());
	MCMenusSetMenuObject(nil);
	EXPECT_EQ(nullptr, MCMenusGetMenuObject());
}
