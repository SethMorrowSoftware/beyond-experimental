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

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "dispatch.h"
#include "globals.h"
#include "oxterror.h"
#include "messagepath.h"
#include "osspec.h"
#include "saveprops.h"
#include "stack.h"
#include "system.h"
#include "templateobjects.h"
#include "uidc.h"
#include "undolst.h"
#include "util.h"

// The card that a handler went to, and whether the message that is on its way has yet to
// go there (messagepath.h). Which way a message goes then is in the script tests
// (tests/lcs/core/engine/dynamic-path.livecodescript).

namespace
{

class dynamic_path : public ::testing::Test
{
protected:
	OXTStack *m_stack = nil;
	OXTCard *m_card = nil;

	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
		if (OXTsystem == nil)
			OXTS_preinit();
		X_clear_globals();
		OXTUndoInitialize();
		ASSERT_TRUE(OXTErrorsInitialize());
		OXTScreenReplace(new OXTUIDC);
		OXTDeletedObjectsSetup();
		OXTDispatcherOpen();
		OXTTemplatesOpen();

		m_stack = new OXTStack;
		m_card = new OXTCard;
		m_card -> setparent(m_stack);
	}

	void TearDown() override
	{
		delete m_card;
		delete m_stack;
		OXTTemplatesClose();
		delete OXTdispatcher;
		OXTDispatcherInitialize();
		OXTDeletedObjectsTeardown();
		OXTMessagePathFinalize();
		delete OXTscreen;
		OXTScreenReplace(nil);
		OXTErrorsFinalize();
		OXTUndoFinalize();
		OXTFinalize();
	}

	void delete_card(void)
	{
		delete m_card;
		m_card = nil;
	}
};

} // namespace

TEST_F(dynamic_path, there_is_none_at_the_start)
{
	EXPECT_EQ(nullptr, OXTMessagePathGetDynamicCard());
	EXPECT_FALSE(OXTMessagePathIsDynamic());

	// No handler has gone anywhere
	OXTMessagePathStart t_start(true);
	EXPECT_FALSE(OXTMessagePathIsDynamic());
}

TEST_F(dynamic_path, is_for_what_is_called_or_dispatched)
{
	OXTMessagePathSetDynamicCard(m_card);
	EXPECT_EQ(m_card, OXTMessagePathGetDynamicCard());
	EXPECT_FALSE(OXTMessagePathIsDynamic());
	{
		OXTMessagePathStart t_start(true);
		EXPECT_TRUE(OXTMessagePathIsDynamic());
	}
	{
		OXTMessagePathStart t_start(false);
		EXPECT_FALSE(OXTMessagePathIsDynamic());
	}
	EXPECT_FALSE(OXTMessagePathIsDynamic());
}

TEST_F(dynamic_path, a_message_in_between_changes_nothing)
{
	OXTMessagePathSetDynamicCard(m_card);
	OXTMessagePathStart t_start(true);
	{
		OXTMessagePathStart t_in_between(false);
		EXPECT_FALSE(OXTMessagePathIsDynamic());
		{
			OXTMessagePathStart t_one_more(true);
			EXPECT_TRUE(OXTMessagePathIsDynamic());
			OXTMessagePathEndDynamic();
			EXPECT_FALSE(OXTMessagePathIsDynamic());
		}
		EXPECT_FALSE(OXTMessagePathIsDynamic());
	}
	EXPECT_TRUE(OXTMessagePathIsDynamic());

	// It goes to the card once
	OXTMessagePathEndDynamic();
	EXPECT_FALSE(OXTMessagePathIsDynamic());
	EXPECT_EQ(m_card, OXTMessagePathGetDynamicCard());
}

TEST_F(dynamic_path, ends_with_the_card)
{
	OXTMessagePathSetDynamicCard(m_card);
	OXTMessagePathStart t_start(true);
	delete_card();
	EXPECT_FALSE(OXTMessagePathIsDynamic());
	EXPECT_EQ(nullptr, OXTMessagePathGetDynamicCard());
}

// While the debugger has a script, and while a message that waited is handled, what belongs
// to the script that is in the middle of something is put aside
TEST_F(dynamic_path, comes_back_with_the_script)
{
	OXTMessagePathSetDynamicCard(m_card);
	OXTSaveprops t_props;
	OXTU_saveprops(t_props);
	OXTU_resetprops(False);
	EXPECT_EQ(nullptr, OXTMessagePathGetDynamicCard());
	OXTU_restoreprops(t_props);
	EXPECT_EQ(m_card, OXTMessagePathGetDynamicCard());
}

// (This read the memory of the card that was gone)
TEST_F(dynamic_path, does_not_come_back_when_the_card_is_gone)
{
	OXTMessagePathSetDynamicCard(m_card);
	OXTSaveprops t_props;
	OXTU_saveprops(t_props);
	OXTU_resetprops(False);
	delete_card();
	OXTU_restoreprops(t_props);
	EXPECT_EQ(nullptr, OXTMessagePathGetDynamicCard());
}
