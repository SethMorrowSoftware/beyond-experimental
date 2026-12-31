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

class Told : public OXTGraphic
{
public:
	Told(char p_name, std::string& r_log)
		: m_name(p_name), m_log(r_log)
	{
	}

	// A capital letter when it says that it is selected then
	Exec_stat handle(Handler_type, OXTNameRef, OXTParameter *, OXTObject *) override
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
	OXTStack *m_stack = nil;
	OXTCard *m_card = nil;
	Told *m_a = nil;
	Told *m_b = nil;
	Told *m_c = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		OXTMessagesSetLocked(true);
		// (The first stack is the home stack, which nothing deletes)
		m_stack = make_stack();
		m_card = make_card(m_stack, "a");
		m_stack -> appendcard(m_card);
		m_a = make_control(m_card, 'a');
		m_b = make_control(m_card, 'b');
		m_c = make_control(m_card, 'c');
		OXTMessagesSetLocked(false);
		ASSERT_TRUE(OXTScriptResultInitialize());
		OXTSelectedObjectsInitialize();
		OXTSelectedObjectsInitializeMove();
	}

	void TearDown() override
	{
		OXTSelectedObjectsFinalize();
		OXTMessagesSetLocked(true);
		delete m_stack;
		OXTScriptResultFinalize();
		EngineWithObjects::TearDown();
	}

	Told *make_control(OXTCard *p_card, char p_name)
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
		OXTMessagesLocked t_locked;
		std::vector<Told *> t_objects;
		while (OXTObject *t_object = OXTSelectedObjectsGetFirst())
		{
			t_objects . push_back(static_cast<Told *>(t_object));
			t_names += t_objects . back() -> m_name;
			OXTSelectedObjectsRemove(t_object);
		}
		for (size_t i = 0; i < t_objects . size(); i++)
			OXTSelectedObjectsAdd(t_objects[i]);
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
	EXPECT_EQ(OXTSelectedObjectsGetFirst(), nullptr);
	OXTAutoListRef t_ids;
	ASSERT_TRUE(OXTSelectedObjectsGetIds(&t_ids));
	EXPECT_TRUE(OXTListIsEmpty(*t_ids));
	OXTSelectedObjectsClear(true);
	OXTSelectedObjectsRemove(m_a);
	OXTSelectedObjectsBringToFront(m_a);
	OXTSelectedObjectsRedraw();
	EXPECT_FALSE(OXTSelectedObjectsEndMove());
	EXPECT_FALSE(OXTSelectedObjectsCopy());
	EXPECT_FALSE(OXTSelectedObjectsCut());
	EXPECT_FALSE(OXTSelectedObjectsDelete());
	EXPECT_EQ(told(), "");
}

TEST_F(selectedobjects, are_in_the_order_in_which_they_were)
{
	OXTSelectedObjectsAdd(m_b);
	OXTSelectedObjectsAdd(m_a);
	OXTSelectedObjectsAdd(m_c);
	EXPECT_EQ(told(), "BAC");
	EXPECT_EQ(selected(), "bac");
	EXPECT_TRUE(m_a -> getstate(CS_SELECTED));

	OXTSelectedObjectsBringToFront(m_c);
	EXPECT_EQ(selected(), "cba");
	OXTSelectedObjectsBringToFront(m_c);
	EXPECT_EQ(selected(), "cba");
	EXPECT_EQ(told(), "");

	OXTSelectedObjectsReplace(m_a);
	EXPECT_EQ(told(), "A");
	EXPECT_EQ(selected(), "a");
	EXPECT_FALSE(m_b -> getstate(CS_SELECTED));
}

// It says that it is selected until all is done
TEST_F(selectedobjects, are_told_when_they_are_not_any_more)
{
	OXTSelectedObjectsAdd(m_a);
	OXTSelectedObjectsAdd(m_b);
	OXTSelectedObjectsAdd(m_c);
	told();
	OXTSelectedObjectsRemove(m_b);
	EXPECT_EQ(told(), "B");
	EXPECT_FALSE(m_b -> getstate(CS_SELECTED));
	OXTSelectedObjectsRemove(m_b);
	EXPECT_EQ(told(), "");
	EXPECT_EQ(selected(), "ac");

	// (Only the last of them, and all are out then)
	OXTSelectedObjectsClear(true);
	EXPECT_EQ(told(), "c");
	EXPECT_EQ(selected(), "");
	EXPECT_FALSE(m_a -> getstate(CS_SELECTED));

	OXTSelectedObjectsAdd(m_a);
	told();
	OXTSelectedObjectsClear(false);
	EXPECT_EQ(told(), "");
	EXPECT_EQ(selected(), "");
}

TEST_F(selectedobjects, can_be_there_twice)
{
	OXTSelectedObjectsAdd(m_a);
	OXTSelectedObjectsAdd(m_b);
	OXTSelectedObjectsAdd(m_a);
	OXTSelectedObjectsRemove(m_a);
	EXPECT_EQ(OXTSelectedObjectsGetFirst(), m_b);
	EXPECT_EQ(selected(), "ba");
}

