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

// Chars (grapheme clusters) of text with emoji sequences in it: a ZWJ
// sequence is one char, and regional indicators pair up into flags, two by
// two, as Unicode's extended grapheme clusters have it (neville,
// openxtalk.org p=27557). The legacyCharBreaks (MCUnicodeSetLegacyGraphemeBreaks)
// gives the old counts back: a ZWJ sequence several chars, any run of
// regional indicators one char.

#include "gtest/gtest.h"

#include "foundation.h"
#include "foundation-unicode.h"
#include "foundation-auto.h"

#include <vector>

static void MakeText(std::initializer_list<codepoint_t> p_codepoints, MCStringRef& r_string)
{
    std::vector<unichar_t> t_units;
    for (codepoint_t t_cp : p_codepoints)
    {
        if (t_cp >= 0x10000)
        {
            t_units.push_back(unichar_t(0xD800 + ((t_cp - 0x10000) >> 10)));
            t_units.push_back(unichar_t(0xDC00 + ((t_cp - 0x10000) & 0x3FF)));
        }
        else
            t_units.push_back(unichar_t(t_cp));
    }
    ASSERT_TRUE(MCStringCreateWithChars(t_units.data(), uindex_t(t_units.size()), r_string));
}

static uindex_t CountChars(MCStringRef p_string)
{
    MCRange t_chars;
    EXPECT_TRUE(MCStringUnmapGraphemeIndices(p_string, MCRangeMake(0, MCStringGetLength(p_string)), t_chars));
    return t_chars.length;
}

// Restores the rules a test changed, whatever the test does.
struct LegacyBreaks
{
    bool m_was;
    explicit LegacyBreaks(bool p_legacy) : m_was(MCUnicodeGetLegacyGraphemeBreaks())
    {
        MCUnicodeSetLegacyGraphemeBreaks(p_legacy);
    }
    ~LegacyBreaks() { MCUnicodeSetLegacyGraphemeBreaks(m_was); }
};

#define MAN 0x1F468
#define WOMAN 0x1F469
#define GIRL 0x1F467
#define ZWJ 0x200D
#define RI_G 0x1F1EC
#define RI_B 0x1F1E7
#define RI_F 0x1F1EB
#define RI_R 0x1F1F7

TEST(graphemes, zwj_sequences_are_one_char)
{
    LegacyBreaks t_rules(false);

    MCAutoStringRef t_family, t_rainbow, t_technologist, t_around;
    MakeText({MAN, ZWJ, WOMAN, ZWJ, GIRL}, &t_family);
    MakeText({0x1F3F3, 0xFE0F, ZWJ, 0x1F308}, &t_rainbow);
    MakeText({WOMAN, 0x1F3FD, ZWJ, 0x1F4BB}, &t_technologist);
    MakeText({'a', MAN, ZWJ, WOMAN, ZWJ, GIRL, 'z'}, &t_around);

    EXPECT_EQ(CountChars(*t_family), 1u) << "family";
    EXPECT_EQ(CountChars(*t_rainbow), 1u) << "rainbow flag (pictograph, variation selector, joiner)";
    EXPECT_EQ(CountChars(*t_technologist), 1u) << "skin tone before the joiner";
    EXPECT_EQ(CountChars(*t_around), 3u) << "a, the family, z";

    // char 2 is the whole family: code units 1 to 8
    MCRange t_units;
    ASSERT_TRUE(MCStringMapGraphemeIndices(*t_around, MCRangeMake(1, 1), t_units));
    EXPECT_EQ(t_units.offset, 1u);
    EXPECT_EQ(t_units.length, 8u);

    // the field's cursor moves over the family whole, both ways
    EXPECT_EQ(MCStringGraphemeBreakIteratorAdvance(*t_around, 1), 9u);
    EXPECT_EQ(MCStringGraphemeBreakIteratorRetreat(*t_around, 9), 1u);
    EXPECT_FALSE(MCStringIsGraphemeClusterBoundary(*t_around, 4)) << "between the joiner and the woman";
    EXPECT_TRUE(MCStringIsGraphemeClusterBoundary(*t_around, 9)) << "before z";
}

