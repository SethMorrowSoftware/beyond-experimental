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


#include "dispatch.h"
#include "stack.h"
#include "card.h"
#include "group.h"
#include "field.h"
#include "paragraf.h"
#include "image.h"
#include "widget.h"
#include "mcerror.h"
#include "sellst.h"
#include "undolst.h"
#include "util.h"
#include "stacklst.h"
#include "variable.h"
#include "graphics_util.h"

#include "globals.h"
#include "scriptresult.h"
#include "clipboard.h"
#include "controldrag.h"

#include <algorithm>
#include <vector>

////////////////////////////////////////////////////////////////////////////////

typedef std::vector<MCObjectHandle> Objects;

static Objects s_objects;
static bool s_kept;

// How many cards and groups are closing, and what was selected in them
static uindex_t s_closing;
static Objects s_closed;

// The drag: where it began, and where the pointer was last
static MCPoint s_move_start;
static MCPoint s_move_last;
static bool s_move_with_copies;

void MCSelectedObjectsInitialize(void)
{
	s_objects . clear();
	s_kept = false;
	s_closing = 0;
	s_closed . clear();
	s_move_start = s_move_last = MCPointMake(0, 0);
	s_move_with_copies = false;
}

void MCSelectedObjectsFinalize(void)
{
	s_kept = false;
	MCSelectedObjectsClear(false);
	s_closed . clear();
}

////////////////////////////////////////////////////////////////////////////////

// Takes out those that have been deleted
static void forgetdeleted(void)
{
	s_objects . erase(std::remove_if(s_objects . begin(), s_objects . end(),
	                                 [](const MCObjectHandle& p_object) { return !p_object . IsValid(); }),
	                  s_objects . end());
}

// Where an object is the first time, or the end
static Objects::iterator find(MCObject *p_object)
{
	return std::find_if(s_objects . begin(), s_objects . end(),
	                    [=](const MCObjectHandle& p_other) { return p_other . IsBoundTo(p_object); });
}

static size_t count(MCObject *p_object)
{
	return std::count_if(s_objects . begin(), s_objects . end(),
	                     [=](const MCObjectHandle& p_other) { return p_other . IsBoundTo(p_object); });
}

// The controls among them: not a card or a stack, which are not dragged when a handler selects
// them meanwhile
static Objects controls(void)
{
	forgetdeleted();
	Objects t_controls;
	for (size_t i = 0; i < s_objects . size(); i++)
		if (s_objects[i] -> gettype() >= CT_GROUP)
			t_controls . push_back(s_objects[i]);
	return t_controls;
}

// Takes the first one out and gives it to the caller
static MCObjectHandle takefirst(void)
{
	MCObjectHandle t_object = s_objects . front();
	s_objects . erase(s_objects . begin());
	return t_object;
}

////////////////////////////////////////////////////////////////////////////////

MCObject *MCSelectedObjectsGetFirst(void)
{
	forgetdeleted();
	return s_objects . empty() ? nil : s_objects . front() . Get();
}

bool MCSelectedObjectsGetIds(MCListRef& r_ids)
{
	MCAutoListRef t_list;
	if (!MCListCreateMutable('\n', &t_list))
		return false;

	forgetdeleted();
	for (size_t i = 0; i < s_objects . size(); i++)
	{
		MCAutoValueRef t_id;
		if (!s_objects[i] -> names(P_LONG_ID, &t_id) ||
			!MCListAppend(*t_list, *t_id))
			return false;
	}

	return MCListCopy(*t_list, r_ids);
}

////////////////////////////////////////////////////////////////////////////////

void MCSelectedObjectsClear(bool p_send_message)
{
	if (s_kept)
		return;

	MCObjectHandle t_object;
	while (!s_objects . empty())
	{
		t_object = takefirst();
		if (t_object . IsValid())
			t_object -> deselect();
	}

	if (p_send_message && t_object . IsValid())
		t_object -> message(MCM_selected_object_changed);
}

void MCSelectedObjectsReplace(MCObject *p_object)
{
	MCSelectedObjectsClear(false);
	MCSelectedObjectsAdd(p_object);
}

