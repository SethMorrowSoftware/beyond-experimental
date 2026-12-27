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

class Thing : public MCObject
{
public:
	bool visit_self(MCObjectVisitor *) override
	{
		return true;
	}
};

class dragdrop : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(MCInitialize());
		// (what an object that goes away asks for)
		if (MCsystem == nil)
			MCS_preinit();
		m_undos = MCundos;
		MCundos = new MCUndolist;
		m_screen = MCscreen;
		MCscreen = new MCUIDC;
		MCDeletedObjectsSetup();
		MCDragDropInitialize();
		m_one = new Thing;
		m_two = new Thing;
	}

	void TearDown() override
	{
		delete m_one;
		delete m_two;
		MCDragDropInitialize();
		MCDeletedObjectsTeardown();
		delete MCscreen;
		MCscreen = m_screen;
		delete MCundos;
		MCundos = m_undos;
		MCFinalize();
	}

	void expect_no_objects(void)
	{
		EXPECT_FALSE(MCDragDropGetCandidate() . IsValid());
		EXPECT_FALSE(MCDragDropGetSource() . IsValid());
		EXPECT_FALSE(MCDragDropGetDestination() . IsValid());
		EXPECT_FALSE(MCDragDropGetDropField() . IsValid());
	}

	Thing *m_one = nullptr;
	Thing *m_two = nullptr;

private:
	MCUndolist *m_undos;
	MCUIDC *m_screen;
};

} // namespace

TEST_F(dragdrop, nothing_is_dragged_when_the_engine_starts)
{
	expect_no_objects();
	EXPECT_EQ(DRAG_ACTION_NONE, MCDragDropGetAction());
	EXPECT_EQ(DRAG_ACTION_NONE, MCDragDropGetOptions() . allowed_actions);
	EXPECT_EQ(0u, MCDragDropGetOptions() . image_id);

	// ...nor when it starts again in the same process
	MCDragDropSetCandidate(m_one);
	MCDragDropSetSource(m_one);
	MCDragDropSetDestination(m_two);
	MCDragDropSetAction(DRAG_ACTION_LINK);
	MCDragDropSetAllowedActions(DRAG_ACTION_MOVE | DRAG_ACTION_LINK);
	MCDragDropSetImageId(1234);
	MCDragDropInitialize();
	expect_no_objects();
	EXPECT_EQ(DRAG_ACTION_NONE, MCDragDropGetAction());
	EXPECT_EQ(DRAG_ACTION_NONE, MCDragDropGetOptions() . allowed_actions);
	EXPECT_EQ(0u, MCDragDropGetOptions() . image_id);
}

TEST_F(dragdrop, a_press_of_the_mouse_forgets_what_was_said_of_the_last_drag)
{
	MCPoint t_offset = {3, 4};
	MCDragDropSetAllowedActions(DRAG_ACTION_MOVE | DRAG_ACTION_LINK);
	MCDragDropSetImageId(1234);
	MCDragDropSetImageOffset(t_offset);
	MCDragDropSetAction(DRAG_ACTION_MOVE);
	EXPECT_EQ(DRAG_ACTION_MOVE | DRAG_ACTION_LINK, MCDragDropGetOptions() . allowed_actions);
	EXPECT_EQ(1234u, MCDragDropGetOptions() . image_id);
	EXPECT_EQ(3, MCDragDropGetOptions() . image_offset . x);
	EXPECT_EQ(4, MCDragDropGetOptions() . image_offset . y);
	EXPECT_EQ(DRAG_ACTION_MOVE, MCDragDropGetAction());

	MCDragDropPrepare();
	EXPECT_EQ(DRAG_ACTION_COPY, MCDragDropGetOptions() . allowed_actions);
	EXPECT_EQ(0u, MCDragDropGetOptions() . image_id);
	EXPECT_EQ(0, MCDragDropGetOptions() . image_offset . x);
	EXPECT_EQ(0, MCDragDropGetOptions() . image_offset . y);
	EXPECT_EQ(DRAG_ACTION_NONE, MCDragDropGetAction());
}

TEST_F(dragdrop, an_object_that_is_not_on_the_screen_any_more_is_in_no_drag)
{
	MCDragDropSetSource(m_one);
	MCDragDropSetDestination(m_two);

	MCDragDropForgetObject(m_two, false);
	EXPECT_TRUE(MCDragDropGetSource() . IsBoundTo(m_one));
	EXPECT_FALSE(MCDragDropGetDestination() . IsValid());

	// (what is dragged can be over itself)
	MCDragDropSetDestination(m_one);
	MCDragDropForgetObject(m_two, true);
	EXPECT_TRUE(MCDragDropGetSource() . IsBoundTo(m_one));
	EXPECT_TRUE(MCDragDropGetDestination() . IsBoundTo(m_one));
	MCDragDropForgetObject(m_one, true);
	expect_no_objects();
}

TEST_F(dragdrop, a_deleted_object_is_in_no_drag)
{
	Thing *t_thing = new Thing;
	MCDragDropSetCandidate(t_thing);
	MCDragDropSetSource(t_thing);
	MCDragDropSetDestination(t_thing);
	delete t_thing;
	expect_no_objects();
}

TEST_F(dragdrop, nothing_is_dragged_after_the_end)
{
	MCDragDropSetCandidate(m_one);
	MCDragDropSetSource(m_one);
	MCDragDropSetDestination(m_two);
	MCDragDropSetAction(DRAG_ACTION_COPY);
	MCDragDropEnd();
	expect_no_objects();
	// What was done with it is still there to ask for
	EXPECT_EQ(DRAG_ACTION_COPY, MCDragDropGetAction());
}
