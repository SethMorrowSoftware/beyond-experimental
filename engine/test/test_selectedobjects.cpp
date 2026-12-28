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
#include "graphic.h"
#include "interface-settings.h"
#include "lockmessages.h"
#include "param.h"
#include "scriptresult.h"
#include "sellst.h"
#include "undolst.h"
#include "util.h"

#include <functional>
#include <string>

// What is selected (sellst.h), with controls that write down when they are told. What the pointer
// tool and scripts do with it is in tests/lcs/core/interface/selected-objects.livecodescript.

namespace
{

class Told : public MCGraphic
{
public:
	Told(char p_name, std::string& r_log)
		: m_name(p_name), m_log(r_log)
	{
	}

	// A capital letter when it says that it is selected then
	Exec_stat handle(Handler_type, MCNameRef, MCParameter *, MCObject *) override
	{
		m_log += getstate(CS_SELECTED) ? m_name - 'a' + 'A' : m_name;
		std::function<void()> t_do;
		t_do . swap(m_then);
		if (t_do)
			t_do();
		return ES_NORMAL;
	}

	// What a handler of the next message does
	std::function<void()> m_then;

	char m_name;

private:
	std::string& m_log;
};

class selectedobjects : public EngineWithObjects
{
protected:
	std::string m_log;
	MCStack *m_stack = nil;
	MCCard *m_card = nil;
	Told *m_a = nil;
	Told *m_b = nil;
	Told *m_c = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		MCMessagesSetLocked(true);
		// (The first stack is the home stack, which nothing deletes)
		m_stack = make_stack();
		m_card = make_card(m_stack, "a");
		m_stack -> appendcard(m_card);
		m_a = make_control(m_card, 'a');
		m_b = make_control(m_card, 'b');
		m_c = make_control(m_card, 'c');
		MCMessagesSetLocked(false);
		ASSERT_TRUE(MCScriptResultInitialize());
		MCSelectedObjectsInitialize();
		MCSelectedObjectsInitializeMove();
	}

	void TearDown() override
	{
		MCSelectedObjectsFinalize();
		MCMessagesSetLocked(true);
		delete m_stack;
		MCScriptResultFinalize();
		EngineWithObjects::TearDown();
	}

	Told *make_control(MCCard *p_card, char p_name)
	{
		Told *t_control = new Told(p_name, m_log);
		t_control -> setparent(p_card);
		p_card -> newcontrol(t_control, False);
		return t_control;
	}

	// The first one, then the others: each is taken out without a message
	std::string selected(void)
	{
		std::string t_names;
		MCMessagesLocked t_locked;
		std::vector<Told *> t_objects;
		while (MCObject *t_object = MCSelectedObjectsGetFirst())
		{
			t_objects . push_back(static_cast<Told *>(t_object));
			t_names += t_objects . back() -> m_name;
			MCSelectedObjectsRemove(t_object);
		}
		for (size_t i = 0; i < t_objects . size(); i++)
			MCSelectedObjectsAdd(t_objects[i]);
		return t_names;
	}

	std::string told(void)
	{
		std::string t_log;
		t_log . swap(m_log);
		return t_log;
	}

	void deleted(Told *p_control)
	{
		EXPECT_TRUE(p_control -> del(true));
		p_control -> scheduledelete(false);
	}
};

}

TEST_F(selectedobjects, are_none_to_begin_with)
{
	EXPECT_EQ(MCSelectedObjectsGetFirst(), nullptr);
	MCAutoListRef t_ids;
	ASSERT_TRUE(MCSelectedObjectsGetIds(&t_ids));
	EXPECT_TRUE(MCListIsEmpty(*t_ids));
	MCSelectedObjectsClear(true);
	MCSelectedObjectsRemove(m_a);
	MCSelectedObjectsBringToFront(m_a);
	MCSelectedObjectsRedraw();
	EXPECT_FALSE(MCSelectedObjectsEndMove());
	EXPECT_FALSE(MCSelectedObjectsCopy());
	EXPECT_FALSE(MCSelectedObjectsCut());
	EXPECT_FALSE(MCSelectedObjectsDelete());
	EXPECT_EQ(told(), "");
}

