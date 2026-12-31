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

#include "engine_with_objects.h"

#include "group.h"
#include "oxtio.h"

#include <string>

// What is set while a stack or a copied object is written or read, and the groups that a
// stack no longer has.

namespace
{

class saving : public EngineWithObjects
{
protected:
	static std::string translated(const char *p_text)
	{
		std::string t_text(p_text);
		IO_translate_text(&t_text[0], uint32_t(t_text . size()));
		return t_text;
	}

	static std::string offset(void)
	{
		return std::to_string(OXTGroupSaveOffset::Get() . x) + "," + std::to_string(OXTGroupSaveOffset::Get() . y);
	}

	static OXTGroup *make_group(void)
	{
		return (OXTGroup *)OXTTemplatesGetGroup() -> clone(False, OP_NONE, false);
	}
};

} // namespace

// Whose characters the native text is (oxtio.cpp): a byte of the file says so

TEST_F(saving, text_of_this_system)
{
	// (an engine that starts has read none, and nor does this one know another's)
	EXPECT_FALSE(IO_is_other_charset());
	EXPECT_EQ("a\x8a\xe4", translated("a\x8a\xe4"));

	IO_set_charset(CHARSET);
	EXPECT_FALSE(IO_is_other_charset());
	EXPECT_EQ("a\x8a\xe4", translated("a\x8a\xe4"));
}

TEST_F(saving, text_of_the_other_system)
{
	IO_set_charset(CHARSET == 0 ? 1 : 0);
	EXPECT_TRUE(IO_is_other_charset());

	// (an a with two dots is 8A on a Mac, and E4 on Windows and on Linux)
#ifdef __MACROMAN__
	EXPECT_EQ("a\x8a", translated("a\xe4"));
#else
	EXPECT_EQ("a\xe4", translated("a\x8a"));
#endif
	EXPECT_EQ("", translated(""));

	// The next file is this system's again
	IO_set_charset(CHARSET);
	EXPECT_EQ("a\x8a\xe4", translated("a\x8a\xe4"));
}

// How far the groups are scrolled that what is saved is in (group.cpp)

TEST_F(saving, groups_that_are_scrolled)
{
	EXPECT_EQ("0,0", offset());
	{
		OXTGroupSaveOffset t_group(10, 20);
		EXPECT_EQ("10,20", offset());
		{
			OXTGroupSaveOffset t_group_in_it(1, 2);
			EXPECT_EQ("11,22", offset());
			{
				// An object that is copied meanwhile is in none of them
				OXTGroupSaveOffset t_copy;
				EXPECT_EQ("0,0", offset());
				{
					OXTGroupSaveOffset t_group_of_it(5, 6);
					EXPECT_EQ("5,6", offset());
				}
				EXPECT_EQ("0,0", offset());
			}
			EXPECT_EQ("11,22", offset());
		}
		EXPECT_EQ("10,20", offset());
	}
	EXPECT_EQ("0,0", offset());
}

// The groups that were ungrouped (group.cpp)

TEST_F(saving, a_group_that_was_ungrouped_is_the_next_that_is_made)
{
	OXTGroup *t_first = make_group();
	OXTGroup *t_second = make_group();
	EXPECT_FALSE(t_first -> takefromungrouped());

	t_first -> keepasungrouped();
	EXPECT_FALSE(t_second -> takefromungrouped());
	t_second -> keepasungrouped();

	// (the last comes first)
	EXPECT_EQ(t_second, OXTGroup::takeungroupedornew());
	EXPECT_FALSE(t_second -> takefromungrouped());
	EXPECT_EQ(t_first, OXTGroup::takeungroupedornew());

	// There is none left, so this one is new
	OXTGroup *t_new = OXTGroup::takeungroupedornew();
	EXPECT_NE(t_first, t_new);
	EXPECT_NE(t_second, t_new);

	delete t_new;
	delete t_second;
	delete t_first;
}

TEST_F(saving, a_group_that_was_ungrouped_can_be_taken_back)
{
	OXTGroup *t_first = make_group();
	OXTGroup *t_second = make_group();
	OXTGroup *t_third = make_group();
	t_first -> keepasungrouped();
	t_second -> keepasungrouped();
	t_third -> keepasungrouped();

	EXPECT_TRUE(t_second -> takefromungrouped());
	EXPECT_FALSE(t_second -> takefromungrouped());
	delete t_second;

	// An engine that ends deletes the rest of them
	OXTGroupHandle t_first_handle(t_first);
	OXTGroupHandle t_third_handle(t_third);
	OXTGroup::deleteungrouped();
	EXPECT_FALSE(t_first_handle . IsValid());
	EXPECT_FALSE(t_third_handle . IsValid());
	OXTGroup::deleteungrouped();
}
