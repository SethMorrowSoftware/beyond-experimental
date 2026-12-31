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

// Errors (OXTErrorRef): what they say, and which one is the last that was thrown.

#include "gtest/gtest.h"

#include "foundation.h"
#include "foundation-auto.h"

#include <string>

static std::string Message(OXTErrorRef p_error)
{
	OXTAutoStringRefAsUTF8String t_utf8;
	EXPECT_TRUE(t_utf8.Lock(OXTErrorGetMessage(p_error)));
	return std::string(*t_utf8, t_utf8.Size());
}

static std::string Said(const char *p_format)
{
	OXTAutoStringRef t_format;
	OXTAutoErrorRef t_error;
	EXPECT_TRUE(OXTStringCreateWithCString(p_format, &t_format));
	EXPECT_TRUE(OXTErrorCreateWithMessageS(&t_error, kOXTGenericErrorTypeInfo, *t_format,
			"what", OXTSTR("file"), "count", kOXTMinusOne, "none", nullptr, nullptr));
	return Message(*t_error);
}

TEST(error, says_what_it_was_given)
{
	EXPECT_EQ(Said("the %{what} is %{count}%%"), "the file is -1%");
	EXPECT_EQ(Said("%{what}%{WHAT}"), "filefile");
	EXPECT_EQ(Said("[%{none}][%{other}][%{}]"), "[][][]");
	EXPECT_EQ(Said(""), "");
	EXPECT_EQ(Said("%"), "%");
	EXPECT_EQ(Said("%{"), "%{");
	EXPECT_EQ(Said("50% of {what}"), "50% of {what}");
	EXPECT_EQ(Said("no end: %{what"), "no end: what");

	OXTAutoErrorRef t_error, t_plain, t_out_of_memory;
	ASSERT_TRUE(OXTErrorCreateS(&t_error, kOXTGenericErrorTypeInfo, "reason", OXTSTR("that is why"), nullptr));
	EXPECT_EQ(Message(*t_error), "that is why");
	OXTValueRef t_reason;
	ASSERT_TRUE(OXTArrayFetchValue(OXTErrorGetInfo(*t_error), false, OXTNAME("reason"), t_reason));
	EXPECT_TRUE(OXTValueIsEqualTo(t_reason, OXTSTR("that is why")));
	EXPECT_TRUE(OXTNameIsEqualToCaseless(OXTErrorGetDomain(*t_error), OXTNAME("runtime")));

	ASSERT_TRUE(OXTErrorCreate(kOXTGenericErrorTypeInfo, nullptr, &t_plain));
	EXPECT_EQ(Message(*t_plain), "");
	EXPECT_EQ(OXTErrorGetInfo(*t_plain), nullptr);

	// as text it is its message, and it equals the others of its kind
	OXTAutoStringRef t_description;
	ASSERT_TRUE(OXTValueCopyDescription(*t_error, &t_description));
	EXPECT_TRUE(OXTStringIsEqualToCString(*t_description, "that is why", kOXTStringOptionCompareExact));
	EXPECT_TRUE(OXTValueIsEqualTo(*t_error, *t_plain));
	EXPECT_EQ(OXTValueHash(*t_error), OXTValueHash(*t_plain));
	ASSERT_TRUE(OXTErrorCreate(kOXTOutOfMemoryErrorTypeInfo, nullptr, &t_out_of_memory));
	EXPECT_FALSE(OXTValueIsEqualTo(*t_error, *t_out_of_memory));
}

TEST(error, the_last_one)
{
	OXTErrorReset();
	EXPECT_FALSE(OXTErrorIsPending());
	EXPECT_EQ(OXTErrorPeek(), nullptr);
	OXTAutoErrorRef t_none;
	EXPECT_FALSE(OXTErrorCatch(&t_none));

	EXPECT_FALSE(OXTErrorThrowGeneric(OXTSTR("one")));
	EXPECT_FALSE(OXTErrorThrowGenericWithMessage(OXTSTR("%{number}!"), "number", OXTSTR("two"), nullptr));
	ASSERT_TRUE(OXTErrorIsPending());
	EXPECT_EQ(Message(OXTErrorPeek()), "two!");

	// The same one once more. It was released before it was kept.
	EXPECT_FALSE(OXTErrorThrow(OXTErrorPeek()));
	EXPECT_EQ(Message(OXTErrorPeek()), "two!");
	{
		OXTAutoErrorRef t_error;
		ASSERT_TRUE(OXTErrorCatch(&t_error));
		EXPECT_EQ(Message(*t_error), "two!");
		EXPECT_FALSE(OXTErrorIsPending());
	}

	EXPECT_FALSE(OXTErrorThrowUnimplemented(OXTSTR("not here")));
	EXPECT_EQ(Message(OXTErrorPeek()), "not here");
	EXPECT_FALSE(OXTErrorThrowUnboundType(kOXTGenericErrorTypeInfo));
	EXPECT_EQ(Message(OXTErrorPeek()), "attempt to use unbound named type livecode.lang.GenericError");
	EXPECT_FALSE(OXTErrorThrowOutOfMemory());
	EXPECT_EQ(Message(OXTErrorPeek()), "out of memory");
	OXTErrorReset();
	EXPECT_FALSE(OXTErrorIsPending());
}

TEST(error, where_it_was)
{
	OXTAutoErrorRef t_error;
	ASSERT_TRUE(OXTErrorCreateS(&t_error, kOXTGenericErrorTypeInfo, "reason", OXTSTR("x"), nullptr));
	EXPECT_EQ(OXTErrorGetDepth(*t_error), 0u);
	EXPECT_EQ(OXTErrorGetTargetAtLevel(*t_error, 0), nullptr);
	EXPECT_EQ(OXTErrorGetRowAtLevel(*t_error, 0), 0u);
	for (uindex_t i = 0; i < 4; i++)
	{
		OXTAutoNumberRef t_target;
		ASSERT_TRUE(OXTNumberCreateWithUnsignedInteger(i, &t_target));
		ASSERT_TRUE(OXTErrorUnwind(*t_error, *t_target, 10 + i, 20 + i));
	}
	EXPECT_EQ(OXTErrorGetDepth(*t_error), 4u);
	for (uindex_t i = 0; i < 4; i++)
	{
		EXPECT_EQ(OXTNumberFetchAsUnsignedInteger(static_cast<OXTNumberRef>(OXTErrorGetTargetAtLevel(*t_error, i))), i);
		EXPECT_EQ(OXTErrorGetRowAtLevel(*t_error, i), 10 + i);
		EXPECT_EQ(OXTErrorGetColumnAtLevel(*t_error, i), 20 + i);
	}
	for (uindex_t t_level : { 4u, 5u, UINDEX_MAX })
	{
		EXPECT_EQ(OXTErrorGetTargetAtLevel(*t_error, t_level), nullptr);
		EXPECT_EQ(OXTErrorGetRowAtLevel(*t_error, t_level), 0u);
		EXPECT_EQ(OXTErrorGetColumnAtLevel(*t_error, t_level), 0u);
	}
}
