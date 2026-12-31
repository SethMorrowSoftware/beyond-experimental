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


// The lists that text is put together with (OXTListRef): each new part comes
// behind a delimiter. And the sets of small numbers (OXTSetRef).

#include "gtest/gtest.h"

#include "foundation.h"
#include "foundation-auto.h"

static void ExpectText(OXTListRef p_list, const char *p_text)
{
    OXTAutoStringRef t_text;
    ASSERT_TRUE(OXTListCopyAsString(p_list, &t_text));
    EXPECT_TRUE(OXTStringIsEqualToCString(*t_text, p_text, kOXTStringOptionCompareExact))
        << OXTStringGetCString(*t_text) << " is not " << p_text;
}

TEST(list, each_kind_of_part)
{
    OXTAutoListRef t_list;
    ASSERT_TRUE(OXTListCreateMutable(',', &t_list));
    EXPECT_TRUE(OXTListIsEmpty(*t_list));
    ExpectText(*t_list, "");

    OXTAutoNumberRef t_number;
    ASSERT_TRUE(OXTNumberCreateWithInteger(12, &t_number));
    ASSERT_TRUE(OXTListAppend(*t_list, OXTSTR("text")));
    EXPECT_FALSE(OXTListIsEmpty(*t_list));
    ASSERT_TRUE(OXTListAppend(*t_list, OXTNAME("name")));
    ASSERT_TRUE(OXTListAppend(*t_list, *t_number));
    ASSERT_TRUE(OXTListAppend(*t_list, kOXTTrue));
    ASSERT_TRUE(OXTListAppend(*t_list, kOXTEmptyString));
    ASSERT_TRUE(OXTListAppendFormat(*t_list, "%d%%", 5));
    ASSERT_TRUE(OXTListAppendNativeChars(*t_list, (const char_t *)"chars", 5));
    ASSERT_TRUE(OXTListAppendSubstring(*t_list, OXTSTR("abcdef"), OXTRangeMake(2, 3)));
    ExpectText(*t_list, "text,name,12,true,,5%,chars,cde");

    OXTAutoListRef t_lines;
    ASSERT_TRUE(OXTListCreateMutable(OXTSTR(" and "), &t_lines));
    ASSERT_TRUE(OXTListAppend(*t_lines, *t_list));
    ASSERT_TRUE(OXTListAppend(*t_lines, kOXTEmptyList));
    ASSERT_TRUE(OXTListAppend(*t_lines, OXTSTR("more")));
    ExpectText(*t_lines, "text,name,12,true,,5%,chars,cde and  and more");
}

TEST(list, a_copy_stays_as_it_is)
{
    OXTAutoListRef t_list;
    ASSERT_TRUE(OXTListCreateMutable('\n', &t_list));
    OXTAutoListRef t_empty;
    ASSERT_TRUE(OXTListCopy(*t_list, &t_empty));
    ASSERT_TRUE(OXTListAppend(*t_list, OXTSTR("one")));
    OXTAutoListRef t_copy;
    ASSERT_TRUE(OXTListCopy(*t_list, &t_copy));
    ASSERT_TRUE(OXTListAppend(*t_list, OXTSTR("two")));

    ExpectText(*t_empty, "");
    ExpectText(*t_copy, "one");
    ExpectText(*t_list, "one\ntwo");

    // One that nothing can change any more is its own copy
    OXTAutoListRef t_again;
    ASSERT_TRUE(OXTListCopy(*t_copy, &t_again));
    EXPECT_EQ(*t_copy, *t_again);

    // And one that nothing else holds becomes the copy
    OXTListRef t_only, t_kept;
    ASSERT_TRUE(OXTListCreateMutable('\n', t_only));
    ASSERT_TRUE(OXTListAppend(t_only, OXTSTR("three")));
    ASSERT_TRUE(OXTListCopyAndRelease(t_only, t_kept));
    EXPECT_EQ(t_only, t_kept);
    ExpectText(t_kept, "three");
    OXTValueRelease(t_kept);
}

TEST(list, can_be_put_into_itself)
{
    OXTAutoListRef t_list;
    ASSERT_TRUE(OXTListCreateMutable(',', &t_list));
    ASSERT_TRUE(OXTListAppend(*t_list, OXTSTR("a")));
    ASSERT_TRUE(OXTListAppend(*t_list, OXTSTR("b")));
    ASSERT_TRUE(OXTListAppend(*t_list, *t_list));
    ExpectText(*t_list, "a,b,a,b");
}

TEST(set, all_the_elements_of_a_limb)
{
    OXTAutoSetRef t_set;
    ASSERT_TRUE(OXTSetCreateMutable(&t_set));
    for (uindex_t i = 0; i < 70; i++)
        ASSERT_TRUE(OXTSetIncludeIndex(*t_set, i));
    for (uindex_t i = 0; i < 70; i += 31)
        ASSERT_TRUE(OXTSetExcludeIndex(*t_set, i));
    for (uindex_t i = 0; i < 100; i++)
        EXPECT_EQ(i < 70 && i % 31 != 0, OXTSetContainsIndex(*t_set, i)) << i;
}
