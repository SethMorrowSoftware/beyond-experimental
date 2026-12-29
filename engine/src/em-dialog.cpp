/*                                                                     -*-c++-*-

Copyright (C) 2003-2015 LiveCode Ltd.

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

#include "prefix.h"

#include "em-dc.h"
#include "em-async.h"
#include "em-util.h"

#include "engine-stop.h"
#include "globals.h"
#include "uidc.h"

/* The dialogs that the engine shows in its page, and the files that it takes
 * from the user and gives to them. They need nothing of the stacks: what a
 * dialog waits with is the screen's. */

/* These functions are implemented in javascript (em-dialog.js) */
extern "C" uint32_t MCEmscriptenDialogOpen(uint32_t p_kind, uint32_t p_type, const unichar_t *p_title, size_t p_title_length, const unichar_t *p_message, size_t p_message_length, const unichar_t *p_buttons, size_t p_buttons_length, const unichar_t *p_text, size_t p_text_length);
extern "C" uint32_t MCEmscriptenDialogPickFiles(const unichar_t *p_title, size_t p_title_length, const unichar_t *p_message, size_t p_message_length, bool p_multiple, bool p_folder, const unichar_t *p_accept, size_t p_accept_length, const unichar_t *p_labels, size_t p_labels_length);
extern "C" bool MCEmscriptenDialogIsOpen(uint32_t p_id);
extern "C" int32_t MCEmscriptenDialogGetButton(uint32_t p_id);
extern "C" bool MCEmscriptenDialogGetText(uint32_t p_id, unichar_t **r_text, size_t *r_text_length);
extern "C" void MCEmscriptenDialogRelease(uint32_t p_id);
extern "C" bool MCEmscriptenOfferDownload(const unichar_t *p_path, size_t p_path_length);
extern "C" bool MCEmscriptenOpenDocument(const unichar_t *p_path, size_t p_path_length);

/* Waits until the dialog <p_id> of the page is closed, then reads what
 * it returned and forgets it. The engine goes on running its timers
 * and answering the page's events meanwhile, as in the modal loop of a
 * desktop dialog; the dialog covers the stacks' windows, so they get
 * no clicks. A click on one of its buttons resumes the engine. */
static void
MCEmscriptenDialogWait(uint32_t p_id, int32_t &r_button, MCStringRef *r_text)
{
	while (!MCEngineIsQuitting() && MCEmscriptenDialogIsOpen(p_id))
	{
		if (MCscreen->wait(60.0, True, True))
			break;
	}

	/* Closed by quitting (or a wait that could not yield): cancelled */
	if (MCEmscriptenDialogIsOpen(p_id))
		r_button = -1;
	else
		r_button = MCEmscriptenDialogGetButton(p_id);

	if (r_text != nil)
	{
		unichar_t *t_chars = nil;
		size_t t_length = 0;
		if (r_button < 0 ||
		    !MCEmscriptenDialogGetText(p_id, &t_chars, &t_length) ||
		    !MCStringCreateWithCharsAndRelease(t_chars, t_length, *r_text))
		{
			*r_text = MCValueRetain(kMCEmptyString);
		}
	}

	MCEmscriptenDialogRelease(p_id);
}

/* Converts nil to empty and locks the string as UTF-16 */
static bool
MCEmscriptenDialogLock(MCAutoStringRefAsUTF16String &x_u16, MCStringRef p_string)
{
	return x_u16.Lock(p_string != nil ? p_string : kMCEmptyString);
}

