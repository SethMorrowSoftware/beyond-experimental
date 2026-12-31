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


// Records: values with names and types (OXTRecordRef), which is what an array is
// made into for an extension that takes a record.

#include "gtest/gtest.h"

#include "foundation.h"
#include "foundation-auto.h"

// "one" is a text, "two" is a number, "three" can be anything
class RecordTest: public ::testing::Test
{
protected:
    OXTAutoTypeInfoRef m_type;
    OXTAutoStringRef m_text;
    OXTAutoNumberRef m_number;

    void SetUp(void) override
    {
        OXTRecordTypeFieldInfo t_fields[] =
        {
            {OXTNAME("one"), kOXTStringTypeInfo},
            {OXTNAME("two"), kOXTNumberTypeInfo},
            {OXTNAME("three"), kOXTAnyTypeInfo},
        };
        OXTAutoTypeInfoRef t_type;
        ASSERT_TRUE(OXTRecordTypeInfoCreate(t_fields, 3, &t_type));
        ASSERT_TRUE(OXTNamedTypeInfoCreate(OXTNAME("org.example.test.record"), &m_type));
        ASSERT_TRUE(OXTNamedTypeInfoBind(*m_type, *t_type));
        ASSERT_TRUE(OXTStringFormat(&m_text, "text %d", 1));
        ASSERT_TRUE(OXTNumberCreateWithInteger(2, &m_number));
    }

    void TearDown(void) override
    {
        OXTErrorReset();
        EXPECT_TRUE(OXTNamedTypeInfoUnbind(*m_type));
    }

    bool Create(OXTRecordRef& r_record)
    {
        OXTValueRef t_values[] = {*m_text, *m_number, kOXTTrue};
        return OXTRecordCreate(*m_type, t_values, 3, r_record);
    }

    static OXTValueRef Fetch(OXTRecordRef p_record, OXTNameRef p_field)
    {
        OXTValueRef t_value;
        return OXTRecordFetchValue(p_record, p_field, t_value) ? t_value : nullptr;
    }
};

TEST_F(RecordTest, has_the_values_it_is_made_with)
{
    OXTAutoValueRefBase<OXTRecordRef> t_record;
    ASSERT_TRUE(Create(&t_record));
    EXPECT_FALSE(OXTRecordIsMutable(*t_record));
    EXPECT_EQ(*m_text, Fetch(*t_record, OXTNAME("one")));
    EXPECT_EQ(*m_number, Fetch(*t_record, OXTNAME("TWO")));
    EXPECT_EQ(kOXTTrue, Fetch(*t_record, OXTNAME("three")));
    EXPECT_EQ(nullptr, Fetch(*t_record, OXTNAME("four")));

    uintptr_t t_iterator = 0;
    OXTNameRef t_field;
    OXTValueRef t_value;
    ASSERT_TRUE(OXTRecordIterate(*t_record, t_iterator, t_field, t_value));
    EXPECT_TRUE(OXTNameIsEqualToCaseless(t_field, OXTNAME("one")));
    EXPECT_EQ(*m_text, t_value);
    ASSERT_TRUE(OXTRecordIterate(*t_record, t_iterator, t_field, t_value));
    ASSERT_TRUE(OXTRecordIterate(*t_record, t_iterator, t_field, t_value));
    EXPECT_EQ(kOXTTrue, t_value);
    EXPECT_FALSE(OXTRecordIterate(*t_record, t_iterator, t_field, t_value));
}

TEST_F(RecordTest, refuses_values_of_other_types)
{
    OXTAutoValueRefBase<OXTRecordRef> t_record;
    OXTValueRef t_values[] = {*m_number, *m_number, kOXTTrue};
    EXPECT_FALSE(OXTRecordCreate(*m_type, t_values, 3, &t_record));
    EXPECT_TRUE(OXTErrorIsPending());
    OXTErrorReset();

    // and too few of them
    t_values[0] = *m_text;
    EXPECT_FALSE(OXTRecordCreate(*m_type, t_values, 2, &t_record));
    EXPECT_TRUE(OXTErrorIsPending());
    OXTErrorReset();

    ASSERT_TRUE(OXTRecordCreateMutable(*m_type, &t_record));
    EXPECT_FALSE(OXTRecordStoreValue(*t_record, OXTNAME("two"), *m_text));
    OXTErrorReset();
    EXPECT_FALSE(OXTRecordStoreValue(*t_record, OXTNAME("four"), *m_text));
    EXPECT_EQ(kOXTNull, Fetch(*t_record, OXTNAME("two")));
}

