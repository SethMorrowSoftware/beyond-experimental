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

class OXTCardnode : public OXTDLlist
{
public:
	OXTCardHandle card;

	OXTDLlistAdaptorFunctions(OXTCardnode)
};

// A ring of cards. The next one of each is older, and the next one of the oldest is the
// newest. A card in it can be gone: a stack that was made before the wait that is on now
// (an answer dialog is one) stays until that is over when it is deleted, and so do its cards.
class OXTCardlist
{
	// Where go back and go forth are, and pop card: the newest, until they go elsewhere
	OXTCardnode *cards = nullptr;
	OXTCardnode *first = nullptr;
	uint2 interval = 0;

	void trim();
	bool stepoverdeleted(bool p_to_newer);
public:
	void clear();
	bool GetRecent(OXTExecContext& ctxt, OXTStack *stack, Properties which, OXTStringRef& r_props);
	void addcard(OXTCard *cptr);
	void deletecard(OXTCard *cptr);
	void deletestack(OXTStack *stack);
	// (False if there is no card to go to)
	bool gorel(int2 offset);
	OXTCard *getrel(int2 offset);
	bool godirect(bool start);
	OXTCard *getcurrent() { return cards->card; }
	void pushcard(OXTCard *card);
	OXTCard *popcard();
};

////////////////////////////////////////////////////////////////////////////////

struct OXTRecentCardsState
{
	OXTCardlist recent;
	OXTCardlist pushed;
	bool locked = false;
};

static OXTRecentCardsState s_recent_cards;

////////////////////////////////////////////////////////////////////////////////

void OXTCardlist::clear()
{
	while (cards != NULL)
	{
		OXTCardnode *cptr = cards->remove
		                   (cards);
		delete cptr;
	}
	first = nullptr;
	interval = 0;
}

void OXTCardlist::trim()
{
    // Check for and remove any dead cards from the list
    deletecard(nil);
    
    while (interval > MIN_FILL)
	{
		cards = cards->prev();
		OXTCardnode *cptr = cards->remove
		                   (cards);
		if (first == cptr)
			first = cards;
		delete cptr;
		interval--;
	}
}

bool OXTCardlist::GetRecent(OXTExecContext& ctxt, OXTStack *stack, Properties which, OXTStringRef& r_props)
{
	// Get list of recent card short names or long ids
	trim();
	OXTCardnode *tmp = cards;

	OXTAutoListRef t_prop_list;

	bool t_success;
	t_success = true; 

	if (t_success)
		t_success = OXTListCreateMutable('\n', &t_prop_list);
	
	if (t_success && tmp != NULL)
	{
		do
		{
			if (stack == NULL || tmp->card->getstack() == stack)
			{
				OXTAutoStringRef t_property;
				if (which == P_SHORT_NAME)
					tmp -> card -> GetShortName(ctxt, &t_property);
				else
					tmp -> card -> GetLongId(ctxt, 0, &t_property);
					
				t_success = !ctxt . HasError();
				if (t_success)
					t_success = OXTListAppend(*t_prop_list, *t_property);
			}
			tmp = tmp->next();
		}
		while (tmp != cards && t_success);
	}

	if (t_success)
		t_success = OXTListCopyAsString(*t_prop_list, r_props);

	return t_success;
}

void OXTCardlist::addcard(OXTCard *card)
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

	OXTCardnode *nptr = new (nothrow) OXTCardnode;
	nptr->card = card;
	
	if (cards == NULL)
		first = nptr;
	nptr->insertto(cards);
	if (interval++ > MAX_FILL)
		trim();
}

