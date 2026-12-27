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

// OXT-Beyond: MCVariable::exchangevalue (variable.cpp) sets the value of a
// variable aside and puts it back. A Mac does that with the result while the
// screen is updated (redraw.cpp, MCRedrawKeepResult), where a handler can
// run and empty it. The variable has to be the same one all along, because
// externals are given the result through a container on it that is made once
// (externalv1.cpp, MCExternalContextQuery).

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "exec.h"
#include "variable.h"

class variable : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(MCInitialize());
		ASSERT_TRUE(MCVariable::createwithname(kMCEmptyName, m_variable));
	}

	void TearDown() override
	{
		delete m_variable;
		MCFinalize();
	}

	MCVariable *m_variable = nil;
};

TEST_F(variable, a_value_is_set_aside_and_put_back)
{
	MCAutoStringRef t_string;
	ASSERT_TRUE(MCStringFormat(&t_string, "what %s returned", "a function"));
	ASSERT_TRUE(m_variable -> setvalueref(*t_string));

	MCExecValue t_aside;
	m_variable -> exchangevalue(t_aside);
	EXPECT_TRUE(m_variable -> isclear());
	// (the same string, not a copy of it)
	EXPECT_EQ(kMCExecValueTypeStringRef, t_aside . type);
	EXPECT_EQ(*t_string, t_aside . stringref_value);

	// a handler empties the result, and leaves one of its own
	m_variable -> clear();
	ASSERT_TRUE(m_variable -> setvalueref(MCSTR("another")));

	m_variable -> exchangevalue(t_aside);
	EXPECT_EQ(*t_string, m_variable -> getvalueref());
	EXPECT_TRUE(MCStringIsEqualToCString(t_aside . stringref_value, "another", kMCStringOptionCompareExact));
	MCExecTypeRelease(t_aside);
}

TEST_F(variable, a_number_an_array_and_nothing_are_too)
{
	m_variable -> setnvalue(1.5);
	MCExecValue t_number;
	m_variable -> exchangevalue(t_number);
	EXPECT_TRUE(m_variable -> isclear());
	EXPECT_EQ(kMCExecValueTypeDouble, t_number . type);
	m_variable -> exchangevalue(t_number);
	EXPECT_EQ(kMCExecValueTypeDouble, m_variable -> getexecvalue() . type);
	EXPECT_EQ(1.5, m_variable -> getexecvalue() . double_value);
	EXPECT_EQ(kMCExecValueTypeNone, t_number . type);

	MCAutoArrayRef t_array;
	ASSERT_TRUE(MCArrayCreateMutable(&t_array));
	ASSERT_TRUE(MCArrayStoreValueAtIndex(*t_array, 1, MCSTR("one")));
	ASSERT_TRUE(m_variable -> setvalueref(*t_array));
	MCExecValue t_aside;
	m_variable -> exchangevalue(t_aside);
	EXPECT_FALSE(m_variable -> isarray());
	m_variable -> exchangevalue(t_aside);
	EXPECT_TRUE(m_variable -> isarray());

	// a result that is empty, with nothing done to it meanwhile
	m_variable -> clear();
	m_variable -> exchangevalue(t_aside);
	m_variable -> exchangevalue(t_aside);
	EXPECT_TRUE(m_variable -> isclear());
	MCExecTypeRelease(t_aside);
}

TEST_F(variable, a_container_on_it_stays_good)
{
	// what an external has of the result
	MCContainer t_container(m_variable);
	ASSERT_TRUE(m_variable -> setvalueref(MCSTR("the script's")));

	MCExecValue t_aside;
	m_variable -> exchangevalue(t_aside);
	// what it reads and sets now is not the value that is aside
	EXPECT_TRUE(MCValueIsEmpty(t_container . get_valueref()));
	ASSERT_TRUE(t_container . set_valueref(MCSTR("the external's")));
	EXPECT_TRUE(MCStringIsEqualToCString((MCStringRef)m_variable -> getvalueref(), "the external's", kMCStringOptionCompareExact));
	EXPECT_TRUE(MCStringIsEqualToCString(t_aside . stringref_value, "the script's", kMCStringOptionCompareExact));

	m_variable -> exchangevalue(t_aside);
	EXPECT_TRUE(MCStringIsEqualToCString((MCStringRef)t_container . get_valueref(), "the script's", kMCStringOptionCompareExact));
	MCExecTypeRelease(t_aside);
}
