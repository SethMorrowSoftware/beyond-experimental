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
#include "card-host.h"
#include "control-host.h"
#include "exec.h"
#include "graphics_util.h"
#include "group.h"
#include "inputstate.h"
#include "lockmessages.h"
#include "oxttheme.h"
#include "scriptresult.h"
#include "sellst.h"
#include "toolstate.h"

// What cards, and the groups and buttons on them, ask of their stack and its window (card-host.h).
// The engine's own answers are in the script tests (cards, groups and menus in
// tests/lcs/core/interface); here a test gives its own.

namespace
{

class TestHost : public OXTCardHost
{
public:
	OXTStack *stack = nil;
	OXTCard *card = nil;
	int gone_to = 0;
	int stopped = 0;
	OXTStack *menu = nil;
	OXTRectangle button = {0, 0, 0, 0};
	Window_mode mode = WM_CLOSED;
	bool menu_goes = false;
	int containers = 0;
	OXTGroup *container_of = nil;
	bool can_contain = true;
	int2 x = 0;
	int2 y = 0;
	int cleared = 0;
	int closed = 0;
	OXTCard *forgotten = nil;

	void GoTo(OXTStack *p_stack, OXTCard *p_card) override
	{
		gone_to += 1;
		stack = p_stack;
		card = p_card;
		p_stack -> lookatcard(p_card);
	}

	void StopEditing(OXTStack *p_stack) override
	{
		stopped += 1;
		stack = p_stack;
	}

	void OpenMenu(OXTStack *p_menu, const OXTRectangle& p_button, Window_mode p_mode) override
	{
		menu = p_menu;
		button = p_button;
		mode = p_mode;
		if (menu_goes)
		{
			p_menu -> removereferences();
			p_menu -> scheduledelete(false);
		}
	}

	bool CreateNativeContainer(OXTGroup *p_group) override
	{
		containers += 1;
		container_of = p_group;
		return can_contain;
	}

#ifdef _MAC_DESKTOP
	OXTButton *system_menu = nil;
	int freed = 0;

	bool FindSystemMenu(OXTButton *p_button, bool p_just_for_accel) override
	{
		return true;
	}

	void OpenSystemMenu(OXTButton *p_button) override
	{
		system_menu = p_button;
	}

	void FreeSystemMenu(OXTButton *p_button) override
	{
		freed += 1;
	}
#endif

	void PointerMoved(OXTCard *p_card, int2 p_x, int2 p_y) override
	{
		card = p_card;
		x = p_x;
		y = p_y;
	}

	void ClearToolTip(void) override
	{
		cleared += 1;
	}

	void CloseToolTip(void) override
	{
		closed += 1;
	}

	void ForgetCard(OXTCard *p_card) override
	{
		forgotten = p_card;
	}
};

// It counts as open, so that it needs no font (a test has none)
class TestButton : public OXTButton
{
public:
	TestButton(void)
	{
		opened = 1;
		flags &= ~F_TRAVERSAL_ON;
	}

	~TestButton(void) override
	{
		opened = 0;
	}

	bool shows(void) const
	{
		return showsmenu();
	}
};

class card_host : public EngineWithObjects
{
protected:
	void SetUp() override
	{
		EngineWithObjects::SetUp();
		// (no script is told of what is made and done here)
		OXTMessagesSetLocked(true);
		m_stack = add_stack("Host");
		m_card = m_stack -> getcards();
		OXTCardSetHost(&m_host);
	}

	void TearDown() override
	{
		OXTEngineConnectCards();
		OXTMessagesSetLocked(false);
		EngineWithObjects::TearDown();
	}

	OXTStack *add_stack(const char *p_name)
	{
		OXTStack *t_stack = make_stack();
		t_stack -> setparent(OXTdispatcher);
		t_stack -> setname_cstring(p_name);
		t_stack -> appendcard(make_card(t_stack, "a"));
		OXTdispatcher -> appendstack(t_stack);
		return t_stack;
	}

	OXTCard *add_card(const char *p_name)
	{
		OXTCard *t_card = make_card(m_stack, p_name);
		m_stack -> appendcard(t_card);
		return t_card;
	}

	TestHost m_host;
	OXTStack *m_stack = nil;
	OXTCard *m_card = nil;
};

}

