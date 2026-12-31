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


#ifndef EMSCRIPTEN_CLIPBOARD_H
#define EMSCRIPTEN_CLIPBOARD_H


#include "raw-clipboard.h"
#include "foundation-auto.h"


class OXTEmscriptenRawClipboard;
class OXTEmscriptenRawClipboardItem;


/* A representation of the item on a clipboard: its type and its data */
class OXTEmscriptenRawClipboardItemRep :
  public OXTRawClipboardItemRep
{
public:

    // Inherited from OXTRawClipboardItemRep
    virtual OXTStringRef CopyTypeString() const;
    virtual OXTDataRef CopyData() const;

private:

    OXTAutoStringRef m_type;
    OXTAutoDataRef m_bytes;

    // Controlled by the parent OXTEmscriptenRawClipboardItem
    friend class OXTEmscriptenRawClipboardItem;
    OXTEmscriptenRawClipboardItemRep(OXTStringRef p_type, OXTDataRef p_bytes);
    ~OXTEmscriptenRawClipboardItemRep();
};


class OXTEmscriptenRawClipboardItem :
  public OXTRawClipboardItem
{
public:

    // Inherited from OXTRawClipboardItem
    virtual uindex_t GetRepresentationCount() const;
    virtual const OXTEmscriptenRawClipboardItemRep* FetchRepresentationAtIndex(uindex_t p_index) const;
    virtual bool AddRepresentation(OXTStringRef p_type, OXTDataRef p_bytes);
    virtual bool AddRepresentation(OXTStringRef p_type, render_callback_t, void* p_context);

private:

    OXTEmscriptenRawClipboard* m_clipboard;
    OXTAutoArray<OXTEmscriptenRawClipboardItemRep*> m_reps;

    // Lifetime is managed by the parent OXTEmscriptenRawClipboard
    friend class OXTEmscriptenRawClipboard;
    OXTEmscriptenRawClipboardItem(OXTEmscriptenRawClipboard* p_clipboard);
    ~OXTEmscriptenRawClipboardItem();
};


/* The engine's clipboards on the web hold their data themselves: the
 * page cannot read the system's clipboard when it likes. The system
 * clipboard (the clipboard of the copy, cut and paste commands and of
 * the clipboardData) gives what is copied to the browser's clipboard,
 * and gets what the user pastes from it (em-clipboard.js). */
class OXTEmscriptenRawClipboard :
  public OXTRawClipboard
{
public:

    // Inherited from OXTRawClipboard
    virtual uindex_t GetItemCount() const;
    virtual const OXTEmscriptenRawClipboardItem* GetItemAtIndex(uindex_t p_index) const;
    virtual OXTEmscriptenRawClipboardItem* GetItemAtIndex(uindex_t p_index);
    virtual void Clear();
    virtual bool IsOwned() const;
    virtual bool IsExternalData() const;
    virtual OXTEmscriptenRawClipboardItem* CreateNewItem();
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

    // Marks the data as changed
    void SetDirty();

    // Replaces the data with what the user pasted into the page
    void BeginExternalData();
    bool AddExternalData(OXTRawClipboardKnownType p_type, OXTDataRef p_bytes);

    // p_system: the system clipboard, which the browser's clipboard
    // follows
    OXTEmscriptenRawClipboard(bool p_system);

private:

    ~OXTEmscriptenRawClipboard();

    // The clipboard's one item
    OXTEmscriptenRawClipboardItem* m_item;

    bool m_system;
    bool m_dirty;
    bool m_external_data;
};


#endif  /* ifndef EMSCRIPTEN_CLIPBOARD_H */
