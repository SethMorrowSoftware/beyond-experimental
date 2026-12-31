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

#ifndef __LIBBROWSER_INTERNAL_H__
#define __LIBBROWSER_INTERNAL_H__

#include <libbrowser.h>

////////////////////////////////////////////////////////////////////////////////

typedef bool (*OXTBrowserIterateCallback)(OXTBrowser *p_browser, void *p_context);

////////////////////////////////////////////////////////////////////////////////
// C++ Implementation Class

// Browser implementation base class
class OXTBrowserBase : public OXTBrowser
{
public:
    OXTBrowserBase(void);
    virtual ~OXTBrowserBase(void);

	void SetNavigationRequestHandler(OXTBrowserNavigationRequestHandler *p_handler);
	void SetEventHandler(OXTBrowserEventHandler *p_handler);
	void SetJavaScriptHandler(OXTBrowserJavaScriptHandler *p_handler);
	void SetProgressHandler(OXTBrowserProgressHandler *p_handler);

	OXTBrowserNavigationRequestHandler *GetNavigationRequestHandler(void);
	OXTBrowserEventHandler *GetEventHandler(void);
	OXTBrowserJavaScriptHandler *GetJavaScriptHandler(void);
	OXTBrowserProgressHandler *GetProgressHandler(void);

	virtual bool OnNavigationRequest(OXTBrowserNavigationRequest *p_request);

	virtual void OnNavigationBegin(bool p_in_frame, const char *p_url);
	virtual void OnNavigationComplete(bool p_in_frame, const char *p_url);
	virtual void OnNavigationFailed(bool p_in_frame, const char *p_url, const char *p_error);
	virtual void OnDocumentLoadBegin(bool p_in_frame, const char *p_url);
	virtual void OnDocumentLoadComplete(bool p_in_frame, const char *p_url);
	virtual void OnDocumentLoadFailed(bool p_in_frame, const char *p_url, const char *p_error);
	
	virtual void OnNavigationRequestUnhandled(bool p_in_frame, const char *p_url);
	
	virtual void OnJavaScriptCall(const char *p_handler, OXTBrowserListRef p_params);

	virtual void OnProgressChanged(const char *p_url, uint32_t p_progress);

	static bool BrowserListAdd(OXTBrowser *p_browser);
	static void BrowserListRemove(OXTBrowser *p_browser);
	static bool BrowserListIterate(OXTBrowserIterateCallback p_callback, void *p_context);

private:
	struct OXTBrowserListEntry
	{
		OXTBrowser *browser;
		
		OXTBrowserListEntry *next;
	};
	
	static OXTBrowserListEntry *s_browser_list;
	
	OXTBrowserNavigationRequestHandler *m_navigation_request_handler;
	OXTBrowserEventHandler *m_event_handler;
	OXTBrowserJavaScriptHandler *m_javascript_handler;
	OXTBrowserProgressHandler *m_progress_handler;
};

////////////////////////////////////////////////////////////////////////////////

class OXTBrowserNavigationRequestBase : public OXTBrowserNavigationRequest
{
public:
	OXTBrowserNavigationRequestBase(const char *p_url, bool p_frame, OXTBrowserNavigationType p_type);
	virtual ~OXTBrowserNavigationRequestBase();
	
	virtual const char *GetURL(void);
	virtual bool IsFrame(void);
	virtual OXTBrowserNavigationType GetNavigationType(void);
	
	virtual void Continue(void) = 0;
	virtual void Cancel(void) = 0;

private:
	char *m_url;
	bool m_frame;
	OXTBrowserNavigationType m_navigation_type;
};

////////////////////////////////////////////////////////////////////////////////

typedef bool (*OXTBrowserFactoryCreationFunc)(OXTBrowserFactoryRef &r_factory);
struct OXTBrowserFactoryMap
{
	const char *factory_id;
	OXTBrowserFactoryRef instance;
	
	OXTBrowserFactoryCreationFunc constructor;
};

extern OXTBrowserFactoryMap* s_factory_list;

////////////////////////////////////////////////////////////////////////////////

// OXT-Beyond: a JSON array as a list, with the values CEF gives a
// javascriptHandler's parameters (libbrowser_json.cpp)
bool OXTBrowserListCreateFromJSON(const char *p_json, OXTBrowserListRef &r_list);

////////////////////////////////////////////////////////////////////////////////

bool OXTBrowserAddRunloopAction(OXTBrowserRunloopCallback p_callback, void *p_context);
void OXTBrowserRemoveRunloopAction(OXTBrowserRunloopCallback p_callback, void *p_context);
bool OXTBrowserRunloopWait();
void OXTBrowserRunloopBreakWait();

bool OXTBrowserMemoryAllocate(size_t p_size, void *&r_mem);
bool OXTBrowserMemoryReallocate(void *p_mem, size_t p_new_size, void *& r_new_mem);
void OXTBrowserMemoryDeallocate(void *p_mem);
void OXTBrowserMemoryClear(void *p_mem, size_t p_size);

