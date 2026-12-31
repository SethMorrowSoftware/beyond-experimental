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

// OXT-Beyond: the lists of what is wrong (oxterror.h), and what becomes of an
// error that no script caught (uncaughterror.h). What a script gets from an error
// is in tests/lcs/core/execution/errors.livecodescript.

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "osspec.h"

#include "globals.h"
#include "scriptresult.h"
#include "oxterror.h"
#include "object.h"
#include "param.h"
#include "saveprops.h"
#include "startup.h"
#include "system.h"
#include "uidc.h"
#include "uncaughterror.h"
#include "undolst.h"
#include "util.h"
#include "variable.h"

#include <ctype.h>

#include <algorithm>
#include <string>
#include <vector>

namespace
{

std::string text_of(OXTStringRef p_string)
{
	OXTAutoMallocPointer<char> t_text;
	EXPECT_TRUE(OXTStringConvertToCString(p_string, &t_text));
	return *t_text;
}

std::string text_of(OXTError& p_error)
{
	OXTAutoStringRef t_text;
	EXPECT_TRUE(p_error.copyasstringref(&t_text));
	return text_of(*t_text);
}

typedef std::vector<std::string> Log;

// An object that writes down what it is told
class Listener : public OXTObject
{
public:
	Listener(OXTNameRef p_name, Log& p_log)
		: m_log(p_log)
	{
		setname(p_name);
	}

	bool visit_self(OXTObjectVisitor *) override
	{
		return true;
	}

	void timer(OXTNameRef p_message, OXTParameter *p_parameters) override
	{
		std::string t_line = text_of(OXTNameGetString(getname())) + ": " + text_of(OXTNameGetString(p_message));
		for (OXTParameter *t_parameter = p_parameters; t_parameter != nullptr; t_parameter = t_parameter->getnext())
			t_line += " [" + text_of(static_cast<OXTStringRef>(t_parameter->getvalueref_argument())) + "]";
		m_log.push_back(t_line);
	}

private:
	Log& m_log;
};

class errors : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());

		// The parts of a running engine that an object, an error and the
		// pending messages reach
		if (OXTsystem == nil)
			OXTS_preinit();
#if defined(_MACOSX)
		// (an engine on a Mac makes this when it starts. The name of an object
		// without an owner needs it.)
		static uint1 s_upper[256];
		for (int i = 0; i < 256; i++)
			s_upper[i] = uint1(toupper(i));
		if (OXTuppercasingtable == nullptr)
			OXTuppercasingtable = s_upper;
#endif
		m_screen = OXTscreen;
		m_execution = OXTeerror;
		m_parsing = OXTperror;
		m_has_ui = OXTStartupHasUI();
		m_error_dialog = OXTM_error_dialog;
		OXTUndoInitialize();
		ASSERT_TRUE(OXTScriptResultInitialize());
		OXTeerror = new OXTError;
		OXTperror = new OXTError;
		OXTStartupSetEnginePath(OXTSTR("engine"));
		OXTStartupSetHasUI(true);
		OXTM_error_dialog = OXTNAME("errorDialog");
		OXTDeletedObjectsSetup();
		OXTScreenReplace(new OXTUIDC);
		m_a = new Listener(OXTNAME("a"), m_log);
		m_b = new Listener(OXTNAME("b"), m_log);
	}

	void TearDown() override
	{
		delete m_a;
		delete m_b;
		OXTErrorsSetObject(nil);
		OXTErrorDialogsSetReceiver(nil);
		OXTDeletedObjectsTeardown();
		delete OXTscreen;
		delete OXTeerror;
		delete OXTperror;
		OXTScriptResultFinalize();
		OXTUndoFinalize();
		OXTScreenReplace(m_screen);
		OXTeerror = m_execution;
		OXTperror = m_parsing;
		OXTStartupFinalize();
		OXTStartupSetHasUI(m_has_ui);
		OXTM_error_dialog = m_error_dialog;
		OXTFinalize();
	}

	// What the objects have been told since the last time
	Log told(void)
	{
		// (a wait of no time handles one message)
		size_t t_count;
		do
		{
			t_count = m_log.size();
			OXTscreen->wait(0, True, False);
		}
		while (m_log.size() > t_count);
		Log t_log;
		t_log.swap(m_log);
		return t_log;
	}

	Log m_log;
	Listener *m_a = nullptr;
	Listener *m_b = nullptr;

