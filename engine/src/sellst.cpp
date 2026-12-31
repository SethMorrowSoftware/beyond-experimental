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
#include "oxterror.h"
#include "selectedobjects.h"
#include "sellst.h"
#include "undolst.h"
#include "util.h"
#include "stacklst.h"
#include "variable.h"
#include "graphics_util.h"

#include "globals.h"
#include "scriptresult.h"
#include "clipboard.h"

////////////////////////////////////////////////////////////////////////////////

typedef OXTSelectedObjectsList Objects;

////////////////////////////////////////////////////////////////////////////////

Exec_stat OXTSelectedObjectsGroup(uint2 p_line, uint2 p_pos, OXTGroup*& r_group)
{
	Objects& t_selected = OXTSelectedObjectsGetList();
	OXTSelectedObjectsForgetDeleted();

	r_group = nil;
	OXTScriptResultClear();
	if (t_selected . empty() ||
		t_selected . front() -> gettype() > CT_LAST_CONTROL ||
		t_selected . front() -> gettype() < CT_GROUP)
		return ES_NORMAL;

	OXTObject *t_parent = t_selected . front() -> getparent();
	// (a template object: select the templateButton)
	if (t_parent == nil)
	{
		OXTeerror -> add(EE_GROUP_NOTGROUPABLE, p_line, p_pos);
		return ES_ERROR;
	}
	for (size_t i = 0; i < t_selected . size(); i++)
	{
		// MERG-2013-05-07: [[ Bug 10863 ]] If grouping a shared group, throw
		//   an error.
		if (t_selected[i] -> gettype() == CT_GROUP && t_selected[i] . GetAs<OXTGroup>() -> isshared())
		{
			OXTeerror -> add(EE_GROUP_NOBG, p_line, p_pos);
			return ES_ERROR;
		}

		// MERG-2013-05-07: [[ Bug 10863 ]] If the parent of all the objects
		//   isn't the same, throw an error.
		if (t_selected[i] -> getparent() != t_parent)
		{
			OXTeerror -> add(EE_GROUP_DIFFERENTPARENT, p_line, p_pos);
			return ES_ERROR;
		}
	}

	OXTSelectedObjectsSortByLayer();
	OXTControl *t_controls = NULL;
	while (!t_selected . empty())
	{
		OXTControl *t_control = OXTSelectedObjectsTakeFirst() . GetAs<OXTControl>();
		t_control -> deselect();
		// (One that was selected twice is there already)
		if (t_control -> getparent() != t_parent)
			continue;
		if (t_parent -> gettype() == CT_CARD)
		{
			OXTCard *t_card = static_cast<OXTCard *>(t_parent);
			if (!t_card -> removecontrol(t_control, False, True))
				continue;
			t_card -> getstack() -> removecontrol(t_control);
		}
		else
			static_cast<OXTGroup *>(t_parent) -> removecontrol(t_control, True);
		t_control -> appendto(t_controls);
	}
	OXTGroup *t_group = OXTGroup::takeungroupedornew();
	t_group -> makegroup(t_controls, t_parent);

	if (!t_group -> isdeleted())
	{
		// (A handler of newGroup may have selected something)
		OXTSelectedObjectsClear(false);
		t_group -> select();
		t_selected . push_back(OXTObjectHandle(t_group));
	}
	t_group -> message(OXTM_selected_object_changed);

	r_group = t_group;
	return ES_NORMAL;
}

////////////////////////////////////////////////////////////////////////////////

