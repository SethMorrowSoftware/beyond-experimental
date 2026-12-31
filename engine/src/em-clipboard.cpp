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


#include "prefix.h"

#include "em-clipboard.h"


// Implemented in em-clipboard.js: gives the browser's clipboard the
// text, HTML and PNG image of the system clipboard (each nil if it has
// none)
extern "C" void OXTEmscriptenClipboardSetSystem(const byte_t *p_text, size_t p_text_length,
                                               const byte_t *p_html, size_t p_html_length,
                                               const byte_t *p_png, size_t p_png_length);


// The system clipboard, which em-clipboard.js fills with what the user
// pastes
static OXTEmscriptenRawClipboard *s_system_clipboard = nil;

// The types of the representations, as MIME types. The clipboard keeps
// text as UTF-8 only.
static const char * const s_formats[kOXTRawClipboardKnownTypeLast+1] =
{
    "text/plain;charset=utf-8",     // UTF-8 text
    NULL,                           // UTF-16 text
    NULL,                           // ISO-8859-1 text
    NULL,                           // MacRoman text
    NULL,                           // Windows codepage 1252 text

    "text/rtf",                     // Rich Text format
    "text/html",                    // HTML

    "image/png",                    // PNG image
    "image/gif",                    // GIF image
    "image/jpeg",                   // JPEG image
	"image/tiff",					// TIFF image
    NULL,                           // Windows metafile
    NULL,                           // Windows enhanced metafile
    NULL,                           // Windows bitmap
    NULL,                           // Windows v5 bitmap

    "application/x-revolution",     // LiveCode serialised objects
    "text/x-revolution-styled",     // LiveCode styled text

    NULL,                           // File path
    "application/x-livecode-file-list", // File path list (OXT-Beyond)
    NULL,                           // URL
    NULL,                           // URL list
};


OXTRawClipboard* OXTRawClipboard::CreateSystemClipboard()
{
    OXTEmscriptenRawClipboard *t_clipboard = new (nothrow) OXTEmscriptenRawClipboard(true);
    if (s_system_clipboard == nil)
        s_system_clipboard = t_clipboard;
    return t_clipboard;
}

OXTRawClipboard* OXTRawClipboard::CreateSystemSelectionClipboard()
{
    return new (nothrow) OXTEmscriptenRawClipboard(false);
}

OXTRawClipboard* OXTRawClipboard::CreateSystemDragboard()
{
    return new (nothrow) OXTEmscriptenRawClipboard(false);
}


////////////////////////////////////////////////////////////////////////////////


OXTEmscriptenRawClipboard::OXTEmscriptenRawClipboard(bool p_system) :
  m_item(NULL),
  m_system(p_system),
  m_dirty(false),
  m_external_data(false)
{
}

OXTEmscriptenRawClipboard::~OXTEmscriptenRawClipboard()
{
    if (s_system_clipboard == this)
        s_system_clipboard = nil;
    if (m_item != NULL)
        m_item->Release();
}

uindex_t OXTEmscriptenRawClipboard::GetItemCount() const
{
    return m_item == NULL ? 0 : 1;
}

const OXTEmscriptenRawClipboardItem* OXTEmscriptenRawClipboard::GetItemAtIndex(uindex_t p_index) const
{
    if (p_index > 0 || m_item == NULL)
        return NULL;
    m_item->Retain();
    return m_item;
}

OXTEmscriptenRawClipboardItem* OXTEmscriptenRawClipboard::GetItemAtIndex(uindex_t p_index)
{
    if (p_index > 0 || m_item == NULL)
        return NULL;
    m_item->Retain();
    return m_item;
}

void OXTEmscriptenRawClipboard::Clear()
{
    m_dirty = true;
    m_external_data = false;
    if (m_item != NULL)
        m_item->Release();
    m_item = NULL;
}

bool OXTEmscriptenRawClipboard::IsOwned() const
{
    // The data is the engine's unless the user pasted it in
    return !m_external_data;
}

bool OXTEmscriptenRawClipboard::IsExternalData() const
{
    return m_external_data;
}

OXTEmscriptenRawClipboardItem* OXTEmscriptenRawClipboard::CreateNewItem()
{
    // The clipboard holds one item
    if (m_item != NULL)
        return NULL;

    m_item = new (nothrow) OXTEmscriptenRawClipboardItem(this);
    if (m_item == NULL)
        return NULL;
    m_item->Retain();
    return m_item;
}

