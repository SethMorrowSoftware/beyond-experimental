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
#include "control-host.h"
#include "exec.h"
#include "field.h"
#include "lockmessages.h"
#include "scrolbar.h"
#include "undolst.h"

// What all controls ask of their card, their stack and the tooltip (control-host.h). The engine's
// own answers are in the script tests (undo, layers, focus, scrollbars and tooltips in tests/lcs/
// core/interface and field); here a test gives its own.

namespace
{

class TestHost : public MCControlHost
{
public:
	MCCard *card = nil;
	MCControl *control = nil;
	uint2 layer = 0;
	uint4 group = 0;
	bool can_relayer = true;
	int scrollbars = 0;
	int tooltips = 0;

	void PutBack(MCCard *p_card, MCControl *p_control, uint2 p_layer, uint4 p_group) override
	{
		card = p_card;
		control = p_control;
		layer = p_layer;
		group = p_group;
	}

	bool Relayer(MCCard *p_card, MCControl *p_control, uint2 p_layer) override
	{
		card = p_card;
		control = p_control;
		layer = p_layer;
		return can_relayer;
	}

	void HoldPointer(MCCard *p_card, MCControl *p_control) override
	{
		card = p_card;
		control = p_control;
	}

	void SetKeyFocus(MCStack *p_stack, MCControl *p_control) override
	{
		control = p_control;
	}

	MCScrollbar *CreateScrollbar(void) override
	{
		scrollbars += 1;
		return new MCScrollbar;
	}

	void SetToolTip(MCStringRef p_text) override
	{
		tooltips += 1;
	}
};

class control_host : public EngineWithObjects
{
protected:
	void SetUp() override
	{
		EngineWithObjects::SetUp();
		// (no script is told of what is made here)
		MCMessagesLocked t_locked;
		m_stack = make_stack();
		m_stack -> setparent(MCdispatcher);
		m_stack -> setname_cstring("Host");
		m_stack -> appendcard(make_card(m_stack, "a"));
		MCdispatcher -> appendstack(m_stack);
		m_card = m_stack -> getcards();
		m_button = new MCButton;
		add(m_button, 1001);
		m_field = new MCField;
		add(m_field, 1002);
		MCControlSetHost(&m_host);
	}

	void TearDown() override
	{
		MCEngineConnectControls();
		EngineWithObjects::TearDown();
	}

	void add(MCControl *p_control, uint32_t p_id)
	{
		p_control -> setparent(m_card);
		p_control -> setid(p_id);
		m_stack -> appendcontrol(p_control);
		m_card -> newcontrol(p_control, False);
	}

	TestHost m_host;
	MCStack *m_stack = nil;
	MCCard *m_card = nil;
	MCButton *m_button = nil;
	MCField *m_field = nil;
};

}

TEST_F(control_host, one_that_was_deleted_goes_back_to_where_it_was)
{
	Ustruct t_record(UT_DELETE);
	t_record . ud . place . layer = 2;
	t_record . ud . place . group = 77;
	m_button -> undo(&t_record);
	EXPECT_EQ(m_card, m_host . card);
	EXPECT_EQ(m_button, m_host . control);
	EXPECT_EQ(2, m_host . layer);
	EXPECT_EQ(77u, m_host . group);
	EXPECT_EQ(UT_REPLACE, t_record . type) << "the next undo deletes it again";
}

TEST_F(control_host, the_card_says_whether_a_control_goes_to_a_layer)
{
	EXPECT_TRUE(static_cast<MCObject *>(m_field) -> setlayer(m_card, 1));
	EXPECT_EQ(m_card, m_host . card);
	EXPECT_EQ(m_field, m_host . control);
	EXPECT_EQ(1, m_host . layer);

	m_host . can_relayer = false;
	EXPECT_FALSE(static_cast<MCObject *>(m_field) -> setlayer(m_card, 2));
	EXPECT_EQ(2, m_host . layer);
}

TEST_F(control_host, a_field_gets_a_scrollbar_once_it_has_one)
{
	MCExecContext ctxt(m_field, nil, nil);
	m_field -> SetVScrollbar(ctxt, true);
	EXPECT_EQ(1, m_host . scrollbars);
	m_field -> SetVScrollbar(ctxt, true);
	EXPECT_EQ(1, m_host . scrollbars) << "it has one";
	m_field -> SetHScrollbar(ctxt, true);
	EXPECT_EQ(2, m_host . scrollbars);
	m_field -> SetVScrollbar(ctxt, false);
	EXPECT_EQ(2, m_host . scrollbars);
	m_field -> SetVScrollbar(ctxt, true);
	EXPECT_EQ(3, m_host . scrollbars);
	EXPECT_FALSE(ctxt . HasError());
}

TEST_F(control_host, only_the_one_under_the_pointer_changes_the_tooltip)
{
	MCExecContext ctxt(m_button, nil, nil);
	m_button -> SetToolTip(ctxt, MCSTR("press"));
	EXPECT_EQ(0, m_host . tooltips);

	MCAutoStringRef t_text;
	m_button -> GetToolTip(ctxt, &t_text);
	EXPECT_TRUE(MCStringIsEqualTo(*t_text, MCSTR("press"), kMCStringOptionCompareExact));
}