static void add(MCObject *p_object, bool p_send_message)
{
	if (p_object -> isdeleted())
		return;

	forgetdeleted();
	if (!s_objects . empty() &&
		(p_object -> getstack() != s_objects . front() -> getstack() ||
		 s_objects . front() -> gettype() < CT_GROUP))
		MCSelectedObjectsClear(false);

	// (A handler of what these send may delete the object)
	MCObjectHandle t_object = p_object -> GetHandle();
	if (MCField *t_field = MCField::getactive())
		t_field -> unselect(True, True);
	if (t_object . IsValid())
		t_object -> select();
	if (!t_object . IsValid())
		return;

	s_objects . push_back(t_object);

	if (p_send_message)
		t_object -> message(MCM_selected_object_changed);
}

void MCSelectedObjectsAdd(MCObject *p_object)
{
	add(p_object, true);
}

void MCSelectedObjectsRemove(MCObject *p_object)
{
	forgetdeleted();

	Objects::iterator t_place = find(p_object);
	if (t_place == s_objects . end())
		return;

	MCObjectHandle t_object = *t_place;
	s_objects . erase(t_place);

	// It still says that it is selected while it is told. (A handler may select it
	// again, and then it is)
	size_t t_times = count(p_object);
	t_object -> message(MCM_selected_object_changed);
	if (t_object . IsValid() && count(p_object) <= t_times)
		t_object -> deselect();
}

void MCSelectedObjectsBringToFront(MCObject *p_object)
{
	forgetdeleted();

	Objects::iterator t_place = find(p_object);
	if (t_place != s_objects . end())
		std::rotate(s_objects . begin(), t_place, t_place + 1);
}

void MCSelectedObjectsSetKept(bool p_kept)
{
	s_kept = p_kept;
}

void MCSelectedObjectsRedraw(void)
{
	forgetdeleted();
	for (size_t i = 0; i < s_objects . size(); i++)
	{
		// MW-2012-09-19: [[ Bug 10182 ]] Cards and stacks can be in the list
		//   so make sure we treat those differently from controls!
		if (s_objects[i] -> gettype() <= CT_CARD)
			s_objects[i] -> getstack() -> dirtyall();
		else
			s_objects[i] . GetAs<MCControl>() -> layer_redrawall();
	}
}

////////////////////////////////////////////////////////////////////////////////

void MCSelectedObjectsRemoveClosed(MCObject *p_object)
{
	if (s_closing == 0 || p_object -> isdeleted())
		MCSelectedObjectsRemove(p_object);
	else
		s_closed . push_back(p_object -> GetHandle());
}

MCSelectedObjectsClosing::MCSelectedObjectsClosing(void)
{
	s_closing++;
}

MCSelectedObjectsClosing::~MCSelectedObjectsClosing(void)
{
	if (--s_closing > 0 || s_closed . empty())
		return;

	// (A handler of the message may close another card)
	Objects t_closed;
	t_closed . swap(s_closed);
	for (size_t i = 0; i < t_closed . size(); i++)
		if (t_closed[i] . IsValid())
			MCSelectedObjectsRemove(t_closed[i] . Get());
}

////////////////////////////////////////////////////////////////////////////////

// Puts them in the order of their layers
static void sortbylayer(void)
{
	forgetdeleted();
	if (s_objects . empty())
		return;

	MCCard *t_card = s_objects . front() -> getcard();
	std::vector< std::pair<uint2, MCObjectHandle> > t_sorted;
	for (size_t i = 0; i < s_objects . size(); i++)
	{
		uint2 t_layer = 0;
		t_card -> count(CT_LAYER, CT_UNDEFINED, s_objects[i], t_layer, True);
		t_sorted . push_back(std::make_pair(t_layer, s_objects[i]));
	}

	std::stable_sort(t_sorted . begin(), t_sorted . end(),
	                 [](const std::pair<uint2, MCObjectHandle>& p_left, const std::pair<uint2, MCObjectHandle>& p_right)
	                 { return p_left . first < p_right . first; });

	for (size_t i = 0; i < s_objects . size(); i++)
		s_objects[i] = t_sorted[i] . second;
}

