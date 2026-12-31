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


#ifndef ANDROID_CLIPBOARD_H
#define ANDROID_CLIPBOARD_H


#include "raw-clipboard.h"
#include "foundation-auto.h"


class OXTAndroidRawClipboard :
  public OXTRawClipboard
{
public:
    
    // Inherited from OXTRawClipboard
    virtual uindex_t GetItemCount() const;
    virtual const OXTRawClipboardItem* GetItemAtIndex(uindex_t p_index) const;
    virtual OXTRawClipboardItem* GetItemAtIndex(uindex_t p_index);
    virtual void Clear();
    virtual bool IsOwned() const;
    virtual bool IsExternalData() const;
    virtual OXTRawClipboardItem* CreateNewItem();
    virtual bool AddItem(OXTRawClipboardItem* p_item);
    virtual bool PushUpdates();
    virtual bool PullUpdates();
    virtual bool FlushData();
    virtual uindex_t GetMaximumItemCount() const;
    virtual OXTStringRef GetKnownTypeString(OXTRawClipboardKnownType p_type) const;
    virtual OXTDataRef EncodeFileListForTransfer(OXTStringRef p_file_list) const;
    virtual OXTStringRef DecodeTransferredFileList(OXTDataRef p_data) const;
	virtual OXTDataRef EncodeHTMLFragmentForTransfer(OXTDataRef p_html) const;
	virtual OXTDataRef DecodeTransferredHTML(OXTDataRef p_html) const;
};


#endif  /* ifndef ANDROID_CLIPBOARD_H */
