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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_CLIPBOARD_KEYS__
#define __OXT_CLIPBOARD_KEYS__

#include "exec-context.h"

// What the script language asks the clipboard, and what is dragged, for "is among the keys of"
// (OXTIs in operator.cpp): whether there is something of that kind. "raw" are the names that the
// system itself uses for the kinds, and "full" are the engine's names for all of them.

////////////////////////////////////////////////////////////////////////////////

void OXTPasteboardEvalIsAmongTheKeysOfTheClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);
void OXTPasteboardEvalIsNotAmongTheKeysOfTheClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);
void OXTPasteboardEvalIsAmongTheKeysOfTheDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);
void OXTPasteboardEvalIsNotAmongTheKeysOfTheDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);

void OXTPasteboardEvalIsAmongTheKeysOfTheRawClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);
void OXTPasteboardEvalIsNotAmongTheKeysOfTheRawClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);
void OXTPasteboardEvalIsAmongTheKeysOfTheRawDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);
void OXTPasteboardEvalIsNotAmongTheKeysOfTheRawDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);
void OXTPasteboardEvalIsAmongTheKeysOfTheFullClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);
void OXTPasteboardEvalIsNotAmongTheKeysOfTheFullClipboardData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);
void OXTPasteboardEvalIsAmongTheKeysOfTheFullDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);
void OXTPasteboardEvalIsNotAmongTheKeysOfTheFullDragData(OXTExecContext& ctxt, OXTNameRef p_key, bool& r_result);

////////////////////////////////////////////////////////////////////////////////

// Who answers. The engine's own is in exec-pasteboard.cpp, and a test can have another.
// p_dragged: what is dragged is meant, and not what is on the clipboard
class OXTClipboardKeysHost
{
public:
	virtual void IsAmongTheKeys(OXTExecContext& ctxt, bool p_dragged, OXTNameRef p_key, bool& r_result) = 0;
	virtual void IsAmongTheRawKeys(OXTExecContext& ctxt, bool p_dragged, OXTNameRef p_key, bool& r_result) = 0;
	virtual void IsAmongTheFullKeys(OXTExecContext& ctxt, bool p_dragged, OXTNameRef p_key, bool& r_result) = 0;

protected:
	// (nobody deletes one)
	~OXTClipboardKeysHost(void) = default;
};

// As long as there is none, there is nothing on the clipboard, and nothing is dragged
void OXTClipboardKeysSetHost(OXTClipboardKeysHost *p_host);

////////////////////////////////////////////////////////////////////////////////

#endif
