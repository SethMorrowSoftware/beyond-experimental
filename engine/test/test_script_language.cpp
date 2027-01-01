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

// OXT-Beyond: the script language with nothing around it (script_language.h), and with the
// commands, chunks and functions of the engine. What it does by itself is in
// test_language_scripts.cpp. What the language gives a script is in tests/lcs; what is held
// here is that it needs no more than this (docs/development/script-pipeline.md).

#include "script_language.h"

#include "colornames.h"
#include "exec-engine.h"
#include "handler.h"
#include "param.h"
#include "scriptcontexts.h"
#include "scriptflow.h"
#include "scriptpt.h"

#include <algorithm>
#include <memory>
#include <vector>

namespace
{

// While one of these runs, nobody is there to ask for a file, a process or the time either
class script_language : public ScriptLanguage
{
protected:
	void SetUp() override
	{
		ScriptLanguage::SetUp();
		m_system = OXTsystem;
		OXTsystem = nullptr;
	}

	void TearDown() override
	{
		// (an object that is deleted closes its sockets, and looks at the clock for that)
		OXTsystem = m_system;
		ScriptLanguage::TearDown();
	}

private:
	OXTSystemInterface *m_system = nullptr;
};

// A screen on which the user stops the script when it has asked so many times
class ScreenOfWhoStops : public OXTUIDC
{
public:
	ScreenOfWhoStops(int p_questions)
		: m_questions(p_questions)
	{
		OXTScreenReplace(this);
	}

	~ScreenOfWhoStops() override
	{
		OXTScreenReplace(nullptr);
	}

	Boolean abortkey() override
	{
		return m_questions-- == 0;
	}

private:
	int m_questions;
};

} // namespace

TEST_F(script_language, works_out_an_expression_of_the_engine)
{
	static const struct { const char *expression, *value; } s_cases[] =
	{
		{ "char 2 to 4 of \"abcdef\"", "bcd" },
		{ "last word of \"x y  z\"", "z" },
		{ "item -2 of \"a,b,c\"", "b" },
		{ "the number of lines in (\"a\" & return & \"b\")", "2" },
		{ "base64Encode(\"abc\")", "YWJj" },
		{ "value(\"6 * 7\")", "42" },
	};
	for (const auto& t_case : s_cases)
		EXPECT_EQ(value(t_case.expression), t_case.value) << t_case.expression;
}

TEST_F(script_language, works_with_arrays)
{
	EXPECT_EQ(run(
		"local a, b, t\n"
		"put \"x:1,y:2\" into a\n"
		"split a using comma and \":\"\n"
		"put 3 into b[\"y\"]\n"
		"put 4 into b[\"z\"][1]\n"
		"union a with b\n"
		"put arrayDecode(arrayEncode(a)) into b\n"
		"put (a is b) && (a is an array) && the number of elements of b into t\n"
		"put \"/\" & b[\"y\"] & b[\"z\"][1] && (\"z\" is among the keys of b) after t\n"
		"delete variable b[\"y\"]\n"
		"intersect a with b\n"
		"get the keys of a\n"
		"sort it\n"
		"return t & \"/\" & it"), "true true 3/24 true/x\nz");
	EXPECT_EQ(run(
		"local a, t\n"
		"put [3, \"b\", [\"c\"]] into a\n"
		"repeat for each element e in a\n"
		"   if e is an array then put e[1] after t else put e after t\n"
		"end repeat\n"
		"return t & a[-1][1] & the extents of a"), "3bc1,3");
}

TEST_F(script_language, has_random_numbers)
{
	EXPECT_EQ(run(
		"local t\n"
		"repeat 100\n"
		"   get random(6)\n"
		"   if it is not among the items of \"1,2,3,4,5,6\" then return it\n"
		"   if any item of \"a,b\" is not among the chars of \"ab\" then return \"any\"\n"
		"   add it to t\n"
		"end repeat\n"
		"return t >= 100 and t <= 600"), "true");
}

TEST_F(script_language, runs_statements)
{
	EXPECT_EQ(run(
		"local a\n"
		"put 1 into a[\"x\"][\"y\"]\n"
		"add 4 to a[\"x\"][\"z\"]\n"
		"put a[\"x\"] into a\n"
		"combine a using comma and \":\"\n"
		"return a"), "y:1,z:4");
	EXPECT_EQ(run(
		"local t = \"10,-9,8\"\n"
		"sort items of t descending numeric by the abs of each\n"
		"filter items of t without \"-*\"\n"
		"replace comma with \"/\" in t\n"
		"put \"<\" before t\n"
		"return t"), "<10/8");
	EXPECT_EQ(run("do \"get 3\" & return & \"put it + 1 into it\"\nreturn it"), "4");
}

