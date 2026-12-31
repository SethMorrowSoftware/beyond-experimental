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

#include "toolstate.h"

// The tool that is chosen, and what takes its place for a while (toolstate.cpp). Choosing one
// needs a stack and the screen: it is in the script tests
// (tests/lcs/core/interface/choose-tool.livecodescript, and image-editing beside it).

namespace
{

class toolstate : public ::testing::Test
{
protected:
	void SetUp() override
	{
		OXTToolsInitialize();
	}

	void TearDown() override
	{
		OXTToolsInitialize();
	}
};

} // namespace

TEST_F(toolstate, browse_at_the_start)
{
	EXPECT_EQ(T_BROWSE, OXTToolsGetCurrent());
	EXPECT_FALSE(OXTToolsReturnSelect());

	OXTToolsBorrowSelect();
	OXTToolsRemember();
	OXTToolsInitialize();
	EXPECT_EQ(T_BROWSE, OXTToolsGetCurrent());
	EXPECT_FALSE(OXTToolsReturnSelect());
	OXTToolsGoBack();
	EXPECT_EQ(T_BROWSE, OXTToolsGetCurrent());
}

TEST_F(toolstate, the_select_tool_is_borrowed_and_returned)
{
	OXTToolsBorrowSelect();
	EXPECT_EQ(T_SELECT, OXTToolsGetCurrent());

	// More of it changes nothing
	OXTToolsBorrowSelect();
	EXPECT_EQ(T_SELECT, OXTToolsGetCurrent());

	EXPECT_TRUE(OXTToolsReturnSelect());
	EXPECT_EQ(T_BROWSE, OXTToolsGetCurrent());
}

TEST_F(toolstate, the_select_tool_is_borrowed_and_kept)
{
	OXTToolsBorrowSelect();
	OXTToolsKeepSelect();
	EXPECT_EQ(T_SELECT, OXTToolsGetCurrent());
	EXPECT_FALSE(OXTToolsReturnSelect());
	EXPECT_EQ(T_SELECT, OXTToolsGetCurrent());

	// And then it is the one that is chosen
	OXTToolsBorrowSelect();
	EXPECT_FALSE(OXTToolsReturnSelect());
	EXPECT_EQ(T_SELECT, OXTToolsGetCurrent());
}

TEST_F(toolstate, goes_back_to_what_was_remembered)
{
	OXTToolsRemember();
	OXTToolsBorrowSelect();
	OXTToolsGoBack();
	EXPECT_EQ(T_BROWSE, OXTToolsGetCurrent());

	OXTToolsBorrowSelect();
	OXTToolsRemember();
	EXPECT_TRUE(OXTToolsReturnSelect());
	OXTToolsGoBack();
	EXPECT_EQ(T_SELECT, OXTToolsGetCurrent());
}
