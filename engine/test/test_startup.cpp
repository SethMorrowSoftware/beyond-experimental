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
		ASSERT_TRUE(OXTInitialize());
		OXTStartupInitialize();
		OXTSecureModeInitialize();
	}

	void TearDown() override
	{
		OXTStartupFinalize();
		OXTStartupInitialize();
		OXTSecureModeInitialize();
		OXTFinalize();
	}

	// A path that nobody else has
	static void make_path(const char *p_name, OXTStringRef& r_path)
	{
		ASSERT_TRUE(OXTStringFormat(r_path, "/folder/%s", p_name));
	}

	static std::string text(OXTStringRef p_string)
	{
		return p_string == nil ? "(none)" : OXTStringGetCString(p_string);
	}

	static void add_stack(const char *p_name)
	{
		OXTAutoStringRef t_path;
		make_path(p_name, &t_path);
		OXTStartupAddStack(*t_path);
	}

	static std::vector<std::string> stacks(void)
	{
		std::vector<std::string> t_stacks;
		for (uindex_t i = 0; i < OXTStartupCountStacks(); i++)
			t_stacks.push_back(text(OXTStartupGetStack(i)));
		return t_stacks;
	}
};

using Stacks = std::vector<std::string>;

} // namespace

TEST_F(startup, nothing_is_known_at_first)
{
	EXPECT_EQ(nullptr, OXTStartupGetEnginePath());
	EXPECT_EQ(nullptr, OXTStartupGetCodePath());
	EXPECT_TRUE(OXTStartupHasUI());
	EXPECT_TRUE(OXTStartupMapsFiles());
	EXPECT_FALSE(OXTStartupHadStacks());
	EXPECT_EQ(0u, OXTStartupCountStacks());
}

TEST_F(startup, the_paths_are_kept)
{
	{
		OXTAutoStringRef t_engine, t_code;
		make_path("engine", &t_engine);
		make_path("code", &t_code);
		OXTStartupSetEnginePath(*t_engine);
		OXTStartupSetCodePath(*t_code);
	}
	EXPECT_EQ("/folder/engine", text(OXTStartupGetEnginePath()));
	EXPECT_EQ("/folder/code", text(OXTStartupGetCodePath()));

	// (The installer finds out where it is only when it has begun)
	{
		OXTAutoStringRef t_engine;
		make_path("installer", &t_engine);
		OXTStartupSetEnginePath(*t_engine);
	}
	EXPECT_EQ("/folder/installer", text(OXTStartupGetEnginePath()));

	// A crash can come after the end, and asks for the engine's
	OXTStartupFinalize();
	EXPECT_EQ(nullptr, OXTStartupGetEnginePath());
	EXPECT_EQ(nullptr, OXTStartupGetCodePath());
}

TEST_F(startup, the_stacks_come_off_the_list_in_their_order)
{
	add_stack("a");
	add_stack("b");
	add_stack("c");
	EXPECT_EQ(Stacks({"/folder/a", "/folder/b", "/folder/c"}), stacks());

	OXTStartupRemoveStack();
	EXPECT_EQ(Stacks({"/folder/b", "/folder/c"}), stacks());

	// (A Mac says that it wants another one while they open)
	add_stack("d");
	OXTStartupRemoveStack();
	EXPECT_EQ(Stacks({"/folder/c", "/folder/d"}), stacks());

	OXTStartupRemoveStack();
	OXTStartupRemoveStack();
	EXPECT_EQ(Stacks(), stacks());
	EXPECT_TRUE(OXTStartupHadStacks());
}

