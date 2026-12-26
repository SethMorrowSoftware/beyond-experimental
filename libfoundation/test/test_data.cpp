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
#include "foundation-auto.h"

#include "foundation-private.h"

// Binary data that something is added to: how its block gets larger
// (__MCMemoryGrow), and that the bytes are right. The strings' tests of the
// same are in test_string.cpp.

static const byte_t kPiece[] = { 0, 1, 0xFF, 3, 0x80, 5, 6 };

static void expect_pieces(MCDataRef p_data, uindex_t p_times)
{
    ASSERT_EQ(7 * p_times, MCDataGetLength(p_data));
    for (uindex_t i = 0; i < 7 * p_times; i++)
        ASSERT_EQ(kPiece[i % 7], MCDataGetByteAtIndex(p_data, i)) << i;
}

// Puts p_times kPiece after p_data and returns how often its block became too
// small. With p_look, an immutable copy is made and let go of after each piece.
static uindex_t grow(MCDataRef p_data, uindex_t p_times, bool p_look, uindex_t& r_copied)
{
    uindex_t t_changes = 0;
    const void *t_block = p_data -> bytes;
    uindex_t t_capacity = p_data -> capacity;
    r_copied = 0;
    for (uindex_t i = 0; i < p_times; i++)
    {
        uindex_t t_length = MCDataGetLength(p_data);
        if (!MCDataAppendBytes(p_data, kPiece, 7))
        {
            ADD_FAILURE() << "piece " << i;
            break;
        }
        if (p_data -> bytes != t_block || p_data -> capacity != t_capacity)
        {
            t_changes++;
            r_copied += t_length;
            t_block = p_data -> bytes;
            t_capacity = p_data -> capacity;
        }
        if (p_look)
        {
            MCAutoDataRef t_copy;
            EXPECT_TRUE(MCDataCopy(p_data, &t_copy));
            EXPECT_FALSE(MCDataIsMutable(*t_copy));
        }
    }
    return t_changes;
}

TEST(data, many_pieces_are_copied_few_times)
{
    MCAutoDataRef t_data;
    ASSERT_TRUE(MCDataCreateMutable(0, &t_data));
    uindex_t t_copied;
    EXPECT_LT(grow(*t_data, 100000, false, t_copied), 100u);
    EXPECT_LE(t_copied, 9u * 700000);
    EXPECT_LE((*t_data) -> capacity - 700000, 700000u / 8 + 64);
    expect_pieces(*t_data, 100000);
}

TEST(data, looking_at_long_data_takes_no_room)
{
    MCAutoDataRef t_data;
    ASSERT_TRUE(MCDataCreateMutable(0, &t_data));
    uindex_t t_copied;
    // (each copy of short data is cut to size)
    grow(*t_data, 3000, true, t_copied);
    EXPECT_LT(grow(*t_data, 97000, true, t_copied), 100u);
    EXPECT_LE(t_copied, 9u * 700000);
    expect_pieces(*t_data, 100000);
}

TEST(data, pieces_that_fill_the_block_to_the_end)
{
    // 32 KB each: without a NUL after the bytes, no room is left over when a
    // block gets just what is needed
    static byte_t t_piece[32768];
    for (uindex_t t_look = 0; t_look < 2; t_look++)
    {
        MCAutoDataRef t_data;
        ASSERT_TRUE(MCDataCreateMutable(0, &t_data));
        uindex_t t_changes = 0;
        const void *t_block = nullptr;
        for (uindex_t i = 0; i < 1024; i++)
        {
            memset(t_piece, i & 0xFF, sizeof(t_piece));
            ASSERT_TRUE(MCDataAppendBytes(*t_data, t_piece, sizeof(t_piece)));
            if ((*t_data) -> bytes != t_block)
                t_changes++;
            t_block = (*t_data) -> bytes;
            if (t_look != 0)
            {
                MCAutoDataRef t_copy;
                ASSERT_TRUE(MCDataCopy(*t_data, &t_copy));
            }
        }
        EXPECT_LT(t_changes, 60u);
        ASSERT_EQ(1024u * 32768, MCDataGetLength(*t_data));
        for (uindex_t i = 0; i < 1024 * 32768; i += 32767)
            ASSERT_EQ((i / 32768) & 0xFF, MCDataGetByteAtIndex(*t_data, i)) << i;
    }
}