TEST_F(selectedobjects, are_of_one_stack_and_one_kind)
{
	OXTMessagesSetLocked(true);
	OXTStack *t_stack = make_stack();
	OXTCard *t_card = make_card(t_stack, "b");
	t_stack -> appendcard(t_card);
	Told *t_other = make_control(t_card, 'x');
	OXTMessagesSetLocked(false);

	OXTSelectedObjectsAdd(m_a);
	OXTSelectedObjectsAdd(m_b);
	OXTSelectedObjectsAdd(t_other);
	EXPECT_EQ(told(), "ABX");
	EXPECT_EQ(selected(), "x");
	EXPECT_FALSE(m_a -> getstate(CS_SELECTED));

	// A card is alone too, when it was the first
	OXTSelectedObjectsAdd(m_card);
	EXPECT_EQ(OXTSelectedObjectsGetFirst(), m_card);
	OXTSelectedObjectsAdd(m_a);
	EXPECT_EQ(selected(), "a");

	OXTMessagesSetLocked(true);
	delete t_stack;
}

TEST_F(selectedobjects, stay_while_they_are_kept)
{
	OXTSelectedObjectsAdd(m_a);
	OXTSelectedObjectsSetKept(true);
	OXTSelectedObjectsClear(true);
	OXTSelectedObjectsReplace(m_b);
	EXPECT_EQ(told(), "AB");
	OXTSelectedObjectsSetKept(false);
	EXPECT_EQ(selected(), "ab");
	OXTSelectedObjectsClear(true);
	EXPECT_EQ(selected(), "");
}

TEST_F(selectedobjects, can_be_deleted_by_a_handler)
{
	// The one that is selected
	m_a -> m_then = [&]() { deleted(m_a); };
	OXTSelectedObjectsAdd(m_a);
	EXPECT_EQ(OXTSelectedObjectsGetFirst(), nullptr);

	// The one that is told that it is not any more
	OXTSelectedObjectsAdd(m_b);
	m_b -> m_then = [&]() { deleted(m_b); };
	OXTSelectedObjectsRemove(m_b);
	EXPECT_EQ(OXTSelectedObjectsGetFirst(), nullptr);
}

TEST_F(selectedobjects, can_be_selected_again_by_a_handler)
{
	OXTSelectedObjectsAdd(m_a);
	OXTSelectedObjectsAdd(m_b);
	m_a -> m_then = [&]() { OXTSelectedObjectsAdd(m_a); };
	OXTSelectedObjectsRemove(m_a);
	EXPECT_EQ(told(), "ABAA");
	EXPECT_TRUE(m_a -> getstate(CS_SELECTED));
	EXPECT_EQ(selected(), "ba");
}

// What closes with its card is told when all of it is closed
TEST_F(selectedobjects, are_told_when_the_last_has_closed)
{
	OXTSelectedObjectsAdd(m_a);
	OXTSelectedObjectsAdd(m_b);
	OXTSelectedObjectsAdd(m_c);
	told();
	OXTSelectedObjectsRemoveClosed(m_a);
	EXPECT_EQ(told(), "A");
	{
		OXTSelectedObjectsClosing t_card;
		{
			OXTSelectedObjectsClosing t_group;
			OXTSelectedObjectsRemoveClosed(m_c);
		}
		OXTSelectedObjectsRemoveClosed(m_b);
		EXPECT_EQ(told(), "");
		m_c -> m_then = [&]() { deleted(m_b); };
	}
	// (The b is deleteGraphic, for which it is not selected any more)
	EXPECT_EQ(told()[0], 'C');
	EXPECT_EQ(OXTSelectedObjectsGetFirst(), nullptr);
}

TEST_F(selectedobjects, move_together)
{
	OXTExecContext ctxt(nil, nil, nil);
	bool t_old_grid = OXTInterfacePaintToolSettings() . grid;
	OXTInterfaceSetGrid(ctxt, true);
	OXTInterfaceSetGridSize(ctxt, 4);

	OXTRectangle t_rect;
	OXTU_set_rect(t_rect, 8, 20, 30, 30);
	m_a -> setrect(t_rect);
	t_rect . x = 101;
	m_b -> setrect(t_rect);

	OXTSelectedObjectsAdd(m_a);
	OXTSelectedObjectsAdd(m_b);
	OXTSelectedObjectsStartMove(15, 25, false);
	EXPECT_FALSE(OXTSelectedObjectsEndMove());
	// The first one goes to the grid, and the other keeps its distance to it
	OXTSelectedObjectsContinueMove(20, 26);
	EXPECT_EQ(m_a -> getrect() . x, 12);
	EXPECT_EQ(m_a -> getrect() . y, 20);
	EXPECT_EQ(m_b -> getrect() . x, 105);
	EXPECT_EQ(m_b -> getrect() . y, 20);
	OXTInterfaceSetGrid(ctxt, false);
	OXTSelectedObjectsContinueMove(35, 46);
	EXPECT_EQ(m_a -> getrect() . x, 28);
	EXPECT_EQ(m_a -> getrect() . y, 41);
	EXPECT_EQ(m_b -> getrect() . x, 121);
	EXPECT_EQ(m_b -> getrect() . y, 41);
	EXPECT_TRUE(OXTSelectedObjectsEndMove());
	OXTUndoForget();

	OXTInterfaceSetGrid(ctxt, t_old_grid);
}
