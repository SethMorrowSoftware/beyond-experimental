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

// OXT-Beyond: an array's kind mark (MCArrayKindMark), LiveCode 11's
// sequence and dictionary. The mark is part of the array's flags: it
// survives copies, mutable copies and the indirect arrays they make, and
// equality and hashing ignore it. Then values at the end of a path of keys,
// which can be longer than the stack has room for calls.

#include "gtest/gtest.h"

#include "foundation.h"
#include "foundation-auto.h"

#include <vector>

static MCArrayRef MakeSequence(uindex_t p_count)
{
    MCArrayRef t_array;
    if (!MCArrayCreateMutable(t_array))
        return nil;
    for (uindex_t i = 1; i <= p_count; i++)
    {
        MCAutoNumberRef t_number;
        if (!MCNumberCreateWithInteger(i * 10, &t_number) ||
            !MCArrayStoreValueAtIndex(t_array, i, *t_number))
        {
            MCValueRelease(t_array);
            return nil;
        }
    }
    return t_array;
}

TEST(array, kindmark_none_by_default)
{
    MCAutoArrayRef t_array;
    t_array.Give(MakeSequence(2));
    ASSERT_TRUE(*t_array != nil);
    EXPECT_EQ(MCArrayGetKindMark(*t_array), kMCArrayKindMarkNone);
    EXPECT_EQ(MCArrayGetKindMark(kMCEmptyArray), kMCArrayKindMarkNone);
}

TEST(array, kindmark_set_and_clear)
{
    MCAutoArrayRef t_array;
    t_array.Give(MakeSequence(2));
    ASSERT_TRUE(MCArraySetKindMark(*t_array, kMCArrayKindMarkSequence));
    EXPECT_EQ(MCArrayGetKindMark(*t_array), kMCArrayKindMarkSequence);
    ASSERT_TRUE(MCArraySetKindMark(*t_array, kMCArrayKindMarkDictionary));
    EXPECT_EQ(MCArrayGetKindMark(*t_array), kMCArrayKindMarkDictionary);
    ASSERT_TRUE(MCArraySetKindMark(*t_array, kMCArrayKindMarkNone));
    EXPECT_EQ(MCArrayGetKindMark(*t_array), kMCArrayKindMarkNone);
    // The elements are untouched
    EXPECT_EQ(MCArrayGetCount(*t_array), 2u);
}

TEST(array, kindmark_survives_copy)
{
    MCAutoArrayRef t_array;
    t_array.Give(MakeSequence(3));
    ASSERT_TRUE(MCArraySetKindMark(*t_array, kMCArrayKindMarkSequence));

    MCAutoArrayRef t_copy;
    ASSERT_TRUE(MCArrayCopy(*t_array, &t_copy));
    EXPECT_FALSE(MCArrayIsMutable(*t_copy));
    EXPECT_EQ(MCArrayGetKindMark(*t_copy), kMCArrayKindMarkSequence);

    // The mutable array is now indirect: storing into it copies its
    // contents, and the mark goes with them
    MCAutoNumberRef t_number;
    ASSERT_TRUE(MCNumberCreateWithInteger(40, &t_number));
    ASSERT_TRUE(MCArrayStoreValueAtIndex(*t_array, 4, *t_number));
    EXPECT_EQ(MCArrayGetKindMark(*t_array), kMCArrayKindMarkSequence);
    EXPECT_EQ(MCArrayGetCount(*t_array), 4u);
    EXPECT_EQ(MCArrayGetCount(*t_copy), 3u);
    EXPECT_EQ(MCArrayGetKindMark(*t_copy), kMCArrayKindMarkSequence);
}