bool OXTEmscriptenRawClipboard::AddItem(OXTRawClipboardItem* p_item)
{
    // The item was added when it was created
    if (m_item != p_item)
        return false;

    m_dirty = true;
    return true;
}

// Fetches the data of a representation of the item, or nil
static OXTDataRef OXTEmscriptenClipboardCopyRep(const OXTEmscriptenRawClipboardItem *p_item, const char *p_type)
{
    if (p_item == NULL || p_type == NULL)
        return nil;
    const OXTRawClipboardItemRep *t_rep = p_item->FetchRepresentationByType(OXTSTR(p_type));
    if (t_rep == NULL)
        return nil;
    return t_rep->CopyData();
}

bool OXTEmscriptenRawClipboard::PushUpdates()
{
    if (!m_dirty)
        return true;
    m_dirty = false;

    // The browser's clipboard follows the system clipboard (and pasting
    // from it is what makes external data, so that is never pushed)
    if (!m_system || m_external_data)
        return true;

    OXTAutoDataRef t_text, t_html, t_png;
    t_text.Give(OXTEmscriptenClipboardCopyRep(m_item, s_formats[kOXTRawClipboardKnownTypeUTF8]));
    t_html.Give(OXTEmscriptenClipboardCopyRep(m_item, s_formats[kOXTRawClipboardKnownTypeHTML]));
    t_png.Give(OXTEmscriptenClipboardCopyRep(m_item, s_formats[kOXTRawClipboardKnownTypePNG]));

    OXTEmscriptenClipboardSetSystem(*t_text != nil ? OXTDataGetBytePtr(*t_text) : nil,
                                   *t_text != nil ? OXTDataGetLength(*t_text) : 0,
                                   *t_html != nil ? OXTDataGetBytePtr(*t_html) : nil,
                                   *t_html != nil ? OXTDataGetLength(*t_html) : 0,
                                   *t_png != nil ? OXTDataGetBytePtr(*t_png) : nil,
                                   *t_png != nil ? OXTDataGetLength(*t_png) : 0);
    return true;
}

bool OXTEmscriptenRawClipboard::PullUpdates()
{
    // What the user pastes is put on the clipboard when it is pasted
    // (OXTEmscriptenClipboardAddExternal), so there is nothing to fetch
    return true;
}

bool OXTEmscriptenRawClipboard::FlushData()
{
    return true;
}

uindex_t OXTEmscriptenRawClipboard::GetMaximumItemCount() const
{
    return 1;
}

OXTStringRef OXTEmscriptenRawClipboard::GetKnownTypeString(OXTRawClipboardKnownType p_type) const
{
    if (p_type > kOXTRawClipboardKnownTypeLast || s_formats[p_type] == NULL)
        return NULL;
    return OXTSTR(s_formats[p_type]);
}

// OXT-Beyond: a list of files is their paths in the engine's file
// system, one a line, as UTF-8. It stays in the page: the files that the
// user drops on a stack are copied into the engine's file system first
// (OXTEmscriptenHandleDrop(), em-dc.cpp), and the browser's clipboard
// only ever gets the paths as text.
OXTDataRef OXTEmscriptenRawClipboard::EncodeFileListForTransfer(OXTStringRef p_file_list) const
{
    OXTDataRef t_data = nil;
    if (!OXTStringEncode(p_file_list, kOXTStringEncodingUTF8, false, t_data))
        return NULL;
    return t_data;
}

OXTStringRef OXTEmscriptenRawClipboard::DecodeTransferredFileList(OXTDataRef p_data) const
{
    OXTStringRef t_list = nil;
    if (!OXTStringDecode(p_data, kOXTStringEncodingUTF8, false, t_list))
        return NULL;
    return t_list;
}

// HTML is UTF-8 throughout
OXTDataRef OXTEmscriptenRawClipboard::EncodeHTMLFragmentForTransfer(OXTDataRef p_html) const
{
	return OXTValueRetain(p_html);
}

OXTDataRef OXTEmscriptenRawClipboard::DecodeTransferredHTML(OXTDataRef p_html) const
{
	return OXTValueRetain(p_html);
}

void OXTEmscriptenRawClipboard::SetDirty()
{
    m_dirty = true;
}

void OXTEmscriptenRawClipboard::BeginExternalData()
{
    Clear();
    m_dirty = false;
    m_external_data = true;
    m_item = new (nothrow) OXTEmscriptenRawClipboardItem(this);
    if (m_item != NULL)
        m_item->Retain();
}