TEST_F(card_host, the_stack_goes_to_a_new_card)
{
	EXPECT_EQ(0, m_host . gone_to) << "the first card of a stack is the one that it is at";
	OXTCard *t_card = add_card("b");
	EXPECT_EQ(1, m_host . gone_to);
	EXPECT_EQ(m_stack, m_host . stack);
	EXPECT_EQ(t_card, m_host . card);
}

TEST_F(card_host, the_stack_goes_to_the_next_card_when_one_is_deleted)
{
	OXTCard *t_card = add_card("b");
	m_stack -> stoplooking();
	ASSERT_EQ(m_card, m_stack -> getcurcard());
	m_stack -> removecard(t_card);
	EXPECT_EQ(1, m_host . gone_to) << "it is not at that one";

	t_card = add_card("c");
	m_stack -> stoplooking();
	m_host . gone_to = 0;
	m_stack -> removecard(m_card);
	EXPECT_EQ(1, m_host . gone_to);
	EXPECT_EQ(t_card, m_host . card);
	EXPECT_EQ(t_card, m_stack -> getcurcard());
	EXPECT_EQ(t_card, m_stack -> getcards());
}

TEST_F(card_host, an_empty_card_takes_the_place_of_the_last_one)
{
	m_stack -> removecard(m_card);
	// (There is no next one but itself)
	EXPECT_EQ(2, m_host . gone_to);
	EXPECT_NE(m_card, m_host . card);
	EXPECT_EQ(m_host . card, m_stack -> getcards());
	EXPECT_EQ(m_stack, m_host . card -> getparent());
}

TEST_F(card_host, a_stack_leaves_the_group_that_is_edited)
{
	m_stack -> leaveedit();
	EXPECT_EQ(1, m_host . stopped);
	EXPECT_EQ(m_stack, m_host . stack);

	m_stack -> stopeditof(m_card);
	EXPECT_EQ(1, m_host . stopped) << "none is edited, that needs the card";
}

TEST_F(card_host, the_tooltip_knows_what_the_pointer_and_the_keys_do)
{
	// (somewhere else on the card)
	TestButton *t_button = new TestButton;
	t_button -> setparent(m_card);
	t_button -> setid(1001);
	t_button -> setrect({100, 100, 50, 20});
	m_stack -> appendcontrol(t_button);
	m_card -> newcontrol(t_button, False);

	m_card -> mfocus(12, 34);
	EXPECT_EQ(m_card, m_host . card);
	EXPECT_EQ(12, m_host . x);
	EXPECT_EQ(34, m_host . y);
	EXPECT_EQ(1, m_host . cleared) << "there is nothing with a tooltip there";
	m_card -> munfocus();
	EXPECT_EQ(2, m_host . cleared);
	EXPECT_EQ(0, m_host . closed);
	m_card -> kdown(OXTSTR("a"), 'a');
	EXPECT_EQ(1, m_host . closed);
	m_card -> mdown(Button1);
	EXPECT_EQ(2, m_host . closed);
}

TEST_F(card_host, the_stack_that_a_button_names_opens_as_its_menu)
{
	OXTStack *t_menu = add_stack("Menu");
	TestButton *t_button = new TestButton;
	t_button -> setparent(m_card);
	t_button -> setid(1001);
	t_button -> setrect(OXTRectangleMake(10, 20, 80, 30));
	m_stack -> appendcontrol(t_button);
	m_card -> newcontrol(t_button, False);
	OXTInputSetMouseStack(m_stack);
	{
		OXTExecContext ctxt(t_button, nil, nil);
		intenum_t t_style = F_MENU;
		t_button -> SetStyle(ctxt, t_style);
		t_button -> SetMenuMode(ctxt, WM_PULLDOWN);
		t_button -> SetMenuName(ctxt, t_menu -> getname());
	}

	t_button -> openmenu(False);
	EXPECT_EQ(t_menu, m_host . menu);
	EXPECT_EQ(WM_PULLDOWN, m_host . mode);
	EXPECT_EQ(80, m_host . button . width);
	EXPECT_EQ(30, m_host . button . height);
	EXPECT_TRUE(t_button -> shows());
	t_button -> closemenu(True, True);
	EXPECT_FALSE(t_button -> shows());

	// (A handler of what a stack gets that opens can delete it)
	m_host . menu_goes = true;
	t_button -> openmenu(False);
	EXPECT_FALSE(t_button -> shows());
	OXTInputSetMouseStack(nil);
}