private:
	OXTUIDC *m_screen;
	OXTError *m_execution;
	OXTError *m_parsing;
	bool m_has_ui;
	OXTNameRef m_error_dialog;
};

} // namespace

TEST_F(errors, a_list_has_a_line_for_each_step)
{
	OXTError t_error;
	EXPECT_TRUE(t_error.isclear());
	t_error.add(153, 2, 5);
	t_error.add(223, 2, 1);
	t_error.add(241, 2, 1, OXTNAME("x"));
	t_error.add(353, 0, 0, "button \"a\"");
	EXPECT_EQ(text_of(t_error), "153,2,5\n223,2,1\n241,2,1,x\n353,0,0,button \"a\"");
	EXPECT_FALSE(t_error.isempty());
	EXPECT_FALSE(t_error.isclear());
}

TEST_F(errors, its_place_is_that_of_the_first_step_that_has_one)
{
	OXTError t_error;
	uint2 t_line, t_column;
	t_error.add(77, 0, 0);
	t_error.geterrorloc(t_line, t_column);
	EXPECT_EQ(t_line, 0);
	t_error.add(153, 7, 3);
	t_error.add(241, 9, 1);
	t_error.geterrorloc(t_line, t_column);
	EXPECT_EQ(t_line, 7);
	EXPECT_EQ(t_column, 3);
	t_error.clear();
	t_error.geterrorloc(t_line, t_column);
	EXPECT_EQ(t_line, 0);
	EXPECT_EQ(t_column, 0);
}

TEST_F(errors, its_owner_has_the_script_that_its_place_is_in)
{
	OXTError t_error;
	EXPECT_EQ(t_error.geterrorowner(), nullptr);
	t_error.add(153, 7, 3);
	EXPECT_EQ(t_error.geterrorowner(), nullptr);
	t_error.adderrorowner(m_a->GetHandle());
	// (the one that called it)
	t_error.add(241, 9, 1);
	t_error.adderrorowner(m_b->GetHandle());
	EXPECT_EQ(t_error.geterrorowner(), m_a);

	OXTError t_copy;
	t_copy.copyfrom(t_error);
	EXPECT_EQ(t_copy.geterrorowner(), m_a);

	// Another place is another's
	t_error.seterrorloc(3, 1);
	EXPECT_EQ(t_error.geterrorowner(), nullptr);
	t_error.adderrorowner(m_b->GetHandle());
	EXPECT_EQ(t_error.geterrorowner(), m_b);
	t_error.clear();
	EXPECT_EQ(t_error.geterrorowner(), nullptr);
}

TEST_F(errors, an_owner_that_is_no_more_is_none)
{
	OXTError t_error;
	Listener *t_deleted = new Listener(OXTNAME("c"), m_log);
	t_error.add(153, 7, 3);
	t_error.adderrorowner(t_deleted->GetHandle());
	delete t_deleted;
	EXPECT_EQ(t_error.geterrorowner(), nullptr);
	// ...and the one that called it does not have the line
	t_error.add(241, 9, 1);
	t_error.adderrorowner(m_a->GetHandle());
	EXPECT_EQ(t_error.geterrorowner(), nullptr);
}

TEST_F(errors, a_step_is_one_line)
{
	OXTError t_error;
	t_error.add(161, 1, 1, "put (\nput 1");
	EXPECT_EQ(text_of(t_error), "161,1,1,put (");
}

TEST_F(errors, there_are_1025_lines_at_most)
{
	// (an error of a handler that calls itself without end)
	OXTError t_error;
	for (int i = 0; i < 3000; i++)
		t_error.add(241, 1, 1);
	std::string t_text = text_of(t_error);
	EXPECT_EQ(std::count(t_text.begin(), t_text.end(), '\n'), 1024);
	t_error.clear();
	t_error.add(241, 1, 1);
	EXPECT_EQ(text_of(t_error), "241,1,1");
}

