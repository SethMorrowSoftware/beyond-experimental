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

//
// List and stack of undos
//
#ifndef	UNDOLIST_H
#define	UNDOLIST_H

enum Undo_type {
    UT_MOVE,
    UT_SIZE,
    UT_DELETE,
    UT_REPLACE,
    UT_DELETE_TEXT,
    UT_REPLACE_TEXT,
    UT_TYPE_TEXT,
	UT_MOVE_TEXT,
    UT_PAINT
};

struct OXTImageBitmap;

struct DTstruct
{
	uint4 index;
	uint4 old_index;
	// The return between two lines went, and there is no data for it
	Boolean newline;
	uint4 newchars;
	OXTParagraph *data;
};

struct Ustruct
{
	Undo_type type;
	union {
		OXTRectangle rect;
		OXTPoint deltas;
		// Where a control was that has been deleted: its layer, and the id of the group
		// that it was in, or 0
		struct
		{
			uint2 layer;
			uint4 group;
		} place;
		DTstruct text;
		// What the image was before it was painted in (UT_PAINT)
		OXTImageBitmap *picture;
	} ud;

	explicit Ustruct(Undo_type p_type)
		: type(p_type)
	{
		OXTMemoryClear(ud);
	}
};

// What can be undone: the records of what was done last, in one list for all the stacks.
// Undo takes that back, and once more does it again. There is one record for most things,
// one for each control when several are moved or deleted, and one for each field when text
// is dragged from one to another.
//
// All of it is on the thread that scripts run on. A new record sends undoChanged to the
// current card of the default stack, and undoing one sends messages too. A handler can do
// anything then: close or delete the object, undo, or do something else that can be undone.
// So a record is given over when all of it is there, and who goes on with the object or the
// record after that looks first whether it still can.

////////////////////////////////////////////////////////////////////////////////

void OXTUndoInitialize(void);
void OXTUndoFinalize(void);

// One more record. (The state is the list's from now on.) False when it is gone again, as a
// handler of undoChanged has done something else
bool OXTUndoSave(OXTObject *p_object, Ustruct *p_state);

// Nothing can be undone any more, or nothing of this object, which is going away
void OXTUndoForget(void);
void OXTUndoForgetObject(OXTObject *p_object);

// The state of the first record when that is one of this object, or nil. It is there until
// the next message.
Ustruct *OXTUndoGetState(OXTObject *p_object);
// Whether that has been undone, so that what comes next does it again
bool OXTUndoIsUndone(void);

// Take back what was done last, or do it again. False when there is nothing.
bool OXTUndoPerform(void);

////////////////////////////////////////////////////////////////////////////////

#endif
