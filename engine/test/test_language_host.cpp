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

// OXT-Beyond: the script language with another engine around it than this one. What the
// language asks of the rest of the engine goes through a few interfaces, and the engine's
// own answers are given to it by MCEngineConnectLanguage (language-host.h). Here a test
// answers, or nobody does (docs/development/script-pipeline.md).

#include "script_language.h"

#include "actions.h"
#include "clipboard-keys.h"
#include "handler.h"
#include "newobj.h"
#include "param.h"
#include "scriptcalls.h"
#include "scriptdebugger.h"
#include "scriptobject.h"
#include "statemnt.h"

#include <vector>

namespace
{

class language_host : public ScriptLanguage
{
protected:
	void TearDown() override
	{
		// (the other tests have the engine's own)
		MCEngineConnectLanguage();
		ScriptLanguage::TearDown();
	}
};

// Runs the handlers that scripts call
struct Calls
{
	static std::vector<std::string> s_calls;

	static void resolve(MCExecContext&, MCNameRef, bool, MCHandler*& r_handler)
	{
		r_handler = nullptr;
	}

	static void call(MCExecContext& ctxt, MCHandler *, MCParameter *p_parameters, MCNameRef p_name, uint2, uint2, bool, bool p_is_function)
	{
		std::string t_call = text_of(MCNameGetString(p_name));
		for (MCParameter *t_parameter = p_parameters; t_parameter != nullptr; t_parameter = t_parameter->getnext())
		{
			MCAutoValueRef t_value;
			MCAutoStringRef t_text;
			ASSERT_TRUE(t_parameter->eval_argument(ctxt, &t_value));
			ASSERT_TRUE(ctxt.ConvertToString(*t_value, &t_text));
			t_call += " " + text_of(*t_text);
		}
		s_calls.push_back(t_call);
		if (p_is_function)
		{
			MCAutoNumberRef t_number;
			ASSERT_TRUE(MCNumberCreateWithInteger(integer_t(s_calls.size()), &t_number));
			ctxt.SetTheResultToValue(*t_number);
		}
	}
};

std::vector<std::string> Calls::s_calls;

// "beep" is a statement of the test's own; the rest is the engine's
class Syntax : public MCSyntaxFactory
{
public:
	int beeps = 0;

	class Beep : public MCStatement
	{
	public:
		Beep(Syntax& p_syntax)
			: m_syntax(p_syntax)
		{
		}

		void exec_ctxt(MCExecContext&) override
		{
			m_syntax.beeps++;
		}

	private:
		Syntax& m_syntax;
	};

	MCStatement *NewStatement(int2 p_which) override
	{
		return p_which == S_BEEP ? new Beep(*this) : MCEngineGetSyntax()->NewStatement(p_which);
	}

	MCExpression *NewFunction(int2 p_which) override
	{
		return MCEngineGetSyntax()->NewFunction(p_which);
	}

	MCExpression *NewOperator(int2 p_which) override
	{
		return MCEngineGetSyntax()->NewOperator(p_which);
	}

	MCExpression *NewChunk() override
	{
		return MCEngineGetSyntax()->NewChunk();
	}

	MCExpression *NewProperty() override
	{
		return MCEngineGetSyntax()->NewProperty();
	}
};

// Hears of everything that a script does
class TestDebugger : public MCScriptDebugger, public MCScriptDebuggerHost
{
public:
	std::string heard;
	bool takes_errors = false;

	TestDebugger()
	{
		s_is_stepping = true;
		s_watch_count = 1;
	}

	~TestDebugger()
	{
		s_is_stepping = false;
		s_watch_count = 0;
	}

	void Trace(MCExecContext&, uint2 p_line, uint2 p_column) override
	{
		heard += "line " + std::to_string(p_line) + (p_column == 0 ? " of a handler, " : ", ");
	}

	void Break(MCExecContext&, uint2 p_line, uint2) override
	{
		heard += "breakpoint in line " + std::to_string(p_line) + ", ";
	}

	void VariableChanged(MCExecContext& ctxt, MCNameRef p_name, bool p_is_global, const MCExecValue& p_value) override
	{
		MCExecValue t_copy;
		MCExecTypeCopy(p_value, t_copy);
		MCAutoValueRef t_value;
		MCAutoStringRef t_text;
		MCExecTypeConvertToValueRefAndReleaseAlways(ctxt, t_copy.type, &t_copy.valueref_value, &t_value);
		ASSERT_TRUE(ctxt.ConvertToString(*t_value, &t_text));
		heard += std::string(p_is_global ? "global " : "") + text_of(MCNameGetString(p_name)) + " is " + text_of(*t_text) + ", ";
	}

	bool Error(MCExecContext&, uint2 p_line, uint2, uint2) override
	{
		heard += "error in line " + std::to_string(p_line) + ", ";
		return takes_errors;
	}

