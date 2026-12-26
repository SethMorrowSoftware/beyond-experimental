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
   Seth Morrow (2026) and Emily-Elizabeth Howard (2026); its Git history and
   CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "parsedef.h"
#include "objdefs.h"


#include "dispatch.h"
#include "stack.h"
#include "card.h"
#include "cardlst.h"
#include "util.h"
#include "exec.h"

#include "globals.h"
#include "currentstacks.h"

#include "dllst.h"

#define MAX_FILL 32
#define MIN_FILL 32

class MCCardnode : public MCDLlist
{
public:
	MCCardHandle card;

	MCDLlistAdaptorFunctions(MCCardnode)
};

// A ring of cards. The next one of each is older, and the next one of the oldest is the
// newest. A card in it can be gone: a stack that was made before the wait that is on now
// (an answer dialog is one) stays until that is over when it is deleted, and so do its cards.
class MCCardlist
{
	// Where go back and go forth are, and pop card: the newest, until they go elsewhere
	MCCardnode *cards = nullptr;
	MCCardnode *first = nullptr;
	uint2 interval = 0;

	void trim();
	bool stepoverdeleted(bool p_to_newer);
	void gotocurrent();
public:
	void clear();
	bool GetRecent(MCExecContext& ctxt, MCStack *stack, Properties which, MCStringRef& r_props);
	void addcard(MCCard *cptr);
	void deletecard(MCCard *cptr);
	void deletestack(MCStack *stack);
	void gorel(int2 offset);
	MCCard *getrel(int2 offset);
	void godirect(bool start);
	void pushcard(MCCard *card);
	MCCard *popcard();
};

////////////////////////////////////////////////////////////////////////////////

struct MCRecentCardsState
{
	MCCardlist recent;
	MCCardlist pushed;
	bool locked = false;
};

static MCRecentCardsState s_recent_cards;

////////////////////////////////////////////////////////////////////////////////

void MCCardlist::clear()
{
	while (cards != NULL)
	{
		MCCardnode *cptr = cards->remove
		                   (cards);
		delete cptr;
	}
	first = nullptr;
	interval = 0;
}

void MCCardlist::trim()
{
    // Check for and remove any dead cards from the list
    deletecard(nil);
    
    while (interval > MIN_FILL)
	{
		cards = cards->prev();
		MCCardnode *cptr = cards->remove
		                   (cards);
		if (first == cptr)
			first = cards;
		delete cptr;
		interval--;
	}
}

bool MCCardlist::GetRecent(MCExecContext& ctxt, MCStack *stack, Properties which, MCStringRef& r_props)
{
	// Get list of recent card short names or long ids
	trim();
	MCCardnode *tmp = cards;

	MCAutoListRef t_prop_list;

	bool t_success;
	t_success = true; 

	if (t_success)
		t_success = MCListCreateMutable('\n', &t_prop_list);
	
	if (t_success && tmp != NULL)
	{
		do
		{
			if (stack == NULL || tmp->card->getstack() == stack)
			{
				MCAutoStringRef t_property;
				if (which == P_SHORT_NAME)
					tmp -> card -> GetShortName(ctxt, &t_property);
				else
					tmp -> card -> GetLongId(ctxt, 0, &t_property);
					
				t_success = !ctxt . HasError();
				if (t_success)
					t_success = MCListAppend(*t_prop_list, *t_property);
			}
			tmp = tmp->next();
		}
		while (tmp != cards && t_success);
	}

	if (t_success)
		t_success = MCListCopyAsString(*t_prop_list, r_props);

	return t_success;
}

void MCCardlist::addcard(MCCard *card)
{
    // Prune all dead cards from the recent list
    trim();
    
    // If the recent list is not to be updated or this card is already at the
    // head of the list, do nothing.
    // OXT-Beyond: lockRecent does not keep out a card of a stack whose
    //   hyperTalkCompatible is true. In HyperCard it kept cards out of the
    //   Recent dialog's pictures only, and "go back" still went back
    //   through every card visited ("LockRecent does not affect the trail
    //   of cards you can go back to", HyperCard's reference): its stacks
    //   lock recent, go to a card, and go back to the card they came from.
    if (cards != NULL && cards->card == card)
		return;
    if (s_recent_cards . locked && (card == NULL || !card->getstack()->ishypertalkcompatible()))
		return;

	MCCardnode *nptr = new (nothrow) MCCardnode;
	nptr->card = card;
	
	if (cards == NULL)
		first = nptr;
	nptr->insertto(cards);
	if (interval++ > MAX_FILL)
		trim();
}

void MCCardlist::deletecard(MCCard *card)
{
	MCCardnode *tmp = cards;
	Boolean restart;
	if (tmp != NULL)
		do
		{
			restart = False;
			if (!tmp->card.IsValid() || tmp->card == card)
			{
				if (tmp == first)
					first = tmp->next();
				if (tmp == cards)
				{
					MCCardnode *tptr = cards->remove
					                   (cards);
					delete tptr;
					interval--;
					tmp = cards;
					if (cards == NULL)
						break;
					else
						restart = True;
				}
				else
				{
					MCCardnode *tptr = tmp->remove
					                   (tmp);
					delete tptr;
					interval--;
				}
			}
			else
				tmp = tmp->next();
		}
		while (restart || tmp != cards);
}