// Makes a copy of each, and the copies are what is selected then. Gives the copy of an object,
// or nil. (A handler of the messages may delete any of them)
static MCControl *copyall(MCControl *p_object)
{
	sortbylayer();
	Objects t_objects = controls();
	MCSelectedObjectsClear(false);

	MCControlHandle t_copy_of_object;
	for (size_t i = 0; i < t_objects . size(); i++)
	{
		if (!t_objects[i] . IsValid())
			continue;

		MCControl *t_copy = t_objects[i] . GetAs<MCControl>() -> clone(True, OP_NONE, false);
		if (t_copy -> isdeleted() || !t_objects[i] . IsValid())
			continue;
		if (t_objects[i] . IsBoundTo(p_object))
			t_copy_of_object = t_copy -> GetHandle();
		t_objects[i] -> deselect();
		add(t_copy, false);
	}

	if (t_copy_of_object . IsValid())
		t_copy_of_object -> message(MCM_selected_object_changed);
	return t_copy_of_object . IsValid() ? t_copy_of_object . Get() : nil;
}

////////////////////////////////////////////////////////////////////////////////

Exec_stat MCSelectedObjectsGroup(uint2 p_line, uint2 p_pos, MCGroup*& r_group)
{
	forgetdeleted();

	r_group = nil;
	MCScriptResultClear();
	if (s_objects . empty() ||
		s_objects . front() -> gettype() > CT_LAST_CONTROL ||
		s_objects . front() -> gettype() < CT_GROUP)
		return ES_NORMAL;

	MCObject *t_parent = s_objects . front() -> getparent();
	// (a template object: select the templateButton)
	if (t_parent == nil)
	{
		MCeerror -> add(EE_GROUP_NOTGROUPABLE, p_line, p_pos);
		return ES_ERROR;
	}
	for (size_t i = 0; i < s_objects . size(); i++)
	{
		// MERG-2013-05-07: [[ Bug 10863 ]] If grouping a shared group, throw
		//   an error.
		if (s_objects[i] -> gettype() == CT_GROUP && s_objects[i] . GetAs<MCGroup>() -> isshared())
		{
			MCeerror -> add(EE_GROUP_NOBG, p_line, p_pos);
			return ES_ERROR;
		}

		// MERG-2013-05-07: [[ Bug 10863 ]] If the parent of all the objects
		//   isn't the same, throw an error.
		if (s_objects[i] -> getparent() != t_parent)
		{
			MCeerror -> add(EE_GROUP_DIFFERENTPARENT, p_line, p_pos);
			return ES_ERROR;
		}
	}

	sortbylayer();
	MCControl *t_controls = NULL;
	while (!s_objects . empty())
	{
		MCControl *t_control = takefirst() . GetAs<MCControl>();
		t_control -> deselect();
		// (One that was selected twice is there already)
		if (t_control -> getparent() != t_parent)
			continue;
		if (t_parent -> gettype() == CT_CARD)
		{
			MCCard *t_card = static_cast<MCCard *>(t_parent);
			if (!t_card -> removecontrol(t_control, False, True))
				continue;
			t_card -> getstack() -> removecontrol(t_control);
		}
		else
			static_cast<MCGroup *>(t_parent) -> removecontrol(t_control, True);
		t_control -> appendto(t_controls);
	}
	MCGroup *t_group = MCGroup::takeungroupedornew();
	t_group -> makegroup(t_controls, t_parent);

	if (!t_group -> isdeleted())
	{
		// (A handler of newGroup may have selected something)
		MCSelectedObjectsClear(false);
		t_group -> select();
		s_objects . push_back(MCObjectHandle(t_group));
	}
	t_group -> message(MCM_selected_object_changed);

	r_group = t_group;
	return ES_NORMAL;
}

////////////////////////////////////////////////////////////////////////////////

