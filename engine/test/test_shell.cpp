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

#if defined(__linux__) || defined(_MACOSX) || defined(_WIN32)

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "command-host.h"
#include "engine-stop.h"
#include "files-settings.h"
#include "oxterror.h"
#include "oxtstring.h"
#include "osspec.h"
#include "notify.h"
#include "processtable.h"
#include "startup.h"
#include "system.h"

#include <stdlib.h>
#if defined(_WIN32)
#include "dskw32wait.h"
#include <windows.h>
#else
#include "dskunxwait.h"
#include <unistd.h>
#endif

#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <vector>

namespace
{

typedef std::vector<std::string> Log;

// What these commands do is the same on every system. p_marker is a file that is made
// when "one" has been written
#if defined(_WIN32)

const char kShell[] = "cmd.exe";
const char kOneAndTwo[] = "echo one&ping -n 2 127.0.0.1 >nul&echo two&exit 3";

std::string OneAndThenNothing(const std::string& p_marker)
{
	return "echo one&type nul>\"" + p_marker + "\"&ping -n 11 127.0.0.1 >nul";
}

bool IsThere(const std::string& p_path)
{
	return GetFileAttributesA(p_path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

std::string MakeFolder(void)
{
	char t_folder[MAX_PATH];
	GetTempPathA(sizeof(t_folder), t_folder);
	std::string t_path = std::string(t_folder) + "shell-test-" + std::to_string(GetCurrentProcessId());
	return CreateDirectoryA(t_path.c_str(), nullptr) ? t_path : "";
}

void RemoveFolder(const std::string& p_path, const std::string& p_file)
{
	DeleteFileA(p_file.c_str());
	RemoveDirectoryA(p_path.c_str());
}

#else

const char kShell[] = "/bin/sh";
const char kOneAndTwo[] = "echo one; sleep 0.2; echo two; exit 3";

#if !defined(MODE_SERVER)
std::string OneAndThenNothing(const std::string& p_marker)
{
	return "echo one; touch " + p_marker + "; exec sleep 30";
}
#endif

bool IsThere(const std::string& p_path)
{
	return access(p_path.c_str(), F_OK) == 0;
}

std::string MakeFolder(void)
{
	char t_folder[] = "/tmp/shell-test-XXXXXX";
	return mkdtemp(t_folder) != nullptr ? t_folder : "";
}

void RemoveFolder(const std::string& p_path, const std::string& p_file)
{
	unlink(p_file.c_str());
	rmdir(p_path.c_str());
}

#endif

// What it asks of the engine while there is nothing to read: Linux goes on with the
// sound before each wait. Without windows the engine is not asked on Linux and macOS, so
// nobody can stop the command there
const Log kWhileItReads =
#if defined(_WIN32)
	{"wait for something"};
#elif defined(_MACOSX) && defined(MODE_SERVER)
	{};
#elif defined(_MACOSX)
	{"wait for something"};
#elif defined(MODE_SERVER)
	{"play"};
#else
	{"play", "wait for something"};
#endif

class Host : public OXTCommandHost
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
#if defined(_WIN32)
		OXTWindowsWait(p_seconds);
#else
		OXTUnixWait(p_seconds, nullptr, 0);
#endif
		OXTNotifyDispatch(false);
		// (the engine does this when a program tells it that it has ended)
		OXTS_checkprocesses();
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
		ASSERT_TRUE(OXTInitialize());
		if (OXTsystem == nil)
			OXTS_preinit();
		ASSERT_TRUE(OXTNotifyInitialize());
		m_had_ui = OXTStartupHasUI();
#if defined(MODE_SERVER)
		OXTStartupSetHasUI(false);
#else
		OXTStartupSetHasUI(true);
#endif
		OXTEngineInitializeStop();
		OXTFilesInitializeSettings();
		OXTFilesChangeShellCommand(OXTSTR(kShell));
		m_old_name = OXTM_shell;
		OXTM_shell = OXTNAME("shell");
		m_old_errors = OXTeerror;
		OXTeerror = new OXTError;
		m_old_host = OXTprocesses.GetHost();
		OXTprocesses.SetHost(&m_host);

		m_folder = MakeFolder();
		ASSERT_FALSE(m_folder.empty());
	}

	void TearDown() override
	{
		RemoveFolder(m_folder, Marker());
		OXTprocesses.Clear();
		OXTprocesses.SetHost(m_old_host);
		delete OXTeerror;
		OXTeerror = m_old_errors;
		OXTM_shell = m_old_name;
		OXTFilesFinalizeSettings();
		OXTEngineInitializeStop();
		OXTStartupSetHasUI(m_had_ui);
		OXTNotifyFinalize();
		OXTFinalize();
	}

	// What shell() gives: "(stopped)", or the output and the exit code
	std::string Run(const std::string& p_command)
	{
		OXTAutoStringRef t_command, t_output;
		EXPECT_TRUE(OXTStringCreateWithCString(p_command.c_str(), &t_command));
		int t_exit_code;
		if (!OXTS_shell(*t_command, &t_output, t_exit_code))
			return "(stopped)";
		return std::string(OXTStringGetCString(*t_output)) + "(" + std::to_string(t_exit_code) + ")";
	}

	// Whether the only program there is ends now. (One that was not ended runs for half
	// a minute.)
	bool Ends(void)
	{
#if defined(_WIN32)
		// The engine has forgotten it already
		HANDLE t_process = OpenProcess(SYNCHRONIZE, FALSE, m_process);
		bool t_ended = m_process != 0 && (t_process == nullptr || WaitForSingleObject(t_process, 5000) == WAIT_OBJECT_0);
		if (t_process != nullptr)
			CloseHandle(t_process);
		return t_ended && OXTprocesses.GetCount() == 0;
#else
		if (OXTprocesses.GetCount() != 1)
			return false;
		for (int i = 0; i < 1000 && OXTprocesses[0].pid != 0; i++)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
			OXTS_checkprocesses();
		}
		return OXTprocesses[0].pid == 0;
#endif
	}

