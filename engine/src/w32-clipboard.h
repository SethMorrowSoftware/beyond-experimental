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


#ifndef W32_CLIPBOARD_H
#define W32_CLIPBOARD_H


#include "clipboard.h"
#include "foundation-auto.h"

#include <ObjIdl.h>


// Forward declarations of classes
class OXTWin32RawClipboardCommon;
class OXTWin32RawClipboard;
class OXTWin32RawClipboardNull;
class OXTWin32RawClipboardItem;
class OXTWin32RawClipboardItemRep;
class OXTWin32DataObject;
class OXTWin32DataObjectFormatEnum;


class OXTWin32RawClipboardItemRep :
  public OXTRawClipboardItemRep
{
public:
    
    // Inherited from OXTRawClipboardItemRep
    virtual OXTStringRef CopyTypeString() const;
    virtual OXTDataRef CopyData() const;
    
private:

    // Parent clipboard item structure
    OXTWin32RawClipboardItem* m_item;
    
    // The FORMATETC structure used by Windows to identify this representation
    FORMATETC m_format;

	// Cache of the type string and data for this representation
	mutable OXTAutoStringRef m_type;
	mutable OXTAutoDataRef m_bytes;

	// Controlled by the parent OXTWin32RawClipboardItem
	friend class OXTWin32RawClipboardItem;
	OXTWin32RawClipboardItemRep(OXTWin32RawClipboardItem* p_parent, const FORMATETC& p_format);
	OXTWin32RawClipboardItemRep(OXTWin32RawClipboardItem* p_parent, OXTStringRef p_type, OXTDataRef p_bytes);
	~OXTWin32RawClipboardItemRep();
};


class OXTWin32RawClipboardItem :
  public OXTRawClipboardItem
{
public:
    
    // Inherited from OXTRawClipboardItem
    virtual uindex_t GetRepresentationCount() const;
    virtual const OXTWin32RawClipboardItemRep* FetchRepresentationAtIndex(uindex_t p_index) const;
    virtual bool AddRepresentation(OXTStringRef p_type, OXTDataRef p_bytes);
    virtual bool AddRepresentation(OXTStringRef p_type, render_callback_t, void* p_context);
    
	// Returns the data object representing the clipboard data
	IDataObject* GetIDataObject() const;
    
    // Returns m_object cast to OXTWin32DataObject if the data is non-external.
    // Will return NULL if m_object_is_external is true.
    OXTWin32DataObject* GetDataObject();

private:
    
    // Parent clipboard
    OXTWin32RawClipboardCommon* m_clipboard;
    
    // The COM object containing the clipboard data
	bool m_object_is_external;
    IDataObject* m_object;

	// Array caching the representations of this item, and whether those of an
	// external object have been listed
	mutable OXTAutoArray<OXTWin32RawClipboardItemRep*> m_reps;
	mutable bool m_listed;

	// Lifetime is managed entirely by the parent OXTWin32RawClipboard
	friend class OXTWin32RawClipboardCommon;
	friend class OXTWin32RawClipboard;
	OXTWin32RawClipboardItem(OXTWin32RawClipboardCommon* p_parent, IDataObject* p_external_data);
	OXTWin32RawClipboardItem(OXTWin32RawClipboardCommon* p_parent);
	~OXTWin32RawClipboardItem();

	// Ensures that the representations have been loaded if the data is from
	// an external source. Does nothing if the data is local.
	void GenerateRepresentations() const;
};


class OXTWin32RawClipboardCommon :
  public OXTRawClipboard
{
public:
    
    // Inherited from OXTRawClipboard
    virtual uindex_t GetItemCount() const;
    virtual const OXTWin32RawClipboardItem* GetItemAtIndex(uindex_t p_index) const;
	virtual OXTWin32RawClipboardItem* GetItemAtIndex(uindex_t p_index);
    virtual void Clear();
    virtual bool IsOwned() const = 0;
    virtual bool IsExternalData() const;
    virtual OXTWin32RawClipboardItem* CreateNewItem();
    virtual bool AddItem(OXTRawClipboardItem* p_item);
    virtual bool PushUpdates() = 0;
    virtual bool PullUpdates() = 0;
    virtual bool FlushData() = 0;
    virtual uindex_t GetMaximumItemCount() const;
    virtual OXTStringRef GetKnownTypeString(OXTRawClipboardKnownType p_type) const;
    virtual OXTDataRef EncodeFileListForTransfer(OXTStringRef p_file_list) const;
	virtual OXTStringRef DecodeTransferredFileList(OXTDataRef p_data) const;
	virtual OXTDataRef EncodeHTMLFragmentForTransfer(OXTDataRef p_html) const;
	virtual OXTDataRef DecodeTransferredHTML(OXTDataRef p_html) const;
	virtual OXTDataRef EncodeBMPForTransfer(OXTDataRef p_bmp) const;
	virtual OXTDataRef DecodeTransferredBMP(OXTDataRef p_bmp) const;

	// Sets the clipboard as being dirty
	void SetDirty();

	// Replaces the item on the clipboard with the given IDataObject. This
	// also marks the clipboard as containing external data.
	bool SetToIDataObject(IDataObject* p_object);

	// Returns the atom for the given type string. If it hasn't been registered
	// yet, this function will do so and return it.
	static UINT CopyAtomForType(OXTStringRef p_type);

	// Returns a string associated with the given clipboard format atom
	static OXTStringRef CopyTypeForAtom(UINT p_atom);

protected:
    
	// The one (and only) item on the clipboard
	OXTWin32RawClipboardItem* m_item;

	// Information about the data on the clipboard
	bool m_dirty;			// Data has been modified
	bool m_external_data;	// Data is from outside LiveCode

	// Table of known type -> clipboard format mappings
	struct format_mapping { UINT atom; const char* string; };
	static format_mapping s_formats[];

	// Constructor
	OXTWin32RawClipboardCommon();

	// Destructor
	~OXTWin32RawClipboardCommon();
};