TEST_F(errors, nothing_is_added_while_errors_are_locked)
{
	// ("there is a", say, looks for something and wants no word of it)
	OXTError t_error;
	{
		OXTErrorsLocked t_locked;
		EXPECT_TRUE(OXTErrorsLocked::Any());
		t_error.add(153, 2, 1);
		{
			OXTErrorsLocked t_inner;
			EXPECT_EQ(2, OXTErrorsLocked::Count());
		}
		t_error.add(154, 2, 1);
	}
	EXPECT_FALSE(OXTErrorsLocked::Any());
	EXPECT_TRUE(t_error.isclear());
	t_error.add(77, 3, 1);
	EXPECT_EQ(text_of(t_error), "77,3,1");
}

// The debugger has shown an error: the handlers that it ends add nothing to it, until no
// script runs any more. A script that waits meanwhile has its own count
TEST_F(errors, stay_locked_until_no_script_runs)
{
	OXTErrorsLocked::StayLocked();
	{
		OXTErrorsLocked t_locked;
	}
	EXPECT_TRUE(OXTErrorsLocked::Any());

	OXTSaveprops t_props;
	OXTU_saveprops(t_props);
	OXTU_resetprops(False);
	EXPECT_FALSE(OXTErrorsLocked::Any());
	OXTU_restoreprops(t_props);
	EXPECT_EQ(1, OXTErrorsLocked::Count());

	OXTU_resetprops(False);
	EXPECT_FALSE(OXTErrorsLocked::Any());
}

// While "do in" and "value" run what they were given, the debugger does not stop at its errors
TEST_F(errors, dialogs_are_as_they_were_after_a_lock)
{
	EXPECT_FALSE(OXTErrorDialogsAreLocked());
	{
		OXTErrorDialogsLocked t_locked;
		EXPECT_TRUE(OXTErrorDialogsAreLocked());
		OXTErrorDialogsSetLocked(false);
	}
	EXPECT_FALSE(OXTErrorDialogsAreLocked());

	OXTErrorDialogsSetLocked(true);
	{
		OXTErrorDialogsLocked t_locked;
	}
	EXPECT_TRUE(OXTErrorDialogsAreLocked());

	OXTU_resetprops(False);
	EXPECT_FALSE(OXTErrorDialogsAreLocked());
}

TEST_F(errors, nobody_owns_one_that_is_locked)
{
	OXTError t_error;
	OXTErrorsLocked t_locked;
	t_error.add(153, 2, 1);
	t_error.adderrorowner(m_a->GetHandle());
	EXPECT_EQ(t_error.geterrorowner(), nullptr);
	// ...but a throw is written down all the same
	t_error.copystringref(OXTSTR("mine"), True);
	t_error.adderrorowner(m_a->GetHandle());
	EXPECT_EQ(t_error.geterrorowner(), m_a);
}

TEST_F(errors, what_is_thrown_stays_as_it_is)
{
	OXTError t_error;
	t_error.copystringref(OXTSTR("mine"), True);
	EXPECT_TRUE(t_error.isthrown());
	t_error.add(241, 2, 1);
	EXPECT_EQ(text_of(t_error), "mine");
	// "throw empty" too is an error
	t_error.copystringref(kOXTEmptyString, True);
	EXPECT_TRUE(t_error.isempty());
	EXPECT_FALSE(t_error.isclear());
	t_error.clear();
	EXPECT_TRUE(t_error.isclear());
}

TEST_F(errors, a_copy_is_the_same_and_its_own)
{
	OXTError t_error, t_copy;
	t_error.add(153, 2, 5);
	t_copy.copyfrom(t_error);
	t_error.add(241, 2, 1);
	EXPECT_EQ(text_of(t_copy), "153,2,5");
	uint2 t_line, t_column;
	t_copy.geterrorloc(t_line, t_column);
	EXPECT_EQ(t_line, 2);
	EXPECT_EQ(t_column, 5);
}

TEST_F(errors, the_object_goes_with_the_error)
{
	OXTError t_other;
	OXTErrorsSetObject(m_a->GetHandle());
	t_other.clear();
	OXTperror->clear();
	EXPECT_TRUE(OXTErrorsGetObject() == m_a);
	OXTeerror->clear();
	EXPECT_TRUE(OXTErrorsGetObject() == nil);
}

