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

#ifndef __OXT_TEST_SCRIPT_LANGUAGE__
#define __OXT_TEST_SCRIPT_LANGUAGE__

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "osspec.h"

#include "callstack.h"
#include "date.h"
#include "exec-context.h"
#include "globals.h"
#include "hndlrlst.h"
#include "language-host.h"
#include "mcerror.h"
#include "mcstring.h"
#include "object.h"
#include "scriptresult.h"
#include "system.h"
#include "uidc.h"
#include "undolst.h"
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

class ScriptLanguage : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
		X_initialize_names();
		if (OXTsystem == nil)
			OXTS_preinit();
		// (what a script can say, and who runs what it calls)
		OXTEngineConnectLanguage();
#if defined(_MACOSX)
		// (an engine on a Mac makes these when it starts, the server too)
		static uint1 s_upper[256], s_lower[256];
		for (int i = 0; i < 256; i++)
		{
			s_upper[i] = uint1(toupper(i));
			s_lower[i] = uint1(tolower(i));
		}
		if (OXTuppercasingtable == nullptr)
			OXTuppercasingtable = s_upper;
		if (OXTlowercasingtable == nullptr)
			OXTlowercasingtable = s_lower;
#endif
		m_old_screen = OXTscreen;
		OXTScreenReplace(nullptr);

		ASSERT_TRUE(OXTErrorsInitialize());
		ASSERT_TRUE(OXTScriptResultInitialize());
		OXTGlobalVariablesInitialize();
		ASSERT_TRUE(OXTGlobalVariablesOpen());
		ASSERT_TRUE(OXTDateTimeInitialize());
		OXTCallStackInitialize();

		// (an object takes itself out of these when it is deleted)
		OXTUndoInitialize();
		OXTDeletedObjectsSetup();
		m_object = make_object();
	}

	void TearDown() override
	{
		m_objects.clear();
		OXTDeletedObjectsTeardown();
		OXTUndoFinalize();
		OXTDateTimeFinalize();
		OXTGlobalVariablesFinalize();
		OXTScriptResultFinalize();
		OXTErrorsFinalize();
		OXTScreenReplace(m_old_screen);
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
	OXTUIDC *m_old_screen;
};

#endif
