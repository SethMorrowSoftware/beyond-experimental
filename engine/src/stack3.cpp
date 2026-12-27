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
#include "aclip.h"
#include "vclip.h"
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

MCCard *MCStack::getcardid(uint4 inid)
{
	// MW-2012-10-10: [[ IdCache ]] First check for the object in the cache.
	MCObject *t_object;
	t_object = findobjectbyid(inid);
	if (t_object != nil && t_object -> gettype() == CT_CARD)
		return (MCCard *)t_object;
	
	MCCard *cptr;
	cptr = cards;
	do
	{
		if (cptr->getid() == inid)
		{
			// MW-2012-10-10: [[ IdCache ]] Cache the found object.
			cacheobjectbyid(cptr);
			return cptr;
		}
		cptr = (MCCard *)cptr->next();
	}
	while (cptr != cards);

	// (While a group is edited, the other cards wait in the saved list)
	if (editing != NULL && savecards != NULL)
		return findcardbyid(inid);
	return NULL;
}

// OK-2009-03-12: [[Bug 7787]] - Temporary fix. This method is the same as getcardid() except
// that it searches the savecards member, enabling cards to be found in edit group mode.
MCCard *MCStack::findcardbyid(uint4 p_id)
{
	MCCard *t_cards;
	if (editing == NULL)
		t_cards = cards;
	else
		t_cards = savecards;

	MCCard *t_card;
	t_card = t_cards;

	do
	{
		if (t_card -> getid() == p_id)
			return t_card;

		t_card = (MCCard *)t_card -> next();
	}
	while (t_card != t_cards);

	return NULL;
}


MCControl *MCStack::getcontrolid(Chunk_term type, uint4 inid, bool p_recurse)
{
	if (controls == NULL && (editing == NULL || savecontrols == NULL))
		return NULL;

	// MW-2012-10-10: [[ IdCache ]] Lookup the object in the cache.
	// (Also while a group with nothing in it is edited: a card finds a shared group that
	// relayer has put into another one in the cache alone)
	MCObject *t_object;
	t_object = findobjectbyid(inid);
	if (t_object != nil && ((type == CT_LAYER && t_object -> gettype() > CT_CARD) || t_object -> gettype() == type))
		return (MCControl *)t_object;

	if (controls != NULL)
	{
		MCControl *tobj = controls;
		do
		{
			MCControl *foundobj;
			if (p_recurse)
			{
				if (tobj -> gettype() == CT_GROUP)
				{
					MCGroup *t_group;
					t_group = (MCGroup *)tobj;
					foundobj = t_group -> findchildwithid(type, inid);
				}
				else
					foundobj = tobj -> findid(type, inid, False);
			}
			else
				foundobj = tobj->findid(type, inid, False);

			if (foundobj != NULL)
			{
				// MW-2012-10-10: [[ IdCache ]] Put the object in the id cache.
				cacheobjectbyid(foundobj);
				return foundobj;
			}

			tobj = (MCControl *)tobj->next();
		}
		while (tobj != controls);
	}
	if (editing != NULL && savecontrols != NULL)
	{
		MCControl *tobj = savecontrols;
		do
		{
			MCControl *foundobj = tobj->findid(type, inid, False);
			if (foundobj != NULL)
			{
				// MW-2012-10-10: [[ IdCache ]] Put the object in the id cache.
				cacheobjectbyid(foundobj);
				return foundobj;
			}
			tobj = (MCControl *)tobj->next();
		}
		while (tobj != savecontrols);
	}
	return NULL;
}

MCControl *MCStack::getcontrolname(Chunk_term type, MCNameRef p_name)
{
	if (controls == NULL)
		return NULL;
	MCControl *tobj = controls;
	do
	{
		MCControl *foundobj = tobj->findname(type, p_name);
		if (foundobj != NULL)
			return foundobj;
		tobj = (MCControl *)tobj->next();
	}
	while (tobj != controls);
	return NULL;
}