TEST(array, kindmark_survives_mutable_copy)
{
    MCAutoArrayRef t_array;
    t_array.Give(MakeSequence(2));
    ASSERT_TRUE(MCArraySetKindMark(*t_array, kMCArrayKindMarkDictionary));
    MCAutoArrayRef t_immutable;
    ASSERT_TRUE(MCArrayCopy(*t_array, &t_immutable));

    MCAutoArrayRef t_mutable;
    ASSERT_TRUE(MCArrayMutableCopy(*t_immutable, &t_mutable));
    EXPECT_EQ(MCArrayGetKindMark(*t_mutable), kMCArrayKindMarkDictionary);

    // Changing the mark of the mutable copy leaves the original alone
    ASSERT_TRUE(MCArraySetKindMark(*t_mutable, kMCArrayKindMarkSequence));
    EXPECT_EQ(MCArrayGetKindMark(*t_mutable), kMCArrayKindMarkSequence);
    EXPECT_EQ(MCArrayGetKindMark(*t_immutable), kMCArrayKindMarkDictionary);
    EXPECT_EQ(MCArrayGetCount(*t_mutable), 2u);
}

TEST(array, kindmark_copy_with_kind_mark)
{
    MCAutoArrayRef t_array;
    t_array.Give(MakeSequence(2));
    MCAutoArrayRef t_immutable;
    ASSERT_TRUE(MCArrayCopy(*t_array, &t_immutable));

    MCAutoArrayRef t_sequence;
    ASSERT_TRUE(MCArrayCopyWithKindMark(*t_immutable, kMCArrayKindMarkSequence, &t_sequence));
    EXPECT_FALSE(MCArrayIsMutable(*t_sequence));
    EXPECT_EQ(MCArrayGetKindMark(*t_sequence), kMCArrayKindMarkSequence);
    EXPECT_EQ(MCArrayGetKindMark(*t_immutable), kMCArrayKindMarkNone);

    // The same mark again is the same array
    MCAutoArrayRef t_again;
    ASSERT_TRUE(MCArrayCopyWithKindMark(*t_sequence, kMCArrayKindMarkSequence, &t_again));
    EXPECT_EQ(*t_again, *t_sequence);

    // An empty array can carry a mark: it is then not the shared empty array
    MCAutoArrayRef t_empty_dictionary;
    ASSERT_TRUE(MCArrayCopyWithKindMark(kMCEmptyArray, kMCArrayKindMarkDictionary, &t_empty_dictionary));
    EXPECT_EQ(MCArrayGetKindMark(*t_empty_dictionary), kMCArrayKindMarkDictionary);
    EXPECT_EQ(MCArrayGetKindMark(kMCEmptyArray), kMCArrayKindMarkNone);
    EXPECT_TRUE(MCArrayIsEmpty(*t_empty_dictionary));
}

TEST(array, kindmark_ignored_by_equality_and_hash)
{
    MCAutoArrayRef t_plain, t_marked;
    t_plain.Give(MakeSequence(3));
    t_marked.Give(MakeSequence(3));
    ASSERT_TRUE(MCArraySetKindMark(*t_marked, kMCArrayKindMarkDictionary));
    EXPECT_TRUE(MCValueIsEqualTo(*t_plain, *t_marked));
    EXPECT_EQ(MCValueHash(*t_plain), MCValueHash(*t_marked));

    MCAutoArrayRef t_empty_sequence;
    ASSERT_TRUE(MCArrayCopyWithKindMark(kMCEmptyArray, kMCArrayKindMarkSequence, &t_empty_sequence));
    EXPECT_TRUE(MCValueIsEqualTo(*t_empty_sequence, kMCEmptyArray));
}

////////////////////////////////////////////////////////////////////////////////

typedef std::vector<MCNameRef> Path;

static bool StoreOnPath(const MCAutoArrayRef& p_array, const Path& p_path, MCValueRef p_value, bool p_case_sensitive = false)
{
    return MCArrayStoreValueOnPath(*p_array, p_case_sensitive, p_path.data(), p_path.size(), p_value);
}

static bool RemoveOnPath(const MCAutoArrayRef& p_array, const Path& p_path, bool p_case_sensitive = false)
{
    return MCArrayRemoveValueOnPath(*p_array, p_case_sensitive, p_path.data(), p_path.size());
}

