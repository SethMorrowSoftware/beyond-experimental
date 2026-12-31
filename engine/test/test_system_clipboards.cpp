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

#include "clipboard.h"
#include "startup.h"

// The clipboards that the engine uses (clipboard.cpp). What scripts do with them is in the
// script tests (tests/lcs/core/engine/clipboards.livecodescript), which replace what is on
// the computer's own: nothing is put on that one here.

namespace
{

class system_clipboards : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());

		// (On Linux they work without a display then)
		m_has_ui = OXTStartupHasUI();
		OXTStartupSetHasUI(false);
		OXTClipboard::InitializeSystemClipboards();
	}

	void TearDown() override
	{
		if (OXTClipboard::GetSystemClipboard() != nil)
			OXTClipboard::CloseSystemClipboards();
		OXTStartupSetHasUI(m_has_ui);
		OXTFinalize();
	}

	static void expect_none(void)
	{
		EXPECT_EQ(nullptr, OXTClipboard::GetSystemClipboard());
		EXPECT_EQ(nullptr, OXTClipboard::GetSystemSelectionClipboard());
		EXPECT_EQ(nullptr, OXTClipboard::GetSystemDragboard());
	}

private:
	bool m_has_ui = true;
};

} // namespace

TEST_F(system_clipboards, three_from_the_start_to_the_end)
{
	// (Android starts the engine again in the same process)
	for (int i = 0; i < 2; i++)
	{
		expect_none();
		OXTClipboard::OpenSystemClipboards();
		OXTClipboard *t_clipboard = OXTClipboard::GetSystemClipboard();
		OXTClipboard *t_selection = OXTClipboard::GetSystemSelectionClipboard();
		OXTClipboard *t_dragboard = OXTClipboard::GetSystemDragboard();
		ASSERT_NE(nullptr, t_clipboard);
		ASSERT_NE(nullptr, t_selection);
		ASSERT_NE(nullptr, t_dragboard);
		EXPECT_NE(t_clipboard, t_selection);
		EXPECT_NE(t_clipboard, t_dragboard);
		EXPECT_NE(t_selection, t_dragboard);
		OXTClipboard::CloseSystemClipboards();
	}
	expect_none();

	// What an engine that did not end well has left
	OXTClipboard::OpenSystemClipboards();
	OXTClipboard *t_clipboard = OXTClipboard::GetSystemClipboard();
	OXTClipboard *t_selection = OXTClipboard::GetSystemSelectionClipboard();
	OXTClipboard *t_dragboard = OXTClipboard::GetSystemDragboard();
	OXTClipboard::InitializeSystemClipboards();
	expect_none();
	t_clipboard -> Release();
	t_selection -> Release();
	t_dragboard -> Release();
}

TEST_F(system_clipboards, the_one_for_what_is_dragged)
{
	OXTClipboard::OpenSystemClipboards();
	OXTClipboard *t_dragboard = OXTClipboard::GetSystemDragboard();
	EXPECT_TRUE(t_dragboard -> IsDragboard());
	EXPECT_FALSE(OXTClipboard::GetSystemClipboard() -> IsDragboard());
	EXPECT_FALSE(OXTClipboard::GetSystemSelectionClipboard() -> IsDragboard());

	// It changes when a drag says so, so it is locked for ever, and nothing is on it yet
	EXPECT_TRUE(t_dragboard -> IsLocked());
	EXPECT_FALSE(OXTClipboard::GetSystemClipboard() -> IsLocked());
	EXPECT_FALSE(OXTClipboard::GetSystemSelectionClipboard() -> IsLocked());
	EXPECT_TRUE(t_dragboard -> IsEmpty());

	EXPECT_TRUE(t_dragboard -> AddText(OXTSTR("dragged")));
	EXPECT_TRUE(t_dragboard -> HasText());
	OXTAutoStringRef t_text;
	EXPECT_TRUE(t_dragboard -> CopyAsText(&t_text));
	EXPECT_TRUE(OXTStringIsEqualToCString(*t_text, "dragged", kOXTStringOptionCompareExact));
	t_dragboard -> Clear();
	EXPECT_TRUE(t_dragboard -> IsEmpty());
}
