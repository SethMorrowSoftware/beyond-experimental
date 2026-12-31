/* Copyright (C) 2015 LiveCode Ltd.
 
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

#include "clipboard.h"

////////////////////////////////////////////////////////////////////////////////

// The clipboards that this program uses (clipboard.h)
struct OXTSystemClipboards
{
    OXTClipboard* clipboard = nullptr;
    OXTClipboard* selection = nullptr;
    OXTClipboard* dragboard = nullptr;
};

static OXTSystemClipboards s_system_clipboards;

OXTClipboard* OXTClipboard::GetSystemClipboard()
{
    return s_system_clipboards.clipboard;
}

OXTClipboard* OXTClipboard::GetSystemSelectionClipboard()
{
    return s_system_clipboards.selection;
}

OXTClipboard* OXTClipboard::GetSystemDragboard()
{
    return s_system_clipboards.dragboard;
}

void OXTClipboard::InitializeSystemClipboards()
{
    s_system_clipboards = OXTSystemClipboards();
}

void OXTClipboard::SetSystemClipboards(OXTClipboard *p_clipboard, OXTClipboard *p_selection, OXTClipboard *p_dragboard)
{
    s_system_clipboards.clipboard = p_clipboard;
    s_system_clipboards.selection = p_selection;
    s_system_clipboards.dragboard = p_dragboard;
}

////////////////////////////////////////////////////////////////////////////////

// Which of them this one is, and what is behind it: the clipboard of the system

bool OXTClipboard::IsDragboard() const
{
	return m_is_dragboard;
}

OXTRawClipboard* OXTClipboard::GetRawClipboard()
{
    return m_clipboard;
}

const OXTRawClipboard* OXTClipboard::GetRawClipboard() const
{
    return m_clipboard;
}
