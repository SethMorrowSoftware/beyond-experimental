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

#ifndef __MC_DRAGDROP__
#define __MC_DRAGDROP__

#include "field.h"
#include "object.h"
#include "sysdefs.h"

// A drag and drop: what is dragged, what it is over, and what will be done with it there
// (dragdrop.cpp). The dispatcher runs it (wmdrag and dodrop of MCDispatch) and the screen
// follows the pointer (dodragdrop of MCUIDC). The data that is dragged is on a clipboard
// of its own (MCClipboard::GetSystemDragboard).
//
// This program can be where a drag comes from, where it goes to, or both. All of it is on
// the thread that scripts run on, and a script can delete any object of the drag in each
// message that the drag sends: what is asked for here can be nil at any time.

////////////////////////////////////////////////////////////////////////////////

void MCDragDropInitialize(void);

////////////////////////////////////////////////////////////////////////////////

// What a script says in dragStart about the drag that begins: what may be done with what
// is dragged (allowableDragActions), and the image that goes with the pointer (dragImage,
// its id or 0) and the place in that image where the pointer is (dragImageOffset)
struct MCDragDropOptions
{
	MCDragActionSet allowed_actions = 0;
	uint32_t image_id = 0;
	MCPoint image_offset = {0, 0};
};

const MCDragDropOptions& MCDragDropGetOptions(void);
void MCDragDropSetAllowedActions(MCDragActionSet p_actions);
void MCDragDropSetImageId(uint32_t p_id);
void MCDragDropSetImageOffset(const MCPoint& p_offset);

// What is done when it is dropped where it is now (dragAction). A script or a field says
// so while it is dragged, and after the drop it is what was done.
MCDragAction MCDragDropGetAction(void);
void MCDragDropSetAction(MCDragAction p_action);

// Whether this program is where the drag comes from (from dragStart until it is dropped or
// given up), and whether it is where the drag is now. It can be both
bool MCDragDropIsSource(void);
void MCDragDropSetIsSource(bool p_is_source);
bool MCDragDropIsTarget(void);
void MCDragDropSetIsTarget(bool p_is_target);

// The mouse button went down, and a drag may begin with that: it has no action yet and no
// image, and can only copy
void MCDragDropPrepare(void);

////////////////////////////////////////////////////////////////////////////////

// The object that was asked with dragStart: a drag begins with it when there is something
// on the clipboard for it after that
const MCObjectHandle& MCDragDropGetCandidate(void);
void MCDragDropSetCandidate(MCObject *p_object);

// Where the drag comes from (dragSource), and what it is over or was dropped on
// (dragDestination). Nil for what is in another program or is no object
const MCObjectHandle& MCDragDropGetSource(void);
void MCDragDropSetSource(MCObject *p_object);
const MCObjectHandle& MCDragDropGetDestination(void);
void MCDragDropSetDestination(MCObject *p_object);

// The field that something was dropped on, and the index of its text where (dropChunk)
const MCFieldHandle& MCDragDropGetDropField(void);
findex_t MCDragDropGetDropIndex(void);
void MCDragDropSetDropField(MCField *p_field, findex_t p_index);

////////////////////////////////////////////////////////////////////////////////

// The drag that came from this program is over
void MCDragDropEnd(void);

// p_object is not on the screen any more, so no drag comes from it or is over it. When it
// is deleted, what was dropped on it is not there any more either
void MCDragDropForgetObject(MCObject *p_object, bool p_deleted);

////////////////////////////////////////////////////////////////////////////////

#endif