// Puts them on the clipboard, and with p_cut deletes them then. False when nothing was
// selected or can be copied
static bool toclipboard(bool p_cut)
{
	forgetdeleted();
	if (s_objects . empty())
		return false;

	// First we construct the pickle of the list of selected objects
	//
	// AL-2014-02-14: [[ UnicodeFileFormat ]] When pickling for the clipboard, make sure it
	//   includes 2.7, 5.5 and 7.0 stackfile formats.
	MCPickleContext *t_context = MCObject::startpickling(true);

	// OK-2008-08-06: [[Bug 6794]] - If no objects were copied because the stack was password protected,
	// then don't write anything to the clipboard. Otherwise the MCClipboard function returns "objects",
	// yet the clipboardData["objects"] will be empty.
	bool t_objects_were_copied = false;
	for (size_t i = 0; i < s_objects . size(); i++)
	{
		if (!s_objects[i] -> getstack() -> iskeyed())
			MCScriptResultSet("can't cut object (stack is password protected)");
		else
		{
			MCObject::continuepickling(t_context, s_objects[i], s_objects[i] -> getcard() -> getid());
			t_objects_were_copied = true;
		}
	}

	MCAutoDataRef t_pickle;
	MCObject::stoppickling(t_context, &t_pickle);
	bool t_success = *t_pickle != nil;

	// OK-2008-08-06: [[Bug 6794]] - Return here before writing to the clipboard to preserve the message in the result.
	if (!t_objects_were_copied)
		return false;

	// Now attempt to write it to the clipboard, whose current contents it
	// replaces
	MCClipboard::AutoLock t_lock(MCClipboard::GetSystemClipboard(), true);
	MCClipboard::GetSystemClipboard() -> Clear();

	// Add the serialised objects to the clipboard
	if (t_success)
		t_success = MCClipboard::GetSystemClipboard() -> AddLiveCodeObjects(*t_pickle);

	// If we are pasting just one object and it is an image, add it to the
	// clipboard as an image, too, so that other applications can paste it.
	if (t_success && s_objects . size() == 1 && s_objects . front() -> gettype() == CT_IMAGE)
	{
		// Failure to add the image to the clipboard is ignored as
		// (while sub-optimal), the paste was mostly successful.
		MCAutoDataRef t_data;
		s_objects . front() . GetAs<MCImage>() -> getclipboardtext(&t_data);
		if (*t_data != nil)
			MCClipboard::GetSystemClipboard() -> AddImage(*t_data);
	}

	// Ensure out changes to the clipboard get pushed out to the OS
	//
	// OXT-Beyond: what is cut has to be there before it goes
	if (!t_lock . Unlock())
		t_success = false;

	if (!t_success)
	{
		MCScriptResultSet("can't write to clipboard");
		return true;
	}

	// If we succeeded remove the objects if its a cut operation
	if (!p_cut || s_objects . empty())
		return true;

	MCStackHandle t_stack = s_objects . front() -> getstack() -> GetHandle();
	while (!s_objects . empty())
	{
		// MW-2008-06-12: [[ Bug 6466 ]] Make sure we don't still delete an
		//   object if the stack is protected.
		// (A handler of the message of another may have deleted it)
		MCObjectHandle t_handle = takefirst();
		if (!t_handle . IsValid())
			continue;
		MCObject *t_object = t_handle . Get();
		if (t_object -> getstack() -> iskeyed() && t_object -> del(true))
			t_object -> scheduledelete();
		if (t_handle . IsValid())
			t_handle -> deselect();
	}
	if (t_stack . IsValid())
		t_stack -> message(MCM_selected_object_changed);
	return true;
}

bool MCSelectedObjectsCopy(void)
{
	return toclipboard(false);
}

bool MCSelectedObjectsCut(void)
{
	return toclipboard(true);
}

// Whether all of them can be deleted. (If not, why is in MCeerror)
static bool aredeletable(void)
{
	for (size_t i = 0; i < s_objects . size(); i++)
		if (!s_objects[i] -> isdeletable(true))
			return false;
	return true;
}

bool MCSelectedObjectsDelete(void)
{
	forgetdeleted();
	if (s_objects . empty() || !aredeletable())
		return false;

	MCUndoForget();

	MCStackHandle t_stack = s_objects . front() -> getstack() -> GetHandle();
	while (!s_objects . empty())
	{
		// (A handler of the message of another may have deleted it)
		MCObjectHandle t_object = takefirst();
		if (!t_object . IsValid())
			continue;
		if (t_object -> gettype() < CT_GROUP)
		{
			t_object -> deselect();
			continue;
		}

		MCControl *t_control = t_object . GetAs<MCControl>();
		uint2 t_layer;
		uint4 t_group;
		t_control -> getplace(t_layer, t_group);

		bool t_deleted;
		if (t_control -> gettype() == CT_WIDGET)
			t_deleted = static_cast<MCWidget *>(t_control) -> delforundo(true);
		else
			t_deleted = t_control -> del(true);

		if (t_deleted)
		{
			// (No scheduledelete() as the undo record now owns it)
			Ustruct *t_state = new (nothrow) Ustruct(UT_DELETE);
			t_state -> ud . place . layer = t_layer;
			t_state -> ud . place . group = t_group;
			MCUndoSave(t_control, t_state);
		}
		else if (t_object . IsValid())
			t_object -> deselect();
	}
	if (t_stack . IsValid())
		t_stack -> message(MCM_selected_object_changed);
	return true;
}