TEST_F(RecordTest, copies)
{
    OXTAutoValueRefBase<OXTRecordRef> t_mutable;
    ASSERT_TRUE(OXTRecordCreateMutable(*m_type, &t_mutable));
    ASSERT_TRUE(OXTRecordStoreValue(*t_mutable, OXTNAME("one"), *m_text));

    // The two others are still null, which their types don't allow
    OXTAutoValueRefBase<OXTRecordRef> t_copy, t_mutable_copy, t_same;
    ASSERT_TRUE(OXTRecordCopy(*t_mutable, &t_copy));
    ASSERT_TRUE(OXTRecordMutableCopy(*t_mutable, &t_mutable_copy));
    EXPECT_FALSE(OXTRecordIsMutable(*t_copy));
    EXPECT_TRUE(OXTRecordIsMutable(*t_mutable_copy));
    EXPECT_TRUE(OXTValueIsEqualTo(*t_mutable, *t_copy));
    EXPECT_TRUE(OXTValueIsEqualTo(*t_mutable, *t_mutable_copy));
    EXPECT_EQ(OXTValueHash(*t_mutable), OXTValueHash(*t_copy));

    ASSERT_TRUE(OXTRecordStoreValue(*t_mutable, OXTNAME("two"), *m_number));
    EXPECT_EQ(kOXTNull, Fetch(*t_copy, OXTNAME("two")));
    EXPECT_EQ(kOXTNull, Fetch(*t_mutable_copy, OXTNAME("two")));
    EXPECT_FALSE(OXTValueIsEqualTo(*t_mutable, *t_copy));

    ASSERT_TRUE(OXTRecordCopy(*t_copy, &t_same));
    EXPECT_EQ(*t_copy, *t_same);

    // One that something else holds stays as it is
    OXTValueRetain(*t_mutable);
    OXTAutoValueRefBase<OXTRecordRef> t_released;
    ASSERT_TRUE(OXTRecordCopyAndRelease(*t_mutable, &t_released));
    EXPECT_NE(*t_mutable, *t_released);
    EXPECT_TRUE(OXTRecordIsMutable(*t_mutable));
    EXPECT_EQ(1u, OXTValueGetRetainCount(*t_mutable));
    EXPECT_TRUE(OXTValueIsEqualTo(*t_mutable, *t_released));
}

TEST_F(RecordTest, lets_go_of_the_value_that_was_there)
{
    uindex_t t_count = OXTValueGetRetainCount(*m_text);
    {
        OXTAutoValueRefBase<OXTRecordRef> t_record;
        ASSERT_TRUE(OXTRecordCreateMutable(*m_type, &t_record));
        ASSERT_TRUE(OXTRecordStoreValue(*t_record, OXTNAME("one"), *m_text));
        EXPECT_EQ(t_count + 1, OXTValueGetRetainCount(*m_text));
        // (also when it is the same)
        ASSERT_TRUE(OXTRecordStoreValue(*t_record, OXTNAME("one"), *m_text));
        EXPECT_EQ(t_count + 1, OXTValueGetRetainCount(*m_text));
        ASSERT_TRUE(OXTRecordStoreValue(*t_record, OXTNAME("one"), kOXTEmptyString));
        EXPECT_EQ(t_count, OXTValueGetRetainCount(*m_text));
        ASSERT_TRUE(OXTRecordStoreValue(*t_record, OXTNAME("three"), *m_text));
    }
    EXPECT_EQ(t_count, OXTValueGetRetainCount(*m_text));
}

TEST_F(RecordTest, becomes_an_array_and_an_array_becomes_one)
{
    OXTAutoValueRefBase<OXTRecordRef> t_record, t_again;
    ASSERT_TRUE(Create(&t_record));
    OXTAutoArrayRef t_array;
    ASSERT_TRUE(OXTRecordEncodeAsArray(*t_record, &t_array));
    EXPECT_EQ(3u, OXTArrayGetCount(*t_array));
    OXTValueRef t_value;
    ASSERT_TRUE(OXTArrayFetchValue(*t_array, false, OXTNAME("two"), t_value));
    EXPECT_EQ(*m_number, t_value);

    ASSERT_TRUE(OXTRecordDecodeFromArray(*t_array, *m_type, &t_again));
    EXPECT_FALSE(OXTRecordIsMutable(*t_again));
    EXPECT_TRUE(OXTValueIsEqualTo(*t_record, *t_again));

    // Not without a value for each field
    OXTAutoArrayRef t_less;
    ASSERT_TRUE(OXTArrayMutableCopy(*t_array, &t_less));
    ASSERT_TRUE(OXTArrayRemoveValue(*t_less, false, OXTNAME("one")));
    OXTAutoValueRefBase<OXTRecordRef> t_none;
    EXPECT_FALSE(OXTRecordDecodeFromArray(*t_less, *m_type, &t_none));
}
