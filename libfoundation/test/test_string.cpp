/* Copyright (C) 2003-2015 LiveCode Ltd.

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

#include "foundation.h"
#include "foundation-unicode.h"
#include "foundation-auto.h"

#include <unicode/uchar.h>


TEST(string, creation)
//
// Checks string creation.
//
{
	MCAutoStringRef t_string;

	const char* t_c_string = "Hello";
	ASSERT_TRUE(
		MCStringCreateWithBytes(
			reinterpret_cast<const byte_t*>(t_c_string),
			5,
			kMCStringEncodingASCII,
			false,
			&t_string
		)
	);

	ASSERT_STREQ(t_c_string, MCStringGetCString(*t_string));
}

TEST(string, format_int)
//
// Checks that basic integer formatting using MCStringFormat works
//
{
	MCAutoStringRef t_string;

	ASSERT_TRUE(MCStringFormat(&t_string, "%i %i", 1, 2));
	ASSERT_STREQ(MCStringGetCString(*t_string), "1 2");
}

TEST(string, format_double_f)
//
// Checks that floating-point formatting using %f works
//
{
	MCAutoStringRef t_string;

	ASSERT_TRUE(MCStringFormat(&t_string, "%.2f %.2f", 1.0, 2.0));
	ASSERT_STREQ(MCStringGetCString(*t_string), "1.00 2.00");
}

TEST(string, format_double_g)
//
// Checks that floating-point formatting using %g works
//
{
	MCAutoStringRef t_string;

	ASSERT_TRUE(MCStringFormat(&t_string, "%g %g", 1.0, 2.0));
	ASSERT_STREQ(MCStringGetCString(*t_string), "1 2");
}

TEST(string, format_int_and_float)
//
// Checks that combinations of integer and floating-point parameters to MCStringFormat work
//
{
	MCAutoStringRef t_string;

	ASSERT_TRUE(MCStringFormat(&t_string, "%i %.2f %u %g", 1, 2.0, 3, 4.0));
	ASSERT_STREQ(MCStringGetCString(*t_string), "1 2.00 3 4");
}

TEST(string, format_string)
//
// Checks that C-string formats work
//
{
	MCAutoStringRef t_string;

	const char* t_cstring = "abcdef";
	ASSERT_TRUE(MCStringFormat(&t_string, "%.3s %s", t_cstring, t_cstring));
	ASSERT_STREQ(MCStringGetCString(*t_string), "abc abcdef");
}

TEST(string, format_stringref)
//
// Checks that stringref arguments to MCStringFormat work
//
{
	MCAutoStringRef t_string;
	MCStringRef kTestString = MCSTR("hello, world");

	ASSERT_TRUE(MCStringFormat(&t_string, "%@", kTestString));
	ASSERT_STREQ(MCStringGetCString(*t_string), MCStringGetCString(kTestString));
}

TEST(string, format_stringref_with_range)
//
// Checks that stringref subrange arguments to MCStringFormat work
//
{
	MCAutoStringRef t_string;
	MCStringRef kTestString = MCSTR("hello, world");

	MCRange t_range = MCRangeMake(0, 5);
	ASSERT_TRUE(MCStringFormat(&t_string, "%*@", &t_range, kTestString));
	ASSERT_STREQ(MCStringGetCString(*t_string), "hello");
}

TEST(string, format_null_valueref)
//
// Checks that a nullptr valueref maps to (null) [ Bug 19866 ]
//
{	MCAutoStringRef t_string;

	ASSERT_TRUE(MCStringFormat(&t_string, "%@", nullptr));
	ASSERT_STREQ(MCStringGetCString(*t_string), "(null)");
}

TEST(string, format_everything)
//
// Checks formatting with lots of different options
//
{
	MCAutoStringRef t_string;
	MCStringRef kTestString = MCSTR("hello, world!");

	MCRange t_range1 = MCRangeMake(0, 5);
	MCRange t_range2 = MCRangeMake(12, 1);

	ASSERT_TRUE(MCStringFormat(&t_string, "Test: %*@%s%*@ %u%g %i%i%i %.3f", &t_range1, kTestString,
		"?", &t_range2, kTestString, 4, 2.0, 0, 1, 2, 0.007));
	ASSERT_STREQ(MCStringGetCString(*t_string), "Test: hello?! 42 012 0.007");
}

static void check_bidi_of_surrogate_range(int p_lower, int p_upper)
{
    int t_size = p_upper - p_lower;

		MCAutoArray<unichar_t> t_pua_chars;
		ASSERT_TRUE(t_pua_chars.Resize(t_size * 2));
    for(int i = 0; i < t_size; i++)
    {
        MCUnicodeCodepointToSurrogates(i + p_lower,
                                       t_pua_chars[i*2], t_pua_chars[i*2 + 1]);
    }

		MCAutoArray<uint8_t> t_props;
		ASSERT_TRUE(t_props.Resize(t_size));
    MCUnicodeGetProperty(t_pua_chars.Ptr(), t_size, kMCUnicodePropertyBidiClass, kMCUnicodePropertyTypeUint8, t_props.Ptr());

    for(int i = 0; i < t_size; i++)
    {
            ASSERT_TRUE(t_props[i] == kMCUnicodeDirectionLeftToRight);
    }
}

TEST(string, surrogate_unicode_props)
//
// Checks that MCUnicodeGetProperty correctly deals with surrogates
// (Regression test for Bug 19045)
//
{
    const int kSPUA_A_Lower = 0xF0000;
    const int kSPUA_A_Upper = 0xFFFFD + 1; // non-inclusive
    check_bidi_of_surrogate_range(kSPUA_A_Lower, kSPUA_A_Upper);

    const int kSPUA_B_Lower = 0x100000;
    const int kSPUA_B_Upper = 0x10FFFD + 1; // non-inclusive
    check_bidi_of_surrogate_range(kSPUA_B_Lower, kSPUA_B_Upper);
}

TEST(string, not_numeric_mark)
//
// MCStringSetIsNotNumeric marks only an immutable string, and the mark goes
// with any change to the string's contents (HyperXTalk pull request #628).
//
{
    MCAutoStringRef t_string;
    ASSERT_TRUE(MCStringCreateWithCString("apple", &t_string));
    ASSERT_FALSE(MCStringIsNotNumeric(*t_string));
    ASSERT_TRUE(MCStringSetIsNotNumeric(*t_string));
    ASSERT_TRUE(MCStringIsNotNumeric(*t_string));

    // A mutable string cannot be marked.
    MCAutoStringRef t_mutable;
    ASSERT_TRUE(MCStringCreateMutable(0, &t_mutable));
    ASSERT_TRUE(MCStringAppend(*t_mutable, *t_string));
    ASSERT_FALSE(MCStringSetIsNotNumeric(*t_mutable));
    ASSERT_FALSE(MCStringIsNotNumeric(*t_mutable));
}

// Make an immutable string with one reference, give it a number or the
// not-numeric mark, turn it mutable in place (as MCStringMutableCopyAndRelease
// does when it holds the only reference), change it with p_change and make it
// immutable again.
template<typename Change>
static MCStringRef change_in_place(const char *p_text, bool p_numeric, double p_number, Change p_change)
{
    MCStringRef t_string = nullptr;
    EXPECT_TRUE(MCStringCreateWithCString(p_text, t_string));
    if (p_numeric)
        EXPECT_TRUE(MCStringSetNumericValue(t_string, p_number));
    else
        EXPECT_TRUE(MCStringSetIsNotNumeric(t_string));

    MCStringRef t_mutable = nullptr;
    EXPECT_TRUE(MCStringMutableCopyAndRelease(t_string, t_mutable));
    // The same string, now mutable: this is the case the flags survive.
    EXPECT_EQ(t_mutable, t_string);
    p_change(t_mutable);

    MCStringRef t_immutable = nullptr;
    EXPECT_TRUE(MCStringCopyAndRelease(t_mutable, t_immutable));
    return t_immutable;
}

TEST(string, number_forgotten_after_substring)
//
// A string whose number was known, then cut down in place by
// MCStringSubstring, must not give the old number back.
//
{
    MCStringRef t_string = change_in_place("123x", true, 123, [](MCStringRef s) {
        ASSERT_TRUE(MCStringSubstring(s, MCRangeMake(3, 1)));
    });
    double t_number;
    EXPECT_FALSE(MCStringGetNumericValue(t_string, t_number));
    EXPECT_FALSE(MCStringIsNotNumeric(t_string));
    EXPECT_TRUE(MCStringIsEqualToCString(t_string, "x", kMCStringOptionCompareExact));
    MCValueRelease(t_string);

    t_string = change_in_place("12abc", false, 0, [](MCStringRef s) {
        ASSERT_TRUE(MCStringSubstring(s, MCRangeMake(0, 2)));
    });
    EXPECT_FALSE(MCStringIsNotNumeric(t_string));
    EXPECT_TRUE(MCStringIsEqualToCString(t_string, "12", kMCStringOptionCompareExact));
    MCValueRelease(t_string);
}

TEST(string, number_forgotten_after_find_and_replace_char)
//
// The same for MCStringFindAndReplaceChar (which hands a native string to
// its native form).
//
{
    MCStringRef t_string = change_in_place("1x", false, 0, [](MCStringRef s) {
        ASSERT_TRUE(MCStringFindAndReplaceChar(s, (codepoint_t)'x', (codepoint_t)'2', kMCStringOptionCompareExact));
    });
    EXPECT_FALSE(MCStringIsNotNumeric(t_string));
    EXPECT_TRUE(MCStringIsEqualToCString(t_string, "12", kMCStringOptionCompareExact));
    MCValueRelease(t_string);

    t_string = change_in_place("15", true, 15, [](MCStringRef s) {
        ASSERT_TRUE(MCStringFindAndReplaceChar(s, (codepoint_t)'5', (codepoint_t)'6', kMCStringOptionCompareExact));
    });
    double t_number;
    EXPECT_FALSE(MCStringGetNumericValue(t_string, t_number));
    EXPECT_TRUE(MCStringIsEqualToCString(t_string, "16", kMCStringOptionCompareExact));
    MCValueRelease(t_string);
}

TEST(string, number_forgotten_after_append)
//
// And for a change that goes through __MCStringChanged.
//
{
    MCStringRef t_string = change_in_place("abc", false, 0, [](MCStringRef s) {
        ASSERT_TRUE(MCStringAppendNativeChars(s, (const char_t *)"1", 1));
    });
    EXPECT_FALSE(MCStringIsNotNumeric(t_string));
    MCValueRelease(t_string);
}

TEST(string, whitespace_below_0x100_matches_icu)
//
// MCUnicodeIsWhitespace answers for the code points below U+0100 itself
// (HyperXTalk pull request #628); it must agree with ICU's White_Space
// property, which it asks for every other code point.
//
{
    for (codepoint_t i = 0; i < 0x100; i++)
        EXPECT_EQ(MCUnicodeIsWhitespace(i), !!u_hasBinaryProperty(i, UCHAR_WHITE_SPACE)) << "U+" << std::hex << i;
}
