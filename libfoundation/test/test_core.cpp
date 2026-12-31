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

#include "foundation.h"
#include "foundation-system.h"

// libFoundation finalized and initialized again in one process, as the
// engine's C++ tests do around each of their tests (engine/test: path,
// numbertext). OXTFinalize released the empty array, set, data and proper
// list and the pending error but kept pointing at them, and OXTArrayCreate,
// OXTSetCreateWithIndices and OXTDataCreateWithBytes hand out the kept empty
// value while it is not nil: the second OXTInitialize retained a freed
// array (AddressSanitizer: heap-use-after-free in __OXTArrayInitialize,
// 2026-12-05). The tests after this one run on the library as it is made
// again here, which tests the rest of it the same way.
TEST(core, initialize_again)
{
    OXTSFinalize();
    OXTFinalize();
    ASSERT_TRUE(OXTInitialize());
    ASSERT_TRUE(OXTSInitialize());

    EXPECT_FALSE(OXTErrorIsPending());

    OXTArrayRef t_array = nil;
    ASSERT_TRUE(OXTArrayCreate(false, nil, nil, 0, t_array));
    EXPECT_TRUE(OXTArrayIsEmpty(t_array));
    EXPECT_EQ(t_array, kOXTEmptyArray);
    OXTValueRelease(t_array);

    OXTSetRef t_set = nil;
    ASSERT_TRUE(OXTSetCreateWithIndices(nil, 0, t_set));
    EXPECT_TRUE(OXTSetIsEmpty(t_set));
    EXPECT_EQ(t_set, kOXTEmptySet);
    OXTValueRelease(t_set);

    OXTDataRef t_data = nil;
    ASSERT_TRUE(OXTDataCreateWithBytes(nil, 0, t_data));
    EXPECT_EQ(OXTDataGetLength(t_data), 0u);
    EXPECT_EQ(t_data, kOXTEmptyData);
    OXTValueRelease(t_data);

    const byte_t t_byte = 'x';
    ASSERT_TRUE(OXTDataCreateWithBytes(&t_byte, 1, t_data));
    ASSERT_EQ(OXTDataGetLength(t_data), 1u);
    EXPECT_EQ(OXTDataGetByteAtIndex(t_data, 0), t_byte);
    OXTValueRelease(t_data);

    OXTProperListRef t_list = nil;
    ASSERT_TRUE(OXTProperListCreate(nil, 0, t_list));
    EXPECT_TRUE(OXTProperListIsEmpty(t_list));
    OXTValueRelease(t_list);

    OXTStringRef t_string = nil;
    ASSERT_TRUE(OXTStringCreateWithCString("again", t_string));
    EXPECT_TRUE(OXTStringIsEqualToCString(t_string, "again", kOXTStringOptionCompareExact));
    OXTValueRelease(t_string);
}

// The lowest number has no positive one in its own type
TEST(core, absolute_values)
{
    EXPECT_EQ(OXTAbs(int32_t(5)), 5u);
    EXPECT_EQ(OXTAbs(int32_t(-5)), 5u);
    EXPECT_EQ(OXTAbs(int32_t(0)), 0u);
    EXPECT_EQ(OXTAbs(INT32_MAX), 2147483647u);
    EXPECT_EQ(OXTAbs(INT32_MIN), 2147483648u);
    EXPECT_EQ(OXTAbs(int64_t(-5)), 5u);
    EXPECT_EQ(OXTAbs(INT64_MIN), 9223372036854775808u);
}
