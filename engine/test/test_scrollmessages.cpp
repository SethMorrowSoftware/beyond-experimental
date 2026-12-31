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

#include "graphic.h"
#include "lockmessages.h"
#include "param.h"
#include "scriptresult.h"
#include "scrollmessages.h"

#include <functional>
#include <string>

// When scrollbarDrag is sent (scrollmessages.h), with controls that write down what they are
// sent. What a field and a group do is in tests/lcs/core/field/scrollbar-drag.livecodescript.

namespace
{

class Heard : public OXTGraphic
{
public:
	Heard(char p_name, std::string& r_log)
		: m_name(p_name), m_log(r_log)
	{
	}

	Exec_stat handle(Handler_type, OXTNameRef, OXTParameter *p_parameters, OXTObject *) override
	{
		m_log += m_name;
		if (p_parameters != nil)
		{
			OXTAutoValueRef t_where;
			t_where = p_parameters -> getvalueref_argument();
			m_log += std::to_string((int)OXTNumberFetchAsReal((OXTNumberRef)*t_where));
		}
		m_log += ' ';
		std::function<void()> t_do;
		t_do . swap(m_then);
		if (t_do)
			t_do();
		return m_result;
	}

	// What a handler of the next message does, and what it ends with
	std::function<void()> m_then;
	Exec_stat m_result = ES_NORMAL;

private:
	char m_name;
	std::string& m_log;
};

class scrollmessages : public EngineWithObjects
{
protected:
	std::string m_log;
	OXTStack *m_stack = nil;
	OXTCard *m_card = nil;
	Heard *m_a = nil;
	Heard *m_b = nil;

	void SetUp() override
	{
		EngineWithObjects::SetUp();
		OXTMessagesSetLocked(true);
		m_stack = make_stack();
		m_card = make_card(m_stack, "a");
		m_stack -> appendcard(m_card);
		m_a = make_control('a');
		m_b = make_control('b');
		OXTMessagesSetLocked(false);

		// (What sends a message empties it)
		ASSERT_TRUE(OXTScriptResultInitialize());
	}

	void TearDown() override
	{
		OXTMessagesSetLocked(true);
		delete m_stack;
		OXTScriptResultFinalize();
		EngineWithObjects::TearDown();
	}

	Heard *make_control(char p_name)
	{
		Heard *t_control = new Heard(p_name, m_log);
		t_control -> setparent(m_card);
		m_card -> newcontrol(t_control, False);
		return t_control;
	}
};

}

TEST_F(scrollmessages, come_at_once_when_nothing_waits)
{
	m_a -> m_result = ES_ERROR;
	EXPECT_EQ(OXTScrollMessagesScrolled(m_a, 5), ES_ERROR);
	EXPECT_EQ(OXTScrollMessagesScrolled(m_b, 7), ES_NORMAL);
	EXPECT_EQ(m_log, "a5 b7 ");
	EXPECT_FALSE(OXTScrollMessagesAreWaiting());
}

TEST_F(scrollmessages, wait_for_the_last_that_makes_them_wait)
{
	m_a -> m_result = ES_ERROR;
	{
		OXTScrollMessagesWait t_outer;
		{
			OXTScrollMessagesWait t_inner;
			EXPECT_EQ(OXTScrollMessagesScrolled(m_a, 5), ES_NORMAL);
			EXPECT_EQ(OXTScrollMessagesScrolled(m_b, 7), ES_NORMAL);
			EXPECT_EQ(OXTScrollMessagesScrolled(m_a, 6), ES_NORMAL);
			EXPECT_TRUE(OXTScrollMessagesAreWaiting());
		}
		EXPECT_EQ(m_log, "");
	}
	EXPECT_EQ(m_log, "a5 b7 a6 ");
	EXPECT_FALSE(OXTScrollMessagesAreWaiting());
}

// (So the order of all messages is the one in which things have happened)
TEST_F(scrollmessages, come_before_any_other_message)
{
	OXTScrollMessagesWait t_wait;
	OXTScrollMessagesScrolled(m_a, 5);
	m_b -> message(kOXTEmptyName);
	EXPECT_EQ(m_log, "a5 b ");
	OXTScrollMessagesScrolled(m_a, 6);
	EXPECT_EQ(m_log, "a5 b ");
	OXTScrollMessagesSend();
	EXPECT_EQ(m_log, "a5 b a6 ");
}

// What a handler scrolls is not a part of what has sent its message
TEST_F(scrollmessages, do_not_wait_in_a_handler)
{
	{
		OXTScrollMessagesWait t_wait;
		m_a -> m_then = [&]()
		{
			m_b -> m_result = ES_ERROR;
			EXPECT_EQ(OXTScrollMessagesScrolled(m_b, 1), ES_ERROR);
			m_log += "done ";
		};
		OXTScrollMessagesScrolled(m_a, 5);
		OXTScrollMessagesScrolled(m_a, 6);
	}
	EXPECT_EQ(m_log, "a5 b1 done a6 ");

	// (Nor does the end of a change in the handler send what waits for the outer one)
	m_log . clear();
	{
		OXTScrollMessagesWait t_wait;
		m_b -> m_then = [&]()
		{
			{
				OXTScrollMessagesWait t_wait_in_handler;
				OXTScrollMessagesScrolled(m_b, 2);
			}
			m_log += "done ";
		};
		m_b -> message(kOXTEmptyName);
		OXTScrollMessagesScrolled(m_a, 7);
		EXPECT_EQ(m_log, "b b2 done ");
	}
	EXPECT_EQ(m_log, "b b2 done a7 ");
}

TEST_F(scrollmessages, are_not_sent_to_what_has_gone)
{
	{
		OXTScrollMessagesWait t_wait;
		m_a -> m_then = [&]()
		{
			EXPECT_TRUE(m_b -> del(true));
			m_b -> scheduledelete(false);
		};
		OXTScrollMessagesScrolled(m_a, 5);
		OXTScrollMessagesScrolled(m_b, 6);
		OXTScrollMessagesScrolled(m_a, 7);
	}
	// (The one of b is deleteGraphic)
	EXPECT_EQ(m_log, "a5 b a7 ");
}

// One that would not have been sent then is not sent later either
TEST_F(scrollmessages, are_none_while_messages_are_locked)
{
	{
		OXTScrollMessagesWait t_wait;
		OXTMessagesSetLocked(true);
		OXTScrollMessagesScrolled(m_a, 5);
		OXTMessagesSetLocked(false);
		m_b -> setstate(True, CS_NO_MESSAGES);
		OXTScrollMessagesScrolled(m_b, 6);
		m_b -> setstate(False, CS_NO_MESSAGES);
	}
	EXPECT_EQ(m_log, "");
}
