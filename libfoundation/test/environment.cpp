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
#include "foundation-system.h"

//
// The libfoundation testing environment
//
class LibfoundationEnvironment : public ::testing::Environment {
public:
	virtual ~LibfoundationEnvironment() {}

	virtual void SetUp() {
		ASSERT_TRUE(OXTInitialize());
        ASSERT_TRUE(OXTSInitialize());
	}

	virtual void TearDown() {
        OXTSFinalize();
		OXTFinalize();
	}
};

// Register the environment
::testing::Environment* const libfoundation_env =
	::testing::AddGlobalTestEnvironment(new LibfoundationEnvironment);
