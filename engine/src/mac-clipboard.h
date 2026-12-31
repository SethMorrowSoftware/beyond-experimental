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



#ifndef MAC_CLIPBOARD_H
#define MAC_CLIPBOARD_H


#include "raw-clipboard.h"

#import <AppKit/AppKit.h>

#include "foundation-auto.h"


class OXTMacRawClipboardItemRep :
public OXTRawClipboardItemRep
{
public:
    
    // Methods inherited from OXTRawClipboardItem
    virtual OXTStringRef CopyTypeString() const;
    virtual OXTDataRef CopyData() const;
    
private:
    
    // The representation is identified by an (item,index) tuple
    id m_item;
    NSUInteger m_index;
    
    // Cache of the StringRef identifying the data type and the DataRef holding
    // the data itself for this representation. These are only initialised when
    // the information is requested.
    mutable OXTAutoStringRef m_type;
    mutable OXTAutoDataRef m_data;
    
    
    // Lifetime is managed by the parent OXTMacRawClipboardItem
    friend class OXTMacRawClipboardItem;
    OXTMacRawClipboardItemRep(id p_item, NSUInteger p_index);
    OXTMacRawClipboardItemRep(id p_item, NSUInteger p_index, OXTStringRef p_type, OXTDataRef p_data);
    virtual ~OXTMacRawClipboardItemRep();
};


class OXTMacRawClipboard;

class OXTMacRawClipboardItem :
  public OXTRawClipboardItem
{
public:
    
    // Methods inherited from OXTRawClipboardItem
    virtual uindex_t GetRepresentationCount() const;
    virtual const OXTMacRawClipboardItemRep* FetchRepresentationAtIndex(uindex_t p_index) const;
    virtual bool AddRepresentation(OXTStringRef p_type, OXTDataRef p_bytes);
    virtual bool AddRepresentation(OXTStringRef p_type, render_callback_t, void* p_context);
    
    
private:
    
    friend class OXTMacRawClipboard;
    
    // Parent clipboard
    OXTMacRawClipboard* m_clipboard;
    
    // The object being wrapped
    id m_item;
    
    // Cache of the representation objects. Marked as mutable as the various
    // representation objects are only allocated when they are requested.
    mutable OXTAutoArray<OXTMacRawClipboardItemRep*> m_rep_cache;
    
    // Constructors. If no item is supplied, a new NSPasteboardItem will be
    // automatically created.
    OXTMacRawClipboardItem(OXTMacRawClipboard* p_clipboard);
    OXTMacRawClipboardItem(OXTMacRawClipboard* p_clipboard, id p_item);
    
    // Destructor
    virtual ~OXTMacRawClipboardItem();
};


class OXTMacRawClipboard :
  public OXTRawClipboard
{
public:
    
    // Methods inherited from OXTRawClipboard
    virtual uindex_t GetItemCount() const;
    virtual const OXTMacRawClipboardItem* GetItemAtIndex(uindex_t p_index) const;
    virtual OXTMacRawClipboardItem* GetItemAtIndex(uindex_t p_index);
    virtual void Clear();
    virtual bool IsOwned() const;
    virtual bool IsExternalData() const;
    virtual OXTMacRawClipboardItem* CreateNewItem();
    virtual bool AddItem(OXTRawClipboardItem* p_item);
    virtual bool PushUpdates();
    virtual bool PullUpdates();
    virtual bool FlushData();
    virtual uindex_t GetMaximumItemCount() const;
    virtual OXTStringRef GetKnownTypeString(OXTRawClipboardKnownType p_type) const;
    virtual OXTDataRef EncodeFileListForTransfer(OXTStringRef p_file_path) const;
    virtual OXTStringRef DecodeTransferredFileList(OXTDataRef p_encoded_path) const;
	virtual OXTDataRef EncodeHTMLFragmentForTransfer(OXTDataRef p_html) const;
	virtual OXTDataRef DecodeTransferredHTML(OXTDataRef p_html) const;
    
    // Constructor. The NSPasteboard being wrapped is required.
    OXTMacRawClipboard(NSPasteboard* p_pasteboard, bool p_release_globally = false);
    
    // Sets the clipboard as being dirty
    void SetDirty();
    
    // Converts a LiveCode-style RawClipboardData key into an OSX UTI
    static OXTStringRef CopyAsUTI(OXTStringRef p_key);
    
private:
    
    // The NSPasteboard being wrapped
    NSPasteboard* m_pasteboard;
    
    // Change count used to track ownership of the clipboard
    NSInteger m_last_changecount;
    
    // The array that we are pushing onto the clipboard
    NSMutableArray* m_items;
    
    // If true, the NSPasteboard must be released with releaseGlobally rather
    // than release.
    bool m_release_globally;
    
    // Indicates whether any changes have been made to the clipboard
    bool m_dirty;
    
    // Indicates that the data on the clipboard is from outside LiveCode
    bool m_external_data;
    
    
    // Table used to map from OXTRawClipboardKnownType constants to Apple's UTIs
    static const char* const s_clipboard_types[];
    
    
    // Destrutor
    virtual ~OXTMacRawClipboard();
};


#endif  /* ifndef MAC_CLIPBOARD_H */