void OXTCardlist::deletecard(OXTCard *card)
{
	OXTCardnode *tmp = cards;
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
					OXTCardnode *tptr = cards->remove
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
					OXTCardnode *tptr = tmp->remove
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

void OXTCardlist::deletestack(OXTStack *stack)
{
	OXTCardnode *tmp = cards;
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
					OXTCardnode *tptr = cards->remove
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
					OXTCardnode *tptr = tmp->remove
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
bool OXTCardlist::stepoverdeleted(bool p_to_newer)
{
	OXTCardnode *t_start = cards;
	while (!cards->card.IsValid())
	{
		cards = p_to_newer ? cards->prev() : cards->next();
		if (cards == t_start)
			return false;
	}
	return true;
}

bool OXTCardlist::gorel(int2 offset)
{
	if (cards == NULL)
		return false;
	bool t_to_newer = offset > 0;
	if (offset > 0)
		while(offset--)
			cards = cards->prev();
	else
		while(offset++)
			cards = cards->next();
	return stepoverdeleted(t_to_newer);
}

OXTCard *OXTCardlist::getrel(int2 offset)
{
	if (cards == NULL)
		return NULL;
	// (It stays where it is)
	OXTCardnode *t_current = cards;
	bool t_to_newer = offset > 0;
	if (offset > 0)
		while(offset--)
			cards = cards->prev();
	else
		while(offset++)
			cards = cards->next();
	OXTCard *t_card = stepoverdeleted(t_to_newer) ? cards->card.Get() : nullptr;
	cards = t_current;
	return t_card;
}

bool OXTCardlist::godirect(bool start)
{
	if (cards == NULL)
		return false;
	if (start)
		cards = first;
	else
		cards = first->next();
	return stepoverdeleted(start);
}

void OXTCardlist::pushcard(OXTCard *card)
{
	if (card == NULL)
		return;
	OXTCardnode *nptr = new (nothrow) OXTCardnode;
	nptr->card = card;
	nptr->insertto(cards);
}

OXTCard *OXTCardlist::popcard()
{
	while (cards != NULL)
	{
		OXTCardnode *tptr = cards->remove
		                   (cards);
		OXTCard *card = tptr->card.IsValid() ? tptr->card.Get() : nil;
		delete tptr;
		if (card != nil)
			return card;
	}

	// Nothing was pushed: pop goes to the Home card, the current card of the
	// home stack, as documented. There may be no home stack, or it may have
	// no current card: return nil then, so that the callers throw an error
	// instead of dereferencing a null card.
	OXTStack *t_home;
	t_home = OXTdispatcher -> gethome();
	if (t_home == nil)
		return nil;
	return t_home -> getcurcard();
}

////////////////////////////////////////////////////////////////////////////////

void OXTRecentCardsInitialize(void)
{
	s_recent_cards = OXTRecentCardsState();
}

void OXTRecentCardsFinalize(void)
{
	OXTRecentCardsForgetAll();
}

void OXTRecentCardsForgetAll(void)
{
	s_recent_cards . recent . clear();
	s_recent_cards . pushed . clear();
}

void OXTRecentCardsForgetCard(OXTCard *p_card)
{
	s_recent_cards . recent . deletecard(p_card);
	s_recent_cards . pushed . deletecard(p_card);
}

void OXTRecentCardsForgetStack(OXTStack *p_stack)
{
	s_recent_cards . recent . deletestack(p_stack);
	s_recent_cards . pushed . deletestack(p_stack);
}

////////////////////////////////////////////////////////////////////////////////

void OXTRecentCardsAdd(OXTCard *p_card)
{
	s_recent_cards . recent . addcard(p_card);
}

bool OXTRecentCardsIsLocked(void)
{
	return s_recent_cards . locked;
}

void OXTRecentCardsSetLocked(bool p_locked)
{
	s_recent_cards . locked = p_locked;
}

bool OXTRecentCardsCopyList(OXTExecContext& ctxt, OXTStack *p_stack, Properties p_which, OXTStringRef& r_list)
{
	return s_recent_cards . recent . GetRecent(ctxt, p_stack, p_which, r_list);
}

OXTCard *OXTRecentCardsGetPrevious(void)
{
	return s_recent_cards . recent . getrel(-1);
}

bool OXTRecentCardsMove(int2 p_offset)
{
	return s_recent_cards . recent . gorel(p_offset);
}

bool OXTRecentCardsMoveToEnd(bool p_start)
{
	return s_recent_cards . recent . godirect(p_start);
}

OXTCard *OXTRecentCardsGetCurrent(void)
{
	return s_recent_cards . recent . getcurrent();
}

////////////////////////////////////////////////////////////////////////////////

void OXTPushedCardsPush(OXTCard *p_card)
{
	s_recent_cards . pushed . pushcard(p_card);
}

OXTCard *OXTPushedCardsPop(void)
{
	return s_recent_cards . pushed . popcard();
}