TEST_F(selectedobjects, are_in_the_order_in_which_they_were)
{
	MCSelectedObjectsAdd(m_b);
	MCSelectedObjectsAdd(m_a);
	MCSelectedObjectsAdd(m_c);
	EXPECT_EQ(told(), "BAC");
	EXPECT_EQ(selected(), "bac");
	EXPECT_TRUE(m_a -> getstate(CS_SELECTED));

	MCSelectedObjectsBringToFront(m_c);
	EXPECT_EQ(selected(), "cba");
	MCSelectedObjectsBringToFront(m_c);
	EXPECT_EQ(selected(), "cba");
	EXPECT_EQ(told(), "");

	MCSelectedObjectsReplace(m_a);
	EXPECT_EQ(told(), "A");
	EXPECT_EQ(selected(), "a");
	EXPECT_FALSE(m_b -> getstate(CS_SELECTED));
}

// It says that it is selected until all is done
TEST_F(selectedobjects, are_told_when_they_are_not_any_more)
{
	MCSelectedObjectsAdd(m_a);
	MCSelectedObjectsAdd(m_b);
	MCSelectedObjectsAdd(m_c);
	told();
	MCSelectedObjectsRemove(m_b);
	EXPECT_EQ(told(), "B");
	EXPECT_FALSE(m_b -> getstate(CS_SELECTED));
	MCSelectedObjectsRemove(m_b);
	EXPECT_EQ(told(), "");
	EXPECT_EQ(selected(), "ac");

	// (Only the last of them, and all are out then)
	MCSelectedObjectsClear(true);
	EXPECT_EQ(told(), "c");
	EXPECT_EQ(selected(), "");
	EXPECT_FALSE(m_a -> getstate(CS_SELECTED));

	MCSelectedObjectsAdd(m_a);
	told();
	MCSelectedObjectsClear(false);
	EXPECT_EQ(told(), "");
	EXPECT_EQ(selected(), "");
}

TEST_F(selectedobjects, can_be_there_twice)
{
	MCSelectedObjectsAdd(m_a);
	MCSelectedObjectsAdd(m_b);
	MCSelectedObjectsAdd(m_a);
	MCSelectedObjectsRemove(m_a);
	EXPECT_EQ(MCSelectedObjectsGetFirst(), m_b);
	EXPECT_EQ(selected(), "ba");
}

TEST_F(selectedobjects, are_of_one_stack_and_one_kind)
{
	MCMessagesSetLocked(true);
	MCStack *t_stack = make_stack();
	MCCard *t_card = make_card(t_stack, "b");
	t_stack -> appendcard(t_card);
	Told *t_other = make_control(t_card, 'x');
	MCMessagesSetLocked(false);

	MCSelectedObjectsAdd(m_a);
	MCSelectedObjectsAdd(m_b);
	MCSelectedObjectsAdd(t_other);
	EXPECT_EQ(told(), "ABX");
	EXPECT_EQ(selected(), "x");
	EXPECT_FALSE(m_a -> getstate(CS_SELECTED));

	// A card is alone too, when it was the first
	MCSelectedObjectsAdd(m_card);
	EXPECT_EQ(MCSelectedObjectsGetFirst(), m_card);
	MCSelectedObjectsAdd(m_a);
	EXPECT_EQ(selected(), "a");

	MCMessagesSetLocked(true);
	delete t_stack;
}

TEST_F(selectedobjects, stay_while_they_are_kept)
{
	MCSelectedObjectsAdd(m_a);
	MCSelectedObjectsSetKept(true);
	MCSelectedObjectsClear(true);
	MCSelectedObjectsReplace(m_b);
	EXPECT_EQ(told(), "AB");
	MCSelectedObjectsSetKept(false);
	EXPECT_EQ(selected(), "ab");
	MCSelectedObjectsClear(true);
	EXPECT_EQ(selected(), "");
}

