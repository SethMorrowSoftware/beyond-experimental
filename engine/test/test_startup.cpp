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

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"

#include "securemode.h"
#include "startup.h"

#include <string>
#include <vector>

// What the engine is told as it starts (startup.h), and what is taken away from its
// scripts (securemode.h). What the options of the command line do is in the script tests
// (tests/lcs/core/engine/start-options.livecodescript).

namespace
{

class startup : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(MCInitialize());
		MCStartupInitialize();
		MCSecureModeInitialize();
	}

	void TearDown() override
	{
		MCStartupFinalize();
		MCStartupInitialize();
		MCSecureModeInitialize();
		MCFinalize();
	}

	// A path that nobody else has
	static void make_path(const char *p_name, MCStringRef& r_path)
	{
		ASSERT_TRUE(MCStringFormat(r_path, "/folder/%s", p_name));
	}

	static std::string text(MCStringRef p_string)
	{
		return p_string == nil ? "(none)" : MCStringGetCString(p_string);
	}

	static void add_stack(const char *p_name)
	{
		MCAutoStringRef t_path;
		make_path(p_name, &t_path);
		MCStartupAddStack(*t_path);
	}

	static std::vector<std::string> stacks(void)
	{
		std::vector<std::string> t_stacks;
		for (uindex_t i = 0; i < MCStartupCountStacks(); i++)
			t_stacks.push_back(text(MCStartupGetStack(i)));
		return t_stacks;
	}
};

using Stacks = std::vector<std::string>;

} // namespace

TEST_F(startup, nothing_is_known_at_first)
{
	EXPECT_EQ(nullptr, MCStartupGetEnginePath());
	EXPECT_EQ(nullptr, MCStartupGetCodePath());
	EXPECT_TRUE(MCStartupHasUI());
	EXPECT_TRUE(MCStartupMapsFiles());
	EXPECT_FALSE(MCStartupHadStacks());
	EXPECT_EQ(0u, MCStartupCountStacks());
}

TEST_F(startup, the_paths_are_kept)
{
	{
		MCAutoStringRef t_engine, t_code;
		make_path("engine", &t_engine);
		make_path("code", &t_code);
		MCStartupSetEnginePath(*t_engine);
		MCStartupSetCodePath(*t_code);
	}
	EXPECT_EQ("/folder/engine", text(MCStartupGetEnginePath()));
	EXPECT_EQ("/folder/code", text(MCStartupGetCodePath()));

	// (The installer finds out where it is only when it has begun)
	{
		MCAutoStringRef t_engine;
		make_path("installer", &t_engine);
		MCStartupSetEnginePath(*t_engine);
	}
	EXPECT_EQ("/folder/installer", text(MCStartupGetEnginePath()));

	// A crash can come after the end, and asks for the engine's
	MCStartupFinalize();
	EXPECT_EQ(nullptr, MCStartupGetEnginePath());
	EXPECT_EQ(nullptr, MCStartupGetCodePath());
}

TEST_F(startup, the_stacks_come_off_the_list_in_their_order)
{
	add_stack("a");
	add_stack("b");
	add_stack("c");
	EXPECT_EQ(Stacks({"/folder/a", "/folder/b", "/folder/c"}), stacks());

	MCStartupRemoveStack();
	EXPECT_EQ(Stacks({"/folder/b", "/folder/c"}), stacks());

	// (A Mac says that it wants another one while they open)
	add_stack("d");
	MCStartupRemoveStack();
	EXPECT_EQ(Stacks({"/folder/c", "/folder/d"}), stacks());

	MCStartupRemoveStack();
	MCStartupRemoveStack();
	EXPECT_EQ(Stacks(), stacks());
	EXPECT_TRUE(MCStartupHadStacks());
}

