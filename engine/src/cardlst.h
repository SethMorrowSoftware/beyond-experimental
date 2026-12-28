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

#ifndef	CARDLIST_H
#define	CARDLIST_H

#include "objdefs.h"
#include "parsedef.h"

class MCExecContext;

// The cards that were visited, the newest first (the recentCards, go back, go recent card),
// and those that a script put aside (push card, pop card). A stack adds the card that it
// shows, and a card or a stack that is deleted has itself forgotten (cardlst.cpp).
//
// All of it is on the thread that scripts run on. To go to a card sends messages, and their
// handlers can go elsewhere or delete any stack.

////////////////////////////////////////////////////////////////////////////////

void MCRecentCardsInitialize(void);

// After the last stack is destroyed
void MCRecentCardsFinalize(void);

// They are in neither of the two any more
void MCRecentCardsForgetCard(MCCard *p_card);
void MCRecentCardsForgetStack(MCStack *p_stack);
void MCRecentCardsForgetAll(void);

////////////////////////////////////////////////////////////////////////////////

// A card is visited: it becomes the newest one, unless scripts have locked the list
// (lockRecent) or it is that already
void MCRecentCardsAdd(MCCard *p_card);

bool MCRecentCardsIsLocked(void);
void MCRecentCardsSetLocked(bool p_locked);

// One line for each card that was visited in a stack, or in any with nil: its short name
// (P_SHORT_NAME) or its long id
bool MCRecentCardsCopyList(MCExecContext& ctxt, MCStack *p_stack, Properties p_which, MCStringRef& r_list);

// The card that was visited before this one (recent card), or nil
MCCard *MCRecentCardsGetPrevious(void);

// Goes to the one as many visits after this one, or before it (less than 0), or to the
// first or the last one (recentcards-go.cpp)
void MCRecentCardsGo(int2 p_offset);
void MCRecentCardsGoToEnd(bool p_start);

// Its two steps. That card is the one that go back and go forth are at. False if there is none
bool MCRecentCardsMove(int2 p_offset);
bool MCRecentCardsMoveToEnd(bool p_start);
// The card that they are at. (To go to it closes a stack first, whose handlers can go elsewhere:
// it is asked for again after that)
MCCard *MCRecentCardsGetCurrent(void);

////////////////////////////////////////////////////////////////////////////////

// Nothing for nil
void MCPushedCardsPush(MCCard *p_card);

// The one that was pushed last, which is taken off; or the Home card, or nil when there is
// neither
MCCard *MCPushedCardsPop(void);

////////////////////////////////////////////////////////////////////////////////

#endif
