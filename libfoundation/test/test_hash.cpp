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
#include "foundation-auto.h"
#include "foundation-unicode.h"
#include "foundation-system.h"

#include <limits>

static_assert(sizeof(hash_t) == sizeof(uint32_t),
              "Update hash tests for this hash size");

/* ----------------------------------------------------------------
 * Numeric hashes
 * ---------------------------------------------------------------- */

template <typename T>
T random_pos_int()
{
    return std::numeric_limits<T>::max() * OXTSRandomReal();
}

TEST(hash, integer)
{
    auto t_uinteger = random_pos_int<uinteger_t>();
    EXPECT_EQ(OXTHashUInteger(0), {0});
    EXPECT_EQ(OXTHashUInteger(1), 2654435761U);
    EXPECT_NE(OXTHashUInteger(t_uinteger), OXTHashUInteger(0));

    auto t_integer = random_pos_int<integer_t>();
    EXPECT_EQ(OXTHashInteger(t_integer), OXTHashUInteger(t_integer));
    EXPECT_EQ(OXTHashInteger(-t_integer), OXTHashInteger(t_integer));
    EXPECT_EQ(OXTHashInteger(INT_MIN), OXTHashUInteger(uinteger_t(INT_MAX) + 1));

    EXPECT_EQ(OXTHashUSize(t_uinteger), OXTHashUInteger(t_uinteger));

    auto t_usize =
        (random_pos_int<size_t>() & ~size_t(UINT_MAX)) | size_t(t_uinteger);
    if (sizeof(t_usize) != sizeof(t_uinteger))
    {
        EXPECT_NE(OXTHashUSize(t_usize), OXTHashUInteger(t_uinteger));
    }

    auto t_ssize = random_pos_int<ssize_t>();
    EXPECT_EQ(OXTHashSize(t_ssize), OXTHashUSize(t_ssize));
    EXPECT_EQ(OXTHashSize(-t_ssize), OXTHashSize(t_ssize));
    EXPECT_EQ(OXTHashSize(SSIZE_MIN), OXTHashUSize(size_t(SSIZE_MAX) + 1));
}

TEST(hash, floating_point)
{
    EXPECT_EQ(OXTHashDouble(0), OXTHashUInteger(0));

    auto t_uinteger = random_pos_int<uinteger_t>();
    double t_intpart = t_uinteger;    EXPECT_EQ(OXTHashDouble(t_intpart), OXTHashUInteger(t_uinteger));
    EXPECT_EQ(OXTHashDouble(-t_intpart), OXTHashUInteger(t_uinteger));

    auto t_fraction = OXTSRandomReal();
    EXPECT_NE(OXTHashDouble(t_fraction), OXTHashUInteger(0));
    EXPECT_EQ(OXTHashDouble(t_fraction), OXTHashDouble(-t_fraction));

    auto t_double = t_fraction + t_intpart;
    EXPECT_NE(OXTHashDouble(t_double), OXTHashDouble(t_intpart));
    EXPECT_NE(OXTHashDouble(t_double), OXTHashDouble(t_fraction));
    EXPECT_EQ(OXTHashDouble(-t_double), OXTHashDouble(t_double));
}

/* OXT-Beyond: hash.floating_point takes a random fraction. Under a half,
 * the hash's second term was a negative double made a hash_t, which is
 * undefined: arm64 made it 0, and the test failed in half its runs there.
 * These fractions are the same in every run, and their hashes are the
 * ones x86-64 always gave. */
TEST(hash, floating_point_fractions)
{
    EXPECT_EQ(OXTHashDouble(0.25), hash_t(3221225473U));
    EXPECT_EQ(OXTHashDouble(-0.25), OXTHashDouble(0.25));
    EXPECT_EQ(OXTHashDouble(0.75), OXTHashUInteger(1) + hash_t(1073741823U));
    EXPECT_EQ(OXTHashDouble(2.25), hash_t(4235129699U));

    EXPECT_NE(OXTHashDouble(0.25), OXTHashDouble(0));
    EXPECT_NE(OXTHashDouble(2.25), OXTHashDouble(2));
    EXPECT_NE(OXTHashDouble(2.75), OXTHashDouble(3));
}

/* OXT-Beyond: an infinity or a NaN hashes as 0, as it did, without the
 * undefined casts of a NaN it took to get there. */
TEST(hash, floating_point_not_finite)
{
    const double t_infinity = std::numeric_limits<double>::infinity();
    EXPECT_EQ(OXTHashDouble(t_infinity), OXTHashUInteger(0));
    EXPECT_EQ(OXTHashDouble(-t_infinity), OXTHashUInteger(0));
    EXPECT_EQ(OXTHashDouble(std::numeric_limits<double>::quiet_NaN()), OXTHashUInteger(0));
}

