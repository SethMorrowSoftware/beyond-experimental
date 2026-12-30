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

#include "exec.h"
#include "field.h"
#include "field-host.h"
#include "lockmessages.h"

// What a field asks of the rest of the engine besides what all controls do (field-host.h). The
// engine's own answers are in the script tests (tests/lcs/core/field and tests/screen); here a
// test gives its own.

namespace
{

class TestHost : public MCFieldHost
{
public:
	int pastes = 0;
	int beams = 0;
	bool beam = false;
	int input_methods = 0;
	bool input_method = false;
	int cleared = 0;
	MCStack *stack = nil;
	MCCard *card = nil;

	void Paste(void) override
	{
		pastes += 1;
	}

	void KeepImage(MCImage *p_image, MCField *p_field) override
	{
	}

	void DrawImage(MCImage *p_image, MCDC *p_dc, int2 p_x, int2 p_y) override
	{
	}

	void SetCursor(MCStack *p_stack, MCCursorRef p_cursor) override
	{
		stack = p_stack;
	}

	void SetIBeam(MCStack *p_stack, bool p_over_text) override
	{
		beams += 1;
		stack = p_stack;
		beam = p_over_text;
	}

	void SetInputMethod(MCStack *p_stack, bool p_active) override
	{
		input_methods += 1;
		stack = p_stack;
		input_method = p_active;
	}

	void ClearInputMethod(MCStack *p_stack) override
	{
		cleared += 1;
		stack = p_stack;
	}

	void ClearKeyFocus(MCCard *p_card) override
	{
		card = p_card;
	}
};

class field_host : public EngineWithObjects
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
		m_field = new MCField;
		m_field -> setparent(m_stack -> getcards());
		m_field -> setid(1001);
		m_stack -> appendcontrol(m_field);
		m_stack -> getcards() -> newcontrol(m_field, False);
		MCFieldSetHost(&m_host);
	}

	void TearDown() override
	{
		MCEngineConnectFields();
		EngineWithObjects::TearDown();
	}

	TestHost m_host;
	MCStack *m_stack = nil;
	MCField *m_field = nil;
};

}

TEST_F(field_host, the_keys_that_paste_leave_it_to_the_engine)
{
	m_field -> fpaste(FT_PASTE, kMCEmptyString, 0);
	EXPECT_EQ(1, m_host . pastes);
}

TEST_F(field_host, a_field_that_is_locked_while_it_has_the_keyboard_needs_no_input_method)
{
	MCExecContext ctxt(m_field, nil, nil);

	// Not one without the keyboard
	m_field -> SetLockText(ctxt, true);
	m_field -> SetLockText(ctxt, false);
	EXPECT_EQ(0, m_host . input_methods);

	m_field -> setstate(True, CS_KFOCUSED);
	m_field -> SetLockText(ctxt, true);
	EXPECT_EQ(1, m_host . input_methods);
	EXPECT_EQ(m_stack, m_host . stack);
	EXPECT_FALSE(m_host . input_method);
	m_field -> SetLockText(ctxt, true);
	EXPECT_EQ(1, m_host . input_methods) << "nothing changed";
	m_field -> SetLockText(ctxt, false);
	EXPECT_EQ(2, m_host . input_methods);
	EXPECT_TRUE(m_host . input_method);
	EXPECT_EQ(nullptr, m_host . card) << "it keeps the keyboard";
	m_field -> setstate(False, CS_KFOCUSED);
}

TEST_F(field_host, a_field_that_is_out_of_the_tab_order_gives_the_keyboard_up)
{
	MCExecContext ctxt(m_field, nil, nil);
	m_field -> setstate(True, CS_KFOCUSED);
	m_field -> SetTraversalOn(ctxt, false);
	EXPECT_EQ(m_stack -> getcards(), m_host . card);
	m_field -> setstate(False, CS_KFOCUSED);

	m_host . card = nil;
	m_field -> SetTraversalOn(ctxt, true);
	EXPECT_EQ(nullptr, m_host . card);
}

TEST_F(field_host, the_beam_goes_when_the_text_can_no_longer_be_edited)
{
	MCExecContext ctxt(m_field, nil, nil);
	m_field -> setstate(True, CS_IBEAM);
	m_field -> SetLockText(ctxt, true);
	EXPECT_EQ(1, m_host . beams);
	EXPECT_FALSE(m_host . beam);
	EXPECT_EQ(m_stack, m_host . stack);
	EXPECT_FALSE(m_field -> getstate(CS_IBEAM));
	m_field -> SetLockText(ctxt, false);
	EXPECT_EQ(1, m_host . beams) << "it comes back when the pointer moves";
}

TEST_F(field_host, what_an_input_method_has_begun_is_given_up_only_when_the_field_says_so)
{
	// (nothing has begun)
	m_field -> stopcomposition(False, True);
	EXPECT_EQ(0, m_host . cleared);

	// The input method has ended it itself
	m_field -> startcomposition();
	m_field -> stopcomposition(False, False);
	EXPECT_EQ(0, m_host . cleared);

	// The field has: it loses the keyboard, or the caret goes elsewhere
	m_field -> startcomposition();
	m_field -> stopcomposition(False, True);
	EXPECT_EQ(1, m_host . cleared);
	EXPECT_EQ(m_stack, m_host . stack);
	m_field -> stopcomposition(False, True);
	EXPECT_EQ(1, m_host . cleared);
}
