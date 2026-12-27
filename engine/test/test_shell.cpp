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

// OXT-Beyond: what shell() asks of the engine while a command runs, and what it does
// when the command has to stop (command-host.h). The engine is one that this test
// makes: there is no screen, no sound and no script. What scripts get of shell() is in
// tests/lcs/core/files, and what comes of its text in test_system_files.cpp.

#include "gtest/gtest.h"

#include "prefix.h"

#if defined(__linux__)

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "command-host.h"
#include "dskunxwait.h"
#include "engine-stop.h"
#include "files-settings.h"
#include "mcerror.h"
#include "mcstring.h"
#include "osspec.h"
#include "processtable.h"
#include "system.h"

#include <stdlib.h>
#include <unistd.h>

#include <functional>
#include <string>
#include <vector>

namespace
{

typedef std::vector<std::string> Log;

class Host : public MCCommandHost
{
public:
	Log log;
	// Whether the command has to stop. Without it none has to
	std::function<bool(void)> stop;

	bool Wait(double p_seconds, bool p_until_something) override
	{
		log.push_back(p_until_something ? "wait for something" : "wait");
		if (stop != nullptr && stop())
			return true;
		MCUnixWait(p_seconds, nullptr, 0);
		// (the engine does this when a program tells it that it has ended)
		MCS_checkprocesses();
		return false;
	}

	void KeepPlaying(void) override { log.push_back("play"); }
	void SetResult(const char *p_text) override { log.push_back(std::string("the result is ") + p_text); }
	void ClearResult(void) override { log.push_back("no result"); }
};

class shell : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(MCInitialize());
		if (MCsystem == nil)
			MCS_preinit();
		MCEngineInitializeStop();
		MCFilesInitializeSettings();
		MCFilesChangeShellCommand(MCSTR("/bin/sh"));
		m_old_name = MCM_shell;
		MCM_shell = MCNAME("shell");
		m_old_errors = MCeerror;
		MCeerror = new MCError;
		m_old_host = MCprocesses.GetHost();
		MCprocesses.SetHost(&m_host);

		char t_folder[] = "/tmp/shell-test-XXXXXX";
		ASSERT_NE(nullptr, mkdtemp(t_folder));
		m_folder = t_folder;
	}

	void TearDown() override
	{
		unlink(Marker().c_str());
		rmdir(m_folder.c_str());
		MCprocesses.Clear();
		MCprocesses.SetHost(m_old_host);
		delete MCeerror;
		MCeerror = m_old_errors;
		MCM_shell = m_old_name;
		MCFilesFinalizeSettings();
		MCEngineInitializeStop();
		MCFinalize();
	}

	// What shell() gives: "(stopped)", or the output and the exit code
	std::string Run(const std::string& p_command)
	{
		MCAutoStringRef t_command, t_output;
		EXPECT_TRUE(MCStringCreateWithCString(p_command.c_str(), &t_command));
		int t_exit_code;
		if (!MCS_shell(*t_command, &t_output, t_exit_code))
			return "(stopped)";
		return std::string(MCStringGetCString(*t_output)) + "(" + std::to_string(t_exit_code) + ")";
	}

	// Whether the only program there is ends now. (One that was not ended runs for half
	// a minute.)
	static bool Ends(void)
	{
		if (MCprocesses.GetCount() != 1)
			return false;
		for (int i = 0; i < 1000 && MCprocesses[0].pid != 0; i++)
		{
			usleep(10000);
			MCS_checkprocesses();
		}
		return MCprocesses[0].pid == 0;
	}

	// A command makes this file when it has written what it has to write
	std::string Marker(void) const { return m_folder + "/written"; }

	// Has a command stop that has made that file, when what it wrote has been read too:
	// the engine reads between two waits
	void StopWhenWritten(void)
	{
		std::string t_marker = Marker();
		m_host.stop = [t_marker, t_times = 0]() mutable
		{
			return access(t_marker.c_str(), F_OK) == 0 && ++t_times == 2;
		};
	}

	Host m_host;

private:
	MCNameRef m_old_name = nullptr;
	MCError *m_old_errors = nullptr;
	MCCommandHost *m_old_host = nullptr;
	std::string m_folder;
};

} // namespace

TEST_F(shell, gives_what_the_command_writes)
{
	EXPECT_EQ("one\ntwo\n(3)", Run("echo one; sleep 0.2; echo two; exit 3"));
	EXPECT_TRUE(MCeerror->isempty());

	// While there is nothing to read it goes on with the sound, and waits
	size_t t_reads = 0;
#if defined(MODE_SERVER)
	// (without the engine: nobody can stop it)
	while (t_reads < m_host.log.size() && m_host.log[t_reads] == "play")
		t_reads++;
	EXPECT_EQ(t_reads, m_host.log.size());
#else
	while (t_reads + 1 < m_host.log.size() && m_host.log[t_reads] == "play")
	{
		EXPECT_EQ("wait for something", m_host.log[t_reads + 1]);
		t_reads += 2;
	}
	// Then it waits for the end, for a while
	for (size_t i = t_reads; i < m_host.log.size(); i++)
		EXPECT_EQ("wait", m_host.log[i]);
#endif
	EXPECT_GE(t_reads, 1u);
}

#if !defined(MODE_SERVER)

TEST_F(shell, is_stopped_by_the_user)
{
	StopWhenWritten();
	EXPECT_EQ("(stopped)", Run("echo one; touch " + Marker() + "; exec sleep 30"));
	EXPECT_FALSE(MCeerror->isempty());
	EXPECT_TRUE(Ends());
}

// The script goes on, with what there is
TEST_F(shell, is_stopped_by_an_engine_that_quits)
{
	MCEngineQuit();
	StopWhenWritten();
	EXPECT_EQ("one\n(0)", Run("echo one; touch " + Marker() + "; exec sleep 30"));
	EXPECT_FALSE(MCeerror->isempty());
	EXPECT_TRUE(Ends());
}

// A command that says no more has a second to end
TEST_F(shell, ends_a_command_that_has_closed_its_output)
{
	EXPECT_EQ("one\n(-1)", Run("echo one; exec > /dev/null 2>&1; exec sleep 30"));
	ASSERT_GE(m_host.log.size(), 20u);
	EXPECT_EQ(Log(20, "wait"), Log(m_host.log.end() - 20, m_host.log.end()));
	EXPECT_TRUE(Ends());
}

TEST_F(shell, is_stopped_while_the_command_ends)
{
	m_host.stop = [this] { return m_host.log.back() == "wait"; };
	EXPECT_EQ("(stopped)", Run("exec > /dev/null 2>&1; exec sleep 30"));
	EXPECT_TRUE(Ends());
}

#endif  // !MODE_SERVER

#endif  // __linux__
