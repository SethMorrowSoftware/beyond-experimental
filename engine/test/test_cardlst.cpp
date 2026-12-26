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

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "cardlst.h"
#include "dispatch.h"
#include "globals.h"
#include "mcerror.h"
#include "osspec.h"
#include "stack.h"
#include "system.h"
#include "templateobjects.h"
#include "uidc.h"
#include "undolst.h"

#include <string>

// The cards that were visited and those that were pushed (cardlst.cpp). What go and pop do
// with them is in the script tests (tests/lcs/core/interface/recent-cards.livecodescript).

namespace
{

class cardlst : public ::testing::Test
{
protected:
	MCStack *m_stack = nil;
	MCCard *m_cards[4] = {};

	void SetUp() override
	{
		ASSERT_TRUE(MCInitialize());
		if (MCsystem == nil)
			MCS_preinit();
		X_clear_globals();
		MCundos = new MCUndolist;
		MCeerror = new MCError;
		MCperror = new MCError;
		MCscreen = new MCUIDC;
		MCDeletedObjectsSetup();
		MCdispatcher = new MCDispatch;
		MCTemplatesOpen();

		m_stack = make_stack();
		for (size_t i = 0; i < 4; i++)
			m_cards[i] = make_card(m_stack, "abcd" + i);
	}

	void TearDown() override
	{
		for (MCCard *t_card : m_cards)
			delete t_card;
		delete m_stack;
		MCTemplatesClose();
		delete MCdispatcher;
		MCdispatcher = nil;
		MCDeletedObjectsTeardown();
		MCRecentCardsFinalize();
		delete MCscreen;
		MCscreen = nil;
		delete MCperror;
		MCperror = nil;
		delete MCeerror;
		MCeerror = nil;
		delete MCundos;
		MCundos = nil;
		MCFinalize();
	}

	static MCStack *make_stack(void)
	{
		return new MCStack;
	}

	// With a name of one letter
	static MCCard *make_card(MCStack *p_stack, const char *p_name)
	{
		MCCard *t_card = new MCCard;
		t_card -> setparent(p_stack);
		MCNewAutoNameRef t_name;
		/* UNCHECKED */ MCNameCreateWithNativeChars((const char_t *)p_name, 1, &t_name);
		t_card -> setname(*t_name);
		return t_card;
	}

	static void remove(MCObject *p_object)
	{
		p_object -> removereferences();
		p_object -> scheduledelete(false);
	}

	// The names of the recent cards of a stack, or of all
	static std::string recent(MCStack *p_stack = nil)
	{
		MCExecContext ctxt(nil, nil, nil);
		MCAutoStringRef t_names;
		if (!MCRecentCardsCopyList(ctxt, p_stack, P_SHORT_NAME, &t_names))
			return "(error)";
		std::string t_result;
		for (uindex_t i = 0; i < MCStringGetLength(*t_names); i++)
			if (MCStringGetCharAtIndex(*t_names, i) != '\n')
				t_result += char(MCStringGetCharAtIndex(*t_names, i));
		return t_result;
	}
};

} // namespace

TEST_F(cardlst, none_at_the_start)
{
	EXPECT_EQ("", recent());
	EXPECT_EQ(nullptr, MCRecentCardsGetPrevious());
	EXPECT_EQ(nullptr, MCPushedCardsPop());
	EXPECT_FALSE(MCRecentCardsIsLocked());

	// There is nowhere to go
	MCRecentCardsGo(-1);
	MCRecentCardsGo(1);
	MCRecentCardsGoToEnd(true);
	MCRecentCardsGoToEnd(false);
	EXPECT_EQ(nullptr, MCdefaultstackptr);
}

TEST_F(cardlst, a_card_that_is_visited_is_the_newest)
{
	MCRecentCardsAdd(m_cards[0]);
	EXPECT_EQ("a", recent());
	EXPECT_EQ(m_cards[0], MCRecentCardsGetPrevious()) << "the only one is the one before itself";
	MCRecentCardsAdd(m_cards[1]);
	MCRecentCardsAdd(m_cards[2]);
	EXPECT_EQ("cba", recent());
	EXPECT_EQ(m_cards[1], MCRecentCardsGetPrevious());
	MCRecentCardsAdd(m_cards[2]);
	EXPECT_EQ("cba", recent()) << "it is the newest already";
	MCRecentCardsAdd(m_cards[0]);
	EXPECT_EQ("acba", recent());
	EXPECT_EQ(m_cards[2], MCRecentCardsGetPrevious());

	// Those of another stack are not in the list of this one
	MCStack *t_other = make_stack();
	MCCard *t_card = make_card(t_other, "x");
	MCRecentCardsAdd(t_card);
	EXPECT_EQ("xacba", recent());
	EXPECT_EQ("acba", recent(m_stack));
	EXPECT_EQ("x", recent(t_other));
	delete t_card;
	delete t_other;
	EXPECT_EQ("acba", recent());
}

TEST_F(cardlst, none_comes_in_while_it_is_locked)
{
	MCRecentCardsAdd(m_cards[0]);
	MCRecentCardsSetLocked(true);
	EXPECT_TRUE(MCRecentCardsIsLocked());
	MCRecentCardsAdd(m_cards[1]);
	EXPECT_EQ("a", recent());
	MCRecentCardsSetLocked(false);
	MCRecentCardsAdd(m_cards[1]);
	EXPECT_EQ("ba", recent());
}