// On the Mac and on Android a browser in a group is in a view of that group
TEST_F(card_host, a_group_gets_a_view_for_those_in_it)
{
	OXTGroup t_group;
	OXTNativeLayer *t_layer = nil;
	m_host . can_contain = false;
	EXPECT_FALSE(t_group . getNativeContainerLayer(t_layer));
	EXPECT_EQ(&t_group, m_host . container_of);
	m_host . can_contain = true;
	EXPECT_TRUE(t_group . getNativeContainerLayer(t_layer));
	EXPECT_EQ(2, m_host . containers);
	EXPECT_EQ(nullptr, t_layer) << "the host has not set one";
}

// The second click of the pointer tool on a card: it is what is selected, and no control has the
// keyboard any more
TEST_F(card_host, the_pointer_tool_selects_the_card_that_is_clicked_twice)
{
	class ControlHost : public OXTControlHost
	{
	public:
		OXTStack *stack = nil;
		OXTControl *control = nil;
		int asked = 0;

		void PutBack(OXTCard *p_card, OXTControl *p_control, uint2 p_layer, uint4 p_group) override {}
		bool Relayer(OXTCard *p_card, OXTControl *p_control, uint2 p_layer) override { return false; }
		void HoldPointer(OXTCard *p_card, OXTControl *p_control) override {}
		OXTScrollbar *CreateScrollbar(void) override { return nil; }
		void SetToolTip(OXTStringRef p_text) override {}

		void SetKeyFocus(OXTStack *p_stack, OXTControl *p_control) override
		{
			asked += 1;
			stack = p_stack;
			control = p_control;
		}
	};

	// A tool is for a stack that can be edited
	class EditedStack : public OXTStack
	{
	public:
		EditedStack(void) { mode = WM_TOP_LEVEL; }
		~EditedStack(void) override { mode = WM_CLOSED; }
	};

	ControlHost t_controls;
	OXTControlHost *t_before = OXTControlGetHost();
	OXTControlSetHost(&t_controls);
	ASSERT_TRUE(OXTScriptResultInitialize());
	OXTSelectedObjectsInitialize();
	OXTToolsInitialize();

	EditedStack *t_stack = new EditedStack;
	OXTCard *t_card = make_card(t_stack, "e");
	t_stack -> appendcard(t_card);

	// The browse tool only sends a message
	t_card -> doubleup(Button1);
	EXPECT_EQ(0, t_controls . asked);
	EXPECT_EQ(nullptr, OXTSelectedObjectsGetFirst());

	OXTToolsSetCurrent(T_POINTER);
	t_card -> doubleup(Button1);
	EXPECT_EQ(1, t_controls . asked);
	EXPECT_EQ(t_stack, t_controls . stack);
	EXPECT_EQ(nullptr, t_controls . control);
	EXPECT_EQ(t_card, OXTSelectedObjectsGetFirst());

	OXTToolsInitialize();
	OXTSelectedObjectsFinalize();
	delete t_stack;
	OXTScriptResultFinalize();
	OXTControlSetHost(t_before);
}

#ifdef _MAC_DESKTOP
namespace
{

class MacTheme : public OXTTheme
{
public:
	uint2 getthemeid() override { return LF_NATIVEMAC; }
	uint2 getthemefamilyid() override { return LF_MAC; }
};

}

TEST_F(card_host, macos_shows_the_lines_of_a_button)
{
	MacTheme t_theme;
	OXTThemeSetCurrent(&t_theme, LF_MAC);
	TestButton *t_button = new TestButton;
	t_button -> setparent(m_card);
	t_button -> setid(1001);
	m_stack -> appendcontrol(t_button);
	m_card -> newcontrol(t_button, False);
	OXTInputSetMouseStack(m_stack);
	{
		OXTExecContext ctxt(t_button, nil, nil);
		t_button -> SetStyle(ctxt, F_MENU);
		t_button -> SetMenuMode(ctxt, WM_POPUP);
	}
	t_button -> openmenu(False);
	EXPECT_EQ(t_button, m_host . system_menu);
	EXPECT_EQ(nullptr, m_host . menu) << "no stack is the menu";
	EXPECT_FALSE(t_button -> shows());
	m_host . freed = 0;
	t_button -> freemenu(True);
	EXPECT_EQ(1, m_host . freed);
	OXTInputSetMouseStack(nil);
	OXTThemeClear();
}
#endif
