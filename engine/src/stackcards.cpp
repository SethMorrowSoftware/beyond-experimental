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
   Seth Morrow (2026), Tom Perry (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "aclip.h"
#include "card.h"
#include "objptr.h"
#include "stack.h"
#include "templateobjects.h"
#include "util.h"
#include "vclip.h"

////////////////////////////////////////////////////////////////////////////////

// Finding a card of a stack: by its number, its name or its id, the one before or after another, or
// the one that an object is on. And how many cards, substacks, clips and controls a stack has

MCCard *MCCard::findname(Chunk_term type, MCNameRef inname)
{
	if (type == CT_CARD && MCU_matchname(inname, CT_CARD, getname()))
		return this;
	else
		return NULL;
}

MCCard *MCCard::findid(Chunk_term type, uint4 inid, Boolean alt)
{
	if (type == CT_CARD && (inid == obj_id || (alt && inid == altid)))
		return this;
	else
		return NULL;
}

Boolean MCCard::countme(uint4 groupid, Boolean marked)
{
	if (marked && !(flags & F_MARKED))
		return False;
	if (groupid == 0)
		return True;
	if (objptrs != NULL)
	{
		MCObjptr *tptr = objptrs;
		do
		{
			if (tptr->getid() == groupid)
				return True;
			tptr = tptr->next();
		}
		while (tptr != objptrs);
	}
	return False;
}

////////////////////////////////////////////////////////////////////////////////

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

Boolean MCStack::count(Chunk_term otype, Chunk_term ptype, MCObject *stop, uint2 &num)
{
	num = 0;
	switch (otype)
	{
	case CT_AUDIO_CLIP:
		if (aclips != NULL)
		{
			MCAudioClip *aptr = aclips;
			do
			{
				num++;
				aptr = aptr->next();
			}
			while (aptr != aclips);
		}
		break;
	case CT_VIDEO_CLIP:
		if (vclips != NULL)
		{
			MCVideoClip *vptr = vclips;
			do
			{
				num++;
				vptr = vptr->next();
			}
			while (vptr != vclips);
		}
		break;
	case CT_CARD:
		if (cards != NULL)
		{
			MCCard *cptr = cards;
			do
			{
				if (cptr->countme(backgroundid, (state & CS_MARKED) != 0))
					num++;
				if (cptr == stop)
					break;
				cptr = cptr->next();
			}
			while (cptr != cards);
		}
		break;
	case CT_STACK:
		if (substacks != NULL)
		{
			MCStack *sptr = substacks;
			do
			{
				num++;
				if (sptr == stop)
					break;
				sptr = sptr->next();
			}
			while (sptr != substacks);
		}
		break;
	default:
		if (controls != NULL)
		{
			MCControl *cptr = controls;
			if (otype == CT_BACKGROUND)
				do
				{
					if (cptr->gettype() == CT_GROUP)
						num++;
					if (cptr == stop)
						break;
					cptr = cptr->next();
				}
				while (cptr != controls);
			// OXT-Beyond: a stack with no card (the templateStack) has
			//   no control on one (this went to no card, and the engine
			//   crashed)
			else if (curcard != nil)
				curcard->count(otype, ptype, stop, num, True);
		}
		break;
	}
	return True;
}

MCCard *MCStack::getchild(Chunk_term etype, MCStringRef p_expression, Chunk_term otype)
{
	if (otype != CT_CARD)
		return NULL;

	uint2 num = 0;

	if (cards == NULL)
	{
		curcard = cards = MCTemplatesGetCard()->clone(False, False);
		cards->setparent(this);
	}

	// OK-2007-04-09 : Allow cards to be found by ID when in edit group mode.
	MCCard *cptr;
	if (editing != NULL && savecards != NULL)
		cptr = savecards;
	else
		cptr = cards;

	MCCard *found = NULL;
	if (etype == CT_EXPRESSION && MCStringIsEqualToCString(p_expression, "window", kMCCompareCaseless))
		etype = CT_THIS;
	switch (etype)
	{
	case CT_THIS:
		if (curcard != NULL)
			return curcard;
		return cards;
	case CT_FIRST:
	case CT_SECOND:
	case CT_THIRD:
	case CT_FOURTH:
	case CT_FIFTH:
	case CT_SIXTH:
	case CT_SEVENTH:
	case CT_EIGHTH:
	case CT_NINTH:
	case CT_TENTH:
		num = etype - CT_FIRST;
		break;
	case CT_NEXT:
		cptr = curcard;
		do
		{
			cptr = cptr->next();
			if (cptr->countme(backgroundid, (state & CS_MARKED) != 0))
				return cptr;
		}
		while (cptr != curcard);
		return NULL;
	case CT_PREV:
		cptr = curcard;
		do
		{
			cptr = cptr->prev();
			if (cptr->countme(backgroundid, (state & CS_MARKED) != 0))
				return cptr;
		}
		while (cptr != curcard);
		return NULL;
	case CT_LAST:
	case CT_MIDDLE:
	case CT_ANY:
		count(otype, CT_UNDEFINED, NULL, num);
		switch (etype)
		{
		case CT_LAST:
			num--;
			break;
		case CT_MIDDLE:
			num >>= 1;
			break;
		case CT_ANY:
			num = MCU_any(num);
			break;
		default:
			break;
		}
		break;
	case CT_ID:
		uint4 inid;
		if (MCU_stoui4(p_expression, inid))
		{
			// OK-2008-06-27: <Bug where looking up a card by id when in edit group mode could cause an infinite loop>
			MCCard *t_cards;
			if (editing != NULL && savecards != NULL)
				t_cards = savecards;
			else
				t_cards = cards;
		
			// OK-2007-04-09 : Allow cards to be found by ID when in edit group mode.
			if (editing == NULL)
				found = curcard -> findid(CT_CARD, inid, True);
			else
				found = NULL;

			if (found == NULL)
				do
				{
					found = cptr->findid(CT_CARD, inid, True);
					if (found != NULL
							&& found->countme(backgroundid, (state & CS_MARKED) != 0))
						break;
					cptr = cptr->next();
				}
				while (cptr != t_cards);
		}
		return found;
	case CT_EXPRESSION:
		if (MCU_stoui2(p_expression, num))
		{
			if (num < 1)
				return NULL;
			num--;
			break;
		}
		else
		{
			do
			{
                MCNewAutoNameRef t_expression;
                /* UNCHECKED */ MCNameCreate(p_expression, &t_expression);
				found = cptr->findname(otype, *t_expression);
				if (found != NULL
				        && found->countme(backgroundid, (state & CS_MARKED) != 0))
					break;
				cptr = cptr->next();
			}
			while (cptr != cards);
		}
		return found;
	default:
		return NULL;
	}
	do
	{
		if (cptr->countme(backgroundid, (state & CS_MARKED) != 0) && num-- == 0)
			return cptr;
		cptr = cptr->next();
	}
	while (cptr != cards);
	return NULL;
}

Boolean MCStack::checkid(uint4 cardid, uint4 controlid)
{
	if (cards != NULL)
	{
		MCCard *cptr = cards;
		do
		{
			if (cptr->getid() == cardid)
				return cptr->checkid(controlid);
			cptr = cptr->next();
		}
		while (cptr != cards);
	}
	if (curcard != NULL && curcard->getid() == cardid)
		return curcard->checkid(controlid);
	return False;
}

////////////////////////////////////////////////////////////////////////////////

MCCard *MCObject::getcard(uint4 cid)
{
	if (cid == 0)
		return getstack()->getchild(CT_THIS, kMCEmptyString, CT_CARD);
	return getstack()->getcardid(cid);
}

////////////////////////////////////////////////////////////////////////////////

// OXT-Beyond: only while cards are looked for (MCInterfaceEvalCardOfBackground...)
void MCStack::setbackground(uint4 p_id)
{
	backgroundid = p_id;
}

void MCStack::clearbackground()
{
	backgroundid = 0;
}

////////////////////////////////////////////////////////////////////////////////