TEST_F(selectedobjects, can_be_deleted_by_a_handler)
{
	// The one that is selected
	m_a -> m_then = [&]() { deleted(m_a); };
	MCSelectedObjectsAdd(m_a);
	EXPECT_EQ(MCSelectedObjectsGetFirst(), nullptr);

	// The one that is told that it is not any more
	MCSelectedObjectsAdd(m_b);
	m_b -> m_then = [&]() { deleted(m_b); };
	MCSelectedObjectsRemove(m_b);
	EXPECT_EQ(MCSelectedObjectsGetFirst(), nullptr);
}

TEST_F(selectedobjects, can_be_selected_again_by_a_handler)
{
	MCSelectedObjectsAdd(m_a);
	MCSelectedObjectsAdd(m_b);
	m_a -> m_then = [&]() { MCSelectedObjectsAdd(m_a); };
	MCSelectedObjectsRemove(m_a);
	EXPECT_EQ(told(), "ABAA");
	EXPECT_TRUE(m_a -> getstate(CS_SELECTED));
	EXPECT_EQ(selected(), "ba");
}

// What closes with its card is told when all of it is closed
TEST_F(selectedobjects, are_told_when_the_last_has_closed)
{
	MCSelectedObjectsAdd(m_a);
	MCSelectedObjectsAdd(m_b);
	MCSelectedObjectsAdd(m_c);
	told();
	MCSelectedObjectsRemoveClosed(m_a);
	EXPECT_EQ(told(), "A");
	{
		MCSelectedObjectsClosing t_card;
		{
			MCSelectedObjectsClosing t_group;
			MCSelectedObjectsRemoveClosed(m_c);
		}
		MCSelectedObjectsRemoveClosed(m_b);
		EXPECT_EQ(told(), "");
		m_c -> m_then = [&]() { deleted(m_b); };
	}
	// (The b is deleteGraphic, for which it is not selected any more)
	EXPECT_EQ(told()[0], 'C');
	EXPECT_EQ(MCSelectedObjectsGetFirst(), nullptr);
}

TEST_F(selectedobjects, move_together)
{
	MCExecContext ctxt(nil, nil, nil);
	bool t_old_grid = MCInterfacePaintToolSettings() . grid;
	MCInterfaceSetGrid(ctxt, true);
	MCInterfaceSetGridSize(ctxt, 4);

	MCRectangle t_rect;
	MCU_set_rect(t_rect, 8, 20, 30, 30);
	m_a -> setrect(t_rect);
	t_rect . x = 101;
	m_b -> setrect(t_rect);

	MCSelectedObjectsAdd(m_a);
	MCSelectedObjectsAdd(m_b);
	MCSelectedObjectsStartMove(15, 25, false);
	EXPECT_FALSE(MCSelectedObjectsEndMove());
	// The first one goes to the grid, and the other keeps its distance to it
	MCSelectedObjectsContinueMove(20, 26);
	EXPECT_EQ(m_a -> getrect() . x, 12);
	EXPECT_EQ(m_a -> getrect() . y, 20);
	EXPECT_EQ(m_b -> getrect() . x, 105);
	EXPECT_EQ(m_b -> getrect() . y, 20);
	MCInterfaceSetGrid(ctxt, false);
	MCSelectedObjectsContinueMove(35, 46);
	EXPECT_EQ(m_a -> getrect() . x, 28);
	EXPECT_EQ(m_a -> getrect() . y, 41);
	EXPECT_EQ(m_b -> getrect() . x, 121);
	EXPECT_EQ(m_b -> getrect() . y, 41);
	EXPECT_TRUE(MCSelectedObjectsEndMove());
	MCUndoForget();

	MCInterfaceSetGrid(ctxt, t_old_grid);
}