TEST_F(startup, an_engine_that_starts_again_knows_nothing)
{
	MCStartupSetEnginePath(MCSTR("/folder/engine"));
	MCStartupSetCodePath(MCSTR("/folder"));
	MCStartupSetHasUI(false);
	MCStartupSetMapsFiles(false);
	add_stack("a");

	MCStartupFinalize();
	MCStartupInitialize();
	EXPECT_EQ(nullptr, MCStartupGetEnginePath());
	EXPECT_EQ(nullptr, MCStartupGetCodePath());
	EXPECT_TRUE(MCStartupHasUI());
	EXPECT_TRUE(MCStartupMapsFiles());
	EXPECT_FALSE(MCStartupHadStacks());
	EXPECT_EQ(0u, MCStartupCountStacks());
}

////////////////////////////////////////////////////////////////////////////////

TEST_F(startup, scripts_may_do_everything_at_first)
{
	EXPECT_EQ(0u, MCSecureModeGetRemoved());
	EXPECT_FALSE(MCSecureModeIsHelper());
	EXPECT_TRUE(MCSecureModeCanAccessDisk());
	EXPECT_TRUE(MCSecureModeCanAccessNetwork());
	EXPECT_TRUE(MCSecureModeCanAccessPrinter());
	EXPECT_TRUE(MCSecureModeCanStartProcesses());
	EXPECT_TRUE(MCSecureModeCanReadRegistry());
	EXPECT_TRUE(MCSecureModeCanWriteRegistry());
	EXPECT_TRUE(MCSecureModeCanAccessDoAlternate());
	EXPECT_TRUE(MCSecureModeCanAccessExternal());
	EXPECT_TRUE(MCSecureModeCanAccessExtension());
	EXPECT_TRUE(MCSecureModeCanAccessAppleScript());
}

TEST_F(startup, what_is_taken_away_from_scripts_does_not_come_back)
{
	MCSecureModeRemove(MC_SECUREMODE_PROCESS);
	EXPECT_FALSE(MCSecureModeCanStartProcesses());
	EXPECT_TRUE(MCSecureModeCanAccessDisk());

	MCSecureModeRemove(MC_SECUREMODE_REGISTRY_READ | MC_SECUREMODE_REGISTRY_WRITE);
	EXPECT_FALSE(MCSecureModeCanStartProcesses());
	EXPECT_FALSE(MCSecureModeCanReadRegistry());
	EXPECT_FALSE(MCSecureModeCanWriteRegistry());
	EXPECT_TRUE(MCSecureModeCanAccessDisk());

	MCSecureModeRemove(0);
	EXPECT_EQ(uint32_t(MC_SECUREMODE_PROCESS | MC_SECUREMODE_REGISTRY_READ | MC_SECUREMODE_REGISTRY_WRITE),
	          MCSecureModeGetRemoved());

	// "set the securityPermissions" has every other bit too
	MCSecureModeRemove(~uint32_t(MC_SECUREMODE_NETWORK));
	EXPECT_EQ(uint32_t(MC_SECUREMODE_ALL & ~MC_SECUREMODE_NETWORK), MCSecureModeGetRemoved());
	EXPECT_TRUE(MCSecureModeCanAccessNetwork());
	EXPECT_FALSE(MCSecureModeCanAccessDisk());
	EXPECT_FALSE(MCSecureModeIsHelper());
}

TEST_F(startup, a_helper_is_an_engine_that_lost_everything_at_once)
{
	// (Bit by bit makes none, and the environment of an app stays what it was)
	MCSecureModeRemove(MC_SECUREMODE_ALL);
	EXPECT_EQ(uint32_t(MC_SECUREMODE_ALL), MCSecureModeGetRemoved());
	EXPECT_FALSE(MCSecureModeIsHelper());

	MCSecureModeRemoveAll();
	EXPECT_EQ(uint32_t(MC_SECUREMODE_ALL), MCSecureModeGetRemoved());
	EXPECT_TRUE(MCSecureModeIsHelper());

	MCSecureModeInitialize();
	EXPECT_EQ(0u, MCSecureModeGetRemoved());
	EXPECT_FALSE(MCSecureModeIsHelper());
}
