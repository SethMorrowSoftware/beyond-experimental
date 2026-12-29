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

struct MCDragDropState
{
	MCDragDropOptions options;
	MCDragAction action = DRAG_ACTION_NONE;

	bool is_source = false;
	bool is_target = false;

	MCObjectHandle candidate;
	MCObjectHandle source;
	MCObjectHandle destination;

	MCFieldHandle drop_field;
	findex_t drop_index = 0;
};

static MCDragDropState s_drag;

void MCDragDropInitialize(void)
{
	s_drag = MCDragDropState();
}

////////////////////////////////////////////////////////////////////////////////

const MCDragDropOptions& MCDragDropGetOptions(void)
{
	return s_drag . options;
}

void MCDragDropSetAllowedActions(MCDragActionSet p_actions)
{
	s_drag . options . allowed_actions = p_actions;
}

void MCDragDropSetImageId(uint32_t p_id)
{
	s_drag . options . image_id = p_id;
}

void MCDragDropSetImageOffset(const MCPoint& p_offset)
{
	s_drag . options . image_offset = p_offset;
}

MCDragAction MCDragDropGetAction(void)
{
	return s_drag . action;
}

void MCDragDropSetAction(MCDragAction p_action)
{
	s_drag . action = p_action;
}

bool MCDragDropIsSource(void)
{
	return s_drag . is_source;
}

void MCDragDropSetIsSource(bool p_is_source)
{
	s_drag . is_source = p_is_source;
}

bool MCDragDropIsTarget(void)
{
	return s_drag . is_target;
}

void MCDragDropSetIsTarget(bool p_is_target)
{
	s_drag . is_target = p_is_target;
}

void MCDragDropPrepare(void)
{
	s_drag . options = MCDragDropOptions();
	s_drag . options . allowed_actions = DRAG_ACTION_COPY;
	s_drag . action = DRAG_ACTION_NONE;
}

////////////////////////////////////////////////////////////////////////////////

const MCObjectHandle& MCDragDropGetCandidate(void)
{
	return s_drag . candidate;
}

void MCDragDropSetCandidate(MCObject *p_object)
{
	// (A handler of dragStart may have deleted it)
	s_drag . candidate = p_object != nil && !p_object -> isdeleted() ? p_object : nil;
}

const MCObjectHandle& MCDragDropGetSource(void)
{
	return s_drag . source;
}

void MCDragDropSetSource(MCObject *p_object)
{
	s_drag . source = p_object;
}

const MCObjectHandle& MCDragDropGetDestination(void)
{
	return s_drag . destination;
}

void MCDragDropSetDestination(MCObject *p_object)
{
	s_drag . destination = p_object;
}

const MCFieldHandle& MCDragDropGetDropField(void)
{
	return s_drag . drop_field;
}

findex_t MCDragDropGetDropIndex(void)
{
	return s_drag . drop_index;
}

void MCDragDropSetDropField(MCField *p_field, findex_t p_index)
{
	s_drag . drop_field = p_field;
	s_drag . drop_index = p_index;
}

////////////////////////////////////////////////////////////////////////////////

void MCDragDropEnd(void)
{
	s_drag . candidate = nil;
	s_drag . source = nil;
	s_drag . destination = nil;
	s_drag . drop_field = nil;
}

void MCDragDropForgetObject(MCObject *p_object, bool p_deleted)
{
	if (s_drag . source . IsBoundTo(p_object))
		s_drag . source = nil;
	if (s_drag . destination . IsBoundTo(p_object))
		s_drag . destination = nil;

	MCObject *t_drop_field = s_drag . drop_field;
	if (p_deleted && t_drop_field == p_object)
		s_drag . drop_field = nil;
}

////////////////////////////////////////////////////////////////////////////////