// The value at the end of the path, or nil
static MCValueRef FetchOnPath(const MCAutoArrayRef& p_array, const Path& p_path, bool p_case_sensitive = false)
{
    MCValueRef t_value;
    if (!MCArrayFetchValueOnPath(*p_array, p_case_sensitive, p_path.data(), p_path.size(), t_value))
        return nil;
    return t_value;
}

// The number of elements of the array at the end of the path, or -1 if there
// is no array
static int CountOnPath(const MCAutoArrayRef& p_array, const Path& p_path)
{
    MCValueRef t_value;
    t_value = FetchOnPath(p_array, p_path);
    if (t_value == nil || MCValueGetTypeCode(t_value) != kMCValueTypeCodeArray)
        return -1;
    return MCArrayGetCount((MCArrayRef)t_value);
}

TEST(array, path_store_and_fetch)
{
    MCNameRef a = MCNAME("a"), b = MCNAME("b"), c = MCNAME("c"), d = MCNAME("d");

    MCAutoArrayRef t_array;
    ASSERT_TRUE(MCArrayCreateMutable(&t_array));

    // The arrays on the way to the value are made
    ASSERT_TRUE(StoreOnPath(t_array, {a, b, c}, MCSTR("one")));
    EXPECT_EQ(MCArrayGetCount(*t_array), 1u);
    EXPECT_EQ(CountOnPath(t_array, {a}), 1);
    EXPECT_EQ(CountOnPath(t_array, {a, b}), 1);
    EXPECT_EQ(FetchOnPath(t_array, {a, b, c}), MCSTR("one"));

    // A value beside it, and one beside each array
    ASSERT_TRUE(StoreOnPath(t_array, {a, b, d}, MCSTR("two")));
    ASSERT_TRUE(StoreOnPath(t_array, {a, c}, MCSTR("three")));
    ASSERT_TRUE(StoreOnPath(t_array, {d}, MCSTR("four")));
    EXPECT_EQ(MCArrayGetCount(*t_array), 2u);
    EXPECT_EQ(CountOnPath(t_array, {a}), 2);
    EXPECT_EQ(CountOnPath(t_array, {a, b}), 2);
    EXPECT_EQ(FetchOnPath(t_array, {a, b, c}), MCSTR("one"));
    EXPECT_EQ(FetchOnPath(t_array, {a, b, d}), MCSTR("two"));
    EXPECT_EQ(FetchOnPath(t_array, {a, c}), MCSTR("three"));
    EXPECT_EQ(FetchOnPath(t_array, {d}), MCSTR("four"));

    // Another value in its place
    ASSERT_TRUE(StoreOnPath(t_array, {a, b, c}, MCSTR("five")));
    EXPECT_EQ(CountOnPath(t_array, {a, b}), 2);
    EXPECT_EQ(FetchOnPath(t_array, {a, b, c}), MCSTR("five"));

    // There is nothing where a key is missing, or past a value that is not
    // an array
    EXPECT_EQ(FetchOnPath(t_array, {b}), MCValueRef(nil));
    EXPECT_EQ(FetchOnPath(t_array, {b, a, c}), MCValueRef(nil));
    EXPECT_EQ(FetchOnPath(t_array, {a, d, c}), MCValueRef(nil));
    EXPECT_EQ(FetchOnPath(t_array, {a, b, c, d}), MCValueRef(nil));

    // Storing past such a value puts an array in its place
    ASSERT_TRUE(StoreOnPath(t_array, {d, a, b}, MCSTR("six")));
    EXPECT_EQ(MCArrayGetCount(*t_array), 2u);
    EXPECT_EQ(CountOnPath(t_array, {d}), 1);
    EXPECT_EQ(CountOnPath(t_array, {d, a}), 1);
    EXPECT_EQ(FetchOnPath(t_array, {d, a, b}), MCSTR("six"));
}

