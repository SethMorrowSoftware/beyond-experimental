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

// OXT-Beyond: the script language with nothing around it (script_language.h). What the
// language gives a script is in tests/lcs; what is held here is that it needs no more
// than this (docs/development/script-pipeline.md).

#include "script_language.h"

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

TEST_F(script_language, works_out_an_expression)
{
	static const struct { const char *expression, *value; } s_cases[] =
	{
		{ "1 + 2 * 3", "7" },
		{ "(1 + 2) * 3", "9" },
		{ "2 ^ 3 ^ 2", "512" },
		{ "-7 div 2 & comma & -7 mod 2", "-3,-1" },
		{ "\"3\" + \"4.5\"", "7.5" },
		{ "1 / 3", "0.333333" },
		{ "\"a\" & \"b\" && \"c\"", "ab c" },
		{ "\"A\" is \"a\"", "true" },
		{ "\"2.0\" is 2", "true" },
		{ "\"b\" < \"a\" or not (1 > 2)", "true" },
		{ "\"b\" is among the items of \"a,b,c\"", "true" },
		{ "char 2 to 4 of \"abcdef\"", "bcd" },
		{ "last word of \"x y  z\"", "z" },
		{ "item -2 of \"a,b,c\"", "b" },
		{ "the number of lines in (\"a\" & return & \"b\")", "2" },
		{ "toUpper(\"abc\") & the length of \"abc\"", "ABC3" },
		{ "offset(\"c\", \"abcabc\", 3)", "3" },
		{ "replaceText(\"a1b22\", \"[0-9]+\", \"-\")", "a-b-" },
		{ "format(\"%05.1f|%-3s|%x\", 3.14159, \"a\", 255)", "003.1|a  |ff" },
		{ "baseConvert(\"ff\", 16, 2)", "11111111" },
		{ "max(3, 1, 2) + sum(\"1,2,3\")", "9" },
		{ "base64Encode(\"abc\")", "YWJj" },
		{ "numToCodepoint(233) is \"E\" & numToCodepoint(769)", "true" },
		{ "value(\"6 * 7\")", "42" },
	};
	for (const auto& t_case : s_cases)
		EXPECT_EQ(value(t_case.expression), t_case.value) << t_case.expression;
}

TEST_F(script_language, knows_what_a_value_is)
{
	static const struct { const char *expression, *value; } s_cases[] =
	{
		{ "\"1e3\" is a number", "true" },
		{ "\"1.5\" is an integer", "false" },
		{ "\"yes\" is not a boolean", "true" },
		{ "\"1,2\" is a point", "true" },
		{ "\"1,2,3\" is a rect", "false" },
		{ "\"light sea green\" is a color", "true" },
		{ "\"#20B2A\" is a color", "false" },
		{ "\"abc\" is not an array", "true" },
		{ "\"abc\" is an ascii string", "true" },
		{ "the length of \"a\" is strictly an integer", "true" },
		{ "\"1\" is strictly an integer", "false" },
		{ "\"1\" is strictly a string", "true" },
		{ "(1 / 2) is strictly a real", "true" },
		{ "(1 is 1) is strictly a boolean", "true" },
		{ "textEncode(\"a\", \"UTF-8\") is strictly a binary string", "true" },
		{ "empty is not strictly nothing", "true" },
		{ "\"1,1\" is within \"0,0,2,2\"", "true" },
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

TEST_F(script_language, finds_patterns)
{
	EXPECT_EQ(run(
		"local x, y, a, b\n"
		"if not matchText(\"ab12\", \"([a-z]+)([0-9]+)\", x, y) then return \"none\"\n"
		"if not matchChunk(\"ab12\", \"(b1)\", a, b) then return \"none\"\n"
		"return y & x & a & b"), "12ab23");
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
		"local t\n"
		"repeat with i = 1 to 9\n"
		"   if i is 3 then next repeat\n"
		"   if i > 5 then exit repeat\n"
		"   put i after t\n"
		"end repeat\n"
		"repeat for each word w in \"a b c\"\n"
		"   put w after t\n"
		"end repeat\n"
		"repeat 2\n"
		"   put \".\" after t\n"
		"end repeat\n"
		"return t"), "1245abc..");
	EXPECT_EQ(run(
		"switch \"b\"\n"
		"case \"a\"\n   return 1\n"
		"case \"b\"\n"
		"case \"c\"\n   return 2\n"
		"default\n   return 3\n"
		"end switch"), "2");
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
	// (a word that means nothing is itself)
	EXPECT_EQ(run("return \"<\" & anyWord & \">\""), "<anyWord>");
}

