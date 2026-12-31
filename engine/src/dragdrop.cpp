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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "dragdrop.h"
#include "uidc.h"

////////////////////////////////////////////////////////////////////////////////

struct OXTDragDropState
{
	OXTDragDropOptions options;
	OXTDragAction action = DRAG_ACTION_NONE;

	bool is_source = false;
	bool is_target = false;

	OXTObjectHandle candidate;
	OXTObjectHandle source;
	OXTObjectHandle destination;

	OXTFieldHandle drop_field;
	findex_t drop_index = 0;
};

static OXTDragDropState s_drag;

void OXTDragDropInitialize(void)
{
	s_drag = OXTDragDropState();
}

////////////////////////////////////////////////////////////////////////////////

const OXTDragDropOptions& OXTDragDropGetOptions(void)
{
	return s_drag . options;
}

void OXTDragDropSetAllowedActions(OXTDragActionSet p_actions)
{
	s_drag . options . allowed_actions = p_actions;
}

void OXTDragDropSetImageId(uint32_t p_id)
{
	s_drag . options . image_id = p_id;
}

void OXTDragDropSetImageOffset(const OXTPoint& p_offset)
{
	s_drag . options . image_offset = p_offset;
}

OXTDragAction OXTDragDropGetAction(void)
{
	return s_drag . action;
}

void OXTDragDropSetAction(OXTDragAction p_action)
{
	s_drag . action = p_action;
}

bool OXTDragDropIsSource(void)
{
	return s_drag . is_source;
}

void OXTDragDropSetIsSource(bool p_is_source)
{
	s_drag . is_source = p_is_source;
}

bool OXTDragDropIsTarget(void)
{
	return s_drag . is_target;
}

void OXTDragDropSetIsTarget(bool p_is_target)
{
	s_drag . is_target = p_is_target;
}

void OXTDragDropPrepare(void)
{
	s_drag . options = OXTDragDropOptions();
	s_drag . options . allowed_actions = DRAG_ACTION_COPY;
	s_drag . action = DRAG_ACTION_NONE;
}

////////////////////////////////////////////////////////////////////////////////

const OXTObjectHandle& OXTDragDropGetCandidate(void)
{
	return s_drag . candidate;
}

void OXTDragDropSetCandidate(OXTObject *p_object)
{
	// (A handler of dragStart may have deleted it)
	s_drag . candidate = p_object != nil && !p_object -> isdeleted() ? p_object : nil;
}

const OXTObjectHandle& OXTDragDropGetSource(void)
{
	return s_drag . source;
}

void OXTDragDropSetSource(OXTObject *p_object)
{
	s_drag . source = p_object;
}

const OXTObjectHandle& OXTDragDropGetDestination(void)
{
	return s_drag . destination;
}

void OXTDragDropSetDestination(OXTObject *p_object)
{
	s_drag . destination = p_object;
}

const OXTFieldHandle& OXTDragDropGetDropField(void)
{
	return s_drag . drop_field;
}

findex_t OXTDragDropGetDropIndex(void)
{
	return s_drag . drop_index;
}

void OXTDragDropSetDropField(OXTField *p_field, findex_t p_index)
{
	s_drag . drop_field = p_field;
	s_drag . drop_index = p_index;
}

////////////////////////////////////////////////////////////////////////////////

void OXTDragDropEnd(void)
{
	s_drag . candidate = nil;
	s_drag . source = nil;
	s_drag . destination = nil;
	s_drag . drop_field = nil;
}

void OXTDragDropForgetObject(OXTObject *p_object, bool p_deleted)
{
	if (s_drag . source . IsBoundTo(p_object))
		s_drag . source = nil;
	if (s_drag . destination . IsBoundTo(p_object))
		s_drag . destination = nil;

	OXTObject *t_drop_field = s_drag . drop_field;
	if (p_deleted && t_drop_field == p_object)
		s_drag . drop_field = nil;
}

////////////////////////////////////////////////////////////////////////////////