TEST_F(cardlst, the_last_one_that_was_pushed_comes_off_first)
{
	MCPushedCardsPush(m_cards[0]);
	MCPushedCardsPush(m_cards[1]);
	MCPushedCardsPush(nil);
	MCPushedCardsPush(m_cards[1]);
	EXPECT_EQ("", recent()) << "they are lists of their own";
	EXPECT_EQ(m_cards[1], MCPushedCardsPop());
	EXPECT_EQ(m_cards[1], MCPushedCardsPop());
	EXPECT_EQ(m_cards[0], MCPushedCardsPop());
	EXPECT_EQ(nullptr, MCPushedCardsPop());
}

TEST_F(cardlst, a_card_that_is_forgotten)
{
	for (MCCard *t_card : m_cards)
	{
		MCRecentCardsAdd(t_card);
		MCPushedCardsPush(t_card);
	}
	MCRecentCardsAdd(m_cards[0]);
	EXPECT_EQ("adcba", recent());
	MCRecentCardsForgetCard(m_cards[0]);
	EXPECT_EQ("dcb", recent());
	MCRecentCardsForgetCard(m_cards[2]);
	EXPECT_EQ("db", recent());
	EXPECT_EQ(m_cards[3], MCPushedCardsPop());
	EXPECT_EQ(m_cards[1], MCPushedCardsPop());
	EXPECT_EQ(nullptr, MCPushedCardsPop());

	MCPushedCardsPush(m_cards[0]);
	MCRecentCardsForgetAll();
	EXPECT_EQ("", recent());
	EXPECT_EQ(nullptr, MCPushedCardsPop());
}

// A stack that is destroyed has its cards forgotten before they are
TEST_F(cardlst, a_stack_that_is_destroyed)
{
	MCRecentCardsAdd(m_cards[0]);
	MCPushedCardsPush(m_cards[0]);
	MCStack *t_other = make_stack();
	MCCard *t_card = make_card(t_other, "x");
	MCRecentCardsAdd(t_card);
	MCPushedCardsPush(t_card);
	MCRecentCardsAdd(m_cards[1]);
	delete t_other;
	EXPECT_EQ("ba", recent());
	EXPECT_EQ(m_cards[0], MCPushedCardsPop());
	delete t_card;
}

// In the wait where it was made, a stack goes at once when it is deleted: when something
// keeps it, its cards are forgotten all the same
TEST_F(cardlst, a_deleted_stack_that_something_keeps)
{
	MCStack *t_other = make_stack();
	MCCard *t_card = make_card(t_other, "x");
	MCRecentCardsAdd(m_cards[0]);
	MCRecentCardsAdd(m_cards[1]);
	MCRecentCardsAdd(t_card);
	MCPushedCardsPush(m_cards[0]);
	MCPushedCardsPush(t_card);
	{
		MCObjectKeeper t_keeper(t_other);
		MCdispatcher -> appendstack(t_other);
		t_card -> removereferences();
		remove(t_other);
		MCDeletedObjectsDoDrain();
		EXPECT_TRUE(t_other -> isdeleted());
		EXPECT_EQ(m_cards[0], MCRecentCardsGetPrevious()) << "the one before b";
		EXPECT_EQ(m_cards[0], MCPushedCardsPop());
	}
	delete t_card;
}

// In a later wait it stays until that is over, and its cards are places in the list where
// nothing goes
TEST_F(cardlst, a_deleted_stack_that_was_made_before_this_wait)
{
	MCStack *t_other = make_stack();
	MCCard *t_card = make_card(t_other, "x");
	MCRecentCardsAdd(m_cards[0]);
	MCRecentCardsAdd(m_cards[1]);
	MCRecentCardsAdd(t_card);
	MCPushedCardsPush(m_cards[0]);
	MCPushedCardsPush(t_card);
	MCDeletedObjectsEnterWait(true);
	MCdispatcher -> appendstack(t_other);
	t_card -> removereferences();
	remove(t_other);
	MCDeletedObjectsDoDrain();
	EXPECT_EQ(m_cards[1], MCRecentCardsGetPrevious()) << "the one before the deleted one";
	EXPECT_EQ(m_cards[0], MCPushedCardsPop());
	EXPECT_EQ(nullptr, MCPushedCardsPop());
	EXPECT_EQ("ba", recent());
	MCDeletedObjectsLeaveWait(true);
	EXPECT_EQ("ba", recent());
	delete t_card;
}

// Nothing but cards that are gone
TEST_F(cardlst, no_card_that_is_left)
{
	MCStack *t_other = make_stack();
	MCCard *t_card = make_card(t_other, "x");
	MCCard *t_card2 = make_card(t_other, "y");
	MCRecentCardsAdd(t_card);
	MCRecentCardsAdd(t_card2);
	MCPushedCardsPush(t_card);
	MCDeletedObjectsEnterWait(true);
	MCdispatcher -> appendstack(t_other);
	t_card -> removereferences();
	t_card2 -> removereferences();
	remove(t_other);
	EXPECT_EQ(nullptr, MCRecentCardsGetPrevious());
	MCRecentCardsGo(-1);
	MCRecentCardsGo(2);
	MCRecentCardsGoToEnd(true);
	MCRecentCardsGoToEnd(false);
	EXPECT_EQ(nullptr, MCdefaultstackptr);
	EXPECT_EQ(nullptr, MCPushedCardsPop());
	MCDeletedObjectsLeaveWait(true);
	delete t_card2;
	delete t_card;
}

// (Android starts the engine again in the same process)
TEST_F(cardlst, starts_again_without_what_was_there)
{
	MCRecentCardsAdd(m_cards[0]);
	MCPushedCardsPush(m_cards[1]);
	MCRecentCardsSetLocked(true);
	MCRecentCardsFinalize();
	MCRecentCardsInitialize();
	EXPECT_EQ("", recent());
	EXPECT_EQ(nullptr, MCPushedCardsPop());
	EXPECT_FALSE(MCRecentCardsIsLocked());
}
