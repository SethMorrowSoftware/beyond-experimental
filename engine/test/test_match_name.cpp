/* Copyright (C) 2016 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "util.h"

#include <string>

class match_name : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
	}

	void TearDown() override
	{
		OXTFinalize();
	}

	// Whether an object of that type, whose short name is p_name, has the name p_text
	static bool matches(const char *p_text, Chunk_term p_type, const char *p_name)
	{
		OXTNewAutoNameRef t_text, t_name;
		return OXTNameCreateWithNativeChars((const char_t *)p_text, OXTCStringLength(p_text), &t_text)
		        && OXTNameCreateWithNativeChars((const char_t *)p_name, OXTCStringLength(p_name), &t_name)
		        && OXTU_matchname(*t_text, p_type, *t_name);
	}
};

TEST_F(match_name, each_type_has_its_word)
{
	static const struct { Chunk_term type; const char *word; } kWords[] =
	{
		{ CT_STACK, "stack" },
		{ CT_AUDIO_CLIP, "audioclip" },
		{ CT_VIDEO_CLIP, "videoclip" },
		{ CT_BACKGROUND, "background" },
		{ CT_CARD, "card" },
		{ CT_GROUP, "group" },
		{ CT_BUTTON, "button" },
		{ CT_SCROLLBAR, "scrollbar" },
		{ CT_PLAYER, "player" },
		{ CT_IMAGE, "image" },
		{ CT_GRAPHIC, "graphic" },
		{ CT_WIDGET, "widget" },
		{ CT_FIELD, "field" },
	};
	for (const auto& t_kind : kWords)
	{
		std::string t_name(t_kind . word);
		EXPECT_TRUE(matches((t_name + " \"A name\"") . c_str(), t_kind . type, "a name")) << t_name;
		EXPECT_FALSE(matches((t_name + " \"another\"") . c_str(), t_kind . type, "a name")) << t_name;
		// (A scrollbar's word may be any)
		if (t_kind . type != CT_SCROLLBAR)
		{
			EXPECT_FALSE(matches("menu \"a name\"", t_kind . type, "a name")) << t_name;
		}
	}
}

TEST_F(match_name, name_itself)
{
	EXPECT_TRUE(matches("A Name", CT_BUTTON, "a name"));
	EXPECT_FALSE(matches("a", CT_BUTTON, "a name"));
	EXPECT_FALSE(matches("", CT_BUTTON, ""));
	EXPECT_FALSE(matches("button \"\"", CT_BUTTON, ""));
}

// The names of all objects of a file are compared with whatever a script has
TEST_F(match_name, text_that_ends_early)
{
	EXPECT_FALSE(matches("button \"a name", CT_BUTTON, "a name"));
	EXPECT_FALSE(matches("button \"a nam\"", CT_BUTTON, "a name"));
	EXPECT_FALSE(matches("but \"a name\"", CT_BUTTON, "a name"));
	EXPECT_FALSE(matches("\"a name\"", CT_BUTTON, "a name"));
	EXPECT_FALSE(matches("\"", CT_BUTTON, "a name"));
}
