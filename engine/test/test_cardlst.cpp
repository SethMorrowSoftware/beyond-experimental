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
#include "currentstacks.h"

#include <string>

// The cards that were visited and those that were pushed (cardlst.cpp). What go and pop do
// with them is in the script tests (tests/lcs/core/interface/recent-cards.livecodescript).

namespace
{

class cardlst : public EngineWithObjects
{
protected:
	OXTStack *m_stack = nil;
	OXTCard *m_cards[4] = {};

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		m_stack = make_stack();
		for (size_t i = 0; i < 4; i++)
			m_cards[i] = make_card(m_stack, "abcd" + i);
	}

	void TearDown() override
	{
		for (OXTCard *t_card : m_cards)
			delete t_card;
		delete m_stack;
		EngineWithObjects::TearDown();
	}

	// The names of the recent cards of a stack, or of all
	static std::string recent(OXTStack *p_stack = nil)
	{
		OXTExecContext ctxt(nil, nil, nil);
		OXTAutoStringRef t_names;
		if (!OXTRecentCardsCopyList(ctxt, p_stack, P_SHORT_NAME, &t_names))
			return "(error)";
		std::string t_result;
		for (uindex_t i = 0; i < OXTStringGetLength(*t_names); i++)
			if (OXTStringGetCharAtIndex(*t_names, i) != '\n')
				t_result += char(OXTStringGetCharAtIndex(*t_names, i));
		return t_result;
	}
};

} // namespace

TEST_F(cardlst, none_at_the_start)
{
	EXPECT_EQ("", recent());
	EXPECT_EQ(nullptr, OXTRecentCardsGetPrevious());
	EXPECT_EQ(nullptr, OXTPushedCardsPop());
	EXPECT_FALSE(OXTRecentCardsIsLocked());

	// There is nowhere to go
	OXTRecentCardsGo(-1);
	OXTRecentCardsGo(1);
	OXTRecentCardsGoToEnd(true);
	OXTRecentCardsGoToEnd(false);
	EXPECT_EQ(nullptr, OXTDefaultStackGet());
}

TEST_F(cardlst, a_card_that_is_visited_is_the_newest)
{
	OXTRecentCardsAdd(m_cards[0]);
	EXPECT_EQ("a", recent());
	EXPECT_EQ(m_cards[0], OXTRecentCardsGetPrevious()) << "the only one is the one before itself";
	OXTRecentCardsAdd(m_cards[1]);
	OXTRecentCardsAdd(m_cards[2]);
	EXPECT_EQ("cba", recent());
	EXPECT_EQ(m_cards[1], OXTRecentCardsGetPrevious());
	OXTRecentCardsAdd(m_cards[2]);
	EXPECT_EQ("cba", recent()) << "it is the newest already";
	OXTRecentCardsAdd(m_cards[0]);
	EXPECT_EQ("acba", recent());
	EXPECT_EQ(m_cards[2], OXTRecentCardsGetPrevious());

	// Those of another stack are not in the list of this one
	OXTStack *t_other = make_stack();
	OXTCard *t_card = make_card(t_other, "x");
	OXTRecentCardsAdd(t_card);
	EXPECT_EQ("xacba", recent());
	EXPECT_EQ("acba", recent(m_stack));
	EXPECT_EQ("x", recent(t_other));
	delete t_card;
	delete t_other;
	EXPECT_EQ("acba", recent());
}

TEST_F(cardlst, none_comes_in_while_it_is_locked)
{
	OXTRecentCardsAdd(m_cards[0]);
	OXTRecentCardsSetLocked(true);
	EXPECT_TRUE(OXTRecentCardsIsLocked());
	OXTRecentCardsAdd(m_cards[1]);
	EXPECT_EQ("a", recent());
	OXTRecentCardsSetLocked(false);
	OXTRecentCardsAdd(m_cards[1]);
	EXPECT_EQ("ba", recent());
}

TEST_F(cardlst, the_last_one_that_was_pushed_comes_off_first)
{
	OXTPushedCardsPush(m_cards[0]);
	OXTPushedCardsPush(m_cards[1]);
	OXTPushedCardsPush(nil);
	OXTPushedCardsPush(m_cards[1]);
	EXPECT_EQ("", recent()) << "they are lists of their own";
	EXPECT_EQ(m_cards[1], OXTPushedCardsPop());
	EXPECT_EQ(m_cards[1], OXTPushedCardsPop());
	EXPECT_EQ(m_cards[0], OXTPushedCardsPop());
	EXPECT_EQ(nullptr, OXTPushedCardsPop());
}

