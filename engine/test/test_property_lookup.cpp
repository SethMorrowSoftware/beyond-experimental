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

// OXT-Beyond: OXTObjectLookupProperty (objectprops.cpp) finds an object's
// property through an index of each property table instead of walking the
// table from the start. It must find the very entry the walk found, for
// every property and every way of asking (effective or not, an array
// property or not, a chunk of text or not), through the parents, when a
// property is in a table more than once, and when the same property in a
// child hides the parent's.

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "exec.h"
#include "object.h"

// The lookup as it was: the table from its first entry, then each parent's
static OXTPropertyInfo *walk_lookup(const OXTObjectPropertyTable *p_table, Properties p_which, bool p_effective, bool p_array_prop, OXTPropertyInfoChunkType p_chunk_type)
{
	for(uindex_t i = 0; i < p_table -> size; i++)
		if (p_table -> table[i] . property == p_which && (!p_table -> table[i] . has_effective || p_table -> table[i] . effective == p_effective) &&
			(p_array_prop == p_table -> table[i] . is_array_prop) &&
			(p_chunk_type == p_table -> table[i] . chunk_type))
			return &p_table -> table[i];

	if (p_table -> parent != nil)
		return walk_lookup(p_table -> parent, p_which, p_effective, p_array_prop, p_chunk_type);

	return nil;
}

static OXTPropertyInfo entry(Properties p_which, bool p_has_effective, bool p_effective, bool p_array, OXTPropertyInfoChunkType p_chunk)
{
	OXTPropertyInfo t_info;
	t_info . property = p_which;
	t_info . effective = p_effective;
	t_info . type = kOXTPropertyTypeAny;
	t_info . type_info = nil;
	t_info . getter = nil;
	t_info . setter = nil;
	t_info . has_effective = p_has_effective;
	t_info . is_array_prop = p_array;
	t_info . chunk_type = p_chunk;
	return t_info;
}

static const OXTPropertyInfoChunkType kNone = kOXTPropertyInfoChunkTypeNone;
static const OXTPropertyInfoChunkType kChar = kOXTPropertyInfoChunkTypeChar;
static const OXTPropertyInfoChunkType kLine = kOXTPropertyInfoChunkTypeLine;

// Like OXTObject's table: the parent of all
static OXTPropertyInfo s_grand_entries[] =
{
	entry(P_NAME, false, false, false, kNone),
	entry(P_WIDTH, false, false, false, kNone),
	entry(P_TEXT_FONT, true, false, false, kNone),
	entry(P_TEXT_FONT, true, true, false, kNone),
	entry(P_TEXT_STYLE, false, false, false, kNone),
	entry(P_TEXT_STYLE, false, false, true, kNone),
	entry(P_UNDEFINED, false, false, false, kNone),
	entry(P_LAYER, false, false, false, kNone),
	// A second entry that matches the same as the first: never found
	entry(P_LAYER, false, false, false, kNone),
};

// Like OXTControl's: hides some of the parent's
static OXTPropertyInfo s_parent_entries[] =
{
	entry(P_TEXT_FONT, true, true, false, kNone),
	entry(P_WIDTH, false, false, false, kNone),
	entry(P_VISIBLE, false, false, false, kNone),
	entry(P_TEXT_SIZE, true, false, false, kNone),
	entry(P_VISIBLE, true, true, false, kNone),
	entry(P_TEXT_SIZE, true, true, false, kNone),
};

// Like OXTField's: chunks of text, entries of one property far apart, and
// the last property there is
static OXTPropertyInfo s_child_entries[] =
{
	entry(P_TEXT_STYLE, false, false, false, kLine),
	entry(P_TEXT_FONT, false, false, false, kChar),
	entry(P_TEXT_STYLE, false, false, true, kChar),
	entry(P_TEXT_STYLE, false, false, false, kChar),
	entry(Properties(__P_LAST - 1), false, false, false, kNone),
	entry(P_TEXT_FONT, true, true, false, kLine),
	entry(P_TEXT_STYLE, true, true, true, kChar),
	entry(P_TEXT_FONT, true, false, false, kLine),
	entry(P_TEXT_STYLE, false, false, false, kLine),
	entry(P_TEXT_STYLE, false, false, true, kLine),
};

static OXTObjectPropertyTable s_grand =
{
	nil,
	sizeof(s_grand_entries) / sizeof(s_grand_entries[0]),
	&s_grand_entries[0],
	nil,
};

static OXTObjectPropertyTable s_parent =
{
	&s_grand,
	sizeof(s_parent_entries) / sizeof(s_parent_entries[0]),
	&s_parent_entries[0],
	nil,
};

static OXTObjectPropertyTable s_child =
{
	&s_parent,
	sizeof(s_child_entries) / sizeof(s_child_entries[0]),
	&s_child_entries[0],
	nil,
};

// A table with no entries, as a parent and as the one asked
static OXTPropertyInfo s_one_entry[] =
{
	entry(P_HEIGHT, false, false, false, kNone),
};

static OXTObjectPropertyTable s_empty =
{
	nil,
	0,
	&s_one_entry[0],
	nil,
};