	void SetMessageBox(MCExecContext&, MCStringRef p_text) override
	{
		heard += "message " + text_of(p_text) + ", ";
	}
};

// Has work for after a statement
class Actions : public MCActionsHost
{
public:
	std::string done;
	bool is_due = false;

	void DrainDeletedObjects() override
	{
		done += "objects ";
	}

	void UpdateScreen() override
	{
		done += "screen ";
	}

	void AnswerEndSignal() override
	{
		done += "signal ";
	}

	bool IsScreenUpdateDue() override
	{
		return is_due;
	}
};

// Has something on the clipboard, and something else is dragged
class ClipboardKeys : public MCClipboardKeysHost
{
public:
	void IsAmongTheKeys(MCExecContext&, bool p_dragged, MCNameRef p_key, bool& r_result) override
	{
		r_result = text_of(MCNameGetString(p_key)) == (p_dragged ? "files" : "text");
	}

	void IsAmongTheRawKeys(MCExecContext&, bool p_dragged, MCNameRef p_key, bool& r_result) override
	{
		r_result = text_of(MCNameGetString(p_key)) == (p_dragged ? "text/uri-list" : "UTF8_STRING");
	}

	void IsAmongTheFullKeys(MCExecContext&, bool p_dragged, MCNameRef p_key, bool& r_result) override
	{
		r_result = text_of(MCNameGetString(p_key)) == (p_dragged ? "files" : "unicode text");
	}
};

// Every object is in a HyperCard stack, and has a name
class ScriptObjects : public MCScriptObjectHost
{
public:
	MCObjectHandle GetHandle(MCObject *) override
	{
		return nullptr;
	}

	void GetLongId(MCExecContext&, MCObject *, MCStringRef& r_long_id) override
	{
		EXPECT_TRUE(MCStringCreateWithCString("an object", r_long_id));
	}

	bool IsHyperTalkCompatible(MCObject *) override
	{
		return true;
	}

	MCVarref *GetIt(MCObject *) override
	{
		return nullptr;
	}

	bool IsBehavior(MCObject *, MCHandlerlist *) override
	{
		return false;
	}

	void KeepBehaviorVariables(MCObject *, uint32_t *, MCVariable *, MCValueRef *, uint32_t) override
	{
	}

	void ClearBehaviorVariables(MCObject *) override
	{
	}

	MCVariable *GetBehaviorVariable(MCParentScriptUse *, MCObject *, uint32_t) override
	{
		return nullptr;
	}
};

} // namespace

TEST_F(language_host, hands_over_what_a_script_calls)
{
	static const MCScriptCallHost s_calls = { Calls::resolve, Calls::call };
	Calls::s_calls.clear();
	ASSERT_TRUE(m_object->compile("function test\n   say \"a\", 1 + 2\n   return asked(\"b\") + 40\nend test"));
	MCHandler *t_test = nullptr;
	ASSERT_EQ(m_object->gethandlers()->findhandler(HT_FUNCTION, MCNAME("test"), t_test), ES_NORMAL);
	MCScriptCallSetHost(&s_calls);

	char t_here;
	MCCallStackBegin(&t_here);
	MCExecContext ctxt(m_object, m_object->gethandlers(), t_test);
	EXPECT_EQ(t_test->exec(ctxt, nullptr), ES_NORMAL);
	EXPECT_EQ(Calls::s_calls, (std::vector<std::string>{ "say a 3", "asked b" }));

	// Nobody runs it: that is an error, and no crash
	MCScriptCallSetHost(nullptr);
	EXPECT_EQ(value("asked(1)").substr(0, 6), "error ");
	EXPECT_EQ(Calls::s_calls.size(), 2);
}

TEST_F(language_host, compiles_the_statements_it_is_given)
{
	Syntax t_syntax;
	MCSyntaxSetFactory(&t_syntax);
	EXPECT_EQ(run("repeat 3\nbeep\nend repeat\nif 2 > 1 then beep\nreturn \"done\""), "done");
	EXPECT_EQ(t_syntax.beeps, 4);
	// (what this compiled has to go before the factory does)
	ASSERT_TRUE(m_object->compile(""));
}