TEST_F(script_language, gives_a_handler_its_parameters)
{
	ASSERT_TRUE(m_object->compile("function parameters\n   return paramCount() & param(2)\nend parameters\n")) << text_of(*OXTperror);
	EXPECT_EQ(value("parameters(1, \"b\", 3)"), "3b");
}

TEST_F(script_language, gives_a_result_in_three_ways)
{
	ASSERT_TRUE(m_object->compile(
		"on plain\n   return 1\nend plain\n"
		"on good\n   return 2 for value\nend good\n"
		"on bad\n   return 3 for error\nend bad\n"
		"on nothing\n   get 5\nend nothing\n"
		"\n"
		"function commands\n"
		"   local t\n"
		"   put \"old\" into it\n"
		"   plain\n   put it & \"/\" & the result & return after t\n"
		"   good\n   put it & \"/\" & the result & return after t\n"
		"   bad\n   put it & \"/\" & the result & return after t\n"
		"   put \"old\" into it\n"
		"   nothing\n   put it & \"/\" & the result after t\n"
		"   return t\n"
		"end commands\n"
		"\n"
		"function functions\n"
		"   local t\n"
		"   put plain() & \"/\" & the result & return after t\n"
		"   put good() & \"/\" & the result & return after t\n"
		"   put bad() & \"/\" & the result after t\n"
		"   return t\n"
		"end functions\n"
		"function plain\n   return 1\nend plain\n"
		"function good\n   return 2 for value\nend good\n"
		"function bad\n   return 3 for error\nend bad\n")) << text_of(*OXTperror);
	EXPECT_EQ(value("commands()"), "old/1\n2/\n/3\nold/");
	EXPECT_EQ(value("functions()"), "1/1\n2/\n/3");
}

TEST_F(script_language, leaves_the_result_as_the_last_command_left_it)
{
	ASSERT_TRUE(m_object->compile(
		"on returns\n   return 1\nend returns\n"
		"on returnsNothing\n   returns\nend returnsNothing\n"
		"function f\n   returnsNothing\n   return the result & param(0) & param(1) & \".\"\nend f\n"));
	EXPECT_EQ(value("f()"), "1f.");
}

TEST_F(script_language, knows_whose_script_has_called)
{
	TestScript *t_other = make_object();
	OXTExecContext t_caller(t_other, nullptr, nullptr);
	OXTExecContext ctxt(m_object, nullptr, nullptr);

	// If nobody has called, it is the one who asks
	EXPECT_EQ(OXTScriptCaller::Get(), nullptr);
	EXPECT_EQ(ctxt.GetHandleOfCaller().Get(), m_object);
	{
		OXTScriptCaller t_has_called(t_caller);
		EXPECT_EQ(OXTScriptCaller::Get(), &t_caller);
		EXPECT_EQ(ctxt.GetHandleOfCaller().Get(), t_other);
		{
			OXTScriptCaller t_calls_back(ctxt);
			EXPECT_EQ(OXTScriptCaller::Get(), &ctxt);
		}
		EXPECT_EQ(OXTScriptCaller::Get(), &t_caller);
	}
	EXPECT_EQ(OXTScriptCaller::Get(), nullptr);
}

TEST_F(script_language, knows_a_caller_for_every_message)
{
	TestScript *t_other = make_object();
	{
		// The script that has called, if one has: what an external does to its context
		// is done to the script
		OXTExecContext t_script(m_object, nullptr, nullptr);
		OXTScriptCaller t_has_called(t_script);
		{
			OXTMessageCaller t_message(t_other);
			EXPECT_EQ(&t_message.GetContext(), &t_script);
			EXPECT_EQ(OXTScriptCaller::Get(), &t_script);
		}
		EXPECT_EQ(OXTScriptCaller::Get(), &t_script);
	}
	EXPECT_EQ(OXTScriptCaller::Get(), nullptr);

	// If none has, it is as if the object that the message is for had called
	EXPECT_FALSE(OXTScriptCaller::IsScript());
	{
		OXTMessageCaller t_message(t_other);
		OXTExecContext& ctxt = t_message.GetContext();
		EXPECT_EQ(OXTScriptCaller::Get(), &ctxt);
		EXPECT_FALSE(OXTScriptCaller::IsScript());
		EXPECT_EQ(ctxt.GetObject(), t_other);
		EXPECT_TRUE(OXTStringIsEqualToCString(ctxt.GetItemDelimiter(), ",", kOXTCompareExact));
		// ...but that has no "it"
		EXPECT_EQ(ctxt.GetIt(), nullptr);
		ctxt.SetItToValue(kOXTTrue);
		EXPECT_FALSE(ctxt.HasError());

		// (and what one message leads to may send the next)
		OXTMessageCaller t_next(m_object);
		EXPECT_EQ(&t_next.GetContext(), &ctxt);
	}
	EXPECT_EQ(OXTScriptCaller::Get(), nullptr);
}