TEST(graphemes, joiner_without_a_pictograph_before_it)
{
    LegacyBreaks t_rules(false);

    // a joiner stays with what is before it (GB9), but joins the next
    // pictograph only to a pictograph (GB11): "a" + joiner, then the woman
    MCAutoStringRef t_text;
    MakeText({'a', ZWJ, WOMAN}, &t_text);
    EXPECT_EQ(CountChars(*t_text), 2u);
}

TEST(graphemes, flags_pair_up)
{
    LegacyBreaks t_rules(false);

    MCAutoStringRef t_one, t_two, t_three, t_odd;
    MakeText({RI_G, RI_B}, &t_one);
    MakeText({RI_G, RI_B, RI_F, RI_R}, &t_two);
    MakeText({RI_G, RI_B, RI_F, RI_R, RI_G, RI_B}, &t_three);
    MakeText({'x', RI_G, RI_B, RI_F, RI_R, RI_G}, &t_odd);

    EXPECT_EQ(CountChars(*t_one), 1u);
    EXPECT_EQ(CountChars(*t_two), 2u);
    EXPECT_EQ(CountChars(*t_three), 3u);
    EXPECT_EQ(CountChars(*t_odd), 4u) << "x, two flags, one indicator on its own";

    // the second flag is code units 4 to 7, and the cursor stops between
    // the flags going back too
    MCRange t_units;
    ASSERT_TRUE(MCStringMapGraphemeIndices(*t_two, MCRangeMake(1, 1), t_units));
    EXPECT_EQ(t_units.offset, 4u);
    EXPECT_EQ(t_units.length, 4u);
    EXPECT_EQ(MCStringGraphemeBreakIteratorRetreat(*t_two, 8), 4u);
    EXPECT_TRUE(MCStringIsGraphemeClusterBoundary(*t_two, 4));
    EXPECT_FALSE(MCStringIsGraphemeClusterBoundary(*t_two, 6));
}

TEST(graphemes, unchanged_by_the_new_rules)
{
    LegacyBreaks t_rules(false);

    // the Scotland flag (a tag sequence), a skin tone, a combining accent,
    // Hangul jamo: one char each, as before
    MCAutoStringRef t_scotland, t_thumbs, t_accent, t_hangul, t_plain;
    MakeText({0x1F3F4, 0xE0067, 0xE0062, 0xE0073, 0xE0063, 0xE0074, 0xE007F}, &t_scotland);
    MakeText({0x1F44D, 0x1F3FD}, &t_thumbs);
    MakeText({'e', 0x301}, &t_accent);
    MakeText({0x1100, 0x1161, 0x11A8}, &t_hangul);
    MakeText({'a', 'b', 0x263A, 'c'}, &t_plain);

    EXPECT_EQ(CountChars(*t_scotland), 1u);
    EXPECT_EQ(CountChars(*t_thumbs), 1u);
    EXPECT_EQ(CountChars(*t_accent), 1u);
    EXPECT_EQ(CountChars(*t_hangul), 1u);
    EXPECT_EQ(CountChars(*t_plain), 4u);
}

TEST(graphemes, legacy_rules_give_the_old_counts)
{
    LegacyBreaks t_rules(true);

    MCAutoStringRef t_family, t_two, t_scotland, t_joiner;
    MakeText({MAN, ZWJ, WOMAN, ZWJ, GIRL}, &t_family);
    MakeText({RI_G, RI_B, RI_F, RI_R}, &t_two);
    MakeText({0x1F3F4, 0xE0067, 0xE0062, 0xE0073, 0xE0063, 0xE0074, 0xE007F}, &t_scotland);
    MakeText({'a', ZWJ, 'b'}, &t_joiner);

    EXPECT_EQ(CountChars(*t_family), 5u);
    EXPECT_EQ(CountChars(*t_two), 1u);
    EXPECT_EQ(CountChars(*t_scotland), 1u);
    EXPECT_EQ(CountChars(*t_joiner), 3u);
    EXPECT_TRUE(MCStringIsGraphemeClusterBoundary(*t_family, 2));
}

TEST(graphemes, rules_can_change_after_a_string_is_made)
{
    // what a string caches about itself holds under both rules
    MCAutoStringRef t_joiner;
    MakeText({'a', ZWJ, 'b'}, &t_joiner);
    {
        LegacyBreaks t_rules(true);
        EXPECT_EQ(CountChars(*t_joiner), 3u);
    }
    {
        LegacyBreaks t_rules(false);
        EXPECT_EQ(CountChars(*t_joiner), 2u);
    }
}