MCObject *MCStack::getAVid(Chunk_term type, uint4 inid)
{
	MCObject *objs;
	if (type == CT_AUDIO_CLIP)
		objs = aclips;
	else
		objs = vclips;
	if (objs == NULL)
		return NULL;
	MCObject *tobj = objs;
	do
	{
		if (tobj->getid() == inid)
			return tobj;
		tobj = tobj->next();
	}
	while (tobj != objs);
	return NULL;
}

bool MCStack::getAVname(Chunk_term type, MCNameRef p_name, MCObject*& r_object)
{
	MCObject *objs;
	if (type == CT_AUDIO_CLIP)
		objs = aclips;
	else
		objs = vclips;
	if (objs == NULL)
		return false;
	MCObject *tobj = objs;

    // AL-2014-05-27: [[ Bug 12530 ]] Expression for audio or video clip can be numerical
    uint2 t_num;
    if (MCU_stoui2(MCNameGetString(p_name), t_num))
    {
        --t_num;
        while (t_num--)
        {
            tobj = tobj->next();
            if (tobj == objs)
                return false;
        }
        r_object = tobj;
        return true;
    }
    
	do
	{
		if (MCU_matchname(p_name, type, tobj->getname()))
        {
			r_object = tobj;
            return true;
        }
		tobj = tobj->next();
	}
	while (tobj != objs);
	return false;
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

MCStack *MCStack::findstackwindowid(uintptr_t p_win_id)
{
	if (p_win_id == 0)
		return NULL;
	if (MCscreen->dtouint((Drawable)window) == p_win_id)
		return this;
	if (substacks != NULL)
	{
		MCStack *tptr = substacks;
		do
		{
			if (MCscreen->dtouint((Drawable)tptr->window) == p_win_id)
				return tptr;
			tptr = (MCStack *)tptr->next();
		}
		while (tptr != substacks);
	}
	return NULL;
}

void MCStack::translatecoords(MCStack *dest, int2 &x, int2 &y)
{
	// WEBREV
	// IM-2013-10-09: [[ FullscreenMode ]] Reimplement using MCStack::stacktogloballoc
	MCPoint t_loc;
	t_loc = MCPointMake(x, y);

	t_loc = stacktogloballoc(t_loc);
	t_loc = dest->globaltostackloc(t_loc);

	x = t_loc.x;
	y = t_loc.y;
}

uint4 MCStack::newid()
{
	return ++obj_id;
}

void MCStack::appendaclip(MCAudioClip *aptr)
{
	aptr->appendto(aclips);
	aptr->setid(newid());
	aptr->setparent(this);
    
    // AL-2014-11-27: [[ NewIdeMEssages ]] Send newAudioclip message
    aptr->message(MCM_new_audioclip);
}

void MCStack::removeaclip(MCAudioClip *aptr)
{
    // AL-2014-11-27: [[ NewIdeMEssages ]] Send deleteAudioclip message
    if (MCObjectDeletion::sends(aptr, MCM_delete_audioclip))
        aptr->message(MCM_delete_audioclip);
    // OXT-Beyond: (a handler of it may have deleted the clip)
    if (!aptr->isdeleted())
        aptr->remove(aclips);
}

void MCStack::appendvclip(MCVideoClip *vptr)
{
	vptr->appendto(vclips);
	vptr->setid(newid());
	vptr->setparent(this);
    
    // AL-2014-11-27: [[ NewIdeMEssages ]] Send newVideoclip message
    vptr->message(MCM_new_videoclip);
}

void MCStack::removevclip(MCVideoClip *vptr)
{
    // AL-2014-11-27: [[ NewIdeMEssages ]] Send deleteVideoclip message
    if (MCObjectDeletion::sends(vptr, MCM_delete_videoclip))
        vptr->message(MCM_delete_videoclip);
    // OXT-Beyond: (a handler of it may have deleted the clip)
    if (!vptr->isdeleted())
        vptr->remove(vclips);
}

void MCStack::appendcontrol(MCControl *optr)
{
	optr->appendto(controls);
}

// While a group is edited, the stack shows its controls, and the cards and what is on
// them wait in the saved lists

void MCStack::removecontrol(MCControl *optr)
{
	if (optr->gettype() == CT_GROUP)
	{
		// (A group that was ungrouped is not one of its controls any more; another
		// card that it was on may still name it)
		MCGroup *t_group = static_cast<MCGroup *>(optr);
		if (t_group->takefromungrouped())
			return;
		MCGroup *t_owner = t_group->isshared() ? getgroupwith(t_group) : nullptr;
		if (t_owner != nullptr)
		{
			t_owner->removecontrol(t_group, True);
			return;
		}
	}

	if (editing != NULL && optr == savecontrols)
		optr->remove(savecontrols);
	else
		optr->remove(controls);
}

static MCGroup *findgroupwith(MCControl *p_control, MCControl *p_list)
{
	if (p_list == NULL)
		return nullptr;
	MCControl *t_control = p_list;
	do
	{
		if (t_control->gettype() == CT_GROUP)
		{
			MCGroup *t_group = static_cast<MCGroup *>(t_control);
			MCControl *t_in = t_group->getfirstcontrol();
			if (t_in != NULL)
				do
				{
					if (t_in == p_control)
						return t_group;
					t_in = t_in->next();
				}
				while (t_in != t_group->getfirstcontrol());
			t_group = findgroupwith(p_control, t_group->getfirstcontrol());
			if (t_group != nullptr)
				return t_group;
		}
		t_control = t_control->next();
	}
	while (t_control != p_list);
	return nullptr;
}

MCGroup *MCStack::getgroupwith(MCControl *p_control)
{
	MCGroup *t_group = findgroupwith(p_control, controls);
	if (t_group == nullptr && editing != NULL)
		t_group = findgroupwith(p_control, savecontrols);
	return t_group;
}

bool MCStack::isingroup(MCObject *p_object, MCObject *p_group)
{
	MCObject *t_object = p_object;
	while (t_object != nullptr && t_object->gettype() >= CT_GROUP)
	{
		if (t_object == p_group)
			return true;
		MCGroup *t_owner = nullptr;
		if (t_object->gettype() == CT_GROUP && static_cast<MCGroup *>(t_object)->isshared())
			t_owner = getgroupwith(static_cast<MCGroup *>(t_object));
		t_object = t_owner != nullptr ? t_owner : t_object->getparent();
	}
	return false;
}

static bool isoncardsof(MCCard *p_cards, MCGroup *p_group)
{
	if (p_cards == NULL)
		return false;
	MCCard *cptr = p_cards;
	do
	{
		if (cptr->checkid(p_group->getid()))
			return true;
		cptr = cptr->next();
	}
	while (cptr != p_cards);
	return false;
}

bool MCStack::isoncards(MCGroup *p_group)
{
	return isoncardsof(cards, p_group) || (editing != NULL && isoncardsof(savecards, p_group));
}

static void removefromcardsof(MCCard *p_cards, MCGroup *p_group, MCCard *p_except)
{
	if (p_cards == NULL)
		return;
	MCCard *cptr = p_cards;
	do
	{
		if (cptr == p_except)
			;
		else if (cptr->getopened() && cptr->checkid(p_group->getid()))
		{
			// (It closes there. That takes the stack for its parent, and it may be in a group)
			MCObject *t_parent = p_group->getparent();
			cptr->removecontrol(p_group, False, True);
			if (t_parent != nil && t_parent != cptr)
				p_group->setparent(t_parent);
		}
		else
			cptr->removeid(p_group->getid());
		cptr = cptr->next();
	}
	while (cptr != p_cards);
}

void MCStack::removefromcards(MCGroup *p_group, MCCard *p_except)
{
	removefromcardsof(cards, p_group, p_except);
	if (editing != NULL)
		removefromcardsof(savecards, p_group, p_except);
}

void MCStack::removecontentsfromcards(MCGroup *p_group, MCCard *p_other)
{
	MCControl *t_controls = p_group->getfirstcontrol();
	if (t_controls == NULL)
		return;
	MCControl *t_control = t_controls;
	do
	{
		if (t_control->gettype() == CT_GROUP)
		{
			MCGroup *t_group = static_cast<MCGroup *>(t_control);
			if (t_group->isshared())
			{
				removefromcards(t_group);
				if (p_other != nullptr)
					p_other->removeid(t_group->getid());
			}
			removecontentsfromcards(t_group, p_other);
		}
		t_control = t_control->next();
	}
	while (t_control != t_controls);
}

void MCStack::appendcard(MCCard *cptr)
{
	cptr->setparent(this);
	if (cards == NULL)
		curcard = cards = cptr;
	else
	{
		curcard->append(cptr);
		setcard(cptr, True, False);
	}
	cptr->message(MCM_new_card);
}

void MCStack::lookatcard(MCCard *p_card)
{
	if (m_own_card == nil)
		m_own_card = curcard;
	curcard = p_card;
	if (curcard == m_own_card)
		m_own_card = nil;
}

void MCStack::stoplooking(void)
{
	curcard = getowncard();
	m_own_card = nil;
}

void MCStack::removecard(MCCard *cptr)
{
	// OXT-Beyond: (the card that the stack is at, while it looks at another one)
	if (m_own_card == cptr)
		stoplooking();

	// A handler of closeCard or deleteCard may have started to edit a group. While it is
	// edited the cards are the saved ones
	MCObjectKeeper t_keeper(this);
	stopeditof(cptr);
	if (cptr->isdeleted())
		return;
	if (state & CS_IGNORE_CLOSE)
	{
		// The stack is closing, and of its cards only the current one is open
		if (curcard == cptr)
			curcard = cptr->next();
		cptr->close();
		cptr->remove(editing != NULL ? savecards : cards);
		if (cards == NULL)
		{
			cards = curcard = MCTemplatesGetCard()->clone(False, False);
			cards->setparent(this);
		}
	}
	else
	{
		if (curcard == cptr)
			setcard(cptr->next(), True, False);
		// If there is no other, an empty one takes its place. When a handler
		// deletes that one, too, the next comes without a message.
		for (int i = 0; i < 2; i++)
		{
			// (One of preOpenCard may have gone back to it, or edit a group)
			stopeditof(cptr);
			if (curcard != cptr)
				break;
			MCCard *newcard = MCTemplatesGetCard()->clone(False, False);
			newcard->setparent(this);
			newcard->appendto(cards);
			if (i == 0)
				setcard(newcard, True, False);
			else
			{
				MCMessagesLocked t_locked;
				setcard(newcard, True, False);
			}
		}
		// (A handler may have deleted this one before)
		if (cptr->isdeleted())
			return;
		cptr->remove(editing != NULL ? savecards : cards);
		dirtywindowname();
	}
	MCRecentCardsForgetCard(cptr);
}

MCObject *MCStack::getsubstackobjid(Chunk_term type, uint4 inid)
{
	MCStack *sptr = this;
	MCObject *optr = NULL;
	if (!MCdispatcher->ismainstack(this))
		sptr = parent->getstack();
	if (type == CT_AUDIO_CLIP || type == CT_VIDEO_CLIP)
		optr = sptr->getAVid(type, inid);
	else
		optr = sptr->getcontrolid(type, inid);
	if (optr != NULL)
		return optr;
	if (sptr->substacks != NULL)
	{
		MCStack *tptr = sptr->substacks;
		do
		{
			if (type == CT_AUDIO_CLIP || type == CT_VIDEO_CLIP)
				optr = tptr->getAVid(type, inid);
			else
				optr = tptr->getcontrolid(type, inid);
			if (optr != NULL)
				return optr;
			tptr = (MCStack *)tptr->next();
		}
		while (tptr != sptr->substacks);
	}
	return NULL;
}

MCObject *MCStack::getobjid(Chunk_term type, uint4 inid)
{
	if (inid == 0)
		return NULL;
	MCObject *optr = NULL;
	if (type == CT_AUDIO_CLIP || type == CT_VIDEO_CLIP)
		optr = getAVid(type, inid);
	else
		optr = getcontrolid(type, inid);
	if (optr != NULL)
		return optr;
	if ((optr = getsubstackobjid(type, inid)) != NULL)
		return optr;
	else
		return MCdispatcher->getobjid(type, inid);
}

MCObject *MCStack::getsubstackobjname(Chunk_term type, MCNameRef p_name)
{
	MCStack *sptr = this;
	MCObject *optr = NULL;
	if (!MCdispatcher->ismainstack(this))
		sptr = parent->getstack();
	if (type == CT_AUDIO_CLIP || type == CT_VIDEO_CLIP)
	{
		/* UNCHECKED */ sptr->getAVname(type, p_name, optr);
	}
	else
		optr = sptr->getcontrolname(type, p_name);
	if (optr != NULL)
		return optr;
	if (sptr->substacks != NULL)
	{
		MCStack *tptr = sptr->substacks;
		do
		{
			if (type == CT_AUDIO_CLIP || type == CT_VIDEO_CLIP)
			{
				/* UNCHECKED */ tptr->getAVname(type, p_name, optr);
			}
			else
				optr = tptr->getcontrolname(type, p_name);
			if (optr != NULL)
				return optr;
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


void MCStack::createmenu(MCControl *nc, uint2 width, uint2 height)
{
	// MW-2014-03-12: [[ Bug 11914 ]] Mark the stack as an engine menu.
	m_is_menu = true;

	allowmessages(False);
	flags &= ~F_RESIZABLE;
	rect.width = minwidth = maxwidth = width;
	rect.height = minheight = maxheight = height;
	controls = nc;
	curcard = cards = MCTemplatesGetCard()->clone(False, False);
	curcard->allowmessages(False);
	curcard->setsprop(P_SHOW_BORDER, MCSTR(MCtruestring));
	setsprop(P_COLORS, kMCEmptyString);
	if (nc->gettype() == CT_FIELD && IsMacLFAM())
	{
		curcard->setsprop(P_BORDER_WIDTH, MCSTR("0"));
		uint2 i;
		MCObject *tparent = getparent();
#if defined(_MACOSX) /* OXT-TOM: macOS */
		if  (!tparent->getcindex(DI_BACK, i) && !tparent->getpindex(DI_BACK,i))
		{
			// tperry 7-12-2025 -- Use dark background for menu windows in dark mode
			// This fixes ComboBox popup menu white background in dark mode
#ifdef _MAC_DESKTOP
			extern bool MCPlatformGetSystemAppearanceIsDark(void);
			if (MCPlatformGetSystemAppearanceIsDark())
				setsprop(P_BACK_COLOR,  MCSTR("61,61,61"));  // Dark gray for dark mode
			else
#endif
				setsprop(P_BACK_COLOR,  MCSTR("255,255,255"));  // White for light mode
		}
#else /* OXT-TOM: Windows */
		if  (!tparent->getcindex(DI_BACK, i) && !tparent->getpindex(DI_BACK,i))
			setsprop(P_BACK_COLOR,  MCSTR("255,255,255"));
#endif /* OXT-TOM */
	}
	else
		if ((nc->gettype() == CT_FIELD && MCThemeGetLook() != LF_MOTIF)
		        || IsMacLF() || (MCThemeGetCurrent() && MCThemeGetCurrent()->getthemeid() == LF_NATIVEWIN))
		{
			curcard->setsprop(P_BORDER_WIDTH, MCSTR("1"));
			if (IsMacLF() || nc->gettype() == CT_FIELD || (MCThemeGetCurrent() && MCThemeGetCurrent()->getthemeid() == LF_NATIVEWIN))
				curcard->setsprop(P_3D, MCSTR(MCfalsestring));
		}
	
	if ( nc->gettype() != CT_FIELD && (MCThemeGetCurrent() && MCThemeGetCurrent()->getthemeid() == LF_NATIVEWIN))
	{
		uint2 i;
		MCObject *tparent = getparent();

		if  (!tparent->getcindex(DI_BACK, i) && !tparent->getpindex(DI_BACK,i))
        {
            MCAutoStringRef colorbuf;
            MCThemeGetCurrent()->getmenucolor(WCOLOR_BACK, &colorbuf);
			setsprop(P_BACK_COLOR, *colorbuf);
        }
		if  (!tparent->getcindex(DI_BORDER, i) && !tparent->getpindex(DI_BORDER,i))
        {
            MCAutoStringRef colorbuf;
            MCThemeGetCurrent()->getmenucolor(WCOLOR_BORDER, &colorbuf);
			setsprop(P_BORDER_COLOR, *colorbuf);
        }
		if  (!tparent->getcindex(DI_FORE, i) && !tparent->getpindex(DI_FORE,i))
        {
            MCAutoStringRef colorbuf;
            MCThemeGetCurrent()->getmenucolor(WCOLOR_TEXT, &colorbuf);
			setsprop(P_FORE_COLOR, *colorbuf);
        }
		if  (!tparent->getcindex( DI_HILITE, i) && !tparent->getpindex( DI_HILITE,i))
        {
            MCAutoStringRef colorbuf;
            MCThemeGetCurrent()->getmenucolor(WCOLOR_HILIGHT, &colorbuf);
			setsprop(P_HILITE_COLOR, *colorbuf);
        }
	}

	cards->setparent(this);
	updatecardsize();
	
	MCControl *cptr = nc;
	do
	{
		cptr->setid(newid());
		cptr->allowmessages(False);
		cards->newcontrol(cptr, False);
		cptr = (MCControl *)cptr->next();
	}
	while (cptr != nc);
}

void MCStack::menuset(uint2 button, uint2 defy)
{
	MCButton *bptr = (MCButton *)curcard->getnumberedchild(button, CT_BUTTON, CT_UNDEFINED);
	if (bptr == NULL)
	{
		lasty = defy;
		return;
	}
	MCRectangle trect = bptr->getrect();
	lasty = trect.y + (trect.height >> 1);
}

void MCStack::menumup(uint2 which, MCStringRef &r_string, uint2 &selline)
{
	// The original behaviour of this function interprets an empty string and
	// the null string as different things: the empty string means that the
	// function succeeded but there is no text while the null string indicates
	// that no menu handled the key event.
	r_string = nil;
	// IM-2014-08-06: [[ Bug 13059 ]] menumup() can be called on pop-up menu stacks
	// configured through menuname so remove check for m_is_menu
	{
        MCControl *focused = curcard->getmfocused();
        if (focused == NULL)
            focused = curcard->getkfocused();
        MCButton *bptr = (MCButton *)focused;
        if (focused != NULL && (focused->gettype() == CT_FIELD
                                || (focused->gettype() == CT_BUTTON
                                    && bptr->getmenumode() != WM_CASCADE)))
        {
            bool t_has_tags = bptr->getmenuhastags();
            
            MCExecContext ctxt(this, nil, nil);
            MCAutoStringRef t_label;
            MCStringRef t_name = nil;
            if (focused -> gettype() == CT_FIELD)
			/* UNCHECKED */ static_cast<MCField *>(focused) -> selectedtext(&t_label);
            else
                focused->getstringprop(ctxt, 0, P_LABEL, true, &t_label);
            t_name = MCNameGetString(focused->getname());
            if (!MCStringIsEmpty(t_name) && t_has_tags)
                r_string = MCValueRetain(t_name);
            else
                r_string = MCValueRetain(*t_label);
            
            /*		{
             // If the name exists, use it in preference to the label
             if (t_has_tags && !MCStringIsEqualTo(*t_label, t_name, kMCStringOptionCompareExact))
             r_string = MCValueRetain(t_name);
             else
             r_string = MCValueRetain(*t_label);
             }*/
            
            if (focused->gettype() == CT_FIELD)
            {
                MCField *f = (MCField *)focused;
                selline = f->hilitedline();
			}
			else
				curcard->count(CT_LAYER, CT_UNDEFINED, focused, selline, True);
		}
	}
	curcard->mup(which, false);
}


void MCStack::menukdown(MCStringRef p_string, KeySym key, MCStringRef &r_string, uint2 &selline)
{
	r_string = nil;
	// MW-2014-03-12: [[ Bug 11914 ]] Only do internal menu actions if this is an
	//   engine menu.
	if (m_is_menu)
	{
        MCControl *kfocused = curcard->getkfocused();
        if (kfocused != NULL)
        {
            // OK-2010-03-08: [[Bug 8650]] - Check its actually a button before casting,
            // with combo boxes on OS X this will be a field.
            if (kfocused ->gettype() == CT_BUTTON && ((MCButton*)kfocused)->getmenuhastags())
            {
                r_string = MCValueRetain(MCNameGetString(kfocused->getname()));
            }
            else
            {
                MCAutoStringRef t_string;
                MCExecContext ctxt(this, nil, nil);
                kfocused->getstringprop(ctxt, 0, P_LABEL, True, &t_string);
                r_string = MCValueRetain(*t_string);
                
			}
			curcard->count(CT_LAYER, CT_UNDEFINED, kfocused, selline, True);
        }
        
        curcard->kdown(p_string, key);
        curcard->kunfocus();
    }
	else
		curcard -> kdown(p_string, key);
}

void MCStack::findaccel(uint2 key, MCStringRef &r_pick, bool &r_disabled)
{
	if (controls != NULL)
	{
		MCButton *bptr = (MCButton *)controls;
		bool t_menuhastags = bptr->getmenuhastags();
		do
		{
			if (bptr->getaccelkey() == key && bptr->getaccelmods() == MCInputGetModifiers())
			{
				if (t_menuhastags)
					r_pick = MCValueRetain(MCNameGetString(bptr->getname()));
				else 
					r_pick = MCValueRetain(bptr->getlabeltext());
				r_disabled = bptr->isdisabled() == True;
				return;
			}
			if (bptr->getmenumode() == WM_CASCADE && bptr->getmenu() != NULL)
			{
				MCStringRef t_accel = nil;
				bptr->getmenu()->findaccel(key, t_accel, r_disabled);
				if (!MCStringIsEmpty(t_accel))
				{
					MCAutoStringRef t_label;
					/* UNCHECKED */ MCStringCreateMutable(0, &t_label);
					if (t_menuhastags)
						/* UNCHECKED */ MCStringAppend(*t_label, MCNameGetString(bptr->getname()));
					else
						/* UNCHECKED */ MCStringAppend(*t_label, bptr->getlabeltext());
					
					/* UNCHECKED */ MCStringAppendFormat(*t_label, "|%@", t_accel);

                    // SN-2014-09-11: [[ Bug 13405 ]] The string we just built should be returned.
                    // Changed to a stringCopy, to avoid returning a mutable string.
					MCStringCopy(*t_label, r_pick);
					return;
				}
			}
			bptr = (MCButton *)bptr->next();

		}
		while (bptr != controls);
	}
	r_pick = MCValueRetain(kMCEmptyString);
}

void MCStack::raise()
{
	MCscreen->raisewindow(window);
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

const Linkatts *MCStack::getlinkatts()
{
	return linkatts != NULL ? linkatts : &MCInterfaceLinkSettings();
}