class OXTWin32RawClipboard :
  public OXTWin32RawClipboardCommon
{
public:

	// Inherited from OXTWin32RawClipboardCommon
	virtual bool IsOwned() const;
	virtual bool PushUpdates();
	virtual bool PullUpdates();
	virtual bool FlushData();

	OXTWin32RawClipboard();
};

class OXTWin32RawClipboardNull :
  public OXTWin32RawClipboardCommon
{
public:

	// Inherited from OXTWin32RawClipboardCommon
	virtual bool IsOwned() const;
	virtual bool PushUpdates();
	virtual bool PullUpdates();
	virtual bool FlushData();

	OXTWin32RawClipboardNull();
};


class OXTWin32DataObject :
  public IDataObject,
  public OXTMixinRefcounted<OXTWin32DataObject>
{
public:

	// Methods belonging to the IUnknown interface
	STDMETHODIMP_(ULONG) AddRef();		// Forwards to OXTAutoRefcounted::Retain
	STDMETHODIMP_(ULONG) Release();		// Note: hides OXTAutoRefcounted::Release (but forwards to it)
	STDMETHODIMP QueryInterface(REFIID riid, void** ppvObject);

	// Methods belonging to the IDataObject interface
	STDMETHODIMP DAdvise(FORMATETC* pformatetc, DWORD advf, IAdviseSink* pAdvSink, DWORD* pdwConnection);
	STDMETHODIMP DUnadvise(DWORD dwConnection);
	STDMETHODIMP EnumDAdvise(IEnumSTATDATA** ppenumAdvise);
	STDMETHODIMP EnumFormatEtc(DWORD dwDirection, IEnumFORMATETC** ppenumFormatEtc);
	STDMETHODIMP GetCanonicalFormatEtc(FORMATETC* pformatetcIn, FORMATETC* pformatetcOut);
	STDMETHODIMP GetData(FORMATETC* pformatetcIn, STGMEDIUM* pmedium);
	STDMETHODIMP GetDataHere(FORMATETC* pformatetc, STGMEDIUM* pmedium);
	STDMETHODIMP QueryGetData(FORMATETC* pformatetc);
	STDMETHODIMP SetData(FORMATETC* pformatetc, STGMEDIUM* pmedium, BOOL fRelease);

	// Adds a representation to this object
	bool AddRepresentation(OXTStringRef p_type, OXTDataRef p_bytes);

	// Constructor
	OXTWin32DataObject();

private:

	// The list of representations of this object
	OXTAutoStringRefArray m_types;
	OXTAutoDataRefArray m_bytes;

	// What others keep in this object. Windows does: the image of what is dragged,
	// which it shows only if it can put it here, and what became of the drag.
	// Those who want something of it know what to ask for: it is in no list.
	struct Kept { FORMATETC format; STGMEDIUM medium; };
	OXTAutoArray<Kept> m_kept;

	// Lifetime is managed through reference counting
	friend class OXTMixinRefcounted<OXTWin32DataObject>;
	~OXTWin32DataObject();

	// Utility method that finds the DataRef for the given FORMATETC
	HRESULT FindDataForFormat(FORMATETC* pformatetcIn, OXTDataRef& r_data);

	// Finds what others keep here, and gives it to one who asks for it
	const Kept* FindKept(const FORMATETC* p_format) const;
	HRESULT ShareKept(const Kept& p_kept, STGMEDIUM& r_medium);

	// The enumerator needs access to the internals of this class
	friend class OXTWin32DataObjectFormatEnum;
};


class OXTWin32DataObjectFormatEnum :
  public IEnumFORMATETC,
  public OXTMixinRefcounted<OXTWin32DataObjectFormatEnum>
{
public:

	// Methods belonging to the IUnknown interface
	STDMETHODIMP_(ULONG) AddRef();		// Forwards to OXTAutoRefcounted::Retain
	STDMETHODIMP_(ULONG) Release();		// Note: hides OXTAutoRefcounted::Release (but forwards to it)
	STDMETHODIMP QueryInterface(REFIID riid, void** ppvObject);

	// Methods belonging to the IEnumFORMATETC interface
	STDMETHODIMP Clone(IEnumFORMATETC **ppenum);
	STDMETHODIMP Next(ULONG celt, FORMATETC* rgelt, ULONG* pceltFetched);
	STDMETHODIMP Reset();
	STDMETHODIMP Skip(ULONG celt);

	// Constructor
	OXTWin32DataObjectFormatEnum(OXTWin32DataObject* p_object, uindex_t m_index = 0);

private:

	// The data object being wrapped and the current offset within that object
	OXTWin32DataObject* m_object;
	uindex_t m_index;

	// Destructor
	friend class OXTMixinRefcounted<OXTWin32DataObjectFormatEnum>;
	~OXTWin32DataObjectFormatEnum();
};


#endif  /* ifndef W32_CLIPBOARD_H */
