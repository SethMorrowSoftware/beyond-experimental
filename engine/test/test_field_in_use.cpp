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
	OXTStack *m_stack = nil;
	OXTCard *m_card = nil;
	OXTField *m_one = nil;
	OXTField *m_two = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		m_stack = make_stack();
		m_card = make_card(m_stack, "c");
		m_one = make_field(OXTSTR("alpha beta alpha"));
		m_two = make_field(OXTSTR("beta gamma"));
	}

	void TearDown() override
	{
		delete m_one;
		delete m_two;
		delete m_card;
		delete m_stack;
		EngineWithObjects::TearDown();
	}

	OXTField *make_field(OXTStringRef p_text)
	{
		OXTField *t_field = new OXTField;
		t_field -> setparent(m_card);
		t_field -> settext(0, p_text, False);
		return t_field;
	}

	static bool find(OXTField *p_field, OXTStringRef p_text)
	{
		OXTExecContext ctxt(nil, nil, nil);
		return p_field -> find(ctxt, 0, FM_NORMAL, p_text, True) == True;
	}
};

} // namespace

TEST_F(field_in_use, none_at_the_start)
{
	EXPECT_EQ(nullptr, OXTField::getactive());
	EXPECT_EQ(nullptr, OXTField::getclicked());
	EXPECT_EQ(nullptr, OXTField::getfound());
	OXTField::forgetclicked();
	OXTField::forgetfound();
	EXPECT_FALSE(OXTField::takefound() . IsBound());

	// (Android starts the engine again in the same process)
	EXPECT_TRUE(find(m_one, OXTSTR("beta")));
	EXPECT_EQ(m_one, OXTField::getfound());
	OXTField::initializeinuse();
	EXPECT_EQ(nullptr, OXTField::getfound());
}

TEST_F(field_in_use, only_one_has_what_find_found)
{
	EXPECT_FALSE(find(m_one, OXTSTR("gamma")));
	EXPECT_EQ(nullptr, OXTField::getfound());
	EXPECT_TRUE(find(m_one, OXTSTR("beta")));
	EXPECT_EQ(m_one, OXTField::getfound());
	EXPECT_TRUE(find(m_two, OXTSTR("gamma")));
	EXPECT_EQ(m_two, OXTField::getfound());

	// Nothing is found in the first one any more: this says nothing about the other
	m_one -> clearfound();
	EXPECT_EQ(m_two, OXTField::getfound());
	m_two -> clearfound();
	EXPECT_EQ(nullptr, OXTField::getfound());

	EXPECT_TRUE(find(m_two, OXTSTR("beta")));
	OXTField::forgetfound();
	EXPECT_EQ(nullptr, OXTField::getfound());
}

TEST_F(field_in_use, one_that_is_deleted_is_not_found)
{
	EXPECT_TRUE(find(m_one, OXTSTR("beta")));
	remove(m_one);
	EXPECT_EQ(nullptr, OXTField::getfound());
	m_one = nil;
	OXTField::forgetfound();
	EXPECT_TRUE(find(m_two, OXTSTR("beta")));
	EXPECT_EQ(m_two, OXTField::getfound());
}

// find takes it away while it goes to the card
TEST_F(field_in_use, what_was_found_is_given_back)
{
	EXPECT_TRUE(find(m_one, OXTSTR("beta")));
	OXTFieldHandle t_found = OXTField::takefound();
	EXPECT_EQ(nullptr, OXTField::getfound());
	ASSERT_TRUE(t_found . IsValid());
	OXTField::givebackfound(t_found);
	EXPECT_EQ(m_one, OXTField::getfound());

	// A handler of the messages about the card finds something in another field: that is
	// forgotten
	t_found = OXTField::takefound();
	EXPECT_TRUE(find(m_two, OXTSTR("gamma")));
	OXTField::givebackfound(t_found);
	EXPECT_EQ(m_one, OXTField::getfound());
	m_two -> clearfound();
	EXPECT_EQ(m_one, OXTField::getfound());

	// In the same one: what it found last stays
	t_found = OXTField::takefound();
	EXPECT_TRUE(find(m_one, OXTSTR("alpha")));
	OXTField::givebackfound(t_found);
	EXPECT_EQ(m_one, OXTField::getfound());

	// It deletes the field
	t_found = OXTField::takefound();
	remove(m_one);
	m_one = nil;
	EXPECT_FALSE(t_found . IsValid());
	EXPECT_EQ(nullptr, OXTField::getfound());
}