TEST_F(script_language, notes_which_handlers_wait)
{
	OXTExecContext t_outer(m_object, nullptr, nullptr), t_inner(m_object, nullptr, nullptr);
	EXPECT_EQ(OXTScriptContexts::GetCount(), 0u);
	{
		OXTScriptContextsEntry t_waits(t_outer, 7, 3);
		EXPECT_EQ(t_outer.GetLine(), 7);
		OXTScriptContextsEntry t_waits_too(t_inner);
		EXPECT_EQ(t_inner.GetLine(), 0);
		ASSERT_EQ(OXTScriptContexts::GetCount(), 2u);
		EXPECT_EQ(OXTScriptContexts::Get(0), &t_outer);
		EXPECT_EQ(OXTScriptContexts::Get(1), &t_inner);
	}
	EXPECT_EQ(OXTScriptContexts::GetCount(), 0u);

	// Which is what "do ... in caller" goes by
	ASSERT_TRUE(m_object->compile(
		"function outer\nlocal tValue\nput 1 into tValue\nput inner() after tValue\nreturn tValue\nend outer\n"
		"function inner\ndo \"put 2 into tValue\" in caller\nreturn 3\nend inner\n"));
	EXPECT_EQ(value("outer()"), "23");
	EXPECT_EQ(OXTScriptContexts::GetCount(), 0u);

	// ...and what is an error if nobody has called
	OXTExecContext ctxt(m_object, nullptr, nullptr);
	OXTEngineExecDoInCaller(ctxt, OXTSTR("put 1 into tValue"), 1, 1);
	OXTAutoStringRef t_error;
	EXPECT_TRUE(ctxt.HasError() && OXTeerror->copyasstringref(&t_error));
	EXPECT_TRUE(OXTStringIsEqualToCString(*t_error, "778,1,1", kOXTCompareExact));
	OXTeerror->clear();
}

TEST_F(script_language, has_each_without_a_declaration)
{
	OXTVariable *t_newest = OXTGlobalVariablesGetNewest();
	EXPECT_EQ(run("local tList\nput \"b,a,c\" into tList\nsort items of tList by each\nreturn tList"), "a,b,c");
	EXPECT_EQ(OXTGlobalVariablesGetNewest(), t_newest);
}

TEST_F(script_language, says_where_an_error_came_from)
{
	ASSERT_TRUE(m_object->compile(
		"function outer\n"
		"   inner\n"
		"   return 1\n"
		"end outer\n"
		"on inner\n"
		"   get 1 / 0\n"
		"end inner\n"));
	// Each line is what failed, its line and its column; and the handler and the
	// object, where one of them ends
	EXPECT_EQ(value("outer()"),
	          "error "
	          "153,6,1\n"
	          "223,6,1\n"
	          "241,6,1,inner\n"
	          "353,0,0,the templateControl\n"
	          "573,2,1,inner\n"
	          "241,2,1,outer\n"
	          "353,0,0,the templateControl\n"
	          "219,0,1,outer\n"
	          "831,0,1");
}

TEST_F(script_language, stops_when_the_user_says_so)
{
	ASSERT_TRUE(m_object->compile(
		"local sTurns = 0\n"
		"on forever\n"
		"   repeat forever\n"
		"      add 1 to sTurns\n"
		"   end repeat\n"
		"end forever\n"
		"function turns\n"
		"   return sTurns\n"
		"end turns\n"
		"function test\n"
		"   forever\n"
		"end test\n"));
	// (it is asked at each call, of which there are two, and after each turn of a loop)
	ScreenOfWhoStops t_screen(5);
	EXPECT_EQ(value("test()"),
	          "error "
	          "488,4,1\n"
	          "241,3,1,forever\n"
	          "353,0,0,the templateControl\n"
	          "573,11,1,forever\n"
	          "241,11,1,test\n"
	          "353,0,0,the templateControl\n"
	          "219,0,1,test\n"
	          "831,0,1");
	EXPECT_EQ(value("turns()"), "4");
}