TEST_F(startup, an_engine_that_starts_again_knows_nothing)
{
	OXTStartupSetEnginePath(OXTSTR("/folder/engine"));
	OXTStartupSetCodePath(OXTSTR("/folder"));
	OXTStartupSetHasUI(false);
	OXTStartupSetMapsFiles(false);
	add_stack("a");

	OXTStartupFinalize();
	OXTStartupInitialize();
	EXPECT_EQ(nullptr, OXTStartupGetEnginePath());
	EXPECT_EQ(nullptr, OXTStartupGetCodePath());
	EXPECT_TRUE(OXTStartupHasUI());
	EXPECT_TRUE(OXTStartupMapsFiles());
	EXPECT_FALSE(OXTStartupHadStacks());
	EXPECT_EQ(0u, OXTStartupCountStacks());
}

////////////////////////////////////////////////////////////////////////////////

TEST_F(startup, scripts_may_do_everything_at_first)
{
	EXPECT_EQ(0u, OXTSecureModeGetRemoved());
	EXPECT_FALSE(OXTSecureModeIsHelper());
	EXPECT_TRUE(OXTSecureModeCanAccessDisk());
	EXPECT_TRUE(OXTSecureModeCanAccessNetwork());
	EXPECT_TRUE(OXTSecureModeCanAccessPrinter());
	EXPECT_TRUE(OXTSecureModeCanStartProcesses());
	EXPECT_TRUE(OXTSecureModeCanReadRegistry());
	EXPECT_TRUE(OXTSecureModeCanWriteRegistry());
	EXPECT_TRUE(OXTSecureModeCanAccessDoAlternate());
	EXPECT_TRUE(OXTSecureModeCanAccessExternal());
	EXPECT_TRUE(OXTSecureModeCanAccessExtension());
	EXPECT_TRUE(OXTSecureModeCanAccessAppleScript());
}

TEST_F(startup, what_is_taken_away_from_scripts_does_not_come_back)
{
	OXTSecureModeRemove(OXT_SECUREMODE_PROCESS);
	EXPECT_FALSE(OXTSecureModeCanStartProcesses());
	EXPECT_TRUE(OXTSecureModeCanAccessDisk());

	OXTSecureModeRemove(OXT_SECUREMODE_REGISTRY_READ | OXT_SECUREMODE_REGISTRY_WRITE);
	EXPECT_FALSE(OXTSecureModeCanStartProcesses());
	EXPECT_FALSE(OXTSecureModeCanReadRegistry());
	EXPECT_FALSE(OXTSecureModeCanWriteRegistry());
	EXPECT_TRUE(OXTSecureModeCanAccessDisk());

	OXTSecureModeRemove(0);
	EXPECT_EQ(uint32_t(OXT_SECUREMODE_PROCESS | OXT_SECUREMODE_REGISTRY_READ | OXT_SECUREMODE_REGISTRY_WRITE),
	          OXTSecureModeGetRemoved());

	// "set the securityPermissions" has every other bit too
	OXTSecureModeRemove(~uint32_t(OXT_SECUREMODE_NETWORK));
	EXPECT_EQ(uint32_t(OXT_SECUREMODE_ALL & ~OXT_SECUREMODE_NETWORK), OXTSecureModeGetRemoved());
	EXPECT_TRUE(OXTSecureModeCanAccessNetwork());
	EXPECT_FALSE(OXTSecureModeCanAccessDisk());
	EXPECT_FALSE(OXTSecureModeIsHelper());
}

TEST_F(startup, a_helper_is_an_engine_that_lost_everything_at_once)
{
	// (Bit by bit makes none, and the environment of an app stays what it was)
	OXTSecureModeRemove(OXT_SECUREMODE_ALL);
	EXPECT_EQ(uint32_t(OXT_SECUREMODE_ALL), OXTSecureModeGetRemoved());
	EXPECT_FALSE(OXTSecureModeIsHelper());

	OXTSecureModeRemoveAll();
	EXPECT_EQ(uint32_t(OXT_SECUREMODE_ALL), OXTSecureModeGetRemoved());
	EXPECT_TRUE(OXTSecureModeIsHelper());

	OXTSecureModeInitialize();
	EXPECT_EQ(0u, OXTSecureModeGetRemoved());
	EXPECT_FALSE(OXTSecureModeIsHelper());
}
