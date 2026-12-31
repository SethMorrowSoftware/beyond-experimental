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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "field.h"
#include "globals.h"
#include "selectedobjects.h"
#include "sellst.h"
#include "stack.h"

#include <algorithm>

////////////////////////////////////////////////////////////////////////////////

typedef OXTSelectedObjectsList Objects;

static Objects s_objects;
static bool s_kept;

// How many cards and groups are closing, and what was selected in them
static uindex_t s_closing;
static Objects s_closed;

void OXTSelectedObjectsInitialize(void)
{
	s_objects . clear();
	s_kept = false;
	s_closing = 0;
	s_closed . clear();
}

void OXTSelectedObjectsFinalize(void)
{
	s_kept = false;
	OXTSelectedObjectsClear(false);
	s_closed . clear();
}

////////////////////////////////////////////////////////////////////////////////

OXTSelectedObjectsList& OXTSelectedObjectsGetList(void)
{
	return s_objects;
}

void OXTSelectedObjectsForgetDeleted(void)
{
	s_objects . erase(std::remove_if(s_objects . begin(), s_objects . end(),
	                                 [](const OXTObjectHandle& p_object) { return !p_object . IsValid(); }),
	                  s_objects . end());
}

void OXTSelectedObjectsSortByLayer(void)
{
	Objects& t_selected = OXTSelectedObjectsGetList();
	OXTSelectedObjectsForgetDeleted();
	if (t_selected . empty())
		return;

	OXTCard *t_card = t_selected . front() -> getcard();
	std::vector< std::pair<uint2, OXTObjectHandle> > t_sorted;
	for (size_t i = 0; i < t_selected . size(); i++)
	{
		uint2 t_layer = 0;
		t_card -> count(CT_LAYER, CT_UNDEFINED, t_selected[i], t_layer, True);
		t_sorted . push_back(std::make_pair(t_layer, t_selected[i]));
	}

	std::stable_sort(t_sorted . begin(), t_sorted . end(),
	                 [](const std::pair<uint2, OXTObjectHandle>& p_left, const std::pair<uint2, OXTObjectHandle>& p_right)
	                 { return p_left . first < p_right . first; });

	for (size_t i = 0; i < t_selected . size(); i++)
		t_selected[i] = t_sorted[i] . second;
}

// Where an object is the first time, or the end
static Objects::iterator find(OXTObject *p_object)
{
	return std::find_if(s_objects . begin(), s_objects . end(),
	                    [=](const OXTObjectHandle& p_other) { return p_other . IsBoundTo(p_object); });
}

static size_t count(OXTObject *p_object)
{
	return std::count_if(s_objects . begin(), s_objects . end(),
	                     [=](const OXTObjectHandle& p_other) { return p_other . IsBoundTo(p_object); });
}

OXTObjectHandle OXTSelectedObjectsTakeFirst(void)
{
	OXTObjectHandle t_object = s_objects . front();
	s_objects . erase(s_objects . begin());
	return t_object;
}

////////////////////////////////////////////////////////////////////////////////

OXTObject *OXTSelectedObjectsGetFirst(void)
{
	OXTSelectedObjectsForgetDeleted();
	return s_objects . empty() ? nil : s_objects . front() . Get();
}

bool OXTSelectedObjectsGetIds(OXTListRef& r_ids)
{
	OXTAutoListRef t_list;
	if (!OXTListCreateMutable('\n', &t_list))
		return false;

	OXTSelectedObjectsForgetDeleted();
	for (size_t i = 0; i < s_objects . size(); i++)
	{
		OXTAutoValueRef t_id;
		if (!s_objects[i] -> names(P_LONG_ID, &t_id) ||
			!OXTListAppend(*t_list, *t_id))
			return false;
	}

	return OXTListCopy(*t_list, r_ids);
}

////////////////////////////////////////////////////////////////////////////////

