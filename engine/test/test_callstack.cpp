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

// OXT-Beyond: how deep handlers can call each other (callstack.h). The addresses
// are those in an array, so a stack can be as full as a test wants.

#include "gtest/gtest.h"

#include "prefix.h"

#include "callstack.h"

namespace
{

const uint32_t kMegabyte = 1024 * 1024;

char s_stack[kMegabyte];

class callstack : public ::testing::Test
{
protected:
	void SetUp() override
	{
		m_size = OXTCallStackGetSize();
		m_next_size = OXTCallStackGetNextSize();
		OXTCallStackInitialize();
		OXTCallStackBegin(end());
	}

	void TearDown() override
	{
		OXTCallStackSetSize(m_size);
		OXTCallStackSetNextSize(m_next_size);
		OXTCallStackInitialize();
		// (the tests that call handlers do it from here)
		char t_here;
		OXTCallStackBegin(&t_here);
	}

	// Stacks grow towards lower addresses
	static char *end(void)
	{
		return s_stack + sizeof(s_stack);
	}

	static char *with(uint32_t p_taken)
	{
		return end() - p_taken;
	}

private:
	uint32_t m_size;
	uint32_t m_next_size;
};

// Calls itself until the stack is nearly full, and gives how much of it is taken then
size_t fill_stack(const char *p_bottom)
{
	volatile char t_frame[1000];
	t_frame[0] = 0;
	char *t_here = const_cast<char *>(&t_frame[0]);
	size_t t_taken = p_bottom - t_here;
	if (!OXTCallStackIsNearlyFull(t_here))
		t_taken = fill_stack(p_bottom);
	// (or this call would take the place of the one before it)
	t_frame[1] = 0;
	return t_taken;
}

TEST_F(callstack, is_measured_from_where_it_begins)
{
	EXPECT_EQ(0u, OXTCallStackGetTaken(end()));
	EXPECT_EQ(5000u, OXTCallStackGetTaken(with(5000)));

	OXTCallStackBegin(with(2000));
	EXPECT_EQ(3000u, OXTCallStackGetTaken(with(5000)));
	// (a function that was called before the one that said where it begins)
	EXPECT_EQ(2000u, OXTCallStackGetTaken(end()));
}

TEST_F(callstack, handlers_can_go_as_deep_as_the_limit)
{
	EXPECT_EQ(400000u, OXTCallStackGetRecursionLimit());
	EXPECT_FALSE(OXTHandlersAreTooDeep(with(0)));
	EXPECT_FALSE(OXTHandlersAreTooDeep(with(400000)));
	EXPECT_TRUE(OXTHandlersAreTooDeep(with(400001)));

	OXTCallStackSetRecursionLimit(500000, with(1000));
	EXPECT_EQ(500000u, OXTCallStackGetRecursionLimit());
	EXPECT_FALSE(OXTHandlersAreTooDeep(with(500000)));
	EXPECT_TRUE(OXTHandlersAreTooDeep(with(500001)));

	// What an engine that starts in the same process has
	OXTCallStackInitialize();
	EXPECT_EQ(400000u, OXTCallStackGetRecursionLimit());
}

TEST_F(callstack, the_limit_leaves_room_where_it_is_set)
{
	OXTCallStackSetRecursionLimit(10, with(100000));
	EXPECT_EQ(300000u, OXTCallStackGetRecursionLimit());

	OXTCallStackSetRecursionLimit(10, with(1000));
#ifdef _WINDOWS
	EXPECT_EQ(65536u, OXTCallStackGetRecursionLimit());
#else
	EXPECT_EQ(3000u, OXTCallStackGetRecursionLimit());
#endif

	// (Only the engine for Windows knows how large its stack really is)
	OXTCallStackSetRecursionLimit(100 * kMegabyte, with(1000));
#ifdef _WINDOWS
	EXPECT_EQ(OXTCallStackGetSize() - 65536, OXTCallStackGetRecursionLimit());
#else
	EXPECT_EQ(100 * kMegabyte, OXTCallStackGetRecursionLimit());
#endif
}

TEST_F(callstack, a_message_can_go_without_the_limit)
{
	{
		OXTNoRecursionLimit t_no_limit;
		EXPECT_FALSE(OXTHandlersAreTooDeep(with(400001)));
		EXPECT_FALSE(OXTHandlersAreTooDeep(s_stack));
		// (the limit is there to be read and set all the same)
		EXPECT_EQ(400000u, OXTCallStackGetRecursionLimit());
		{
			OXTNoRecursionLimit t_another;
			EXPECT_FALSE(OXTHandlersAreTooDeep(with(400001)));
		}
		EXPECT_FALSE(OXTHandlersAreTooDeep(with(400001)));
	}
	EXPECT_TRUE(OXTHandlersAreTooDeep(with(400001)));
}

TEST_F(callstack, the_next_one_can_have_another_size)
{
	EXPECT_EQ(8 * kMegabyte, OXTCallStackGetSize());
	EXPECT_EQ(8 * kMegabyte, OXTCallStackGetNextSize());

	OXTCallStackSetNextSize(2 * kMegabyte);
	EXPECT_EQ(8 * kMegabyte, OXTCallStackGetSize());
	EXPECT_EQ(2 * kMegabyte, OXTCallStackGetNextSize());
	EXPECT_EQ(400000u, OXTCallStackGetRecursionLimit());

	// The next one can be smaller than was asked for
	OXTCallStackSetSize(kMegabyte);
	EXPECT_EQ(kMegabyte, OXTCallStackGetSize());
	EXPECT_EQ(kMegabyte, OXTCallStackGetNextSize());
	EXPECT_EQ(400000u, OXTCallStackGetRecursionLimit());

	// and the limit comes down when it is more than that has
	OXTCallStackSetSize(300000);
	EXPECT_EQ(300000u - 65536u, OXTCallStackGetRecursionLimit());

	// The sizes are what the process has: an engine that starts in it again
	// has them too
	OXTCallStackInitialize();
	EXPECT_EQ(300000u, OXTCallStackGetSize());
}

TEST_F(callstack, is_nearly_full_before_it_is)
{
	char t_here;
	OXTCallStackBegin(&t_here);
	EXPECT_FALSE(OXTCallStackIsNearlyFull(&t_here));

	// It stops, whatever the stack of the tests is like, and not at once
	EXPECT_GT(fill_stack(&t_here), 100000u);
	EXPECT_FALSE(OXTCallStackIsNearlyFull(&t_here));

	// (the recursionLimit is for handlers)
	OXTCallStackSetRecursionLimit(100, &t_here);
	EXPECT_GT(fill_stack(&t_here), 100000u);
}

TEST_F(callstack, is_never_nearly_full_when_its_end_is_not_known)
{
	// (the array is on no stack that the system knows of)
	EXPECT_FALSE(OXTCallStackIsNearlyFull(end()));
	EXPECT_FALSE(OXTCallStackIsNearlyFull(with(kMegabyte)));
}

} // namespace
