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

#ifndef __OXT_DRAGDROP__
#define __OXT_DRAGDROP__

#include "field.h"
#include "object.h"
#include "sysdefs.h"

// A drag and drop: what is dragged, what it is over, and what will be done with it there
// (dragdrop.cpp). The dispatcher runs it (wmdrag and dodrop of OXTDispatch) and the screen
// follows the pointer (dodragdrop of OXTUIDC). The data that is dragged is on a clipboard
// of its own (OXTClipboard::GetSystemDragboard).
//
// This program can be where a drag comes from, where it goes to, or both. All of it is on
// the thread that scripts run on, and a script can delete any object of the drag in each
// message that the drag sends: what is asked for here can be nil at any time.

////////////////////////////////////////////////////////////////////////////////

void OXTDragDropInitialize(void);

////////////////////////////////////////////////////////////////////////////////

// What a script says in dragStart about the drag that begins: what may be done with what
// is dragged (allowableDragActions), and the image that goes with the pointer (dragImage,
// its id or 0) and the place in that image where the pointer is (dragImageOffset)
struct OXTDragDropOptions
{
	OXTDragActionSet allowed_actions = 0;
	uint32_t image_id = 0;
	OXTPoint image_offset = {0, 0};
};

const OXTDragDropOptions& OXTDragDropGetOptions(void);
void OXTDragDropSetAllowedActions(OXTDragActionSet p_actions);
void OXTDragDropSetImageId(uint32_t p_id);
void OXTDragDropSetImageOffset(const OXTPoint& p_offset);

// What is done when it is dropped where it is now (dragAction). A script or a field says
// so while it is dragged, and after the drop it is what was done.
OXTDragAction OXTDragDropGetAction(void);
void OXTDragDropSetAction(OXTDragAction p_action);

// Whether this program is where the drag comes from (from dragStart until it is dropped or
// given up), and whether it is where the drag is now. It can be both
bool OXTDragDropIsSource(void);
void OXTDragDropSetIsSource(bool p_is_source);
bool OXTDragDropIsTarget(void);
void OXTDragDropSetIsTarget(bool p_is_target);

// The mouse button went down, and a drag may begin with that: it has no action yet and no
// image, and can only copy
void OXTDragDropPrepare(void);

////////////////////////////////////////////////////////////////////////////////

// The object that was asked with dragStart: a drag begins with it when there is something
// on the clipboard for it after that
const OXTObjectHandle& OXTDragDropGetCandidate(void);
void OXTDragDropSetCandidate(OXTObject *p_object);

// Where the drag comes from (dragSource), and what it is over or was dropped on
// (dragDestination). Nil for what is in another program or is no object
const OXTObjectHandle& OXTDragDropGetSource(void);
void OXTDragDropSetSource(OXTObject *p_object);
const OXTObjectHandle& OXTDragDropGetDestination(void);
void OXTDragDropSetDestination(OXTObject *p_object);

// The field that something was dropped on, and the index of its text where (dropChunk)
const OXTFieldHandle& OXTDragDropGetDropField(void);
findex_t OXTDragDropGetDropIndex(void);
void OXTDragDropSetDropField(OXTField *p_field, findex_t p_index);

////////////////////////////////////////////////////////////////////////////////

// The drag that came from this program is over
void OXTDragDropEnd(void);

// p_object is not on the screen any more, so no drag comes from it or is over it. When it
// is deleted, what was dropped on it is not there any more either
void OXTDragDropForgetObject(OXTObject *p_object, bool p_deleted);

////////////////////////////////////////////////////////////////////////////////

#endif
