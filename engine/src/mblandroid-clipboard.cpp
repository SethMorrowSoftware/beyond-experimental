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



#include "mblandroid-clipboard.h"


OXTRawClipboard* OXTRawClipboard::CreateSystemClipboard()
{
    return new OXTAndroidRawClipboard;
}

OXTRawClipboard* OXTRawClipboard::CreateSystemSelectionClipboard()
{
    return new OXTAndroidRawClipboard;
}

OXTRawClipboard* OXTRawClipboard::CreateSystemDragboard()
{
    return new OXTAndroidRawClipboard;
}


uindex_t OXTAndroidRawClipboard::GetItemCount() const
{
    return 0;
}

const OXTRawClipboardItem* OXTAndroidRawClipboard::GetItemAtIndex(uindex_t p_index) const
{
    return NULL;
}

OXTRawClipboardItem* OXTAndroidRawClipboard::GetItemAtIndex(uindex_t p_index)
{
    return NULL;
}

void OXTAndroidRawClipboard::Clear()
{
    ;
}

bool OXTAndroidRawClipboard::IsOwned() const
{
    return false;
}

bool OXTAndroidRawClipboard::IsExternalData() const
{
    return false;
}

OXTRawClipboardItem* OXTAndroidRawClipboard::CreateNewItem()
{
    return NULL;
}

bool OXTAndroidRawClipboard::AddItem(OXTRawClipboardItem* p_item)
{
    return false;
}

// No clipboard of the system's is behind this one, so there is nothing to push
// or to fetch, and no failure either: scripts find a clipboard that is empty
bool OXTAndroidRawClipboard::PushUpdates()
{
    return true;
}

bool OXTAndroidRawClipboard::PullUpdates()
{
    return true;
}

bool OXTAndroidRawClipboard::FlushData()
{
    return false;
}

uindex_t OXTAndroidRawClipboard::GetMaximumItemCount() const
{
    return 1;
}

OXTStringRef OXTAndroidRawClipboard::GetKnownTypeString(OXTRawClipboardKnownType p_type) const
{
    return NULL;
}

OXTDataRef OXTAndroidRawClipboard::EncodeFileListForTransfer(OXTStringRef p_file_list) const
{
    return NULL;
}

OXTStringRef OXTAndroidRawClipboard::DecodeTransferredFileList(OXTDataRef p_data) const
{
    return NULL;
}

OXTDataRef OXTAndroidRawClipboard::EncodeHTMLFragmentForTransfer(OXTDataRef p_html) const
{
	return NULL;
}

OXTDataRef OXTAndroidRawClipboard::DecodeTransferredHTML(OXTDataRef p_html) const
{
	return NULL;
}