void MCCardlist::deletestack(MCStack *stack)
{
	MCCardnode *tmp = cards;
	Boolean restart;
	if (tmp != NULL)
		do
		{
			restart = False;
			if (!tmp->card.IsValid() || tmp->card->getstack() == stack)
			{
				if (tmp == first)
					first = tmp->next();
				if (tmp == cards)
				{
					MCCardnode *tptr = cards->remove
					                   (cards);
					delete tptr;
					interval--;
					tmp = cards;
					if (cards == NULL)
						break;
					else
						restart = True;
				}
				else
				{
					MCCardnode *tptr = tmp->remove
					                   (tmp);
					delete tptr;
					interval--;
				}
			}
			else
				tmp = tmp->next();
		}
		while (restart || tmp != cards);
}

// Goes on from a card that is gone to the next one that is not, if there is one
bool MCCardlist::stepoverdeleted(bool p_to_newer)
{
	MCCardnode *t_start = cards;
	while (!cards->card.IsValid())
	{
		cards = p_to_newer ? cards->prev() : cards->next();
		if (cards == t_start)
			return false;
	}
	return true;
}

void MCCardlist::gotocurrent()
{
	MCStack *sptr = cards->card->getstack();
	if (sptr != MCDefaultStackGet() && MCDefaultStackGet()->hcstack())
		MCDefaultStackGet()->close();
	sptr->setcard(cards->card, False, False);
	sptr->openrect(sptr->getrect(), WM_LAST, NULL, WP_DEFAULT, OP_NONE);
	// (A handler of its messages may have deleted it)
	if (!sptr->isdeleted())
		MCDefaultStackSet(sptr);
}

void MCCardlist::gorel(int2 offset)
{
	if (cards == NULL)
		return;
	bool t_to_newer = offset > 0;
	if (offset > 0)
		while(offset--)
			cards = cards->prev();
	else
		while(offset++)
			cards = cards->next();
	if (stepoverdeleted(t_to_newer))
		gotocurrent();
}

MCCard *MCCardlist::getrel(int2 offset)
{
	if (cards == NULL)
		return NULL;
	// (It stays where it is)
	MCCardnode *t_current = cards;
	bool t_to_newer = offset > 0;
	if (offset > 0)
		while(offset--)
			cards = cards->prev();
	else
		while(offset++)
			cards = cards->next();
	MCCard *t_card = stepoverdeleted(t_to_newer) ? cards->card.Get() : nullptr;
	cards = t_current;
	return t_card;
}

void MCCardlist::godirect(bool start)
{
	if (cards == NULL)
		return;
	if (start)
		cards = first;
	else
		cards = first->next();
	if (stepoverdeleted(start))
		gotocurrent();
}

void MCCardlist::pushcard(MCCard *card)
{
	if (card == NULL)
		return;
	MCCardnode *nptr = new (nothrow) MCCardnode;
	nptr->card = card;
	nptr->insertto(cards);
}

MCCard *MCCardlist::popcard()
{
	while (cards != NULL)
	{
		MCCardnode *tptr = cards->remove
		                   (cards);
		MCCard *card = tptr->card.IsValid() ? tptr->card.Get() : nil;
		delete tptr;
		if (card != nil)
			return card;
	}

	// Nothing was pushed: pop goes to the Home card, the current card of the
	// home stack, as documented. There may be no home stack, or it may have
	// no current card: return nil then, so that the callers throw an error
	// instead of dereferencing a null card.
	MCStack *t_home;
	t_home = MCdispatcher -> gethome();
	if (t_home == nil)
		return nil;
	return t_home -> getcurcard();
}

////////////////////////////////////////////////////////////////////////////////

void MCRecentCardsInitialize(void)
{
	s_recent_cards = MCRecentCardsState();
}

void MCRecentCardsFinalize(void)
{
	MCRecentCardsForgetAll();
}

void MCRecentCardsForgetAll(void)
{
	s_recent_cards . recent . clear();
	s_recent_cards . pushed . clear();
}

void MCRecentCardsForgetCard(MCCard *p_card)
{
	s_recent_cards . recent . deletecard(p_card);
	s_recent_cards . pushed . deletecard(p_card);
}

void MCRecentCardsForgetStack(MCStack *p_stack)
{
	s_recent_cards . recent . deletestack(p_stack);
	s_recent_cards . pushed . deletestack(p_stack);
}

////////////////////////////////////////////////////////////////////////////////

void MCRecentCardsAdd(MCCard *p_card)
{
	s_recent_cards . recent . addcard(p_card);
}

bool MCRecentCardsIsLocked(void)
{
	return s_recent_cards . locked;
}

void MCRecentCardsSetLocked(bool p_locked)
{
	s_recent_cards . locked = p_locked;
}

bool MCRecentCardsCopyList(MCExecContext& ctxt, MCStack *p_stack, Properties p_which, MCStringRef& r_list)
{
	return s_recent_cards . recent . GetRecent(ctxt, p_stack, p_which, r_list);
}

MCCard *MCRecentCardsGetPrevious(void)
{
	return s_recent_cards . recent . getrel(-1);
}

void MCRecentCardsGo(int2 p_offset)
{
	s_recent_cards . recent . gorel(p_offset);
}

void MCRecentCardsGoToEnd(bool p_start)
{
	s_recent_cards . recent . godirect(p_start);
}

////////////////////////////////////////////////////////////////////////////////

void MCPushedCardsPush(MCCard *p_card)
{
	s_recent_cards . pushed . pushcard(p_card);
}

MCCard *MCPushedCardsPop(void)
{
	return s_recent_cards . pushed . popcard();
}