static OXTObjectPropertyTable s_over_empty =
{
	&s_empty,
	1,
	&s_one_entry[0],
	nil,
};

static void expect_same_everywhere(const OXTObjectPropertyTable *p_table, const char *p_name)
{
	static const OXTPropertyInfoChunkType kChunks[] = { kNone, kChar, kLine };
	int t_found = 0;
	// Past the last property too: no table has those
	for (int t_which = 0; t_which < int(__P_LAST) + 4; t_which++)
		for (int t_effective = 0; t_effective < 2; t_effective++)
			for (int t_array = 0; t_array < 2; t_array++)
				for (OXTPropertyInfoChunkType t_chunk : kChunks)
				{
					OXTPropertyInfo *t_walked = walk_lookup(p_table, Properties(t_which), t_effective != 0, t_array != 0, t_chunk);
					OXTPropertyInfo *t_looked_up = OXTObjectLookupProperty(p_table, Properties(t_which), t_effective != 0, t_array != 0, t_chunk);
					EXPECT_EQ(t_walked, t_looked_up)
						<< p_name << ": property " << t_which << ", effective " << t_effective
						<< ", array " << t_array << ", chunk " << int(t_chunk);
					if (t_walked != nil)
						t_found++;
				}
	// The tables are not empty of matches: the test asks something real
	if (p_table -> size > 0)
	{
		EXPECT_GT(t_found, 0) << p_name;
	}
}

TEST(property_lookup, same_entry_as_the_walk)
{
	// The child first, so that its index is made before its parents' are
	expect_same_everywhere(&s_child, "child");
	expect_same_everywhere(&s_parent, "parent");
	expect_same_everywhere(&s_grand, "grand");
	expect_same_everywhere(&s_over_empty, "over empty");
	expect_same_everywhere(&s_empty, "empty");
}

TEST(property_lookup, asked_again_the_same)
// The second time a table is asked, its index is there already
{
	OXTPropertyInfo *t_first = OXTObjectLookupProperty(&s_child, P_TEXT_STYLE, false, false, kLine);
	EXPECT_EQ(&s_child_entries[0], t_first);
	EXPECT_NE(nullptr, s_child . index);
	EXPECT_EQ(t_first, OXTObjectLookupProperty(&s_child, P_TEXT_STYLE, false, false, kLine));
}

TEST(property_lookup, which_entry)
// What the walk finds, spelled out
{
	// The child hides its parent's entry; the grandparent's is found where
	// nothing nearer has the property
	EXPECT_EQ(&s_parent_entries[1], OXTObjectLookupProperty(&s_child, P_WIDTH, false, false, kNone));
	EXPECT_EQ(&s_grand_entries[0], OXTObjectLookupProperty(&s_child, P_NAME, false, false, kNone));
	// Effective and not: the parent has only the effective text font
	EXPECT_EQ(&s_parent_entries[0], OXTObjectLookupProperty(&s_child, P_TEXT_FONT, true, false, kNone));
	EXPECT_EQ(&s_grand_entries[2], OXTObjectLookupProperty(&s_child, P_TEXT_FONT, false, false, kNone));
	// An entry without an effective form answers both
	EXPECT_EQ(&s_parent_entries[2], OXTObjectLookupProperty(&s_child, P_VISIBLE, true, false, kNone));
	EXPECT_EQ(&s_parent_entries[2], OXTObjectLookupProperty(&s_child, P_VISIBLE, false, false, kNone));
	// Of two entries that match, the first
	EXPECT_EQ(&s_grand_entries[7], OXTObjectLookupProperty(&s_child, P_LAYER, false, false, kNone));
	// Chunks of text and arrays
	EXPECT_EQ(&s_child_entries[3], OXTObjectLookupProperty(&s_child, P_TEXT_STYLE, false, false, kChar));
	EXPECT_EQ(&s_child_entries[2], OXTObjectLookupProperty(&s_child, P_TEXT_STYLE, true, true, kChar));
	EXPECT_EQ(&s_child_entries[9], OXTObjectLookupProperty(&s_child, P_TEXT_STYLE, false, true, kLine));
	EXPECT_EQ(&s_grand_entries[5], OXTObjectLookupProperty(&s_child, P_TEXT_STYLE, false, true, kNone));
	EXPECT_EQ(nullptr, OXTObjectLookupProperty(&s_child, P_TEXT_SIZE, false, false, kChar));
	// The last property there is, and one past it
	EXPECT_EQ(&s_child_entries[4], OXTObjectLookupProperty(&s_child, Properties(__P_LAST - 1), false, false, kNone));
	EXPECT_EQ(nullptr, OXTObjectLookupProperty(&s_child, __P_LAST, false, false, kNone));
	// No entries at all
	EXPECT_EQ(nullptr, OXTObjectLookupProperty(&s_empty, P_HEIGHT, false, false, kNone));
	EXPECT_EQ(&s_one_entry[0], OXTObjectLookupProperty(&s_over_empty, P_HEIGHT, false, false, kNone));
}