void OXTSelectedObjectsClear(bool p_send_message)
{
	if (s_kept)
		return;

	OXTObjectHandle t_object;
	while (!s_objects . empty())
	{
		t_object = OXTSelectedObjectsTakeFirst();
		if (t_object . IsValid())
			t_object -> deselect();
	}

	if (p_send_message && t_object . IsValid())
		t_object -> message(OXTM_selected_object_changed);
}

void OXTSelectedObjectsReplace(OXTObject *p_object)
{
	OXTSelectedObjectsClear(false);
	OXTSelectedObjectsAdd(p_object);
}

static void add(OXTObject *p_object, bool p_send_message)
{
	if (p_object -> isdeleted())
		return;

	OXTSelectedObjectsForgetDeleted();
	if (!s_objects . empty() &&
		(p_object -> getstack() != s_objects . front() -> getstack() ||
		 s_objects . front() -> gettype() < CT_GROUP))
		OXTSelectedObjectsClear(false);

	// (A handler of what these send may delete the object)
	OXTObjectHandle t_object = p_object -> GetHandle();
	if (OXTField *t_field = OXTField::getactive())
		t_field -> unselect(True, True);
	if (t_object . IsValid())
		t_object -> select();
	if (!t_object . IsValid())
		return;

	s_objects . push_back(t_object);

	if (p_send_message)
		t_object -> message(OXTM_selected_object_changed);
}

void OXTSelectedObjectsAdd(OXTObject *p_object)
{
	add(p_object, true);
}

void OXTSelectedObjectsAddQuietly(OXTObject *p_object)
{
	add(p_object, false);
}

void OXTSelectedObjectsRemove(OXTObject *p_object)
{
	OXTSelectedObjectsForgetDeleted();

	Objects::iterator t_place = find(p_object);
	if (t_place == s_objects . end())
		return;

	OXTObjectHandle t_object = *t_place;
	s_objects . erase(t_place);

	// It still says that it is selected while it is told. (A handler may select it
	// again, and then it is)
	size_t t_times = count(p_object);
	t_object -> message(OXTM_selected_object_changed);
	if (t_object . IsValid() && count(p_object) <= t_times)
		t_object -> deselect();
}

void OXTSelectedObjectsBringToFront(OXTObject *p_object)
{
	OXTSelectedObjectsForgetDeleted();

	Objects::iterator t_place = find(p_object);
	if (t_place != s_objects . end())
		std::rotate(s_objects . begin(), t_place, t_place + 1);
}

void OXTSelectedObjectsSetKept(bool p_kept)
{
	s_kept = p_kept;
}

void OXTSelectedObjectsRedraw(void)
{
	OXTSelectedObjectsForgetDeleted();
	for (size_t i = 0; i < s_objects . size(); i++)
	{
		// MW-2012-09-19: [[ Bug 10182 ]] Cards and stacks can be in the list
		//   so make sure we treat those differently from controls!
		if (s_objects[i] -> gettype() <= CT_CARD)
			s_objects[i] -> getstack() -> dirtyall();
		else
			s_objects[i] . GetAs<OXTControl>() -> layer_redrawall();
	}
}

////////////////////////////////////////////////////////////////////////////////

void OXTSelectedObjectsRemoveClosed(OXTObject *p_object)
{
	if (s_closing == 0 || p_object -> isdeleted())
		OXTSelectedObjectsRemove(p_object);
	else
		s_closed . push_back(p_object -> GetHandle());
}

OXTSelectedObjectsClosing::OXTSelectedObjectsClosing(void)
{
	s_closing++;
}

OXTSelectedObjectsClosing::~OXTSelectedObjectsClosing(void)
{
	if (--s_closing > 0 || s_closed . empty())
		return;

	// (A handler of the message may close another card)
	Objects t_closed;
	t_closed . swap(s_closed);
	for (size_t i = 0; i < t_closed . size(); i++)
		if (t_closed[i] . IsValid())
			OXTSelectedObjectsRemove(t_closed[i] . Get());
}

////////////////////////////////////////////////////////////////////////////////
