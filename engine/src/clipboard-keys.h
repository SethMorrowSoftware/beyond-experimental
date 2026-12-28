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

#ifndef __MC_CLIPBOARD_KEYS__
#define __MC_CLIPBOARD_KEYS__

#include "exec-context.h"

// What the script language asks the clipboard, and what is dragged, for "is among the keys of"
// (MCIs in operator.cpp): whether there is something of that kind. "raw" are the names that the
// system itself uses for the kinds, and "full" are the engine's names for all of them.

////////////////////////////////////////////////////////////////////////////////

void MCPasteboardEvalIsAmongTheKeysOfTheClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);
void MCPasteboardEvalIsNotAmongTheKeysOfTheClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);
void MCPasteboardEvalIsAmongTheKeysOfTheDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);
void MCPasteboardEvalIsNotAmongTheKeysOfTheDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);

void MCPasteboardEvalIsAmongTheKeysOfTheRawClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);
void MCPasteboardEvalIsNotAmongTheKeysOfTheRawClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);
void MCPasteboardEvalIsAmongTheKeysOfTheRawDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);
void MCPasteboardEvalIsNotAmongTheKeysOfTheRawDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);
void MCPasteboardEvalIsAmongTheKeysOfTheFullClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);
void MCPasteboardEvalIsNotAmongTheKeysOfTheFullClipboardData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);
void MCPasteboardEvalIsAmongTheKeysOfTheFullDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);
void MCPasteboardEvalIsNotAmongTheKeysOfTheFullDragData(MCExecContext& ctxt, MCNameRef p_key, bool& r_result);

////////////////////////////////////////////////////////////////////////////////

// Who answers. The engine's own is in exec-pasteboard.cpp, and a test can have another.
// p_dragged: what is dragged is meant, and not what is on the clipboard
class MCClipboardKeysHost
{
public:
	virtual void IsAmongTheKeys(MCExecContext& ctxt, bool p_dragged, MCNameRef p_key, bool& r_result) = 0;
	virtual void IsAmongTheRawKeys(MCExecContext& ctxt, bool p_dragged, MCNameRef p_key, bool& r_result) = 0;
	virtual void IsAmongTheFullKeys(MCExecContext& ctxt, bool p_dragged, MCNameRef p_key, bool& r_result) = 0;

protected:
	// (nobody deletes one)
	~MCClipboardKeysHost(void) = default;
};

// As long as there is none, there is nothing on the clipboard, and nothing is dragged
void MCClipboardKeysSetHost(MCClipboardKeysHost *p_host);

////////////////////////////////////////////////////////////////////////////////

#endif