bool OXTEmscriptenRawClipboard::AddExternalData(OXTRawClipboardKnownType p_type, OXTDataRef p_bytes)
{
    OXTStringRef t_type = GetKnownTypeString(p_type);
    if (m_item == NULL || !m_external_data || t_type == NULL)
        return false;

    // AddRepresentation marks the clipboard dirty, but this data came
    // from the browser's clipboard
    bool t_success = m_item->AddRepresentation(t_type, p_bytes);
    m_dirty = false;
    return t_success;
}


////////////////////////////////////////////////////////////////////////////////


OXTEmscriptenRawClipboardItem::OXTEmscriptenRawClipboardItem(OXTEmscriptenRawClipboard* p_clipboard) :
  m_clipboard(p_clipboard),
  m_reps()
{
}

OXTEmscriptenRawClipboardItem::~OXTEmscriptenRawClipboardItem()
{
    for (uindex_t i = 0; i < m_reps.Size(); i++)
        delete m_reps[i];
}

uindex_t OXTEmscriptenRawClipboardItem::GetRepresentationCount() const
{
    return m_reps.Size();
}

const OXTEmscriptenRawClipboardItemRep* OXTEmscriptenRawClipboardItem::FetchRepresentationAtIndex(uindex_t p_index) const
{
    if (p_index >= m_reps.Size())
        return NULL;
    return m_reps[p_index];
}

bool OXTEmscriptenRawClipboardItem::AddRepresentation(OXTStringRef p_type, OXTDataRef p_bytes)
{
    if (p_type == NULL || p_bytes == NULL)
        return false;

    m_clipboard->SetDirty();

    // Replace the representation of this type, if there is one
    for (uindex_t i = 0; i < m_reps.Size(); i++)
    {
        if (OXTStringIsEqualTo(*m_reps[i]->m_type, p_type, kOXTStringOptionCompareExact))
        {
            m_reps[i]->m_bytes.Reset(p_bytes);
            return true;
        }
    }

    OXTEmscriptenRawClipboardItemRep *t_rep = new (nothrow) OXTEmscriptenRawClipboardItemRep(p_type, p_bytes);
    if (t_rep == NULL)
        return false;

    uindex_t t_index = m_reps.Size();
    if (!m_reps.Extend(t_index + 1))
    {
        delete t_rep;
        return false;
    }
    m_reps[t_index] = t_rep;
    return true;
}

bool OXTEmscriptenRawClipboardItem::AddRepresentation(OXTStringRef p_type, render_callback_t p_callback, void* p_context)
{
    // Data is never rendered on demand
    return false;
}


////////////////////////////////////////////////////////////////////////////////


OXTEmscriptenRawClipboardItemRep::OXTEmscriptenRawClipboardItemRep(OXTStringRef p_type, OXTDataRef p_bytes) :
  m_type(p_type),
  m_bytes(p_bytes)
{
}

OXTEmscriptenRawClipboardItemRep::~OXTEmscriptenRawClipboardItemRep()
{
}

OXTStringRef OXTEmscriptenRawClipboardItemRep::CopyTypeString() const
{
    return OXTValueRetain(*m_type);
}

OXTDataRef OXTEmscriptenRawClipboardItemRep::CopyData() const
{
    return OXTValueRetain(*m_bytes);
}


////////////////////////////////////////////////////////////////////////////////

// Called by em-clipboard.js when the user pastes into the page: the
// system clipboard's data becomes what was pasted, one representation
// at a time (p_type is a OXTRawClipboardKnownType)

extern "C" OXT_DLLEXPORT_DEF
void OXTEmscriptenClipboardBeginExternal()
{
    if (s_system_clipboard != nil)
        s_system_clipboard->BeginExternalData();
}

extern "C" OXT_DLLEXPORT_DEF
bool OXTEmscriptenClipboardAddExternal(uint32_t p_type, const byte_t *p_bytes, uint32_t p_length)
{
    if (s_system_clipboard == nil || p_type > kOXTRawClipboardKnownTypeLast)
        return false;

    OXTAutoDataRef t_data;
    if (!OXTDataCreateWithBytes(p_bytes, p_length, &t_data))
        return false;

    return s_system_clipboard->AddExternalData(OXTRawClipboardKnownType(p_type), *t_data);
}
