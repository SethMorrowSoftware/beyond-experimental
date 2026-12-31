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
// List of windows in their stacking order
//
#ifndef	STACKLIST_H
#define	STACKLIST_H

#include "object.h"
#include "stack.h"

#include <vector>

// The stacks that are open, in the order in which their windows are in front of each other.
// A menu that is open is one of them, as each is a stack.
//
// When a stack opens it is added, and it is taken out as it closes. The engine says when it
// comes to the front. The top stack (currentstacks.h) is the first of those of the lowest
// mode, so an editable or toplevel stack comes before a palette that is in front of it.
//
// All of it is on the thread that scripts run on.

////////////////////////////////////////////////////////////////////////////////

void OXTOpenStacksInitialize(void);
void OXTOpenStacksFinalize(void);

////////////////////////////////////////////////////////////////////////////////

// How many there are, and each of them: the first (0) is in front of all others. There is none
// (nil) after the last. A handler can open and close stacks and change their order, so where
// the walk over them can run one, it is better done over a copy: the handle of a stack that has
// been deleted is not valid any more, and one that has been closed is not open.
uindex_t OXTOpenStacksGetCount(void);
OXTStack *OXTOpenStacksGet(uindex_t p_index);
bool OXTOpenStacksHas(OXTStack *p_stack);
std::vector<OXTStackHandle> OXTOpenStacksGetAll(void);

// The one a script means with a number, from 1. Nil if there is none, or if it is a menu
OXTStack *OXTOpenStacksGetNumber(uint2 p_number);

// A property of each, one on a line. (Not of menus)
bool OXTOpenStacksGetProperties(OXTExecContext& ctxt, Properties p_property, OXTListRef& r_list);

////////////////////////////////////////////////////////////////////////////////

// It has opened, and comes to the front
void OXTOpenStacksAdd(OXTStack *p_stack);
void OXTOpenStacksRemove(OXTStack *p_stack);

// It comes to the front. (On Windows it stays behind the palettes, while the raisePalettes is
// true, and behind dialogs.) Then, and with nil, the top stack is the one that is it now.
void OXTOpenStacksTop(OXTStack *p_stack);

// While the raisePalettes is true, all palettes come to the front, unless the stack is one. On
// Linux their windows then belong to that of the stack (to that of the first stack that is
// no palette, for nil).
void OXTOpenStacksRaisePalettes(OXTStack *p_stack);

// (The list's part of that: the palettes come to its front)
void OXTOpenStacksMovePalettesToFront(void);

// (Each closes itself)
void OXTOpenStacksCloseAll(void);

////////////////////////////////////////////////////////////////////////////////

// The application has come to the front, or gone to the back. The palettes come and go with
// it, while the hidePalettes is true and if there is another stack.
void OXTOpenStacksSetActive(bool p_active);
bool OXTOpenStacksIsActive(void);

// (What that answers from now on: the palettes stay as they are)
void OXTOpenStacksMarkActive(bool p_active);

// What the system does to a palette then (lnxmisc.cpp, w32misc.cpp)
void OXTOpenStacksShowPalette(OXTStack *p_palette, bool p_show);

// The hidePalettes has changed (desktop-stack.cpp: on a Mac the system hides them)
void OXTOpenStacksHidePalettesChanged(void);

// This window, of a sheet or a modal dialog, opens or is closing: each stack can be used or not
// from now on, by what is in front of it
void OXTOpenStacksEnableForModal(Window p_window, bool p_closing);

// The mode by which a window is in front of others: that of a modal dialog also for a window that
// belongs to one
int OXTOpenStacksGetWindowMode(OXTStack *p_stack);

////////////////////////////////////////////////////////////////////////////////

// The idle messages start again
void OXTOpenStacksRestartIdle(void);

// The windows are put in front of the backdrop
void OXTOpenStacksPutOnBackdrop(void);

// Every font is looked for again. (After new ones have been loaded, or when the
// formatForPrinting changes)
void OXTOpenStacksPurgeFonts(void);

// Every window is made anew
void OXTOpenStacksReopenWindows(void);

////////////////////////////////////////////////////////////////////////////////

#endif