inline bool OXTBrowserMemoryAllocateClear(size_t p_size, void *&r_mem)
{
	void *t_mem;
	if (!OXTBrowserMemoryAllocate(p_size, t_mem))
		return false;
	OXTBrowserMemoryClear(t_mem, p_size);
	r_mem = t_mem;
	return true;
}

template <class T>
inline bool OXTBrowserMemoryNew(T*&r_obj)
{
	return OXTBrowserMemoryAllocateClear(sizeof(T), (void*&)r_obj);
}

template <class T>
inline void OXTBrowserMemoryDelete(T* p_obj)
{
	OXTBrowserMemoryDeallocate(p_obj);
}

template<typename T>
inline bool OXTBrowserMemoryReallocate(T *p_block, size_t p_new_size, T*& r_new_block)
{
	return OXTBrowserMemoryReallocate((void*)p_block, p_new_size, (void*&)r_new_block);
}

template <class T>
inline bool OXTBrowserMemoryNewArray(uindex_t p_count, T*&r_array)
{
	return OXTBrowserMemoryAllocateClear(sizeof(T) * p_count, (void*&)r_array);
}

template <class T>
inline bool OXTBrowserMemoryResizeArray(uindex_t p_new_count, T*& x_array, uindex_t& x_count)
{
	if (OXTBrowserMemoryReallocate(x_array, p_new_count * sizeof(T), x_array))
	{
		if (p_new_count > x_count)
			OXTBrowserMemoryClear((uint8_t *)(x_array) + x_count * sizeof(T), (p_new_count - x_count) * sizeof(T));
		x_count = p_new_count;
		return true;
	}
	return false;
}

template <class T>
inline void OXTBrowserMemoryDeleteArray(T*p_array)
{
	OXTBrowserMemoryDeallocate(p_array);
}
template <class T>
inline void OXTBrowserMemoryClear(T &p_struct)
{
	OXTBrowserMemoryClear(&p_struct, sizeof(T));
}

////////////////////////////////////////////////////////////////////////////////

inline void OXTBrowserCStringAssign(char *&x_variable, char *p_value)
{
	if (x_variable == p_value)
		return;
		
	if (x_variable != nil)
		OXTCStringFree(x_variable);
	x_variable = p_value;
}

inline bool OXTBrowserCStringAssignCopy(char *&x_variable, const char *p_value)
{
	char *t_copy;
	if (!OXTCStringClone(p_value, t_copy))
		return false;
	
	OXTBrowserCStringAssign(x_variable, t_copy);
	return true;
}

////////////////////////////////////////////////////////////////////////////////

struct OXTBrowserValue
{
	OXTBrowserValueType type;
	union
	{
		bool boolean;
		int32_t integer;
		double double_val;
		char *utf8_string;
		OXTBrowserListRef array;
		OXTBrowserDictionaryRef dictionary;
	};
};

void OXTBrowserValueClear(OXTBrowserValue &p_value);
bool OXTBrowserValueCopy(const OXTBrowserValue &p_src, OXTBrowserValue &r_dst);

bool OXTBrowserValueSetBoolean(OXTBrowserValue &self, bool p_value);
bool OXTBrowserValueGetBoolean(OXTBrowserValue &self, bool &r_value);
bool OXTBrowserValueSetInteger(OXTBrowserValue &self, int32_t p_value);
bool OXTBrowserValueGetInteger(OXTBrowserValue &self, int32_t &r_value);
bool OXTBrowserValueSetDouble(OXTBrowserValue &self, double p_value);
bool OXTBrowserValueGetDouble(OXTBrowserValue &self, double &r_value);
bool OXTBrowserValueSetUTF8String(OXTBrowserValue &self, const char *p_value);
bool OXTBrowserValueGetUTF8String(OXTBrowserValue &self, char *&r_value);
bool OXTBrowserValueSetList(OXTBrowserValue &self, OXTBrowserListRef p_value);
bool OXTBrowserValueGetList(OXTBrowserValue &self, OXTBrowserListRef &r_value);
bool OXTBrowserValueSetDictionary(OXTBrowserValue &self, OXTBrowserDictionaryRef p_value);
bool OXTBrowserValueGetDictionary(OXTBrowserValue &self, OXTBrowserDictionaryRef &r_value);

bool OXTBrowserListSetValue(OXTBrowserListRef p_list, uint32_t p_index, const OXTBrowserValue &p_value);
bool OXTBrowserListGetValue(OXTBrowserListRef p_list, uint32_t p_index, OXTBrowserValue &r_value);
bool OXTBrowserListAppendValue(OXTBrowserListRef p_list, const OXTBrowserValue &p_value);

bool OXTBrowserDictionarySetValue(OXTBrowserDictionaryRef p_dict, const char *p_key, const OXTBrowserValue &p_value);
bool OXTBrowserDictionaryGetValue(OXTBrowserDictionaryRef p_dict, const char *p_key, OXTBrowserValue &r_value);

////////////////////////////////////////////////////////////////////////////////

#endif //__LIBBROWSER_INTERNAL_H__
