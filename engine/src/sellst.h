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
// What is selected
//
#ifndef	SELLIST_H
#define	SELLIST_H

#include "dllst.h"
#include "stack.h"

// The objects that are selected, with the pointer tool or by select: controls of one stack in
// the order in which they were (one that is selected again is there twice), or one card, or one
// stack. The state CS_SELECTED of an object says that it is one of them.
//
// All of it is on the thread that scripts run on. An object is told with selectedObjectChanged
// when it is selected, or is no longer, and one that has the focus loses it. A handler of these
// messages can do anything: delete the object or its card, close the stack, or select something
// else. So who goes on with an object after any of these looks first whether it is still there.

////////////////////////////////////////////////////////////////////////////////

void MCSelectedObjectsInitialize(void);
void MCSelectedObjectsFinalize(void);

// The first one, or nil
MCObject *MCSelectedObjectsGetFirst(void);
// The long ids of all, one in each line
bool MCSelectedObjectsGetIds(MCListRef& r_ids);

// None of them any more. The message goes to the last one
void MCSelectedObjectsClear(bool p_send_message);
// Only this one, or this one too. (Controls of another stack, a card or a stack are not any
// more then)
void MCSelectedObjectsReplace(MCObject *p_object);
void MCSelectedObjectsAdd(MCObject *p_object);
// Not this one any more
void MCSelectedObjectsRemove(MCObject *p_object);
// This one comes first: the others move with it
void MCSelectedObjectsBringToFront(MCObject *p_object);
// While this is on, they stay, whatever else is selected
void MCSelectedObjectsSetKept(bool p_kept);

// Shows them again, as the colour of their handles has changed
void MCSelectedObjectsRedraw(void);

////////////////////////////////////////////////////////////////////////////////

// The commands without an object: these make a group of them, which is then what is selected
// (nil when there is nothing that can be in one), or are false when there is nothing to copy,
// cut or delete.
Exec_stat MCSelectedObjectsGroup(uint2 p_line, uint2 p_pos, MCGroup*& r_group);
bool MCSelectedObjectsCopy(void);
bool MCSelectedObjectsCut(void);
bool MCSelectedObjectsDelete(void);

// The same when it is not a script that does it but a key: there an error goes nowhere
bool MCSelectedObjectsCopyByKey(void);
bool MCSelectedObjectsCutByKey(void);
bool MCSelectedObjectsDeleteByKey(void);

////////////////////////////////////////////////////////////////////////////////

// As the engine starts: none of them is being dragged
void MCSelectedObjectsInitializeMove(void);

// They are dragged from there. With copies, they stay where they are, and what is selected and
// moves is a copy of each
void MCSelectedObjectsStartMove(int2 p_x, int2 p_y, bool p_with_copies);
void MCSelectedObjectsContinueMove(int2 p_x, int2 p_y);
// Whether they have moved. (Undo moves them back then)
bool MCSelectedObjectsEndMove(void);

////////////////////////////////////////////////////////////////////////////////

// One that closes is not selected any more, and is told. What closes with its card or group
// waits for the last of them: then a handler of the message can delete any of them.
void MCSelectedObjectsRemoveClosed(MCObject *p_object);

// While a card or a group closes what is in it
class MCSelectedObjectsClosing
{
public:
	MCSelectedObjectsClosing(void);
	~MCSelectedObjectsClosing(void);

private:
	MCSelectedObjectsClosing(const MCSelectedObjectsClosing&);
	MCSelectedObjectsClosing& operator=(const MCSelectedObjectsClosing&);
};

////////////////////////////////////////////////////////////////////////////////

#endif