TEST(array, path_case)
{
    MCNameRef a = MCNAME("a"), A = MCNAME("A"), b = MCNAME("b"), B = MCNAME("B");

    MCAutoArrayRef t_array;
    ASSERT_TRUE(MCArrayCreateMutable(&t_array));

    ASSERT_TRUE(StoreOnPath(t_array, {a, b}, MCSTR("one"), true));
    EXPECT_EQ(FetchOnPath(t_array, {A, B}, false), MCSTR("one"));
    EXPECT_EQ(FetchOnPath(t_array, {A, b}, true), MCValueRef(nil));
    EXPECT_EQ(FetchOnPath(t_array, {a, B}, true), MCValueRef(nil));

    ASSERT_TRUE(StoreOnPath(t_array, {A, B}, MCSTR("two"), false));
    EXPECT_EQ(MCArrayGetCount(*t_array), 1u);
    EXPECT_EQ(FetchOnPath(t_array, {a, b}, true), MCSTR("two"));

    ASSERT_TRUE(StoreOnPath(t_array, {a, B}, MCSTR("three"), true));
    ASSERT_TRUE(StoreOnPath(t_array, {A, B}, MCSTR("four"), true));
    EXPECT_EQ(MCArrayGetCount(*t_array), 2u);
    EXPECT_EQ(CountOnPath(t_array, {a}), 2);
    EXPECT_EQ(FetchOnPath(t_array, {a, b}, true), MCSTR("two"));
    EXPECT_EQ(FetchOnPath(t_array, {a, B}, true), MCSTR("three"));
    EXPECT_EQ(FetchOnPath(t_array, {A, B}, true), MCSTR("four"));

    ASSERT_TRUE(RemoveOnPath(t_array, {A, b}, true));
    EXPECT_EQ(FetchOnPath(t_array, {A, B}, true), MCSTR("four"));
    ASSERT_TRUE(RemoveOnPath(t_array, {A, B}, true));
    EXPECT_EQ(FetchOnPath(t_array, {A, B}, true), MCValueRef(nil));
    EXPECT_EQ(CountOnPath(t_array, {a}), 2);
}

TEST(array, path_remove)
{
    MCNameRef a = MCNAME("a"), b = MCNAME("b"), c = MCNAME("c"), d = MCNAME("d");

    MCAutoArrayRef t_array;
    ASSERT_TRUE(MCArrayCreateMutable(&t_array));
    ASSERT_TRUE(StoreOnPath(t_array, {a, b, c}, MCSTR("one")));
    ASSERT_TRUE(StoreOnPath(t_array, {a, b, d}, MCSTR("two")));
    ASSERT_TRUE(StoreOnPath(t_array, {a, c}, MCSTR("three")));

    // Nothing goes where there is nothing on the path
    ASSERT_TRUE(RemoveOnPath(t_array, {b}));
    ASSERT_TRUE(RemoveOnPath(t_array, {b, a, c}));
    ASSERT_TRUE(RemoveOnPath(t_array, {a, d, c}));
    ASSERT_TRUE(RemoveOnPath(t_array, {a, c, d}));
    EXPECT_EQ(CountOnPath(t_array, {a}), 2);
    EXPECT_EQ(CountOnPath(t_array, {a, b}), 2);
    EXPECT_EQ(FetchOnPath(t_array, {a, c}), MCSTR("three"));

    // The arrays that it was in stay, also when they are empty
    ASSERT_TRUE(RemoveOnPath(t_array, {a, b, c}));
    EXPECT_EQ(CountOnPath(t_array, {a, b}), 1);
    EXPECT_EQ(FetchOnPath(t_array, {a, b, d}), MCSTR("two"));
    ASSERT_TRUE(RemoveOnPath(t_array, {a, b, d}));
    EXPECT_EQ(CountOnPath(t_array, {a, b}), 0);
    EXPECT_EQ(CountOnPath(t_array, {a}), 2);

    ASSERT_TRUE(RemoveOnPath(t_array, {a, b}));
    EXPECT_EQ(CountOnPath(t_array, {a, b}), -1);
    EXPECT_EQ(CountOnPath(t_array, {a}), 1);
    ASSERT_TRUE(RemoveOnPath(t_array, {a}));
    EXPECT_TRUE(MCArrayIsEmpty(*t_array));
}

