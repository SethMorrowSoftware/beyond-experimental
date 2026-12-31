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
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "engine-settings.h"
#include "mainloop.h"
#include "scriptflow.h"

static bool s_asked = false;
static int s_runs = 0;
static bool s_was_in_respring = false;

static Boolean is_pending(void)
{
	return s_asked;
}

// What a respring closes makes the engine quit
static Boolean respring(void)
{
	s_asked = false;
	s_runs += 1;
	s_was_in_respring = OXTMainLoopIsInRespring();
	OXTEngineQuitAndExitHandlers();
	return True;
}

struct mainloop : public ::testing::Test
{
	void SetUp() override
	{
		s_asked = false;
		s_runs = 0;
		s_was_in_respring = false;
		OXTMainLoopSetRespring(is_pending, respring);
	}

	void TearDown() override
	{
		OXTMainLoopSetRespring(nullptr, nullptr);
		OXTEngineCancelQuit();
		OXTExitToTop::SetAsked(false);
	}
};

TEST_F(mainloop, respring_runs_once_when_asked_for)
{
	EXPECT_FALSE(OXTMainLoopRunRespring());
	EXPECT_EQ(0, s_runs);

	s_asked = true;
	EXPECT_TRUE(OXTMainLoopRunRespring());
	EXPECT_EQ(1, s_runs);
	EXPECT_TRUE(s_was_in_respring);
	EXPECT_FALSE(OXTMainLoopIsInRespring());

	EXPECT_FALSE(OXTMainLoopRunRespring());
	EXPECT_EQ(1, s_runs);
}

TEST_F(mainloop, engine_goes_on_after_a_respring)
{
	s_asked = true;
	EXPECT_TRUE(OXTMainLoopRunRespring());
	EXPECT_FALSE(OXTEngineIsQuitting());
	EXPECT_FALSE(OXTExitToTop::IsAsked());
}

// The standalone and installer engines, and the server's
TEST_F(mainloop, engine_without_a_respring)
{
	OXTMainLoopSetRespring(nullptr, nullptr);
	OXTEngineQuitAndExitHandlers();
	EXPECT_FALSE(OXTMainLoopRunRespring());
	EXPECT_TRUE(OXTEngineIsQuitting());
}