// Puts them on the clipboard, and with p_cut deletes them then. False when nothing was
// selected or can be copied
static bool toclipboard(bool p_cut)
{
	Objects& t_selected = OXTSelectedObjectsGetList();
	OXTSelectedObjectsForgetDeleted();
	if (t_selected . empty())
		return false;

	// First we construct the pickle of the list of selected objects
	//
	// AL-2014-02-14: [[ UnicodeFileFormat ]] When pickling for the clipboard, make sure it
	//   includes 2.7, 5.5 and 7.0 stackfile formats.
	OXTPickleContext *t_context = OXTObject::startpickling(true);

	// OK-2008-08-06: [[Bug 6794]] - If no objects were copied because the stack was password protected,
	// then don't write anything to the clipboard. Otherwise the OXTClipboard function returns "objects",
	// yet the clipboardData["objects"] will be empty.
	bool t_objects_were_copied = false;
	for (size_t i = 0; i < t_selected . size(); i++)
	{
		if (!t_selected[i] -> getstack() -> iskeyed())
			OXTScriptResultSet("can't cut object (stack is password protected)");
		else
		{
			OXTObject::continuepickling(t_context, t_selected[i], t_selected[i] -> getcard() -> getid());
			t_objects_were_copied = true;
		}
	}

	OXTAutoDataRef t_pickle;
	OXTObject::stoppickling(t_context, &t_pickle);
	bool t_success = *t_pickle != nil;

	// OK-2008-08-06: [[Bug 6794]] - Return here before writing to the clipboard to preserve the message in the result.
	if (!t_objects_were_copied)
		return false;

	// Now attempt to write it to the clipboard, whose current contents it
	// replaces
	OXTClipboard::AutoLock t_lock(OXTClipboard::GetSystemClipboard(), true);
	OXTClipboard::GetSystemClipboard() -> Clear();

	// Add the serialised objects to the clipboard
	if (t_success)
		t_success = OXTClipboard::GetSystemClipboard() -> AddLiveCodeObjects(*t_pickle);

	// If we are pasting just one object and it is an image, add it to the
	// clipboard as an image, too, so that other applications can paste it.
	if (t_success && t_selected . size() == 1 && t_selected . front() -> gettype() == CT_IMAGE)
	{
		// Failure to add the image to the clipboard is ignored as
		// (while sub-optimal), the paste was mostly successful.
		OXTAutoDataRef t_data;
		t_selected . front() . GetAs<OXTImage>() -> getclipboardtext(&t_data);
		if (*t_data != nil)
			OXTClipboard::GetSystemClipboard() -> AddImage(*t_data);
	}

	// Ensure out changes to the clipboard get pushed out to the OS
	//
	// OXT-Beyond: what is cut has to be there before it goes
	if (!t_lock . Unlock())
		t_success = false;

	if (!t_success)
	{
		OXTScriptResultSet("can't write to clipboard");
		return true;
	}

	// If we succeeded remove the objects if its a cut operation
	if (!p_cut || t_selected . empty())
		return true;

	OXTStackHandle t_stack = t_selected . front() -> getstack() -> GetHandle();
	while (!t_selected . empty())
	{
		// MW-2008-06-12: [[ Bug 6466 ]] Make sure we don't still delete an
		//   object if the stack is protected.
		// (A handler of the message of another may have deleted it)
		OXTObjectHandle t_handle = OXTSelectedObjectsTakeFirst();
		if (!t_handle . IsValid())
			continue;
		OXTObject *t_object = t_handle . Get();
		if (t_object -> getstack() -> iskeyed() && t_object -> del(true))
			t_object -> scheduledelete();
		if (t_handle . IsValid())
			t_handle -> deselect();
	}
	if (t_stack . IsValid())
		t_stack -> message(OXTM_selected_object_changed);
	return true;
}

bool OXTSelectedObjectsCopy(void)
{
	return toclipboard(false);
}

bool OXTSelectedObjectsCut(void)
{
	return toclipboard(true);
}

// Whether all of them can be deleted. (If not, why is in OXTeerror)
static bool aredeletable(void)
{
	Objects& t_selected = OXTSelectedObjectsGetList();
	for (size_t i = 0; i < t_selected . size(); i++)
		if (!t_selected[i] -> isdeletable(true))
			return false;
	return true;
}

bool OXTSelectedObjectsDelete(void)
{
	Objects& t_selected = OXTSelectedObjectsGetList();
	OXTSelectedObjectsForgetDeleted();
	if (t_selected . empty() || !aredeletable())
		return false;

	OXTUndoForget();

	OXTStackHandle t_stack = t_selected . front() -> getstack() -> GetHandle();
	while (!t_selected . empty())
	{
		// (A handler of the message of another may have deleted it)
		OXTObjectHandle t_object = OXTSelectedObjectsTakeFirst();
		if (!t_object . IsValid())
			continue;
		if (t_object -> gettype() < CT_GROUP)
		{
			t_object -> deselect();
			continue;
		}

		OXTControl *t_control = t_object . GetAs<OXTControl>();
		uint2 t_layer;
		uint4 t_group;
		t_control -> getplace(t_layer, t_group);

		if (t_control -> delforundo(true))
		{
			// (No scheduledelete() as the undo record now owns it)
			Ustruct *t_state = new (nothrow) Ustruct(UT_DELETE);
			t_state -> ud . place . layer = t_layer;
			t_state -> ud . place . group = t_group;
			OXTUndoSave(t_control, t_state);
		}
		else if (t_object . IsValid())
			t_object -> deselect();
	}
	if (t_stack . IsValid())
		t_stack -> message(OXTM_selected_object_changed);
	return true;
}

bool OXTSelectedObjectsCopyByKey(void)
{
	OXTErrorsLocked t_locked;
	return OXTSelectedObjectsCopy();
}

bool OXTSelectedObjectsCutByKey(void)
{
	OXTErrorsLocked t_locked;
	return OXTSelectedObjectsCut();
}

bool OXTSelectedObjectsDeleteByKey(void)
{
	OXTErrorsLocked t_locked;
	return OXTSelectedObjectsDelete();
}

////////////////////////////////////////////////////////////////////////////////
