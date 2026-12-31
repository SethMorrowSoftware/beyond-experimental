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

// OXT-Beyond: the script language with nothing around it, for tests. There is no stack, no
// screen and no event loop, and the engine has not started: SetUp makes all that a
// script needs to be compiled and to run, as long as it only works something out
// (docs/development/script-pipeline.md).
//
// The tests that engine_language_test_source_files lists (engine-sources.gypi) run twice: with
// the rest of an engine there, whose commands and objects are the real ones, and in a program
// that has nothing but the language (language_alone.h).

#ifndef __OXT_TEST_SCRIPT_LANGUAGE__
#define __OXT_TEST_SCRIPT_LANGUAGE__

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#ifdef TEST_LANGUAGE_ALONE
#include "language_alone.h"
#else
#include "globals.h"
#include "language-host.h"
#include "newobj.h"
#include "object.h"
#include "osspec.h"
#include "system.h"
#include "uidc.h"
#include "undolst.h"
#endif

#include "callstack.h"
#include "date.h"
#include "exec-context.h"
#include "hndlrlst.h"
#include "oxterror.h"
#include "oxtstring.h"
#include "scriptresult.h"
#include "variable.h"

#include <ctype.h>

#include <memory>
#include <string>
#include <vector>

inline std::string text_of(OXTStringRef p_string)
{
	OXTAutoStringRefAsUTF8String t_text;
	EXPECT_TRUE(t_text.Lock(p_string));
	return *t_text;
}

inline std::string text_of(OXTError& p_error)
{
	OXTAutoStringRef t_text;
	EXPECT_TRUE(p_error.copyasstringref(&t_text));
	return text_of(*t_text);
}

#ifndef TEST_LANGUAGE_ALONE

// An object that has a script, and is in no stack
class TestScript : public OXTObject
{
public:
	bool compile(OXTStringRef p_script)
	{
		return m_script.EnsureHandlers()->parse(this, p_script) == PS_NORMAL;
	}

	bool compile(const char *p_script)
	{
		return compile(OXTSTR(p_script));
	}

	bool visit_self(OXTObjectVisitor *) override
	{
		return true;
	}
};

// What of the engine there has to be, besides the language
class TestEngine
{
public:
	// What a script can say, and who runs what it calls
	static OXTSyntaxFactory *syntax(void)
	{
		return OXTEngineGetSyntax();
	}

	static void connect(void)
	{
		OXTEngineConnectLanguage();
	}

	void open(void)
	{
		if (OXTsystem == nil)
			OXTS_preinit();
		connect();
		m_old_screen = OXTscreen;
		OXTScreenReplace(nullptr);
	}

	// (an object takes itself out of these when it is deleted)
	void open_objects(void)
	{
		OXTUndoInitialize();
		OXTDeletedObjectsSetup();
	}

	void close_objects(void)
	{
		OXTDeletedObjectsTeardown();
		OXTUndoFinalize();
	}

	void close(void)
	{
		OXTScreenReplace(m_old_screen);
	}

private:
	OXTUIDC *m_old_screen = nullptr;
};

#endif

class ScriptLanguage : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
		X_initialize_names();
		m_engine.open();

		ASSERT_TRUE(OXTErrorsInitialize());
		ASSERT_TRUE(OXTScriptResultInitialize());
		OXTGlobalVariablesInitialize();
		ASSERT_TRUE(OXTGlobalVariablesOpen());
		ASSERT_TRUE(OXTDateTimeInitialize());
		OXTCallStackInitialize();

		m_engine.open_objects();
		m_object = make_object();
	}

	void TearDown() override
	{
		m_objects.clear();
		m_engine.close_objects();
		OXTDateTimeFinalize();
		OXTGlobalVariablesFinalize();
		OXTScriptResultFinalize();
		OXTErrorsFinalize();
		m_engine.close();
		OXTU_finalize_names();
		OXTFinalize();
	}

	// An object with a script, for as long as the test runs
	TestScript *make_object()
	{
		m_objects.emplace_back(new TestScript);
		return m_objects.back().get();
	}

	// What the script of m_object gives for an expression, or its error
	std::string value(const char *p_expression)
	{
		char t_here;
		OXTCallStackBegin(&t_here);
		OXTExecContext ctxt(m_object, m_object->gethandlers(), nullptr);
		OXTAutoValueRef t_value;
		OXTAutoStringRef t_text;
		ctxt.eval(ctxt, OXTSTR(p_expression), &t_value);
		if (ctxt.HasError())
		{
			std::string t_error = "error " + text_of(*OXTeerror);
			OXTeerror->clear();
			OXTperror->clear();
			return t_error;
		}
		EXPECT_TRUE(ctxt.ConvertToString(*t_value, &t_text));
		return text_of(*t_text);
	}

	// The same for a function's statements
	std::string run(const char *p_statements)
	{
		std::string t_script = std::string("function test\n") + p_statements + "\nend test";
		if (!m_object->compile(t_script.c_str()))
			return "does not compile: " + text_of(*OXTperror);
		return value("test()");
	}

	TestScript *m_object;

private:
	std::vector<std::unique_ptr<TestScript>> m_objects;
	TestEngine m_engine;
};

#endif
