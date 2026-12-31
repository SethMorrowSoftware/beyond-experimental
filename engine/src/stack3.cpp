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
   Seth Morrow (2026), Emily-Elizabeth Howard (2026) and Tom Perry (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "filedefs.h"
#include "mcio.h"


#include "exec.h"
#include "stack.h"
#include "dispatch.h"
#include "card.h"
#include "objptr.h"
#include "mccontrol.h"
#include "image.h"
#include "field.h"
#include "button.h"
#include "group.h"
#include "graphic.h"
#include "player.h"
#include "eps.h"
#include "scrolbar.h"
#include "magnify.h"
#include "cpalette.h"
#include "stacklst.h"
#include "cardlst.h"
#include "sellst.h"
#include "visual.h"
#include "chunk.h"
#include "mcerror.h"
#include "util.h"
#include "date.h"
#include "mode.h"
#include "redraw.h"
#include "font.h"
#include "variable.h"
#include "widget.h"

#include "globals.h"
#include "messagepath.h"
#include "scriptresult.h"
#include "currentstacks.h"
#include "lockmessages.h"
#include "inputstate.h"
#include "templateobjects.h"
#include "mctheme.h"
#include "license.h"
#include "stacksecurity.h"
#include "exec.h"

#include "exec.h"
#include "graphics_util.h"

#include "interface-settings.h"

// I don't think this gets called from anywhere...
Exec_stat MCStack::resubstack(MCStringRef p_data)
{
	Boolean iserror = False;
	MCAutoStringRef t_error;
	
	// MW-2012-09-07: [[ Bug 10372 ]] Record the old stack of substackedness so we
	//   can work out later whether we need to extraopen/close.
	bool t_had_substacks;
	t_had_substacks = substacks != nil;
	
	MCStack *oldsubs = substacks;
	substacks = NULL;
	
	MCAutoArrayRef t_array;
	/* UNCHECKED */ MCStringSplit(p_data, MCSTR("\n"), nil, kMCStringOptionCompareExact, &t_array);
	uindex_t t_count;
	t_count = MCArrayGetCount(*t_array);
	for (uindex_t i = 0; i < t_count; i++)
	{
		MCValueRef t_val;
        /* UNCHECKED */ MCArrayFetchValueAtIndex(*t_array, i + 1, t_val);
		
		// If tsub is one of the existing substacks of the stack, it is set to
		// non-null, as it needs to be removed.
		MCStack *tsub = oldsubs;
		if (tsub != NULL)
		{
			// If t_val doesn't exist as a name, it can't exist as a substack name.
			// t_val is always a stringref (fetched from an MCSplitString array)
			MCNameRef t_name;
			t_name = MCNameLookupCaseless((MCStringRef)t_val);
		
			if (t_name != nil)
				while (tsub -> hasname(t_name))
				{
					tsub = (MCStack *)tsub->nptr;
					if (tsub == oldsubs)
					{
						tsub = NULL;
						break;
					}
				}
		}
		
		// OK-2008-04-10 : Added parameters to mainstackChanged message
		Boolean t_was_mainstack;
		if (tsub == NULL)
		{
			MCNewAutoNameRef t_name;
			/* UNCHECKED */ MCNameCreate((MCStringRef)t_val, &t_name);
			MCStack *toclone = MCdispatcher -> findstackname(*t_name);
			t_was_mainstack = MCdispatcher -> ismainstack(toclone);	
			
			if (toclone != NULL)
			/* UNCHECKED */ MCStackSecurityCopyStack(toclone, tsub);
		}
		else
		{
			// If we are here then it means tsub was found in the current list of
			// substacks of this stack.
			t_was_mainstack = False;
			
			tsub -> remove(oldsubs);
		}
		
		if (tsub != NULL)
		{
			MCObject *t_old_mainstack;
			if (t_was_mainstack)
				t_old_mainstack = tsub;
			else
				t_old_mainstack = tsub -> getparent();
			
			tsub->appendto(substacks);
			tsub->parent = this;
			tsub->message_with_valueref_args(MCM_main_stack_changed, t_old_mainstack -> getname(), getname());
		}
		else
		{
			iserror = True;
			t_error = ((MCStringRef)t_val);
		}
	}
	
	while (oldsubs != NULL)
	{
		MCStack *dsub = (MCStack *)oldsubs->remove(oldsubs);
		delete dsub;
	}

	// MW-2012-09-07: [[ Bug 10372 ]] Make sure we sync the appropriate extraopen/close with
	//   the updated substackness of this stack.
	if (t_had_substacks && substacks == NULL)
		extraclose(true);
	else if (!t_had_substacks && substacks != NULL)
		extraopen(true);

	// MW-2011-08-17: [[ Redraw ]] This seems a little extreme, but leave as is
	//   for now.
	MCRedrawDirtyScreen();

	if (iserror)
	{
		MCeerror->add(EE_STACK_BADSUBSTACK, 0, 0, *t_error);
		return ES_ERROR;
	}

	return ES_NORMAL;
}


Exec_stat MCStack::setcard(MCCard *card, Boolean recent, Boolean dynamic)
{
	// (A handler of the caller's messages may have deleted the card)
	if (state & CS_IGNORE_CLOSE || card->isdeleted())
		return ES_NORMAL;
	Boolean wasfocused = False;
	Boolean abort = False;

	if (editing != NULL && card != curcard)
		leaveedit();
	if (!opened)
	{
		curcard = card;
		m_own_card = nil;
		return ES_NORMAL;
	}

	// MW-2011-09-13: [[ Effects ]] If the screen isn't locked and we want an effect then
	//   take a snapshot.
	if (!MCRedrawIsScreenLocked() && MCEffectsAreWaiting())
		snapshotwindow(curcard -> getrect());
	
	// MW-2011-09-14: [[ Redraw ]] We lock the screen between before closeCard and until
	//   after preOpenCard.
	MCRedrawLockScreen();
    
	MCCard *oldcard = curcard;
	bool oldlock = MCMessagesAreLocked();

	// A handler of the messages below may delete the stack or one of the cards
	MCObjectKeeper t_keeper(this);
	t_keeper.keep(oldcard);
	t_keeper.keep(card);
	if (card != oldcard)
	{
		MCField::forgetfound();
		
		if (MCInputGetMouseStack() == this)
			curcard->munfocus();
		if (state & CS_KFOCUSED)
		{
			wasfocused = True;
			curcard->kunfocus();
		}

		// An error in one of these keeps the stack at its card. But a card that is
		// being deleted goes (MCCard::del): it stayed the current card of the stack
		// after it was gone, and that ended the engine.
		bool t_can_stay;
		t_can_stay = !oldcard->getstate(CS_NO_MESSAGES);

		// MW-2008-10-31: [[ ParentScripts ]] Send closeControl appropriately
		if ((MCObjectDeletion::sends(oldcard, MCM_close_control)
					&& curcard -> closecontrols() == ES_ERROR && t_can_stay)
				|| curcard != oldcard || !opened
				|| curcard->message(MCM_close_card) == ES_ERROR
		        || curcard != oldcard || !opened
				|| (MCObjectDeletion::sends(oldcard, MCM_close_background)
					&& curcard -> closebackgrounds(card) == ES_ERROR && t_can_stay)
		        || curcard != oldcard || !opened
				|| card->isdeleted())
		{
			// MW-2011-09-14: [[ Redraw ]] Unlock the screen.
			MCRedrawUnlockScreen();

			if (curcard != oldcard || !opened || card->isdeleted())
				return ES_NORMAL;
			else
				return ES_ERROR;
		}

		if (dynamic && flags & F_DYNAMIC_PATHS)
			MCMessagePathSetDynamicCard(card);
		
		MCscreen->cancelmessageobject(curcard, MCM_idle);
		uint2 oldscroll = getscroll();
		// OXT-Beyond: (the open one, when the stack was only looking at oldcard.
		// It can be the very card that the stack goes to)
		MCCard *t_open_card = getowncard();
		m_own_card = nil;
		curcard = card;

		// MW-2012-02-01: [[ Bug 9966 ]] Make sure we open the new card *then* close
		//   the old card. This prevents any shared groups being closed then opened
		//   again - in particular, players will keep playing.
		if (t_open_card != card)
			curcard->open();
		
        
		// Commit any in-progress paint edit before closing the old card.
		// Without this, the mutable image rep is never serialised: the painted
		// image object exists on the card but its bitmap data is lost when the
		// stack is saved and reloaded (or when the card is revisited).
		if (MCImage *t_edited = MCImage::getedited())
			t_edited->finishediting();

		// MW-2011-11-23: [[ Bug ]] Close the old card here to ensure no players
		//   linger longer than they should.
		if (t_open_card != card)
			t_open_card -> close();
		
		// (A handler of its last messages may have deleted the stack)
		if (isdeleted())
		{
			MCRedrawUnlockScreen();
			return ES_NORMAL;
		}

		// MW-2011-09-12: [[ MacScroll ]] Use 'getnextscroll()' to see if anything needs
		//   changing on that score.
		if (oldscroll != getnextscroll(false))
		{
			setgeom();
			updatemenubar();
		}
		
		updatecardsize();

		// MW-2008-10-31: [[ ParentScripts ]] Send preOpenControl appropriately
        bool t_error;
        t_error = false;
        
        if (!t_error)
            t_error = curcard -> openbackgrounds(true, oldcard) == ES_ERROR || curcard != card || !opened;

        if (!t_error)
        {
#ifdef FEATURE_PLATFORM_PLAYER
            // PM-2014-10-13: [[ Bug 13569 ]] Detach all players before any messages are sent
            MCPlayer::DetachPlayers(this);
#endif
                
            t_error = curcard->message(MCM_preopen_card) == ES_ERROR || curcard != card || !opened;
        }
        
        if (!t_error)
        {
            t_error = curcard -> opencontrols(true) == ES_ERROR || curcard != card || !opened;
#ifdef FEATURE_PLATFORM_PLAYER
            // PM-2014-10-13: [[ Bug 13569 ]] after any messages are sent, attach all players previously detached
             MCPlayer::AttachPlayers(this);
#endif
        }
        
        if (t_error)
		{
			// MW-2011-08-18: [[ Redraw ]] Use global screen lock
			MCRedrawUnlockScreen();
			if (curcard != card)
				return ES_NORMAL;
			else
			{
				// MW-2011-08-17: [[ Redraw ]] Tell the stack to dirty all of itself.
				dirtyall();
				dirtywindowname();
				return ES_ERROR;
			}
		}
        
		MCMessagesSetLocked(true);

		if (mode == WM_TOP_LEVEL || mode == WM_TOP_LEVEL_LOCKED)
		{
			dirtywindowname();

			// MW-2007-09-11: [[ Bug 5139 ]] Don't add activity to recent cards if the stack is an
			//   IDE stack.
			if (recent && !m_is_ide_stack)
				MCRecentCardsAdd(curcard);
		}

		// MW-2011-08-17: [[ Redraw ]] Tell the stack to dirty all of itself.
        dirtyall();
	}
	
	// MW-2011-09-14: [[ Redraw ]] Unlock the screen so the effect stuff has a chance
	//   to run.
	MCRedrawUnlockScreen();

	// MW-2011-08-18: [[ Redraw ]] Update to use redraw.
	if (MCRedrawIsScreenLocked())
	{
		MCEffectsForget();

		if (card != oldcard)
		{
			MCMessagesSetLocked(oldlock);
 
			// MW-2008-10-31: [[ ParentScripts ]] Send openControl appropriately
			if (curcard -> openbackgrounds(false, oldcard) == ES_ERROR
			        || curcard != card
			        || curcard->message(MCM_open_card) == ES_ERROR
					|| curcard != card
					|| curcard -> opencontrols(false) == ES_ERROR
					|| isdeleted())
			{

				if (curcard != card || isdeleted())
					return ES_NORMAL;
				else
					return ES_ERROR;
			}
 
            if (wasfocused)
				curcard->kfocus();
			if (MCInputGetMouseStack() == this && !mfocus(MCInputGetMouseX(), MCInputGetMouseY()))
				curcard->message(MCM_mouse_enter);
		}
		return ES_NORMAL;
	}
	else
		effectrect(curcard->getrect(), abort);

	MCMessagesSetLocked(oldlock);
	if (oldcard != NULL && oldcard != curcard)
	{
		// MW-2008-10-31: [[ ParentScripts ]] Send openControl appropriately
		if (abort
				|| curcard -> openbackgrounds(false, oldcard) == ES_ERROR
		        || curcard != card || !opened
		        || curcard->message(MCM_open_card) == ES_ERROR
		        || curcard != card || !opened
				|| curcard -> opencontrols(false) == ES_ERROR
				|| curcard != card || !opened)
		{
			if (curcard != card || !opened)
				return ES_NORMAL;
			else
				return ES_ERROR;
		}
   		
		if (wasfocused)
			kfocus();
		if (MCInputGetMouseStack() == this && !mfocus(MCInputGetMouseX(), MCInputGetMouseY()))
			curcard->message(MCM_mouse_enter);
	}
    
	return ES_NORMAL;
}


MCStack *MCStack::findstackfile(MCNameRef p_name)
{
	MCAutoStringRef t_fname;
	getstackfile(MCNameGetString(p_name), &t_fname);
	if (!MCStringIsEmpty(*t_fname))
	{
		MCU_watchcursor(getstack(), False);
		MCStack *tstk;
		if (MCdispatcher->loadfile(*t_fname, tstk) == IO_NORMAL)
		{
			MCStack *stackptr = tstk->findsubstackname(p_name);
			
			// MW-2007-12-17: [[ Bug 266 ]] The watch cursor must be reset before we
			//   return back to the caller.
			MCU_unwatchcursor(getstack(), False);
			
			if (stackptr == NULL)
				return tstk;
			
			return stackptr;
		}
		
		// MW-2007-12-17: [[ Bug 266 ]] The watch cursor must be reset before we
		//   return back to the caller.
		MCU_unwatchcursor(getstack(), False);
	}
	return NULL;
}

MCStack *MCStack::findstackname(MCNameRef p_name)
{
	MCStack *foundstk;
	if ((foundstk = findsubstackname(p_name)) != NULL)
		return foundstk;
	else
		return MCdispatcher->findstackname(p_name);
}

MCStack *MCStack::findstackname_string(MCStringRef p_string)
{
	MCNewAutoNameRef t_name;
	/* UNCHECKED */ MCNameCreate(p_string, &t_name);
	return findstackname(*t_name);
}

MCStack *MCStack::findsubstackname(MCNameRef p_name)
{
	if (findname(CT_STACK, p_name) != nil)
		return this;
    
	MCStack *sptr = this;
	uint2 num = 0;
	if (!MCdispatcher->ismainstack(this) && !MCU_stoui2(MCNameGetString(p_name), num))
		sptr = parent->getstack();
	if (sptr->substacks != NULL)
	{
		MCStack *tptr = sptr->substacks;
		if (MCU_stoui2(MCNameGetString(p_name), num))
		{
			while (--num)
			{
				tptr = (MCStack *)tptr->next();
				if (tptr == sptr->substacks)
					return NULL;
			}
			return tptr;
		}
		else
			do
			{
				if (tptr->findname(CT_STACK, p_name) != NULL)
					return tptr;
				tptr = (MCStack *)tptr->next();
			}
        while (tptr != sptr->substacks);
	}
	return NULL;
}

MCStack *MCStack::findstackid(uint4 fid)
{
	if (fid == 0)
		return NULL;
	MCStack *foundstk;
	if ((foundstk = findsubstackid(fid)) != NULL)
		return foundstk;
	else
		return MCdispatcher->findstackid(fid);
}

MCStack *MCStack::findsubstackid(uint4 fid)
{
	if (fid == 0)
		return NULL;
	if (altid == fid)
		return this;

	MCStack *sptr = this;
	if (!MCdispatcher->ismainstack(this))
		sptr = parent->getstack();
	if (substacks != NULL)
	{
		MCStack *tptr = sptr->substacks;
		do
		{
			if (tptr->altid == fid)
				return tptr;
			tptr = (MCStack *)tptr->next();
		}
		while (tptr != sptr->substacks);
	}
	return NULL;
}

MCObject *MCStack::getobjname(Chunk_term type, MCNameRef p_name)
{
	MCObject *optr = NULL;
	uint4 iid;
	if (MCU_stoui4(MCNameGetString(p_name), iid))
	{
		optr = getobjid(type, iid);
		if (optr != NULL)
			return optr;
	}
	if (type == CT_AUDIO_CLIP || type == CT_VIDEO_CLIP)
	{
		/* UNCHECKED */ getAVname(type, p_name, optr);
	}
	else
	{
		optr = getcontrolname(type, p_name);
	}
	if (optr != NULL)
		return optr;
	if ((optr = getsubstackobjname(type, p_name)) != NULL)
		return optr;
	else
		return MCdispatcher->getobjname(type, p_name);
}

void MCStack::enter()
{
	setcursor(getcursor(), False);
	curcard->message(MCM_mouse_enter);
}

void MCStack::flip(uint2 count)
{
	if (count)
	{
		MCCard *cptr = curcard;
		uint4 oldstate = state;
		state &= ~CS_MARKED;
		while (count)
		{
			cptr = (MCCard *)cptr->next();
			if (cptr->countme(0, (oldstate & CS_MARKED) != 0))
			{
				setcard(cptr, True, False);
				count--;
			}
			if (MCscreen->abortkey())
			{
				MCeerror->add(EE_REPEAT_ABORT, 0, 0);
				state = oldstate;
				return;
			}
		}
		state = oldstate;
	}
	// OXT-Beyond: a count of 0 shows no card. "show 0 cards" asks for it, and
	// so do "show -1 cards" (the number -1 is 0 cards), "show 65536 cards"
	// (count has 16 bits), an empty count and "show marked cards" with no
	// card marked. This called abort() for it, as a case that "shouldn't be
	// reached anymore" (MW-2011-08-17: [[ Redraw ]]), which ended the engine
	// (openxtalk.org p=25427)
}

// OXT-Beyond: "sort cards by", "mark cards where" and "find" look at one card
//   of a stack after the other as if the stack was at it: "this card" is that
//   card then, and "field 1" its field. What they look for can come from a
//   function of the script, and that can delete cards or make some, go to
//   another card, or close or delete the stack. So this goes through the cards
//   that there were at the beginning, leaves out those that are gone, and has
//   the stack at its own card again at the end.
class MCStackCardsWalk
{
public:
	MCStackCardsWalk(MCStack *p_stack, MCCard *p_first)
		: m_stack(p_stack), m_keeper(p_stack), m_own_card(p_stack -> curcard),
		  m_is_inner(p_stack -> m_own_card != nil), m_editing(p_stack -> editing),
		  m_next(0), m_is_finished(false)
	{
		if (p_first == nil)
			return;
		MCCard *t_card = p_first;
		do
		{
			m_cards . emplace_back(t_card);
			t_card = t_card -> next();
		}
		while (t_card != p_first);
	}

	~MCStackCardsWalk(void)
	{
		Finish();
	}

	// Look at the next card. False when there is none, or no stack any more.
	bool Next(void)
	{
		while (!m_stack -> isdeleted() && m_next < m_cards . size())
			if (m_cards[m_next++] . IsValid())
			{
				m_stack -> lookatcard(m_cards[m_next - 1] . Get());
				return true;
			}
		return false;
	}

	// The number of the card that is looked at, and the card with a number: nil
	// when it is gone.
	uindex_t GetNumber(void) const
	{
		return m_next - 1;
	}

	MCCard *GetCard(uindex_t p_number) const
	{
		if (m_stack -> isdeleted() || !m_cards[p_number] . IsValid())
			return nil;
		return m_cards[p_number] . Get();
	}

	// Whether the stack has another card now than at the beginning.
	bool IsAway(void) const
	{
		return !m_own_card . IsValid() || m_stack -> curcard != m_own_card . Get();
	}

	// Have the stack at its own card again.
	void Finish(void);

private:
	MCStackCardsWalk(const MCStackCardsWalk&);
	MCStackCardsWalk& operator = (const MCStackCardsWalk&);

	MCStack *m_stack;
	MCObjectKeeper m_keeper;
	MCCardHandle m_own_card;
	bool m_is_inner;
	MCGroup *m_editing;
	std::vector<MCCardHandle> m_cards;
	uindex_t m_next;
	bool m_is_finished;
};

void MCStackCardsWalk::Finish(void)
{
	if (m_is_finished)
		return;
	m_is_finished = true;

	// (A card that is gone, or was put away when a group began to be edited, is
	// not one to go back to)
	if (m_stack -> isdeleted())
		return;
	if (!m_own_card . IsValid() || m_stack -> editing != m_editing)
	{
		m_stack -> stoplooking();
		return;
	}

	// The function that began another walk is still looking at this card
	if (m_is_inner)
	{
		m_stack -> lookatcard(m_own_card . Get());
		return;
	}

	// When a function went to another card, the stack comes back without a message
	MCCard *t_open_card = m_stack -> getowncard();
	m_stack -> curcard = m_own_card . Get();
	m_stack -> m_own_card = nil;
	if (!m_stack -> opened || t_open_card == m_stack -> curcard)
		return;
	m_stack -> curcard -> open();
	t_open_card -> close();
	if (m_stack -> isdeleted())
		return;
	m_stack -> updatecardsize();
	m_stack -> dirtyall();
	m_stack -> dirtywindowname();
}

bool MCStack::sort(MCExecContext &ctxt, Sort_type dir, Sort_type form,
                        MCExpression *by, Boolean marked)
{
	if (by == NULL)
		return false;
	// OXT-Beyond: (the templateStack has no cards, and this never ended)
	if (cards == NULL)
		return false;
	leaveedit();

	MCDefaultStackBefore t_default_before;
	MCDefaultStackSet(this);
	MCStackCardsWalk t_walk(this, curcard);
	MCAutoArrayZeroedNonPod<MCSortnode> items;
	uint4 nitems = 0;
    
    extern void MCStringsSortAddItem(MCExecContext &ctxt, MCSortnode *items, uint4 &nitems, int form, MCValueRef p_input, MCExpression *by, MCErrorKeyCapture *p_capture);
    extern void MCStringsSort(MCSortnode *p_items, uint4 nitems, Sort_type p_dir, Sort_type p_form, MCStringOptions p_options);
    
	{
		MCErrorsLocked t_locked;
		while (t_walk.Next())
		{
			// OXT-Beyond: (the number of the card, as it can be deleted meanwhile)
			items.Extend(nitems + 1);
			items[nitems].data = (void *)(uintptr_t)t_walk.GetNumber();

            if (!marked || curcard->getmark())
            {
                MCStringsSortAddItem(ctxt, items . Ptr(), nitems, form, nil, by, nil);

                // OXT-Beyond: an error for this card (it has no such field) is not one
                //   for the next. It stayed, so all cards after it counted as empty.
                ctxt . IgnoreLastError();
            }
            else
            {
                if (form == ST_DATETIME || form == ST_NUMERIC)
                    /* UNCHECKED */ MCNumberCreateWithReal(-MAXREAL8, items[nitems].nvalue);
                else if (form == ST_BINARY)
                    items[nitems] . dvalue = MCValueRetain(kMCEmptyData);
                else
                    items[nitems] . svalue = MCValueRetain(kMCEmptyString);
                // AL-2014-05-20: [[ Bug 12457 ]] Increment items when 'default' item is added
                nitems++;
            }
		}
	}
	t_walk.Finish();
	leaveedit();
	
	// OXT-Beyond: (a function has deleted the stack, or the one from before)
	t_default_before.giveback();
	if (isdeleted())
		return false;
	
	if (nitems > 1)
		MCStringsSort(items . Ptr(), nitems, dir, form, ctxt . GetStringComparisonType());
	MCCard *newcards = NULL;
	uint4 i;
	for (i = 0 ; i < nitems ; i++)
	{
		MCCard *cptr = t_walk.GetCard((uindex_t)(uintptr_t)items[i].data);
		if (cptr == nil)
			continue;
		cptr->remove(cards);
		cptr->appendto(newcards);
	}
	// OXT-Beyond: (those that a function has made meanwhile stay behind them)
	while (cards != NULL)
		cards->remove(cards)->appendto(newcards);
	cards = newcards;
	setcard(cards, True, False);
	dirtywindowname();
    
    // SN-2014-03-21: [[ Bug 11953 ]] sort card of stack crashes
    // This function must discard a bad target expression error, since a -MAXREAL8/empty string  is provided in that case
    ctxt . IgnoreLastError();
	return true;
}

void MCStack::breakstring(MCStringRef source, MCStringRef*& dest, uindex_t &nstrings, Find_mode fmode)
{
    MCAutoArray<MCStringRef> t_strings;
    nstrings = 0;
	switch (fmode)
	{
	case FM_NORMAL:
	case FM_CHARACTERS:
	case FM_WORD:
        {
			// MW-2007-07-05: [[ Bug 110 ]] - Break string only breaks at spaces, rather than space charaters 
			uint4 l;
            l = 0;
            uint4 remaining_chars;
            remaining_chars = MCStringGetLength(source);
			MCU_skip_spaces(source, l);
            remaining_chars -= l;
            uindex_t t_word_start;
            t_word_start = l;
            
			while(remaining_chars > 0)
			{
				while(remaining_chars > 0 && !MCUnicodeIsWhitespace(MCStringGetCharAtIndex(source, l)))
                {
					l++;
                    remaining_chars--;
                }
                
                MCStringRef t_word;
                uindex_t t_word_length;
                t_word_length = l - t_word_start;
                nstrings++;
                /* UNCHECKED */ MCStringCopySubstring(source, MCRangeMake(t_word_start, t_word_length), t_word);
				t_strings . Push(t_word);
        
                uindex_t t_space_start, t_spaces_length;
                t_space_start = l;
				MCU_skip_spaces(source, l);
                t_word_start = l;
                t_spaces_length = t_word_start - t_space_start;
                remaining_chars -= t_spaces_length;
			}
		}
		break;
	case FM_STRING:
	case FM_WHOLE:
	default:
        nstrings = 0;
		break;
    }

    if (nstrings == 0)
        t_strings . Push(MCValueRetain(source));

    t_strings . Take(dest, nstrings);
}

Boolean MCStack::findone(MCExecContext &ctxt, Find_mode fmode,
                         MCStringRef *strings, uint2 nstrings,
                         MCChunk *field, Boolean firstcard)
{
	Boolean firstword = True;
	uint2 i = 0;
	if (field != NULL)
	{
		MCObject *optr;
		uint4 parid;
		MCErrorsLocked t_locked;
		// IM-2016-11-15: [[ Bug 14080 ]] Create new execcontext so errors in getobj don't affect subsequent evaluations
		MCExecContext t_context(ctxt);
		if (field->getobj(t_context, optr, parid, True) && !isdeleted())
		{
			// IM-2016-11-14: [[ Bug 18666 ]] If the resolved object is not on the current card then don't search it.
			if (parid != 0 && parid != curcard->getid())
				return False;
			
			if (optr->gettype() == CT_FIELD)
			{
				MCField *searchfield = (MCField *)optr;
				while (i < nstrings)
					if (!searchfield->find(t_context, curcard->getid(), fmode, strings[i], firstword))
						return False;
					else
					{
						firstword = False;
						i++;
					}
				return True;
			}
		}
		return False;
	}
	else
	{
		while (i < nstrings)
			if (!curcard->find(ctxt, fmode, strings[i], firstcard, firstword))
				return False;
			else
			{
				firstword = False;
				i++;
			}
		return True;
	}
}

void MCStack::find(MCExecContext &ctxt, Find_mode fmode,
                   MCStringRef tofind, MCChunk *field)
{
	MCStringRef *strings = NULL;
	uindex_t nstrings;
	breakstring(tofind, strings, nstrings, fmode);
	MCFieldHandle oldfound(MCField::getfound());
	Boolean firstcard = oldfound.IsValid();
	
	// A handler of the messages about the cards may delete the stack
	MCObjectKeeper t_keeper(this);
	MCStackCardsWalk t_walk(this, curcard);
	while (t_walk.Next())
	{
		if (findone(ctxt, fmode, strings, nstrings, field, firstcard))
		{
			for (uindex_t i = 0; i < nstrings; i++)
                MCValueRelease(strings[i]);
            // OXT-Beyond: breakstring's array is an MCAutoArray's (malloc)
            MCMemoryDeleteArray(strings);
            
			MCField *newfound = MCField::getfound();
			MCCard *newcard = curcard;
			t_keeper.keep(newcard);
			if (t_walk.IsAway())
			{
				MCFieldHandle t_found = MCField::takefound();
				t_walk.Finish();
				setcard(newcard, True, False);
				
				// The handlers of the messages about the cards may have deleted the field, or
				// gone to another card: then it is not found any more
				newfound = t_found.IsValid() ? t_found.Get() : nil;
				if (newfound != nil && opened && !newfound->getopened())
				{
					newfound->clearfound();
					newfound = nil;
				}
				if (newfound != nil)
					MCField::givebackfound(newfound);
			}
			// (A handler of scrollbarDrag may go to another card, and the stack stays there.
			// The card is not open when a function that "sort" or "mark" asks finds this.)
			t_walk.Finish();
			if (newfound != nil && newfound->getopened())
				newfound->centerfound();
			MCScriptResultClear();
			return;
		}
		firstcard = False;
		MCField::forgetfound();
		if (oldfound.IsValid())
			oldfound->clearfound();
		oldfound = nil;
	}
	t_walk.Finish();
	// MW-2011-08-17: [[ Redraw ]] Tell the stack to dirty all of itself.
	if (!isdeleted())
		dirtyall();
    for (int i = 0 ; i < nstrings ; i++)
        MCValueRelease(strings[i]);
	MCMemoryDeleteArray(strings);
	MCScriptResultSet(MCnotfoundstring);
}

void MCStack::markfind(MCExecContext &ctxt, Find_mode fmode,
                       MCStringRef tofind, MCChunk *field, Boolean mark)
{
	MCField::forgetfound();
	MCStringRef *strings = NULL;
	uindex_t nstrings;
	breakstring(tofind, strings, nstrings, fmode);
	MCStackCardsWalk t_walk(this, curcard);
	while (t_walk.Next())
		if (findone(ctxt, fmode, strings, nstrings, field, False))
		{
			MCField::forgetfound();
			curcard->setmark(mark);
		}
	t_walk.Finish();
    for (uint4 i = 0 ; i < nstrings ; i++)
        MCValueRelease(strings[i]);
	MCMemoryDeleteArray(strings);
	MCField::forgetfound();
}

void MCStack::mark(MCExecContext& ctxt, MCExpression *p_where, bool p_mark)
{
	if (p_where == nil)
	{
		MCCard *cptr = cards;
		do
		{
			cptr->setmark(p_mark);
			cptr = (MCCard *)cptr->next();
		}
		while (cptr != cards);
	}
	else
	{
		MCStackCardsWalk t_walk(this, cards);
		MCErrorsLocked t_locked;
		while (t_walk.Next())
		{
            MCAutoBooleanRef t_condition;
            if (ctxt . EvalExprAsBooleanRef(p_where, EE_MARK_BADSTRING, &t_condition))
			{
				MCCard *t_card = t_walk.GetCard(t_walk.GetNumber());
                if (*t_condition == kMCTrue && t_card != nil)
					t_card->setmark(p_mark);
			}
            else
            {
                // OXT-Beyond: an error for this card (it has no such field) is not
                //   one for the next. It stayed, so no card after it was marked.
                ctxt . IgnoreLastError();
            }
		}
		t_walk.Finish();
	}
}