// While the debugger has a script, and while a message that waited is handled, these are
// put aside. (An object that was deleted meanwhile was put back all the same)
TEST_F(errors, an_object_that_is_gone_does_not_come_back)
{
	OXTErrorsSetObject(m_a->GetHandle());
	OXTErrorDialogsSetReceiver(m_b->GetHandle());
	{
		OXTSaveprops t_props;
		OXTU_saveprops(t_props);
		OXTU_resetprops(False);
		EXPECT_TRUE(OXTErrorDialogsGetReceiver() == nil);
		OXTU_restoreprops(t_props);
		EXPECT_TRUE(OXTErrorsGetObject() == m_a);
		EXPECT_TRUE(OXTErrorDialogsGetReceiver() == m_b);
	}

	OXTSaveprops t_props;
	OXTU_saveprops(t_props);
	delete m_a;
	m_a = nullptr;
	delete m_b;
	m_b = nullptr;
	OXTU_restoreprops(t_props);
	EXPECT_TRUE(OXTErrorsGetObject() == nil);
	EXPECT_TRUE(OXTErrorDialogsGetReceiver() == nil);
}

TEST_F(errors, are_told_to_the_object_that_has_the_script)
{
	OXTeerror->add(153, 2, 1);
	OXTErrorsSetObject(m_a->GetHandle());
	OXTUncaughtErrorSendDialog(m_b);
	EXPECT_TRUE(OXTeerror->isclear());
	EXPECT_TRUE(OXTErrorsGetObject() == nil);
	EXPECT_EQ(told(), Log({"a: errorDialog [153,2,1]"}));

	// ...or to the one whose message it was
	OXTeerror->add(153, 2, 1);
	OXTUncaughtErrorSendDialog(m_b);
	EXPECT_EQ(told(), Log({"b: errorDialog [153,2,1]"}));
}

TEST_F(errors, of_a_text_that_does_not_compile_come_with_what_is_wrong_with_it)
{
	OXTeerror->add(161, 2, 1, "put (");
	OXTperror->add(114, 1, 5);
	OXTErrorsSetObject(m_a->GetHandle());
	OXTUncaughtErrorSendDialog(m_b);
	EXPECT_TRUE(OXTperror->isclear());
	EXPECT_EQ(told(), Log({"a: errorDialog [161,2,1,put (] [114,1,5\n1,0,0,the templateControl]"}));

	// (This ended the engine, when the object was not known)
	OXTperror->add(114, 1, 5);
	OXTUncaughtErrorSendDialog(m_b);
	EXPECT_EQ(told(), Log({"b: errorDialog [] [114,1,5\n1,0,0,the templateControl]"}));
}

TEST_F(errors, are_told_to_who_locked_the_error_dialogs)
{
	OXTeerror->add(153, 2, 1);
	OXTErrorsSetObject(m_a->GetHandle());
	OXTErrorDialogsSetReceiver(m_b->GetHandle());
	OXTUncaughtErrorSendDialog(m_a);
	EXPECT_EQ(told(), Log({"b: errorDialog [153,2,1]"}));
}

TEST_F(errors, of_a_message_are_told_with_windows)
{
	OXTeerror->add(153, 2, 1);
	OXTUncaughtErrorOfMessage(m_a, false);
	EXPECT_TRUE(OXTeerror->isclear());
	EXPECT_EQ(told(), Log({"a: errorDialog [153,2,1]"}));

	// ...but not if its sender does that
	OXTeerror->add(153, 2, 1);
	OXTUncaughtErrorOfMessage(m_a, true);
	EXPECT_EQ(told(), Log());
	EXPECT_EQ(text_of(*OXTeerror), "153,2,1");
}

TEST_F(errors, of_a_message_are_written_without_windows)
{
	OXTStartupSetHasUI(false);
	for (bool t_sender_tells : {false, true})
	{
		OXTeerror->clear();
		OXTeerror->add(153, 2, 7);
		testing::internal::CaptureStderr();
		OXTUncaughtErrorOfMessage(m_a, t_sender_tells);
		EXPECT_EQ(testing::internal::GetCapturedStderr(),
		          "engine: Script execution error at line 2, column 7 in control \"a\"\n");
		EXPECT_EQ(told(), Log());
		EXPECT_EQ(text_of(*OXTeerror), "153,2,7");
	}
}