TEST_F(script_language, calls_handlers)
{
	ASSERT_TRUE(m_object->compile(
		"local sCount = 0\n"
		"constant kTwo = 2\n"
		"\n"
		"function factorial n\n"
		"   if n <= 1 then return 1\n"
		"   return n * factorial(n - 1)\n"
		"end factorial\n"
		"\n"
		"private command increase @xNumber, pBy\n"
		"   add pBy to xNumber\n"
		"   add 1 to sCount\n"
		"end increase\n"
		"\n"
		"function increased\n"
		"   local t = 5\n"
		"   increase t, kTwo\n"
		"   increase t, kTwo\n"
		"   return t & comma & sCount\n"
		"end increased\n"
		"\n"
		"function parameters\n"
		"   return paramCount() & param(2)\n"
		"end parameters\n")) << text_of(*OXTperror);
	EXPECT_EQ(value("factorial(10)"), "3628800");
	EXPECT_EQ(value("increased()"), "9,2");
	// (the variables of a script stay)
	EXPECT_EQ(value("increased()"), "9,4");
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

TEST_F(script_language, keeps_what_goes_wrong_for_others_from_the_script)
{
	OXTExecContext ctxt(m_object, nullptr, nullptr);
	{
		OXTExecStatOfOthers t_others(ctxt);
		ctxt.Throw();
		EXPECT_TRUE(ctxt.HasError());
	}
	EXPECT_FALSE(ctxt.HasError());

	// And an error of the script's own is still there afterwards
	ctxt.Throw();
	{
		OXTExecStatOfOthers t_others(ctxt);
		EXPECT_FALSE(ctxt.HasError());
	}
	EXPECT_TRUE(ctxt.HasError());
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

TEST_F(script_language, notes_a_hundred_handlers_at_most)
{
	OXTExecContext t_first(m_object, nullptr, nullptr), t_other(m_object, nullptr, nullptr);
	OXTExecContext t_deeper(m_object, nullptr, nullptr);
	std::vector<std::unique_ptr<OXTScriptContextsEntry>> t_entries;
	t_entries.emplace_back(new OXTScriptContextsEntry(t_first));
	while (t_entries.size() < OXTScriptContexts::kMost)
		t_entries.emplace_back(new OXTScriptContextsEntry(t_other));
	t_entries.emplace_back(new OXTScriptContextsEntry(t_deeper, 7, 3));
	EXPECT_EQ(OXTScriptContexts::GetCount(), 100u);
	EXPECT_EQ(OXTScriptContexts::Get(0), &t_first);
	EXPECT_EQ(OXTScriptContexts::Get(99), &t_other);
	EXPECT_EQ(t_deeper.GetLine(), 0);

	// The one that was not noted takes nobody off
	t_entries.pop_back();
	EXPECT_EQ(OXTScriptContexts::GetCount(), 100u);
	t_entries.pop_back();
	EXPECT_EQ(OXTScriptContexts::GetCount(), 99u);
	while (!t_entries.empty())
		t_entries.pop_back();
	EXPECT_EQ(OXTScriptContexts::GetCount(), 0u);
}

TEST_F(script_language, knows_which_handler_the_debugger_looks_at)
{
	OXTExecContext t_outer(m_object, nullptr, nullptr), t_inner(m_object, nullptr, nullptr);
	EXPECT_EQ(OXTScriptContexts::GetDebugged(), nullptr);
	{
		OXTScriptContextsEntry t_waits(t_outer);
		EXPECT_EQ(OXTScriptContexts::GetDebugged(), nullptr);
		OXTScriptContexts::SetDebugged(1);
		EXPECT_EQ(OXTScriptContexts::GetDebugged(), nullptr);
		{
			OXTScriptContextsEntry t_waits_too(t_inner);
			EXPECT_EQ(OXTScriptContexts::GetDebugged(), &t_inner);
			OXTScriptContexts::SetDebugged(0);
			EXPECT_EQ(OXTScriptContexts::GetDebugged(), &t_outer);
			OXTScriptContexts::SetDebugged(1);
		}
		// It has ended. (What was on the stack there was used all the same)
		EXPECT_EQ(OXTScriptContexts::GetDebugged(), nullptr);
		OXTScriptContexts::SetDebugged(0);
		OXTScriptContexts::SetNoneDebugged();
		EXPECT_EQ(OXTScriptContexts::GetDebugged(), nullptr);
	}
}

TEST_F(script_language, has_global_variables)
{
	// "msg" and "each" are there without a declaration, in every script. (What "put"
	// does with "msg" is each platform's own: a server writes it to its page)
	OXTVariable *t_own = OXTGlobalVariablesGetNewest();
	ASSERT_TRUE(OXTGlobalVariablesGetMessageBox()->setvalueref(OXTNAME("3")));
	EXPECT_EQ(run("return msg + 1"), "4");
	EXPECT_EQ(value("msg"), "3");
	EXPECT_EQ(run("local tList\nput \"b,a,c\" into tList\nsort items of tList by each\nreturn tList"), "a,b,c");
	EXPECT_EQ(OXTGlobalVariablesGetNewest(), t_own);

	// Any other one is there from when a script names it, for all scripts
	EXPECT_EQ(run("global gFirst, gSecond\nput 7 into gFirst\nput 8 into gSecond\nreturn gFirst"), "7");
	EXPECT_EQ(run("global gFirst\nreturn gFirst"), "7");
	OXTVariable *t_second = OXTGlobalVariablesGetNewest();
	ASSERT_NE(t_second, nullptr);
	EXPECT_TRUE(t_second->hasname(OXTNAME("gSecond")));
	ASSERT_NE(t_second->getnext(), nullptr);
	EXPECT_TRUE(t_second->getnext()->hasname(OXTNAME("gFirst")));

	// The engine can add one of its own, and what came last can go again
	OXTVariable *t_engines = nullptr;
	ASSERT_TRUE(OXTVariable::createwithname(OXTNAME("$_OWN"), t_engines));
	ASSERT_TRUE(t_engines->setvalueref(OXTNAME("own")));
	OXTGlobalVariablesAdd(t_engines);
	EXPECT_EQ(OXTVariable::lookupglobal(OXTNAME("$_OWN")), t_engines);
	EXPECT_EQ(run("return $_OWN"), "own");
	// (a script that uses it goes first)
	ASSERT_TRUE(m_object->compile("on nothing\nend nothing"));
	OXTGlobalVariablesDeleteNewerThan(t_second);
	EXPECT_EQ(OXTGlobalVariablesGetNewest(), t_second);
	EXPECT_EQ(OXTVariable::lookupglobal(OXTNAME("$_OWN")), nullptr);
	EXPECT_EQ(OXTVariable::lookupglobal(OXTNAME("GFIRST")), t_second->getnext());
}

TEST_F(script_language, says_what_is_wrong_with_a_script)
{
	static const struct { const char *script; const char *first; uint2 line; } s_cases[] =
	{
		{ "on a\n   put 1 into\nend a", "", 2 },
		{ "on a\n   if true then\n      get 1\nend a", "", 4 },
		{ "on a\n   get \"no end\nend a", "", 2 },
		{ "on a\n   get (1 + \nend a", "", 2 },
		{ "local a, 2\n", "", 1 },
		{ "on a\n\n\n   repeat with 5\n   end repeat\nend a", "", 4 },
	};
	for (const auto& t_case : s_cases)
	{
		EXPECT_FALSE(m_object->compile(t_case.script)) << t_case.script;
		uint2 t_line, t_column;
		OXTperror->geterrorloc(t_line, t_column);
		EXPECT_EQ(t_line, t_case.line) << t_case.script << "\n" << text_of(*OXTperror);
		EXPECT_TRUE(OXTeerror->isclear());
	}
	// The next one is not blamed for it
	EXPECT_TRUE(m_object->compile("on a\nend a"));
	EXPECT_TRUE(OXTperror->isclear());
}

// The key of an array that is wrong, and a text or a comment that has no end, are errors:
// "set the script" says so, and the IDE shows them. But the script compiles, and runs
TEST_F(script_language, notes_an_error_and_compiles)
{
	static const struct { const char *script; Parse_errors error; } s_cases[] =
	{
		{ "function test\n   get tList[ ]\n   return 5\nend test", PE_VARIABLE_BADINDEX },
		{ "function test\n   get tList[\"a\"\n   return 5\nend test", PE_VARIABLE_NORBRACE },
		{ "function test\"\n   return 5\nend test", PE_PARSE_BADLIT },
		{ "function test/* more\n   return 5\nend test", PE_PARSE_BADCHAR },
	};
	for (const auto& t_case : s_cases)
	{
		EXPECT_TRUE(m_object->compile(t_case.script)) << t_case.script;
		EXPECT_NE(text_of(*OXTperror).find(std::to_string(t_case.error)), std::string::npos) << t_case.script << "\n" << text_of(*OXTperror);
		OXTperror->clear();
		EXPECT_EQ(value("test()"), "5") << t_case.script;
	}
}

// Whoever reads a script tells the script point what is wrong with it. That knows the
// line, the word that was read last, and the column. (That is where the word before it
// begins, in every engine since LiveCode's.)
TEST_F(script_language, writes_down_where_a_script_is_wrong)
{
	OXTScriptPoint sp(m_object, nullptr, OXTSTR("get one two\n  put three"));
	Symbol_type t_type;
	for (int i = 0; i < 3; i++)
		ASSERT_EQ(sp.next(t_type), PS_NORMAL);
	sp.adderror(PE_GET_BADEXP);
	ASSERT_EQ(sp.next(t_type), PS_EOL);
	ASSERT_EQ(sp.skip_eol(), PS_NORMAL);
	ASSERT_EQ(sp.next(t_type), PS_NORMAL);
	sp.adderror(PE_STATEMENT_NOTSEP);
	// Or it is told where, for what began before that
	sp.adderror(PE_PUT_BADEXP, 7, 3);
	EXPECT_EQ(text_of(*OXTperror),
			  std::to_string(PE_GET_BADEXP) + ",1,5,two\n" +
			  std::to_string(PE_STATEMENT_NOTSEP) + ",2,1,put\n" +
			  std::to_string(PE_PUT_BADEXP) + ",7,3");
	OXTperror->clear();

	// What is only tried is not written down
	{
		OXTErrorsLocked t_locked;
		sp.adderror(PE_GET_BADEXP);
		sp.adderror(PE_PUT_BADEXP, 7, 3);
	}
	EXPECT_TRUE(OXTperror->isclear());
	EXPECT_TRUE(OXTeerror->isclear());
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

TEST_F(script_language, catches_an_error)
{
	EXPECT_EQ(run(
		"local t\n"
		"try\n"
		"   put \"a\" after t\n"
		"   throw \"mine\"\n"
		"   put \"b\" after t\n"
		"catch tError\n"
		"   put tError after t\n"
		"finally\n"
		"   put \"c\" after t\n"
		"end try\n"
		"return t"), "aminec");
	EXPECT_TRUE(OXTeerror->isclear());
	EXPECT_EQ(run("throw \"mine\""), "error mine");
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

TEST_F(script_language, stops_at_an_exit_to_top)
{
	ASSERT_TRUE(m_object->compile(
		"local sSteps\n"
		"function steps\n"
		"   return sSteps\n"
		"end steps\n"
		"function nothing\n"
		"end nothing\n"
		"function outer pCall\n"
		"   put \"a\" into sSteps\n"
		"   try\n"
		"      inner\n"
		"   catch tError\n"
		"      put \"no error\" after sSteps\n"
		"   finally\n"
		"      if pCall then get nothing()\n"
		"      put \"f\" after sSteps\n"
		"   end try\n"
		"   put \"c\" after sSteps\n"
		"end outer\n"
		"on inner\n"
		"   put \"b\" after sSteps\n"
		"   exit to top\n"
		"   put \"d\" after sSteps\n"
		"end inner\n"));
	EXPECT_EQ(value("outer(false)"), "");
	// It is no error, and whoever has started it has to see to it
	EXPECT_TRUE(OXTExitToTop::IsAsked());
	OXTExitToTop::SetAsked(false);
	// The finally part starts, but goes no further than its first statement
	EXPECT_EQ(value("steps()"), "ab");

	// The call of a function there ends it, and all goes on
	EXPECT_EQ(value("outer(true)"), "");
	EXPECT_FALSE(OXTExitToTop::IsAsked());
	EXPECT_EQ(value("steps()"), "abfc");
}

// However a try is left, it is no longer open. While one is, a message that the engine sends
// says nothing of its error
TEST_F(script_language, leaves_no_try_open)
{
	static const char *k_scripts[] =
	{
		"try\nend try",
		"try\nput 1 into tX\nend try",
		"try\nthrow \"a\"\nend try",
		"try\nreturn 1\ncatch e\nend try",
		"try\nthrow \"a\"\ncatch e\nthrow \"b\"\nend try",
		"try\nthrow \"a\"\ncatch e\nthrow \"b\"\nfinally\nput 1 into tX\nend try",
		"try\nthrow \"a\"\ncatch e\nput 1 into tX\nfinally\nthrow \"c\"\nend try",
		"try\nthrow \"a\"\ncatch e\npass test\nend try",
		"try\ntry\nthrow \"a\"\nfinally\nreturn 2\nend try\ncatch e\nend try",
		"repeat 2\ntry\nexit repeat\nfinally\nnext repeat\nend try\nend repeat",
		"try\nexit to top\nfinally\nput 1 into tX\nend try",
	};
	for (const char *t_script : k_scripts)
	{
		run(t_script);
		EXPECT_EQ(0, OXTOpenTry::Count()) << t_script;
		OXTExitToTop::SetAsked(false);
		OXTeerror->clear();
	}

	OXTOpenTry t_one;
	EXPECT_EQ(1, OXTOpenTry::Count());
	EXPECT_EQ(run("try\nthrow \"a\"\ncatch e\nreturn e\nend try"), "a");
	EXPECT_EQ(1, OXTOpenTry::Count());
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

TEST_F(script_language, stops_a_handler_that_calls_itself_without_end)
{
#if defined(__SANITIZE_ADDRESS__)
	// (Each call takes more of the stack then, and it would stop at fewer lines)
	char t_here;
	OXTCallStackBegin(&t_here);
	OXTCallStackSetRecursionLimit(3 * OXTCallStackGetRecursionLimit(), &t_here);
#endif
	std::string t_error = run("return test()");
	EXPECT_EQ(t_error.substr(0, 12), "error 2,0,0\n");
	// There are no more lines than these, however deep it was
	EXPECT_EQ(std::count(t_error.begin(), t_error.end(), '\n') + 1, 1025);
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

// Each operator works out all that is before it, so the last one would wait on the stack
// for as many as there are here
TEST_F(script_language, works_out_rows_that_are_longer_than_the_stack)
{
	EXPECT_EQ(value(row("0", "+1", 200000).c_str()), "200000");
	EXPECT_EQ(value(row("200000", "-1", 200000).c_str()), "0");
	EXPECT_EQ(value(row("true", " and true", 200000).c_str()), "true");
	EXPECT_EQ(value(row("the length of (\"\"", "&\"a\"", 20000, ")").c_str()), "20000");
	EXPECT_EQ(value(row("the number of items in (1", ",1", 20000, ")").c_str()), "20001");
	EXPECT_EQ(value(row("", "not ", 200001, "true").c_str()), "false");
	EXPECT_EQ(value(row(row("", "-(", 200001, "1").c_str(), ")", 200001).c_str()), "-1");
}

// Where each needs the value of the next one, there is a value or an error
TEST_F(script_language, stops_at_what_is_too_deep_for_the_stack)
{
	EXPECT_EQ(value(row(row("", "1+(", 1000, "1").c_str(), ")", 1000).c_str()), "1001");
	EXPECT_EQ(value(row(row("", "abs(", 1000, "-1").c_str(), ")", 1000).c_str()), "1");
	EXPECT_EQ(value(row("2", "^1", 1000).c_str()), "2");

	static const struct { const char *more, *middle, *end; } s_cases[] =
	{
		{ "1+(", "1", ")" },
		{ "abs(", "1", ")" },
		{ "1^", "1", "" },
		{ "(", "1", ")" },
		{ "char 1 of (", "1", ")" },
	};
	for (const auto& t_case : s_cases)
	{
		std::string t_text = row("", t_case.more, 300000, t_case.middle);
		std::string t_value = value(row(t_text.c_str(), t_case.end, 300000).c_str());
		EXPECT_TRUE(t_value == "1" || t_value == "300001" || t_value.substr(0, 6) == "error ")
			<< t_case.more << ": " << t_value.substr(0, 60);
	}

	// All works as before after that
	EXPECT_EQ(value("1+(2+(3+4))"), "10");
}

TEST_F(script_language, tells_70000_variables_of_a_handler_apart)
{
	OXTHandler t_handler(HT_FUNCTION, false);
	OXTNewAutoNameRef t_late;
	for (uindex_t i = 0; i < 70000; i++)
	{
		OXTAutoStringRef t_text;
		OXTNewAutoNameRef t_name;
		ASSERT_TRUE(OXTStringFormat(&t_text, "v%u", i));
		ASSERT_TRUE(OXTNameCreate(*t_text, &t_name));
		if (i == 66000)
			t_late = *t_name;

		OXTVarref *t_ref = nullptr;
		ASSERT_EQ(t_handler.newvar(*t_name, kOXTEmptyString, &t_ref), PS_NORMAL);
		ASSERT_EQ(t_ref->getindex(), i);
		delete t_ref;
	}

	OXTVarref *t_ref = nullptr;
	ASSERT_EQ(t_handler.findvar(*t_late, &t_ref), PS_NORMAL);
	EXPECT_EQ(t_ref->getindex(), 66000u);
	delete t_ref;

	// As when a statement that has declared some does not compile
	uindex_t t_counts[3];
	t_handler.getdeclarations(t_counts);
	EXPECT_EQ(t_counts[0], 70000u);
	t_counts[0] = 3;
	t_handler.undeclare(t_counts);
	t_handler.getdeclarations(t_counts);
	EXPECT_EQ(t_counts[0], 3u);
	ASSERT_EQ(t_handler.newvar(*t_late, kOXTEmptyString, &t_ref), PS_NORMAL);
	EXPECT_EQ(t_ref->getindex(), 3u);
	delete t_ref;
}

TEST_F(script_language, counts_70000_parameters)
{
	ASSERT_TRUE(m_object->compile(
		"function count pFirst\n"
		"   return pFirst && paramCount() && param(66000) && param(70000)\n"
		"end count\n")) << text_of(*OXTperror);
	EXPECT_EQ(value(row("count(\"a\"", ",2", 69998, ",\"z\")").c_str()), "a 70000 2 z");
}

TEST_F(script_language, goes_to_the_right_case_of_a_very_long_switch)
{
	std::string t_script = "local t\nrepeat for each item n in \"2,40000,69999,none\"\nswitch n\n";
	for (int i = 0; i < 70000; i++)
	{
		std::string t_number = std::to_string(i);
		t_script += "case " + t_number + "\nput " + t_number + " & comma after t\nbreak\n";
	}
	t_script += "default\nput \"default\" after t\nend switch\nend repeat\nreturn t";
	EXPECT_EQ(run(t_script.c_str()), "2,40000,69999,default");
}
