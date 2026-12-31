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

// OXT-Beyond: the engine as the programs and the sockets of scripts see it
// (engine-host.h). They themselves are tested with an engine of the test's own
// (test_shell.cpp, test_sockets.cpp).

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "command-host.h"
#include "engine-host.h"
#include "globals.h"
#include "osspec.h"
#include "param.h"
#include "scriptresult.h"
#include "system.h"
#include "uidc.h"

#include <string>
#include <vector>

namespace
{

// A screen that writes down what is asked of it
class Screen : public OXTUIDC
{
public:
	std::vector<std::string> log;
	bool stop = false;

	Boolean wait(real8 p_seconds, Boolean p_send_messages, Boolean p_until_something) override
	{
		log.push_back(std::string("wait ") + std::to_string(p_seconds) +
		              (p_send_messages ? ", messages" : "") + (p_until_something ? ", until something" : ""));
		return stop;
	}

	void delaymessage(OXTObject *, OXTNameRef p_message, OXTStringRef p_first, OXTStringRef p_second) override
	{
		log.push_back(Text(p_message) + ": " + Text(p_first) + (p_second != nil ? " " + Text(p_second) : ""));
	}

	void addmessage(OXTObject *, OXTNameRef p_message, real8 p_time, OXTParameter *p_parameters) override
	{
		std::string t_line = Text(p_message) + (p_time == OXTS_lasttime() ? ":" : " at another time:");
		while (p_parameters != nil)
		{
			t_line += " " + Text(p_parameters->getvalueref_argument());
			OXTParameter *t_next = p_parameters->getnext();
			delete p_parameters;
			p_parameters = t_next;
		}
		log.push_back(t_line);
	}

	// With what kind of value it is
	static std::string Text(OXTValueRef p_value)
	{
		switch (OXTValueGetTypeCode(p_value))
		{
		case kOXTValueTypeCodeName:
			return std::string("name ") + OXTStringGetCString(OXTNameGetString((OXTNameRef)p_value));
		case kOXTValueTypeCodeString:
			return std::string("text ") + OXTStringGetCString((OXTStringRef)p_value);
		case kOXTValueTypeCodeData:
			return "data " + std::string((const char *)OXTDataGetBytePtr((OXTDataRef)p_value), OXTDataGetLength((OXTDataRef)p_value));
		default:
			return "?";
		}
	}
};

class engine_host : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
		if (OXTsystem == nil)
			OXTS_preinit();
		ASSERT_TRUE(OXTScriptResultInitialize());
		m_old_screen = OXTscreen;
		m_screen = new Screen;
		OXTScreenReplace(m_screen);
	}

	void TearDown() override
	{
		delete m_screen;
		OXTScreenReplace(m_old_screen);
		OXTScriptResultFinalize();
		OXTFinalize();
	}

	Screen *m_screen = nullptr;

private:
	OXTUIDC *m_old_screen = nullptr;
};

} // namespace

TEST_F(engine_host, waits_with_the_screen)
{
	EXPECT_FALSE(OXTEngineGetHost()->Wait(0.25, true));
	m_screen->stop = true;
	EXPECT_TRUE(OXTEngineGetHost()->Wait(2, false));
	EXPECT_EQ(std::vector<std::string>({"wait 0.250000, until something", "wait 2.000000"}), m_screen->log);
}

TEST_F(engine_host, sets_the_result_of_scripts)
{
	OXTEngineGetHost()->SetResult("not opened");
	EXPECT_TRUE(OXTStringIsEqualToCString((OXTStringRef)OXTScriptResultGet(), "not opened", kOXTStringOptionCompareExact));

	// (An empty result is not one that nobody has set)
	OXTEngineGetHost()->SetResult("");
	EXPECT_TRUE(OXTScriptResultIsEmpty());
	EXPECT_FALSE(OXTEngineGetHost()->IsResultClear());
	OXTEngineGetHost()->ClearResult();
	EXPECT_TRUE(OXTEngineGetHost()->IsResultClear());
	EXPECT_TRUE(OXTScriptResultIsClear());
}

// Those with data count from the time that was read last
TEST_F(engine_host, puts_messages_in_the_queue)
{
	OXTS_time();
	OXTAutoDataRef t_data;
	ASSERT_TRUE(OXTDataCreateWithBytes((const byte_t *)"hello", 5, &t_data));
	OXTEngineGetHost()->Send(nil, OXTNAME("closed"), OXTSTR("a"));
	OXTEngineGetHost()->Send(nil, OXTNAME("failed"), OXTSTR("a"), OXTSTR("timeout"));
	OXTEngineGetHost()->SendData(nil, OXTNAME("read"), OXTNAME("a"), *t_data);
	OXTEngineGetHost()->SendData(nil, OXTNAME("heard"), OXTNAME("b"), *t_data, OXTNAME("a"));
	EXPECT_EQ(std::vector<std::string>({
		"name closed: text a",
		"name failed: text a text timeout",
		"name read: name a data hello",
		"name heard: name b data hello name a"}), m_screen->log);
}

// Nothing plays
TEST_F(engine_host, goes_on_with_no_sound)
{
	OXTEngineGetHost()->KeepPlaying();
	EXPECT_TRUE(m_screen->log.empty());
}
