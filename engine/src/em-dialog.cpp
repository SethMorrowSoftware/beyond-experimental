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
extern "C" uint32_t OXTEmscriptenDialogOpen(uint32_t p_kind, uint32_t p_type, const unichar_t *p_title, size_t p_title_length, const unichar_t *p_message, size_t p_message_length, const unichar_t *p_buttons, size_t p_buttons_length, const unichar_t *p_text, size_t p_text_length);
extern "C" uint32_t OXTEmscriptenDialogPickFiles(const unichar_t *p_title, size_t p_title_length, const unichar_t *p_message, size_t p_message_length, bool p_multiple, bool p_folder, const unichar_t *p_accept, size_t p_accept_length, const unichar_t *p_labels, size_t p_labels_length);
extern "C" bool OXTEmscriptenDialogIsOpen(uint32_t p_id);
extern "C" int32_t OXTEmscriptenDialogGetButton(uint32_t p_id);
extern "C" bool OXTEmscriptenDialogGetText(uint32_t p_id, unichar_t **r_text, size_t *r_text_length);
extern "C" void OXTEmscriptenDialogRelease(uint32_t p_id);
extern "C" bool OXTEmscriptenOfferDownload(const unichar_t *p_path, size_t p_path_length);
extern "C" bool OXTEmscriptenOpenDocument(const unichar_t *p_path, size_t p_path_length);

/* Waits until the dialog <p_id> of the page is closed, then reads what
 * it returned and forgets it. The engine goes on running its timers
 * and answering the page's events meanwhile, as in the modal loop of a
 * desktop dialog; the dialog covers the stacks' windows, so they get
 * no clicks. A click on one of its buttons resumes the engine. */
static void
OXTEmscriptenDialogWait(uint32_t p_id, int32_t &r_button, OXTStringRef *r_text)
{
	while (!OXTEngineIsQuitting() && OXTEmscriptenDialogIsOpen(p_id))
	{
		if (OXTscreen->wait(60.0, True, True))
			break;
	}

	/* Closed by quitting (or a wait that could not yield): cancelled */
	if (OXTEmscriptenDialogIsOpen(p_id))
		r_button = -1;
	else
		r_button = OXTEmscriptenDialogGetButton(p_id);

	if (r_text != nil)
	{
		unichar_t *t_chars = nil;
		size_t t_length = 0;
		if (r_button < 0 ||
		    !OXTEmscriptenDialogGetText(p_id, &t_chars, &t_length) ||
		    !OXTStringCreateWithCharsAndRelease(t_chars, t_length, *r_text))
		{
			*r_text = OXTValueRetain(kOXTEmptyString);
		}
	}

	OXTEmscriptenDialogRelease(p_id);
}

/* Converts nil to empty and locks the string as UTF-16 */
static bool
OXTEmscriptenDialogLock(OXTAutoStringRefAsUTF16String &x_u16, OXTStringRef p_string)
{
	return x_u16.Lock(p_string != nil ? p_string : kOXTEmptyString);
}

bool
OXTEmscriptenShowDialog(OXTEmscriptenDialogKind p_kind,
                       uint32_t p_type,
                       OXTStringRef p_title,
                       OXTStringRef p_message,
                       OXTStringRef *p_buttons,
                       uindex_t p_button_count,
                       OXTStringRef p_text,
                       int32_t &r_button,
                       OXTStringRef *r_text)
{
	if (!OXTEmscriptenAsyncCanYield())
		return false;

	/* The buttons' labels, one per line */
	OXTAutoListRef t_list;
	OXTAutoStringRef t_labels;
	if (!OXTListCreateMutable('\n', &t_list))
		return false;
	for (uindex_t i = 0; i < p_button_count; i++)
	{
		OXTAutoStringRef t_label;
		if (!OXTStringMutableCopy(p_buttons[i], &t_label) ||
		    !OXTStringFindAndReplaceChar(*t_label, '\n', ' ', kOXTStringOptionCompareExact) ||
		    !OXTListAppend(*t_list, *t_label))
			return false;
	}
	if (!OXTListCopyAsString(*t_list, &t_labels))
		return false;

	OXTAutoStringRefAsUTF16String t_title_u16, t_message_u16, t_labels_u16, t_text_u16;
	if (!OXTEmscriptenDialogLock(t_title_u16, p_title) ||
	    !OXTEmscriptenDialogLock(t_message_u16, p_message) ||
	    !OXTEmscriptenDialogLock(t_labels_u16, *t_labels) ||
	    !OXTEmscriptenDialogLock(t_text_u16, p_text))
		return false;

	uint32_t t_id = OXTEmscriptenDialogOpen(p_kind, p_type,
	                                       t_title_u16.Ptr(), t_title_u16.Size(),
	                                       t_message_u16.Ptr(), t_message_u16.Size(),
	                                       t_labels_u16.Ptr(), t_labels_u16.Size(),
	                                       t_text_u16.Ptr(), t_text_u16.Size());

	OXTEmscriptenDialogWait(t_id, r_button, r_text);
	return true;
}

bool
OXTEmscriptenPickFiles(OXTStringRef p_title,
                      OXTStringRef p_message,
                      bool p_multiple,
                      bool p_folder,
                      OXTStringRef p_accept,
                      OXTStringRef &r_paths)
{
	if (!OXTEmscriptenAsyncCanYield())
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
	OXTAutoStringRef t_labels;
	if (!OXTStringCreateWithBytes(reinterpret_cast<const byte_t *>(t_labels_utf8), strlen(t_labels_utf8),
	                             kOXTStringEncodingUTF8, false, &t_labels))
		return false;

	OXTAutoStringRefAsUTF16String t_title_u16, t_message_u16, t_accept_u16, t_labels_u16;
	if (!OXTEmscriptenDialogLock(t_title_u16, p_title) ||
	    !OXTEmscriptenDialogLock(t_message_u16, p_message) ||
	    !OXTEmscriptenDialogLock(t_accept_u16, p_accept) ||
	    !OXTEmscriptenDialogLock(t_labels_u16, *t_labels))
		return false;

	uint32_t t_id = OXTEmscriptenDialogPickFiles(t_title_u16.Ptr(), t_title_u16.Size(),
	                                            t_message_u16.Ptr(), t_message_u16.Size(),
	                                            p_multiple, p_folder,
	                                            t_accept_u16.Ptr(), t_accept_u16.Size(),
	                                            t_labels_u16.Ptr(), t_labels_u16.Size());

	int32_t t_button;
	OXTAutoStringRef t_paths;
	OXTEmscriptenDialogWait(t_id, t_button, &(&t_paths));

	if (t_button >= 0 && !OXTStringIsEmpty(*t_paths))
		r_paths = OXTValueRetain(*t_paths);
	else
		r_paths = nil;
	return true;
}

bool
OXTEmscriptenDownloadFile(OXTStringRef p_path)
{
	OXTAutoStringRefAsUTF16String t_path_u16;
	return t_path_u16.Lock(p_path) &&
		OXTEmscriptenOfferDownload(t_path_u16.Ptr(), t_path_u16.Size());
}

bool
OXTEmscriptenShowDocument(OXTStringRef p_path)
{
	OXTAutoStringRefAsUTF16String t_path_u16;
	return t_path_u16.Lock(p_path) &&
		OXTEmscriptenOpenDocument(t_path_u16.Ptr(), t_path_u16.Size());
}