	// A command makes this file when it has written what it has to write
	std::string Marker(void) const
	{
#if defined(_WIN32)
		return m_folder + "\\written";
#else
		return m_folder + "/written";
#endif
	}

	// Has a command stop that has made that file, when what it wrote has been read too:
	// the engine reads between two waits
	void StopWhenWritten(void)
	{
		m_host.stop = [this, t_times = 0]() mutable
		{
			m_process = OXTprocesses[0].pid;
			return IsThere(Marker()) && ++t_times == 2;
		};
	}

	Host m_host;

private:
	bool m_had_ui = false;
	int4 m_process = 0;
	OXTNameRef m_old_name = nullptr;
	OXTError *m_old_errors = nullptr;
	OXTCommandHost *m_old_host = nullptr;
	std::string m_folder;
};

} // namespace

TEST_F(shell, gives_what_the_command_writes)
{
	EXPECT_EQ("one\ntwo\n(3)", Run(kOneAndTwo));
	EXPECT_TRUE(OXTeerror->isempty());

	size_t t_line = 0;
	size_t t_reads = 0;
	while (!kWhileItReads.empty() && t_line < m_host.log.size() && m_host.log[t_line] == kWhileItReads[0])
	{
		for (size_t i = 0; i < kWhileItReads.size() && t_line < m_host.log.size(); i++)
			EXPECT_EQ(kWhileItReads[i], m_host.log[t_line++]);
		t_reads++;
	}
	if (!kWhileItReads.empty())
	{
		EXPECT_GE(t_reads, 1u);
	}
	// Then it waits for the end, for a while
	for (; t_line < m_host.log.size(); t_line++)
		EXPECT_EQ("wait", m_host.log[t_line]);
}

#if !defined(MODE_SERVER) || defined(_WIN32)

TEST_F(shell, is_stopped_by_the_user)
{
	StopWhenWritten();
	EXPECT_EQ("(stopped)", Run(OneAndThenNothing(Marker())));
	EXPECT_FALSE(OXTeerror->isempty());
	EXPECT_TRUE(Ends());
}

// On Linux the script goes on, with what there is
TEST_F(shell, is_stopped_by_an_engine_that_quits)
{
	OXTEngineQuit();
	StopWhenWritten();
#if defined(__linux__)
	EXPECT_EQ("one\n(0)", Run(OneAndThenNothing(Marker())));
#else
	EXPECT_EQ("(stopped)", Run(OneAndThenNothing(Marker())));
#endif
	EXPECT_FALSE(OXTeerror->isempty());
	EXPECT_TRUE(Ends());
}

#endif

// (A command of Windows' shell cannot close its output)
#if !defined(MODE_SERVER) && !defined(_WIN32)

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

#endif

#endif  // __linux__ || _MACOSX || _WIN32