// What a script only tries says nothing of what is wrong. Then errors are told of again
TEST_F(script_language, tells_of_errors_after_what_is_only_tried)
{
	static const char *k_scripts[] =
	{
		"put \"b,a\" into tX\nsort items of tX by (each + \"a\")\nreturn tX",
		"put \"b,a\" into tX\nfilter items of tX where each + \"a\"\nreturn tX",
		"return merge(\"[[1 +]]<?put (?>\")",
		"return token 2 of \"a \" & quote & \"b\"",
		"convert \"no date\" to seconds\nreturn it",
		"do \"put (\"",
		"return value(\"1 +\")",
		"put 1 into tX[id]\nreturn tX[id]",
	};
	for (const char *t_script : k_scripts)
	{
		run(t_script);
		EXPECT_EQ(0, OXTErrorsLocked::Count()) << t_script;
		OXTeerror->clear();
		OXTperror->clear();
	}
	EXPECT_EQ(run("throw \"mine\""), "error mine");
}

namespace
{

// p_first, and then p_more p_count times
std::string row(const char *p_first, const char *p_more, int p_count, const char *p_last = "")
{
	std::string t_row = p_first;
	for (int i = 0; i < p_count; i++)
		t_row += p_more;
	return t_row + p_last;
}

} // namespace

TEST_F(script_language, counts_the_items_of_a_very_long_row)
{
	EXPECT_EQ(value(row("the number of items in (1", ",1", 20000, ")").c_str()), "20001");
}

// As in test_language_scripts.cpp: there is a value or an error
TEST_F(script_language, stops_at_a_chunk_that_is_too_deep_for_the_stack)
{
	std::string t_text = row("", "char 1 of (", 300000, "1");
	std::string t_value = value(row(t_text.c_str(), ")", 300000).c_str());
	EXPECT_TRUE(t_value == "1" || t_value.substr(0, 6) == "error ") << t_value.substr(0, 60);
	EXPECT_EQ(value("1+(2+(3+4))"), "10");
}

TEST_F(script_language, counts_70000_parameters)
{
	ASSERT_TRUE(m_object->compile(
		"function count pFirst\n"
		"   return pFirst && paramCount() && param(66000) && param(70000)\n"
		"end count\n")) << text_of(*OXTperror);
	EXPECT_EQ(value(row("count(\"a\"", ",2", 69998, ",\"z\")").c_str()), "a 70000 2 z");
}

// The rest of the engine asks the screen for the colors with names, which has no others (test_colornames.cpp)
TEST_F(script_language, has_the_same_colors_on_a_screen)
{
	OXTUIDC t_screen;
	OXTAutoStringRef t_names, t_names_of_screen;
	ASSERT_TRUE(OXTColorListNames(&t_names) && t_screen.getcolornames(&t_names_of_screen));
	EXPECT_EQ(text_of(*t_names_of_screen), text_of(*t_names));

	for (const char *t_text : { "light sea green", "#20B2AA", "32,178,170", "36", "no color" })
	{
		OXTAutoStringRef t_string;
		ASSERT_TRUE(OXTStringCreateWithCString(t_text, &t_string));

		OXTColor t_color = {}, t_color_of_screen = {};
		OXTStringRef t_name = nullptr, t_name_of_screen = nullptr;
		EXPECT_EQ(OXTColorParse(*t_string, t_color, &t_name),
				  t_screen.parsecolor(*t_string, t_color_of_screen, &t_name_of_screen)) << t_text;
		EXPECT_EQ(t_color.red, t_color_of_screen.red) << t_text;
		EXPECT_EQ(t_color.green, t_color_of_screen.green) << t_text;
		EXPECT_EQ(t_color.blue, t_color_of_screen.blue) << t_text;
		EXPECT_EQ(t_name, t_name_of_screen) << t_text;
		OXTValueRelease(t_name);
		OXTValueRelease(t_name_of_screen);

		OXTColor t_found = {}, t_found_by_screen = {};
		EXPECT_EQ(OXTColorLookup(*t_string, &t_found), t_screen.lookupcolor(*t_string, &t_found_by_screen)) << t_text;
		EXPECT_EQ(t_found.green, t_found_by_screen.green) << t_text;
	}
}
