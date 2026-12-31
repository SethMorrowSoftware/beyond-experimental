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

#include "prefix.h"

#include "clickcounter.h"

////////////////////////////////////////////////////////////////////////////////

// Which presses of a mouse button belong together (clickcounter.h)

namespace
{

const uint32_t kInterval = 250;
const uint32_t kDistance = 4;

// A counter, and a mouse that stands at 100,100 until it is moved
class ClickCounter : public ::testing::Test
{
protected:
	uint32_t press(uint32_t p_button, uint32_t p_time, int16_t p_x = 100, int16_t p_y = 100)
	{
		OXTPoint t_place = {p_x, p_y};
		return m_counter.Press(p_button, t_place, p_time, kInterval, kDistance);
	}

	OXTClickCounter m_counter;
};

} // namespace

TEST_F(ClickCounter, TheFirstPressIsAFirstOne)
{
	EXPECT_EQ(0u, m_counter.GetCount());
	EXPECT_EQ(1u, press(1, 0));
	EXPECT_EQ(1u, m_counter.GetCount());
}

TEST_F(ClickCounter, PressesInTimeAreCounted)
{
	EXPECT_EQ(1u, press(1, 1000));
	EXPECT_EQ(2u, press(1, 1249));
	EXPECT_EQ(3u, press(1, 1498));
	EXPECT_EQ(4u, press(1, 1500));
	EXPECT_EQ(4u, m_counter.GetCount());
}

TEST_F(ClickCounter, APressThatIsTooLateIsAFirstOne)
{
	press(1, 1000);
	EXPECT_EQ(1u, press(1, 1250));
	EXPECT_EQ(2u, press(1, 1400));
}

// 65,536 milliseconds later is not at once: the times are not cut to 16 bits
TEST_F(ClickCounter, AMinuteLaterIsTooLate)
{
	press(1, 1000);
	EXPECT_EQ(1u, press(1, 1000 + 65536 + 50));
}

// The clock of a computer that has run for 49 days starts again at 0
TEST_F(ClickCounter, TheClockStartsAgain)
{
	press(1, UINT32_MAX - 100);
	EXPECT_EQ(2u, press(1, 100));
}

TEST_F(ClickCounter, APressSomewhereElseIsAFirstOne)
{
	press(1, 1000);
	EXPECT_EQ(2u, press(1, 1100, 103, 97));
	EXPECT_EQ(1u, press(1, 1200, 107, 97));
	EXPECT_EQ(1u, press(1, 1300, 107, 101));
}

// The numbers are of 16 bits, the distance between two is not
TEST_F(ClickCounter, FarAwayIsNotNear)
{
	press(1, 1000, INT16_MIN, 0);
	EXPECT_EQ(1u, press(1, 1100, INT16_MAX, 0));
}

TEST_F(ClickCounter, AnotherButtonIsAFirstPress)
{
	press(1, 1000);
	EXPECT_EQ(1u, press(3, 1100));
	EXPECT_EQ(1u, press(1, 1200));
	EXPECT_EQ(2u, press(1, 1300));
}

// (a slow click is one of a double click as well, on macOS, the phones and the web)
TEST_F(ClickCounter, FromWhenTheButtonIsLetGo)
{
	press(1, 1000);
	m_counter.Release(1, 1400);
	EXPECT_EQ(2u, press(1, 1600));

	m_counter.Release(3, 1840);
	EXPECT_EQ(1u, press(1, 1850)) << "the button that was let go is another";
}

// Two that are down at once: the second is let go as one of a double click, the third
// as a first one
TEST_F(ClickCounter, EachButtonHasItsOwnCount)
{
	EXPECT_EQ(0u, m_counter.GetCountOf(1));
	press(1, 1000);
	press(1, 1100);
	press(3, 1150);
	EXPECT_EQ(1u, m_counter.GetCount());
	EXPECT_EQ(2u, m_counter.GetCountOf(1));
	EXPECT_EQ(1u, m_counter.GetCountOf(3));
	EXPECT_EQ(0u, m_counter.GetCountOf(2));
}

// (a mouse can have more of them than anybody would think)
TEST_F(ClickCounter, AButtonWithAHighNumber)
{
	EXPECT_EQ(1u, press(1000, 1000));
	EXPECT_EQ(2u, press(1000, 1100));
	EXPECT_EQ(0u, m_counter.GetCountOf(1000));
}

TEST_F(ClickCounter, ItIsReset)
{
	press(1, 1000);
	m_counter.Reset();
	EXPECT_EQ(0u, m_counter.GetCount());
	EXPECT_EQ(1u, press(1, 1010));
	EXPECT_EQ(2u, press(1, 1020));
}