bool
MCEmscriptenShowDialog(MCEmscriptenDialogKind p_kind,
                       uint32_t p_type,
                       MCStringRef p_title,
                       MCStringRef p_message,
                       MCStringRef *p_buttons,
                       uindex_t p_button_count,
                       MCStringRef p_text,
                       int32_t &r_button,
                       MCStringRef *r_text)
{
	if (!MCEmscriptenAsyncCanYield())
		return false;

	/* The buttons' labels, one per line */
	MCAutoListRef t_list;
	MCAutoStringRef t_labels;
	if (!MCListCreateMutable('\n', &t_list))
		return false;
	for (uindex_t i = 0; i < p_button_count; i++)
	{
		MCAutoStringRef t_label;
		if (!MCStringMutableCopy(p_buttons[i], &t_label) ||
		    !MCStringFindAndReplaceChar(*t_label, '\n', ' ', kMCStringOptionCompareExact) ||
		    !MCListAppend(*t_list, *t_label))
			return false;
	}
	if (!MCListCopyAsString(*t_list, &t_labels))
		return false;

	MCAutoStringRefAsUTF16String t_title_u16, t_message_u16, t_labels_u16, t_text_u16;
	if (!MCEmscriptenDialogLock(t_title_u16, p_title) ||
	    !MCEmscriptenDialogLock(t_message_u16, p_message) ||
	    !MCEmscriptenDialogLock(t_labels_u16, *t_labels) ||
	    !MCEmscriptenDialogLock(t_text_u16, p_text))
		return false;

	uint32_t t_id = MCEmscriptenDialogOpen(p_kind, p_type,
	                                       t_title_u16.Ptr(), t_title_u16.Size(),
	                                       t_message_u16.Ptr(), t_message_u16.Size(),
	                                       t_labels_u16.Ptr(), t_labels_u16.Size(),
	                                       t_text_u16.Ptr(), t_text_u16.Size());

	MCEmscriptenDialogWait(t_id, r_button, r_text);
	return true;
}

bool
MCEmscriptenPickFiles(MCStringRef p_title,
                      MCStringRef p_message,
                      bool p_multiple,
                      bool p_folder,
                      MCStringRef p_accept,
                      MCStringRef &r_paths)
{
	if (!MCEmscriptenAsyncCanYield())
		return false;

	/* The labels of the buttons of the dialog that asks for a click to
	 * open the browser's file picker, when it needs one (UTF-8, for the
	 * ellipsis) */
	const char *t_labels_utf8;
	if (p_folder)
		t_labels_utf8 = "Cancel\nChoose Folder\u2026";
	else if (p_multiple)
		t_labels_utf8 = "Cancel\nChoose Files\u2026";
	else
		t_labels_utf8 = "Cancel\nChoose File\u2026";
	MCAutoStringRef t_labels;
	if (!MCStringCreateWithBytes(reinterpret_cast<const byte_t *>(t_labels_utf8), strlen(t_labels_utf8),
	                             kMCStringEncodingUTF8, false, &t_labels))
		return false;

	MCAutoStringRefAsUTF16String t_title_u16, t_message_u16, t_accept_u16, t_labels_u16;
	if (!MCEmscriptenDialogLock(t_title_u16, p_title) ||
	    !MCEmscriptenDialogLock(t_message_u16, p_message) ||
	    !MCEmscriptenDialogLock(t_accept_u16, p_accept) ||
	    !MCEmscriptenDialogLock(t_labels_u16, *t_labels))
		return false;

	uint32_t t_id = MCEmscriptenDialogPickFiles(t_title_u16.Ptr(), t_title_u16.Size(),
	                                            t_message_u16.Ptr(), t_message_u16.Size(),
	                                            p_multiple, p_folder,
	                                            t_accept_u16.Ptr(), t_accept_u16.Size(),
	                                            t_labels_u16.Ptr(), t_labels_u16.Size());

	int32_t t_button;
	MCAutoStringRef t_paths;
	MCEmscriptenDialogWait(t_id, t_button, &(&t_paths));

	if (t_button >= 0 && !MCStringIsEmpty(*t_paths))
		r_paths = MCValueRetain(*t_paths);
	else
		r_paths = nil;
	return true;
}

bool
MCEmscriptenDownloadFile(MCStringRef p_path)
{
	MCAutoStringRefAsUTF16String t_path_u16;
	return t_path_u16.Lock(p_path) &&
		MCEmscriptenOfferDownload(t_path_u16.Ptr(), t_path_u16.Size());
}

bool
MCEmscriptenShowDocument(MCStringRef p_path)
{
	MCAutoStringRefAsUTF16String t_path_u16;
	return t_path_u16.Lock(p_path) &&
		MCEmscriptenOpenDocument(t_path_u16.Ptr(), t_path_u16.Size());
}