bool MCSelectedObjectsCopyByKey(void)
{
	MCErrorsLocked t_locked;
	return MCSelectedObjectsCopy();
}

bool MCSelectedObjectsCutByKey(void)
{
	MCErrorsLocked t_locked;
	return MCSelectedObjectsCut();
}

bool MCSelectedObjectsDeleteByKey(void)
{
	MCErrorsLocked t_locked;
	return MCSelectedObjectsDelete();
}

////////////////////////////////////////////////////////////////////////////////

// Makes a copy of each, and the pointer drags the copies from here on
static void dragcopies(MCControl *p_first, int2 p_x, int2 p_y)
{
	// A handler of what the copies send may wait. The pointer goes on then, or the button comes up
	MCControlDragPause(p_x, p_y);
	MCControlHandle t_copy(copyall(p_first));
	if (t_copy . IsValid())
		t_copy -> setflag(False, F_LOCK_LOCATION);
	MCControlDragCopy(t_copy);
	if (!t_copy . IsValid())
		return;

	MCPoint t_pointer = MCControlDragGetPointer();
	MCSelectedObjectsContinueMove(t_pointer . x, t_pointer . y);
	if (!MCControlDragIsOn())
		MCControlDragFinish(t_copy, false, false);
}

void MCSelectedObjectsStartMove(int2 p_x, int2 p_y, bool p_with_copies)
{
	s_move_with_copies = p_with_copies;
	s_move_start = s_move_last = MCPointMake(p_x, p_y);
}

void MCSelectedObjectsContinueMove(int2 p_x, int2 p_y)
{
	// (What a widget does as it moves may delete another)
	Objects t_objects = controls();
	if (t_objects . empty())
	{
		// What a handler selects from here on begins to move here
		s_move_start = s_move_last = MCPointMake(p_x, p_y);
		return;
	}

	int2 t_moved_x = s_move_last . x - s_move_start . x;
	int2 t_moved_y = s_move_last . y - s_move_start . y;
	for (size_t i = 0; i < t_objects . size(); i++)
	{
		if (!t_objects[i] . IsValid())
			continue;

		MCControl *t_control = t_objects[i] . GetAs<MCControl>();
		MCRectangle t_start_rect = t_control -> getrect();
		t_start_rect . x -= t_moved_x;
		t_start_rect . y -= t_moved_y;
		MCRectangle t_rect = t_start_rect;
		t_rect . x += p_x - s_move_start . x;
		t_rect . y += p_y - s_move_start . y;

		// The first one snaps to the grid, and the others keep their distance to it
		if (i == 0)
		{
			MCU_snap(t_rect . x);
			MCU_snap(t_rect . y);
			if (s_move_with_copies &&
				(t_rect . x != t_control -> getrect() . x || t_rect . y != t_control -> getrect() . y))
			{
				s_move_with_copies = false;
				dragcopies(t_control, p_x, p_y);
				return;
			}
			p_x = s_move_start . x + (t_rect . x - t_start_rect . x);
			p_y = s_move_start . y + (t_rect . y - t_start_rect . y);
		}
		if (t_control -> moveable())
		{
			// IM-2016-09-27: [[ Bug 17779 ]] Change to always calling layer_setrect, which invalidates selection handles if required.
			t_control -> layer_setrect(t_rect, false);
			if (t_objects[i] . IsValid())
				t_control -> resizeparent();
		}
	}
	s_move_last = MCPointMake(p_x, p_y);
}

bool MCSelectedObjectsEndMove(void)
{
	int2 t_moved_x = s_move_last . x - s_move_start . x;
	int2 t_moved_y = s_move_last . y - s_move_start . y;

	// (A handler of undoChanged may select something else)
	Objects t_moved = controls();
	if (t_moved . empty() || (t_moved_x == 0 && t_moved_y == 0))
		return false;

	MCUndoForget();
	for (size_t i = 0; i < t_moved . size(); i++)
	{
		if (!t_moved[i] . IsValid())
			continue;
		Ustruct *t_state = new (nothrow) Ustruct(UT_MOVE);
		t_state -> ud . deltas . x = t_moved_x;
		t_state -> ud . deltas . y = t_moved_y;
		MCUndoSave(t_moved[i], t_state);
	}
	return true;
}

////////////////////////////////////////////////////////////////////////////////
