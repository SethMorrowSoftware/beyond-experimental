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

// The owner of 'the result' (scriptresult.h), as the engine's own functions use it.
// What a script gets of it is in test_script_language.cpp and in the script tests.

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "exec-context.h"
#include "scriptresult.h"
#include "variable.h"

#include <string>

namespace
{

class script_result : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
		ASSERT_TRUE(OXTScriptResultInitialize());
	}

	void TearDown() override
	{
		OXTScriptResultFinalize();
		OXTFinalize();
	}

	static std::string text(void)
	{
		OXTExecContext ctxt(nullptr, nullptr, nullptr);
		OXTAutoValueRef t_value;
		OXTAutoStringRef t_text;
		OXTAutoStringRefAsUTF8String t_utf8;
		if (!OXTScriptResultCopy(&t_value) || !ctxt.ConvertToString(*t_value, &t_text) ||
		    !t_utf8.Lock(*t_text))
			return "(nothing)";
		return *t_utf8;
	}
};

} // namespace

TEST_F(script_result, is_clear_then_what_was_set)
{
	EXPECT_TRUE(OXTScriptResultIsClear());
	// (this is for an empty text that somebody has set)
	EXPECT_FALSE(OXTScriptResultIsEmpty());
	EXPECT_EQ(text(), "");

	OXTScriptResultSet("can't open file");
	EXPECT_FALSE(OXTScriptResultIsClear());
	EXPECT_FALSE(OXTScriptResultIsEmpty());
	EXPECT_EQ(text(), "can't open file");

	OXTScriptResultSet("");
	EXPECT_FALSE(OXTScriptResultIsClear());
	EXPECT_TRUE(OXTScriptResultIsEmpty());

	// (as when a library of the system has no words for what is wrong)
	OXTScriptResultSet(static_cast<const char *>(nullptr));
	EXPECT_TRUE(OXTScriptResultIsEmpty());

	EXPECT_TRUE(OXTScriptResultSetValue(OXTSTR("a text")));
	EXPECT_EQ(text(), "a text");
	OXTScriptResultSetNumber(2.5);
	EXPECT_EQ(text(), "2.5");

	OXTScriptResultClear();
	EXPECT_TRUE(OXTScriptResultIsClear());
}

TEST_F(script_result, is_gone_before_and_after)
{
	OXTScriptResultFinalize();
	OXTAutoValueRef t_value;
	EXPECT_FALSE(OXTScriptResultCopy(&t_value));
	{
		// (a signal can come before the engine has a result)
		OXTScriptResultKeeper t_keeper;
	}
	EXPECT_FALSE(OXTScriptResultCopy(&t_value));

	ASSERT_TRUE(OXTScriptResultInitialize());
	EXPECT_TRUE(OXTScriptResultIsClear());
	// Windows' engine makes it twice: what it said while it started is over
	OXTScriptResultSet("said while it started");
	ASSERT_TRUE(OXTScriptResultInitialize());
	EXPECT_TRUE(OXTScriptResultIsClear());
}

TEST_F(script_result, a_copy_stays_when_the_result_changes)
{
	OXTScriptResultSet("first");
	OXTAutoValueRef t_value;
	ASSERT_TRUE(OXTScriptResultCopy(&t_value));
	OXTScriptResultSet("second");
	EXPECT_TRUE(OXTStringIsEqualToCString(static_cast<OXTStringRef>(*t_value), "first", kOXTCompareExact));
}

TEST_F(script_result, others_can_use_it_for_a_while)
{
	// (an external holds on to it)
	OXTVariable *t_variable = OXTScriptResultGetVariable();

	OXTScriptResultSet("mine");
	{
		OXTScriptResultKeeper t_keeper;
		EXPECT_TRUE(OXTScriptResultIsClear());
		EXPECT_EQ(OXTScriptResultGetVariable(), t_variable);
		OXTScriptResultSet("the debugger's");
		{
			OXTScriptResultKeeper t_inner;
			EXPECT_TRUE(OXTScriptResultIsClear());
			OXTScriptResultSetNumber(1);
		}
		EXPECT_EQ(text(), "the debugger's");
	}
	EXPECT_EQ(text(), "mine");
	EXPECT_EQ(OXTScriptResultGetVariable(), t_variable);

	// A number stays one, and what is clear is clear, not empty
	OXTScriptResultSetNumber(2.5);
	{
		OXTScriptResultKeeper t_keeper;
		OXTScriptResultSet("other");
	}
	double t_number;
	EXPECT_TRUE(t_variable->fetchdouble(t_number));
	EXPECT_EQ(t_number, 2.5);
	OXTScriptResultClear();
	{
		OXTScriptResultKeeper t_keeper;
		OXTScriptResultSet("other");
	}
	EXPECT_TRUE(OXTScriptResultIsClear());
}

// The debugger can stop a script between a handler's 'return x for error' and what its
// caller makes of that
TEST_F(script_result, how_it_was_returned_is_kept_too)
{
	OXTExecContext ctxt(nullptr, nullptr, nullptr);
	ctxt.SetTheReturnError(OXTSTR("bad"));
	{
		OXTScriptResultKeeper t_keeper;
		// (nobody has returned anything in here yet)
		OXTScriptResultSet("other");
		OXTExecValue t_value;
		OXTScriptResultFinishFunction(ctxt, t_value);
		ASSERT_EQ(t_value.type, kOXTExecValueTypeValueRef);
		EXPECT_FALSE(OXTValueIsEmpty(t_value.valueref_value));
		OXTExecTypeRelease(t_value);
	}
	EXPECT_EQ(text(), "bad");
	OXTExecValue t_value;
	OXTScriptResultFinishFunction(ctxt, t_value);
	EXPECT_TRUE(OXTValueIsEmpty(t_value.valueref_value));
	EXPECT_EQ(text(), "bad");
	OXTExecTypeRelease(t_value);

	// It has been taken: this is an ordinary result now
	OXTScriptResultFinishFunction(ctxt, t_value);
	EXPECT_FALSE(OXTValueIsEmpty(t_value.valueref_value));
	OXTExecTypeRelease(t_value);
	EXPECT_FALSE(ctxt.HasError());
}