TEST(array, path_leaves_copies_alone)
{
    MCNameRef a = MCNAME("a"), b = MCNAME("b"), c = MCNAME("c"), d = MCNAME("d");

    MCAutoArrayRef t_array;
    ASSERT_TRUE(MCArrayCreateMutable(&t_array));
    ASSERT_TRUE(StoreOnPath(t_array, {a, b, c}, MCSTR("one")));

    // What a copy shares with the array is copied before it changes
    MCAutoArrayRef t_copy, t_second_copy;
    ASSERT_TRUE(MCArrayCopy(*t_array, &t_copy));
    ASSERT_TRUE(StoreOnPath(t_array, {a, b, c}, MCSTR("two")));
    ASSERT_TRUE(StoreOnPath(t_array, {a, b, d}, MCSTR("three")));
    EXPECT_EQ(FetchOnPath(t_copy, {a, b, c}), MCSTR("one"));
    EXPECT_EQ(CountOnPath(t_copy, {a, b}), 1);

    ASSERT_TRUE(MCArrayCopy(*t_array, &t_second_copy));
    ASSERT_TRUE(RemoveOnPath(t_array, {a, b, c}));
    EXPECT_EQ(CountOnPath(t_array, {a, b}), 1);
    EXPECT_EQ(FetchOnPath(t_second_copy, {a, b, c}), MCSTR("two"));
    EXPECT_EQ(CountOnPath(t_second_copy, {a, b}), 2);
    EXPECT_EQ(FetchOnPath(t_copy, {a, b, c}), MCSTR("one"));
}

TEST(array, path_longer_than_the_stack)
{
    MCNameRef a = MCNAME("a"), b = MCNAME("b");

    // (a call for each step would fill 8 MB of stack, if it took 40 bytes)
    Path t_path(200000, a);

    MCAutoArrayRef t_array;
    ASSERT_TRUE(MCArrayCreateMutable(&t_array));
    ASSERT_TRUE(StoreOnPath(t_array, t_path, MCSTR("one")));
    EXPECT_EQ(FetchOnPath(t_array, t_path), MCSTR("one"));

    // Again, now that all the arrays are there, and beside it
    ASSERT_TRUE(StoreOnPath(t_array, t_path, MCSTR("two")));
    EXPECT_EQ(FetchOnPath(t_array, t_path), MCSTR("two"));
    Path t_beside(t_path);
    t_beside.back() = b;
    EXPECT_EQ(FetchOnPath(t_array, t_beside), MCValueRef(nil));
    ASSERT_TRUE(StoreOnPath(t_array, t_beside, MCSTR("three")));
    EXPECT_EQ(FetchOnPath(t_array, t_beside), MCSTR("three"));

    ASSERT_TRUE(RemoveOnPath(t_array, t_path));
    EXPECT_EQ(FetchOnPath(t_array, t_path), MCValueRef(nil));
    EXPECT_EQ(FetchOnPath(t_array, t_beside), MCSTR("three"));

    // An array that goes takes those in it with it, one call inside the
    // other, so take them out of each other first
    uindex_t t_depth;
    t_depth = 1;
    MCAutoArrayRef t_outer;
    t_outer.Reset(*t_array);
    MCValueRef t_value;
    while (MCArrayFetchValue(*t_outer, false, a, t_value) &&
           MCValueGetTypeCode(t_value) == kMCValueTypeCodeArray)
    {
        MCAutoArrayRef t_inner;
        t_inner = (MCArrayRef)t_value;
        ASSERT_TRUE(MCArrayRemoveValue(*t_outer, false, a));
        t_outer.Reset(*t_inner);
        t_depth += 1;
    }
    EXPECT_EQ(t_depth, t_path.size());
}
