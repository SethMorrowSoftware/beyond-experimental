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

#include "dragdrop.h"
#include "globals.h"
#include "osspec.h"
#include "system.h"
#include "uidc.h"
#include "undolst.h"

// What is known of a drag and drop (dragdrop.cpp): which objects are in it, and what a
// script has said about it. The dispatcher and the system's mouse are not here; drags
// with them are in tools/ci/drag_drop_check.py.

namespace
{

class Thing : public OXTObject
{
public:
	bool visit_self(OXTObjectVisitor *) override
	{
		return true;
	}
};

class dragdrop : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
		// (what an object that goes away asks for)
		if (OXTsystem == nil)
			OXTS_preinit();
		OXTUndoInitialize();
		m_screen = OXTscreen;
		OXTScreenReplace(new OXTUIDC);
		OXTDeletedObjectsSetup();
		OXTDragDropInitialize();
		m_one = new Thing;
		m_two = new Thing;
	}

	void TearDown() override
	{
		delete m_one;
		delete m_two;
		OXTDragDropInitialize();
		OXTDeletedObjectsTeardown();
		delete OXTscreen;
		OXTScreenReplace(m_screen);
		OXTUndoFinalize();
		OXTFinalize();
	}

	void expect_no_objects(void)
	{
		EXPECT_FALSE(OXTDragDropGetCandidate() . IsValid());
		EXPECT_FALSE(OXTDragDropGetSource() . IsValid());
		EXPECT_FALSE(OXTDragDropGetDestination() . IsValid());
		EXPECT_FALSE(OXTDragDropGetDropField() . IsValid());
	}

	Thing *m_one = nullptr;
	Thing *m_two = nullptr;

private:
	OXTUIDC *m_screen;
};

} // namespace

TEST_F(dragdrop, nothing_is_dragged_when_the_engine_starts)
{
	expect_no_objects();
	EXPECT_EQ(DRAG_ACTION_NONE, OXTDragDropGetAction());
	EXPECT_EQ(DRAG_ACTION_NONE, OXTDragDropGetOptions() . allowed_actions);
	EXPECT_EQ(0u, OXTDragDropGetOptions() . image_id);

	// ...nor when it starts again in the same process
	OXTDragDropSetCandidate(m_one);
	OXTDragDropSetSource(m_one);
	OXTDragDropSetDestination(m_two);
	OXTDragDropSetAction(DRAG_ACTION_LINK);
	OXTDragDropSetAllowedActions(DRAG_ACTION_MOVE | DRAG_ACTION_LINK);
	OXTDragDropSetImageId(1234);
	OXTDragDropInitialize();
	expect_no_objects();
	EXPECT_EQ(DRAG_ACTION_NONE, OXTDragDropGetAction());
	EXPECT_EQ(DRAG_ACTION_NONE, OXTDragDropGetOptions() . allowed_actions);
	EXPECT_EQ(0u, OXTDragDropGetOptions() . image_id);
}

TEST_F(dragdrop, a_press_of_the_mouse_forgets_what_was_said_of_the_last_drag)
{
	OXTPoint t_offset = {3, 4};
	OXTDragDropSetAllowedActions(DRAG_ACTION_MOVE | DRAG_ACTION_LINK);
	OXTDragDropSetImageId(1234);
	OXTDragDropSetImageOffset(t_offset);
	OXTDragDropSetAction(DRAG_ACTION_MOVE);
	EXPECT_EQ(DRAG_ACTION_MOVE | DRAG_ACTION_LINK, OXTDragDropGetOptions() . allowed_actions);
	EXPECT_EQ(1234u, OXTDragDropGetOptions() . image_id);
	EXPECT_EQ(3, OXTDragDropGetOptions() . image_offset . x);
	EXPECT_EQ(4, OXTDragDropGetOptions() . image_offset . y);
	EXPECT_EQ(DRAG_ACTION_MOVE, OXTDragDropGetAction());

	OXTDragDropPrepare();
	EXPECT_EQ(DRAG_ACTION_COPY, OXTDragDropGetOptions() . allowed_actions);
	EXPECT_EQ(0u, OXTDragDropGetOptions() . image_id);
	EXPECT_EQ(0, OXTDragDropGetOptions() . image_offset . x);
	EXPECT_EQ(0, OXTDragDropGetOptions() . image_offset . y);
	EXPECT_EQ(DRAG_ACTION_NONE, OXTDragDropGetAction());
}

TEST_F(dragdrop, an_object_that_is_not_on_the_screen_any_more_is_in_no_drag)
{
	OXTDragDropSetSource(m_one);
	OXTDragDropSetDestination(m_two);

	OXTDragDropForgetObject(m_two, false);
	EXPECT_TRUE(OXTDragDropGetSource() . IsBoundTo(m_one));
	EXPECT_FALSE(OXTDragDropGetDestination() . IsValid());

	// (what is dragged can be over itself)
	OXTDragDropSetDestination(m_one);
	OXTDragDropForgetObject(m_two, true);
	EXPECT_TRUE(OXTDragDropGetSource() . IsBoundTo(m_one));
	EXPECT_TRUE(OXTDragDropGetDestination() . IsBoundTo(m_one));
	OXTDragDropForgetObject(m_one, true);
	expect_no_objects();
}

TEST_F(dragdrop, a_deleted_object_is_in_no_drag)
{
	Thing *t_thing = new Thing;
	OXTDragDropSetCandidate(t_thing);
	OXTDragDropSetSource(t_thing);
	OXTDragDropSetDestination(t_thing);
	delete t_thing;
	expect_no_objects();
}

TEST_F(dragdrop, nothing_is_dragged_after_the_end)
{
	OXTDragDropSetCandidate(m_one);
	OXTDragDropSetSource(m_one);
	OXTDragDropSetDestination(m_two);
	OXTDragDropSetAction(DRAG_ACTION_COPY);
	OXTDragDropEnd();
	expect_no_objects();
	// What was done with it is still there to ask for
	EXPECT_EQ(DRAG_ACTION_COPY, OXTDragDropGetAction());
}