TEST_F(cardlst, a_card_that_is_forgotten)
{
	for (OXTCard *t_card : m_cards)
	{
		OXTRecentCardsAdd(t_card);
		OXTPushedCardsPush(t_card);
	}
	OXTRecentCardsAdd(m_cards[0]);
	EXPECT_EQ("adcba", recent());
	OXTRecentCardsForgetCard(m_cards[0]);
	EXPECT_EQ("dcb", recent());
	OXTRecentCardsForgetCard(m_cards[2]);
	EXPECT_EQ("db", recent());
	EXPECT_EQ(m_cards[3], OXTPushedCardsPop());
	EXPECT_EQ(m_cards[1], OXTPushedCardsPop());
	EXPECT_EQ(nullptr, OXTPushedCardsPop());

	OXTPushedCardsPush(m_cards[0]);
	OXTRecentCardsForgetAll();
	EXPECT_EQ("", recent());
	EXPECT_EQ(nullptr, OXTPushedCardsPop());
}

// A stack that is destroyed has its cards forgotten before they are
TEST_F(cardlst, a_stack_that_is_destroyed)
{
	OXTRecentCardsAdd(m_cards[0]);
	OXTPushedCardsPush(m_cards[0]);
	OXTStack *t_other = make_stack();
	OXTCard *t_card = make_card(t_other, "x");
	OXTRecentCardsAdd(t_card);
	OXTPushedCardsPush(t_card);
	OXTRecentCardsAdd(m_cards[1]);
	delete t_other;
	EXPECT_EQ("ba", recent());
	EXPECT_EQ(m_cards[0], OXTPushedCardsPop());
	delete t_card;
}

// In the wait where it was made, a stack goes at once when it is deleted: when something
// keeps it, its cards are forgotten all the same
TEST_F(cardlst, a_deleted_stack_that_something_keeps)
{
	OXTStack *t_other = make_stack();
	OXTCard *t_card = make_card(t_other, "x");
	OXTRecentCardsAdd(m_cards[0]);
	OXTRecentCardsAdd(m_cards[1]);
	OXTRecentCardsAdd(t_card);
	OXTPushedCardsPush(m_cards[0]);
	OXTPushedCardsPush(t_card);
	{
		OXTObjectKeeper t_keeper(t_other);
		OXTdispatcher -> appendstack(t_other);
		t_card -> removereferences();
		remove(t_other);
		OXTDeletedObjectsDoDrain();
		EXPECT_TRUE(t_other -> isdeleted());
		EXPECT_EQ(m_cards[0], OXTRecentCardsGetPrevious()) << "the one before b";
		EXPECT_EQ(m_cards[0], OXTPushedCardsPop());
	}
	delete t_card;
}

// In a later wait it stays until that is over, and its cards are places in the list where
// nothing goes
TEST_F(cardlst, a_deleted_stack_that_was_made_before_this_wait)
{
	OXTStack *t_other = make_stack();
	OXTCard *t_card = make_card(t_other, "x");
	OXTRecentCardsAdd(m_cards[0]);
	OXTRecentCardsAdd(m_cards[1]);
	OXTRecentCardsAdd(t_card);
	OXTPushedCardsPush(m_cards[0]);
	OXTPushedCardsPush(t_card);
	OXTDeletedObjectsEnterWait(true);
	OXTdispatcher -> appendstack(t_other);
	t_card -> removereferences();
	remove(t_other);
	OXTDeletedObjectsDoDrain();
	EXPECT_EQ(m_cards[1], OXTRecentCardsGetPrevious()) << "the one before the deleted one";
	EXPECT_EQ(m_cards[0], OXTPushedCardsPop());
	EXPECT_EQ(nullptr, OXTPushedCardsPop());
	EXPECT_EQ("ba", recent());
	OXTDeletedObjectsLeaveWait(true);
	EXPECT_EQ("ba", recent());
	delete t_card;
}

// Nothing but cards that are gone
TEST_F(cardlst, no_card_that_is_left)
{
	OXTStack *t_other = make_stack();
	OXTCard *t_card = make_card(t_other, "x");
	OXTCard *t_card2 = make_card(t_other, "y");
	OXTRecentCardsAdd(t_card);
	OXTRecentCardsAdd(t_card2);
	OXTPushedCardsPush(t_card);
	OXTDeletedObjectsEnterWait(true);
	OXTdispatcher -> appendstack(t_other);
	t_card -> removereferences();
	t_card2 -> removereferences();
	remove(t_other);
	EXPECT_EQ(nullptr, OXTRecentCardsGetPrevious());
	OXTRecentCardsGo(-1);
	OXTRecentCardsGo(2);
	OXTRecentCardsGoToEnd(true);
	OXTRecentCardsGoToEnd(false);
	EXPECT_EQ(nullptr, OXTDefaultStackGet());
	EXPECT_EQ(nullptr, OXTPushedCardsPop());
	OXTDeletedObjectsLeaveWait(true);
	delete t_card2;
	delete t_card;
}

// (Android starts the engine again in the same process)
TEST_F(cardlst, starts_again_without_what_was_there)
{
	OXTRecentCardsAdd(m_cards[0]);
	OXTPushedCardsPush(m_cards[1]);
	OXTRecentCardsSetLocked(true);
	OXTRecentCardsFinalize();
	OXTRecentCardsInitialize();
	EXPECT_EQ("", recent());
	EXPECT_EQ(nullptr, OXTPushedCardsPop());
	EXPECT_FALSE(OXTRecentCardsIsLocked());
}
