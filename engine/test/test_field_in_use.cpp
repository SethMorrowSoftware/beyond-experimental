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

#include "field.h"

// The field that has the selection, the one that was clicked last and the one with the text
// that find found (field.cpp). The first two come from the screen and the keyboard: they are
// in the script tests (tests/lcs/core/field/field-in-use.livecodescript), with what find does
// in a stack that is open.

namespace
{

class field_in_use : public EngineWithObjects
{
protected:
	MCStack *m_stack = nil;
	MCCard *m_card = nil;
	MCField *m_one = nil;
	MCField *m_two = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		m_stack = make_stack();
		m_card = make_card(m_stack, "c");
		m_one = make_field(MCSTR("alpha beta alpha"));
		m_two = make_field(MCSTR("beta gamma"));
	}

	void TearDown() override
	{
		delete m_one;
		delete m_two;
		delete m_card;
		delete m_stack;
		EngineWithObjects::TearDown();
	}

	MCField *make_field(MCStringRef p_text)
	{
		MCField *t_field = new MCField;
		t_field -> setparent(m_card);
		t_field -> settext(0, p_text, False);
		return t_field;
	}

	static bool find(MCField *p_field, MCStringRef p_text)
	{
		MCExecContext ctxt(nil, nil, nil);
		return p_field -> find(ctxt, 0, FM_NORMAL, p_text, True) == True;
	}
};

} // namespace

TEST_F(field_in_use, none_at_the_start)
{
	EXPECT_EQ(nullptr, MCField::getactive());
	EXPECT_EQ(nullptr, MCField::getclicked());
	EXPECT_EQ(nullptr, MCField::getfound());
	MCField::forgetclicked();
	MCField::forgetfound();
	EXPECT_FALSE(MCField::takefound() . IsBound());

	// (Android starts the engine again in the same process)
	EXPECT_TRUE(find(m_one, MCSTR("beta")));
	EXPECT_EQ(m_one, MCField::getfound());
	MCField::initializeinuse();
	EXPECT_EQ(nullptr, MCField::getfound());
}

TEST_F(field_in_use, only_one_has_what_find_found)
{
	EXPECT_FALSE(find(m_one, MCSTR("gamma")));
	EXPECT_EQ(nullptr, MCField::getfound());
	EXPECT_TRUE(find(m_one, MCSTR("beta")));
	EXPECT_EQ(m_one, MCField::getfound());
	EXPECT_TRUE(find(m_two, MCSTR("gamma")));
	EXPECT_EQ(m_two, MCField::getfound());

	// Nothing is found in the first one any more: this says nothing about the other
	m_one -> clearfound();
	EXPECT_EQ(m_two, MCField::getfound());
	m_two -> clearfound();
	EXPECT_EQ(nullptr, MCField::getfound());

	EXPECT_TRUE(find(m_two, MCSTR("beta")));
	MCField::forgetfound();
	EXPECT_EQ(nullptr, MCField::getfound());
}

TEST_F(field_in_use, one_that_is_deleted_is_not_found)
{
	EXPECT_TRUE(find(m_one, MCSTR("beta")));
	remove(m_one);
	EXPECT_EQ(nullptr, MCField::getfound());
	m_one = nil;
	MCField::forgetfound();
	EXPECT_TRUE(find(m_two, MCSTR("beta")));
	EXPECT_EQ(m_two, MCField::getfound());
}

// find takes it away while it goes to the card
TEST_F(field_in_use, what_was_found_is_given_back)
{
	EXPECT_TRUE(find(m_one, MCSTR("beta")));
	MCFieldHandle t_found = MCField::takefound();
	EXPECT_EQ(nullptr, MCField::getfound());
	ASSERT_TRUE(t_found . IsValid());
	MCField::givebackfound(t_found);
	EXPECT_EQ(m_one, MCField::getfound());

	// A handler of the messages about the card finds something in another field: that is
	// forgotten
	t_found = MCField::takefound();
	EXPECT_TRUE(find(m_two, MCSTR("gamma")));
	MCField::givebackfound(t_found);
	EXPECT_EQ(m_one, MCField::getfound());
	m_two -> clearfound();
	EXPECT_EQ(m_one, MCField::getfound());

	// In the same one: what it found last stays
	t_found = MCField::takefound();
	EXPECT_TRUE(find(m_one, MCSTR("alpha")));
	MCField::givebackfound(t_found);
	EXPECT_EQ(m_one, MCField::getfound());

	// It deletes the field
	t_found = MCField::takefound();
	remove(m_one);
	m_one = nil;
	EXPECT_FALSE(t_found . IsValid());
	EXPECT_EQ(nullptr, MCField::getfound());
}