TEST_F(errors, without_windows_name_the_object_that_has_the_script)
{
	OXTStartupSetHasUI(false);
	OXTeerror->add(153, 9, 1);
	OXTeerror->adderrorowner(m_b->GetHandle());
	OXTeerror->add(241, 2, 7);
	OXTeerror->adderrorowner(m_a->GetHandle());
	testing::internal::CaptureStderr();
	OXTUncaughtErrorOfMessage(m_a, false);
	EXPECT_EQ(testing::internal::GetCapturedStderr(),
	          "engine: Script execution error at line 9, column 1 in control \"b\"\n");
}

TEST_F(errors, without_windows_say_what_a_script_has_thrown)
{
	OXTStartupSetHasUI(false);
	OXTeerror->copystringref(OXTSTR("mine"), True);
	OXTeerror->seterrorloc(4, 2);
	testing::internal::CaptureStderr();
	OXTUncaughtErrorOfMessage(m_a, false);
	// "throw empty"
	OXTeerror->copystringref(kOXTEmptyString, True);
	OXTUncaughtErrorOfMessage(m_a, false);
	EXPECT_EQ(testing::internal::GetCapturedStderr(),
	          "engine: Script execution error at line 4, column 2 in control \"a\": mine\n"
	          "engine: Script execution error at line 4, column 2 in control \"a\"\n");
}

TEST_F(errors, of_a_script_that_does_not_compile_are_written_without_windows)
{
	testing::internal::CaptureStderr();
	OXTUncaughtErrorOfScript(m_a, 5, 3);
	// Whoever locks errors looks for something, and wants no word of it
	OXTStartupSetHasUI(false);
	{
		OXTErrorsLocked t_locked;
		OXTUncaughtErrorOfScript(m_a, 5, 3);
	}
	EXPECT_EQ(testing::internal::GetCapturedStderr(), "");

	testing::internal::CaptureStderr();
	OXTUncaughtErrorOfScript(m_a, 5, 3);
	EXPECT_EQ(testing::internal::GetCapturedStderr(),
	          "engine: Script parsing error at line 5, column 3 in control \"a\"\n");
	EXPECT_EQ(told(), Log());
}

TEST_F(errors, of_a_message_that_was_sent_are_told)
{
	for (bool t_has_ui : {true, false})
	{
		OXTStartupSetHasUI(t_has_ui);
		OXTeerror->add(153, 2, 1);
		OXTUncaughtErrorOfPendingMessage(m_a, OXTNAME("x"));
		EXPECT_EQ(told(), Log({"a: errorDialog [153,2,1]"}));
		// "throw empty"
		OXTeerror->copystringref(kOXTEmptyString, True);
		OXTUncaughtErrorOfPendingMessage(m_a, OXTNAME("x"));
		EXPECT_EQ(told(), Log({"a: errorDialog []"}));
	}
}

TEST_F(errors, of_errorDialog_are_told_to_nobody)
{
	// That would never end
	OXTeerror->add(153, 2, 1);
	OXTperror->add(114, 1, 5);
	OXTErrorsSetObject(m_a->GetHandle());
	OXTUncaughtErrorOfPendingMessage(m_a, OXTNAME("ERRORDIALOG"));
	EXPECT_EQ(told(), Log());
	// ...and nothing of it is in the next
	EXPECT_TRUE(OXTeerror->isclear());
	EXPECT_TRUE(OXTperror->isclear());
	EXPECT_TRUE(OXTErrorsGetObject() == nil);
}

TEST_F(errors, of_idle_are_told_once)
{
	// As a control's timer does it: with windows the message itself has told of it
	for (bool t_has_ui : {true, false})
	{
		OXTStartupSetHasUI(t_has_ui);
		OXTeerror->add(153, 2, 1);
		testing::internal::CaptureStderr();
		OXTUncaughtErrorOfMessage(m_a, false);
		testing::internal::GetCapturedStderr();
		OXTUncaughtErrorOfRepeatedMessage(m_a);
		EXPECT_EQ(told(), Log({"a: errorDialog [153,2,1]"}));
		EXPECT_TRUE(OXTeerror->isclear());
	}
}