TEST_F(language_host, tells_the_debugger_what_a_script_does)
{
	static const char s_statements[] = "local tNumber\nput 3 into tNumber\nadd 1 to tNumber\nreturn tNumber";
	TestDebugger t_debugger;
	MCScriptDebuggerSetHost(&t_debugger);
	EXPECT_EQ(run(s_statements), "4");
	EXPECT_EQ(t_debugger.heard, "line 1 of a handler, line 2, line 3, tNumber is 3, line 4, tNumber is 4, line 5, line 6 of a handler, ");
	t_debugger.heard.clear();
	EXPECT_EQ(run("throw \"no\"").substr(0, 6), "error ");
	EXPECT_NE(t_debugger.heard.find("line 2, error in line 2, "), std::string::npos) << t_debugger.heard;
	MCExecContext ctxt(m_object, nullptr, nullptr);
	t_debugger.heard.clear();
	MCB_break(ctxt, 7, 1);
	MCB_setmsg(ctxt, MCSTR("hello"));
	EXPECT_EQ(t_debugger.heard, "breakpoint in line 7, message hello, ");

	// Nobody is there: the script runs the same
	MCScriptDebuggerSetHost(nullptr);
	t_debugger.heard.clear();
	EXPECT_EQ(run(s_statements), "4");
	EXPECT_EQ(run("throw \"no\"").substr(0, 6), "error ");
	MCB_break(ctxt, 7, 1);
	MCB_setmsg(ctxt, MCSTR("hello"));
	EXPECT_EQ(t_debugger.heard, "");
}

TEST_F(language_host, leaves_work_for_after_a_statement)
{
	Actions t_actions;
	MCActionsInitialize();
	MCActionsSetHost(&t_actions);
	MCActionsRunAfterStatement();
	EXPECT_EQ(t_actions.done, "");

	// The screen waits until it is due, and nothing else does
	MCActionsSchedule(kMCActionsUpdateScreen | kMCActionsDrainDeletedObjects);
	MCActionsRunAfterStatement();
	EXPECT_EQ(t_actions.done, "objects ");
	MCActionsRunAfterStatement();
	EXPECT_EQ(t_actions.done, "objects ");
	t_actions.is_due = true;
	MCActionsRunAfterStatement();
	EXPECT_EQ(t_actions.done, "objects screen ");
	MCActionsRunAfterStatement();
	EXPECT_EQ(t_actions.done, "objects screen ");

	// The signal is last, as the engine may end there
	t_actions.done.clear();
	MCActionsSchedule(kMCActionsAnswerEndSignal | kMCActionsUpdateScreen | kMCActionsDrainDeletedObjects);
	MCActionsRunAll();
	EXPECT_EQ(t_actions.done, "objects screen signal ");

	// Nobody does it: it stays to be done
	t_actions.done.clear();
	MCActionsSetHost(nullptr);
	MCActionsSchedule(kMCActionsDrainDeletedObjects);
	MCActionsRunAll();
	MCActionsSetHost(&t_actions);
	MCActionsRunAll();
	EXPECT_EQ(t_actions.done, "objects ");
}

TEST_F(language_host, asks_what_is_on_the_clipboard)
{
	static const struct { const char *expression, *value; } s_cases[] =
	{
		{ "\"text\" is among the keys of the clipboardData", "true" },
		{ "\"text\" is not among the keys of the clipboardData", "false" },
		{ "\"files\" is among the keys of the clipboardData", "false" },
		{ "\"files\" is among the keys of the dragData", "true" },
		{ "\"UTF8_STRING\" is among the keys of the rawClipboardData", "true" },
		{ "\"text/uri-list\" is not among the keys of the rawDragData", "false" },
		{ "\"unicode text\" is among the keys of the fullClipboardData", "true" },
		{ "\"files\" is not among the keys of the fullDragData", "false" },
	};
	ClipboardKeys t_keys;
	MCClipboardKeysSetHost(&t_keys);
	for (const auto& t_case : s_cases)
		EXPECT_EQ(value(t_case.expression), t_case.value) << t_case.expression;

	// Nobody knows: there is nothing
	MCClipboardKeysSetHost(nullptr);
	EXPECT_EQ(value("\"text\" is among the keys of the clipboardData"), "false");
	EXPECT_EQ(value("\"text\" is not among the keys of the clipboardData"), "true");
}

TEST_F(language_host, asks_about_the_object_of_a_script)
{
	// Arithmetic is HyperCard's there
	EXPECT_NE(value("1 / 0"), "INF");
	ScriptObjects t_objects;
	MCScriptObjectSetHost(&t_objects);
	EXPECT_EQ(value("1 / 0"), "INF");

	MCExecContext ctxt(m_object, nullptr, nullptr);
	MCAutoStringRef t_long_id;
	MCScriptObjectGetLongId(ctxt, m_object, &t_long_id);
	EXPECT_EQ(text_of(*t_long_id), "an object");

	// Nobody knows it: it is an object like any other, with no name
	MCScriptObjectSetHost(nullptr);
	EXPECT_NE(value("1 / 0"), "INF");
	EXPECT_EQ(value("6 * 7"), "42");
	EXPECT_FALSE(MCScriptObjectIsHyperTalkCompatible(m_object));
	EXPECT_FALSE(MCScriptObjectGetHandle(m_object).IsValid());
}