TEST(hash, pointer)
{
    EXPECT_EQ(OXTHashPointer(nullptr), OXTHashUInteger(0));

    bool t_target = false;
    EXPECT_NE(OXTHashPointer(&t_target), OXTHashPointer(nullptr));
}

/* ----------------------------------------------------------------
 * Blob hashes
 * ---------------------------------------------------------------- */

TEST(hash, bytes)
{
    const byte_t k_zeros[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  0,  0,  0};
    const byte_t k_order[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};

    EXPECT_EQ(OXTHashBytes(k_zeros), {0});
    EXPECT_EQ(OXTHashBytes(k_order), {107654892});
    /* Check that hashing isn't length-dependent */
    EXPECT_NE(OXTHashBytes(k_order, sizeof(k_order) / 2),
              OXTHashBytes(k_order));

    auto t_random_bytes_hash = [](hash_t& h) -> hash_t {
        OXTAutoDataRef t_bytes;
        if (!OXTSRandomData(256, &t_bytes))
            return false;
        h = OXTHashBytes(OXTDataGetSpan<const byte_t>(*t_bytes));
        return true;
    };
    hash_t t_left, t_right;
    ASSERT_TRUE(t_random_bytes_hash(t_left) && t_random_bytes_hash(t_right));
    EXPECT_NE(t_left, t_right);
}

/* ----------------------------------------------------------------
 * String hashes
 * ---------------------------------------------------------------- */

hash_t string_hash_exact(OXTStringRef s)
{
    return OXTStringHash(s, kOXTStringOptionCompareExact);
}

hash_t string_hash_caseless(OXTStringRef s)
{
    return OXTStringHash(s, kOXTStringOptionCompareCaseless);
}

template<size_t N>
OXTAutoStringRef string_create_utf8(const char (&utf8)[N])
{
    OXTAutoStringRef s;
    OXTStringCreateWithBytes(reinterpret_cast<const byte_t*>(&utf8),
                            N-1, kOXTStringEncodingUTF8, false, &s);
    return s;
}

template<size_t N>
OXTAutoStringRef string_create_native(const char (&native)[N])
{
    OXTAutoStringRef s;
    OXTStringCreateWithNativeChars((const char_t *)native, N-1, &s);
    return s;
}

TEST(hash, native_string)
{
    OXTAutoStringRef t_mixed = string_create_native("LiveCode");
    OXTAutoStringRef t_lower = string_create_native("livecode");

    /* Check a couple of specific values */
    EXPECT_EQ(string_hash_exact(kOXTEmptyString), {2166136261});
    EXPECT_EQ(string_hash_exact(*t_mixed), {2613309534});

    /* Check folded vs non-folded */
    EXPECT_NE(string_hash_exact(*t_mixed), string_hash_exact(*t_lower));
    EXPECT_EQ(string_hash_caseless(*t_mixed),  string_hash_caseless(*t_lower));
}

TEST(hash, unicode_string)
{
    OXTAutoStringRef t_cat =         string_create_utf8(u8"\U0001F63A");
    OXTAutoStringRef t_private_use = string_create_utf8(u8"\U0000F63A");
    OXTAutoStringRef t_unibyte =     string_create_utf8(u8"\U0000003A");
    OXTAutoStringRef t_lambda =      string_create_utf8(u8"\U000003BB");

    OXTAutoStringRef t_bmp_mixed =
        string_create_utf8(u8"\u039a\u03b1\u03bb\u03b7\u03bc\u03ad\u03c1\u03b1");
    OXTAutoStringRef t_bmp_lower =
        string_create_utf8(u8"\u03ba\u03b1\u03bb\u03b7\u03bc\u03ad\u03c1\u03b1");

    OXTAutoStringRef t_nonbmp_mixed =
        string_create_utf8(u8"\U0001F984 Friendship is Magic!");
    OXTAutoStringRef t_nonbmp_lower =
        string_create_utf8(u8"\U0001F984 friendship is magic!");

    /* Check a specific value */
    EXPECT_EQ(string_hash_exact(*t_lambda), {2244387611});

    /* Check that upper bytes of codepoints are included in hash */
    EXPECT_NE(string_hash_exact(*t_private_use), string_hash_exact(*t_unibyte));
    EXPECT_NE(string_hash_exact(*t_cat), string_hash_exact(*t_private_use));

    /* Check folded vs non-folded */
    EXPECT_NE(string_hash_exact(*t_bmp_mixed),
              string_hash_exact(*t_bmp_lower));
    EXPECT_EQ(string_hash_caseless(*t_bmp_mixed),
              string_hash_caseless(*t_bmp_lower));
    EXPECT_NE(string_hash_exact(*t_nonbmp_mixed),
              string_hash_exact(*t_nonbmp_lower));
    EXPECT_EQ(string_hash_caseless(*t_nonbmp_mixed),
              string_hash_caseless(*t_nonbmp_mixed));
}