TEST(data, copies_do_not_share_the_room)
{
    MCAutoDataRef t_data;
    ASSERT_TRUE(MCDataCreateMutable(0, &t_data));
    uindex_t t_copied;
    grow(*t_data, 10000, false, t_copied);
    while ((*t_data) -> capacity - MCDataGetLength(*t_data) < 1000)
        ASSERT_TRUE(MCDataAppendBytes(*t_data, kPiece, 7));
    uindex_t t_times = MCDataGetLength(*t_data) / 7;

    MCDataRef t_copy = nullptr;
    ASSERT_TRUE(MCDataCopy(*t_data, t_copy));
    ASSERT_TRUE(MCDataAppendBytes(*t_data, (const byte_t *)"xyz", 3));
    ASSERT_EQ(t_times * 7 + 3, MCDataGetLength(*t_data));
    expect_pieces(t_copy, t_times);

    // The copy has the block now, and the room in it is its own
    MCAutoDataRef t_other;
    ASSERT_TRUE(MCDataMutableCopyAndRelease(t_copy, &t_other));
    uindex_t t_more = (*t_other) -> capacity - MCDataGetLength(*t_other);
    for (uindex_t i = 0; i < t_more; i++)
        ASSERT_TRUE(MCDataAppendByte(*t_other, 9));
    EXPECT_EQ(9, MCDataGetByteAtIndex(*t_other, t_times * 7));
    EXPECT_EQ('x', MCDataGetByteAtIndex(*t_data, t_times * 7));
    EXPECT_EQ('y', MCDataGetByteAtIndex(*t_data, t_times * 7 + 1));
}

TEST(data, insert_puts_the_bytes_at_their_place)
{
    MCAutoDataRef t_data;
    ASSERT_TRUE(MCDataCreateMutable(0, &t_data));
    ASSERT_TRUE(MCDataAppendBytes(*t_data, (const byte_t *)"abcdef", 6));
    ASSERT_TRUE(MCDataInsertBytes(*t_data, 2, (const byte_t *)"XYZ", 3));
    ASSERT_EQ(9u, MCDataGetLength(*t_data));
    EXPECT_EQ(0, memcmp(MCDataGetBytePtr(*t_data), "abXYZcdef", 9));

    // Also into itself, and at the end
    ASSERT_TRUE(MCDataInsert(*t_data, 9, *t_data));
    ASSERT_TRUE(MCDataInsert(*t_data, 1, *t_data));
    ASSERT_EQ(36u, MCDataGetLength(*t_data));
    EXPECT_EQ(0, memcmp(MCDataGetBytePtr(*t_data), "aabXYZcdefabXYZcdefbXYZcdefabXYZcdef", 36));
}

TEST(data, copy_and_release_lets_go_of_the_original)
{
    MCAutoDataRef t_contents;
    ASSERT_TRUE(MCDataCreateWithBytes(kPiece, 7, &t_contents));
    ASSERT_EQ(1u, MCValueGetRetainCount(*t_contents));

    // A mutable copy that nothing was changed in yet has the original's bytes
    MCDataRef t_mutable = nullptr;
    ASSERT_TRUE(MCDataMutableCopy(*t_contents, t_mutable));
    ASSERT_EQ(2u, MCValueGetRetainCount(*t_contents));
    MCDataRef t_copy = nullptr;
    ASSERT_TRUE(MCDataCopyAndRelease(t_mutable, t_copy));
    EXPECT_EQ(*t_contents, t_copy);
    EXPECT_EQ(2u, MCValueGetRetainCount(*t_contents));
    MCValueRelease(t_copy);
    EXPECT_EQ(1u, MCValueGetRetainCount(*t_contents));

    // One that is referred to twice keeps the other reference
    MCAutoDataRef t_shared;
    ASSERT_TRUE(MCDataCreateMutable(0, &t_shared));
    ASSERT_TRUE(MCDataAppendBytes(*t_shared, kPiece, 7));
    MCValueRetain(*t_shared);
    ASSERT_TRUE(MCDataCopyAndRelease(*t_shared, t_copy));
    EXPECT_EQ(1u, MCValueGetRetainCount(*t_shared));
    expect_pieces(t_copy, 1);
    MCValueRelease(t_copy);
    expect_pieces(*t_shared, 1);
}
