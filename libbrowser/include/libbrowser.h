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
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#ifndef __LIBBROWSER_H__
#define __LIBBROWSER_H__

////////////////////////////////////////////////////////////////////////////////
// C++ Implementation Class API

enum OXTBrowserNavigationType
{
	kOXTBrowserNavigationTypeFollowLink,
	kOXTBrowserNavigationTypeSubmitForm,
	kOXTBrowserNavigationTypeBackForward,
	kOXTBrowserNavigationTypeReload,
	kOXTBrowserNavigationTypeResubmitForm,
	kOXTBrowserNavigationTypeOther,
};

enum OXTBrowserDataDetectorType
{
	kOXTBrowserDataDetectorTypeNone = 0,
	
	kOXTBrowserDataDetectorTypePhoneNumberBit = 0,
	kOXTBrowserDataDetectorTypeLinkBit = 1,
	kOXTBrowserDataDetectorTypeEmailAddressBit = 2,
	kOXTBrowserDataDetectorTypeMapAddressBit = 3,
	kOXTBrowserDataDetectorTypeCalendarEventBit = 4,
	kOXTBrowserDataDetectorTypeTrackingNumberBit = 5,
	kOXTBrowserDataDetectorTypeFlightNumberBit = 6,
	kOXTBrowserDataDetectorTypeLookupSuggestionBit = 7,
	
	kOXTBrowserDataDetectorTypePhoneNumber = (1 << kOXTBrowserDataDetectorTypePhoneNumberBit),
	kOXTBrowserDataDetectorTypeLink = (1 << kOXTBrowserDataDetectorTypeLinkBit),
	kOXTBrowserDataDetectorTypeEmailAddress = (1 << kOXTBrowserDataDetectorTypeEmailAddressBit),
	kOXTBrowserDataDetectorTypeMapAddress = (1 << kOXTBrowserDataDetectorTypeMapAddressBit),
	kOXTBrowserDataDetectorTypeCalendarEvent = (1 << kOXTBrowserDataDetectorTypeCalendarEventBit),
	kOXTBrowserDataDetectorTypeTrackingNumber = (1 << kOXTBrowserDataDetectorTypeTrackingNumberBit),
	kOXTBrowserDataDetectorTypeFlightNumber = (1 << kOXTBrowserDataDetectorTypeFlightNumberBit),
	kOXTBrowserDataDetectorTypeLookupSuggestion = (1 << kOXTBrowserDataDetectorTypeLookupSuggestionBit),
	
	kOXTBrowserDataDetectorTypeAll =
		kOXTBrowserDataDetectorTypePhoneNumber |
		kOXTBrowserDataDetectorTypeLink |
		kOXTBrowserDataDetectorTypeEmailAddress |
		kOXTBrowserDataDetectorTypeMapAddress |
		kOXTBrowserDataDetectorTypeCalendarEvent |
		kOXTBrowserDataDetectorTypeTrackingNumber |
		kOXTBrowserDataDetectorTypeFlightNumber |
		kOXTBrowserDataDetectorTypeLookupSuggestion,
};

class OXTBrowserRefCounted
{
public:
	OXTBrowserRefCounted();
	virtual ~OXTBrowserRefCounted() {}
	
	void Retain();
	void Release();
	
	virtual void Destroy();
	
private:
	uint32_t m_ref_count;
};

class OXTBrowserNavigationRequest : public OXTBrowserRefCounted
{
public:
	virtual const char *GetURL(void) = 0;
	virtual bool IsFrame(void) = 0;
	virtual OXTBrowserNavigationType GetNavigationType(void) = 0;
	
	virtual void Continue(void) = 0;
	virtual void Cancel(void) = 0;
};

class OXTBrowser;
typedef class OXTBrowserList *OXTBrowserListRef;

// Navigation request handler interface
class OXTBrowserNavigationRequestHandler : public OXTBrowserRefCounted
{
public:
	virtual bool OnNavigationRequest(OXTBrowser *p_browser, OXTBrowserNavigationRequest *p_request) = 0;
};

// Event handler interface
class OXTBrowserEventHandler : public OXTBrowserRefCounted
{
public:
	virtual void OnNavigationBegin(OXTBrowser *p_browser, bool p_in_frame, const char *p_url) = 0;
	virtual void OnNavigationComplete(OXTBrowser *p_browser, bool p_in_frame, const char *p_url) = 0;
	virtual void OnNavigationFailed(OXTBrowser *p_browser, bool p_in_frame, const char *p_url, const char *p_error) = 0;
	virtual void OnDocumentLoadBegin(OXTBrowser *p_browser, bool p_in_frame, const char *p_url) = 0;
	virtual void OnDocumentLoadComplete(OXTBrowser *p_browser, bool p_in_frame, const char *p_url) = 0;
	virtual void OnDocumentLoadFailed(OXTBrowser *p_browser, bool p_in_frame, const char *p_url, const char *p_error) = 0;

	virtual void OnNavigationRequestUnhandled(OXTBrowser *p_browser, bool p_in_frame, const char *p_url) = 0;
};

// Javascript call handler
class OXTBrowserJavaScriptHandler : public OXTBrowserRefCounted
{
public:
	virtual void OnJavaScriptCall(OXTBrowser *p_browser, const char *p_handler, OXTBrowserListRef p_params) = 0;
};

// Progress update handler
class OXTBrowserProgressHandler : public OXTBrowserRefCounted
{
public:
	virtual void OnProgressChanged(OXTBrowser *p_browser, const char *p_url, uint32_t p_progress) = 0;
};

// Properties
enum OXTBrowserProperty
{
	kOXTBrowserVerticalScrollbarEnabled, /* BOOLEAN */
	kOXTBrowserHorizontalScrollbarEnabled, /* BOOLEAN */
	kOXTBrowserAllowNewWindows, /* BOOLEAN */
	kOXTBrowserEnableContextMenu, /* BOOLEAN */
	kOXTBrowserAllowUserInteraction, /* BOOLEAN */
	kOXTBrowserIsSecure, /* BOOLEAN */
	kOXTBrowserURL, /* STRING */
	kOXTBrowserHTMLText, /* STRING */
	kOXTBrowserUserAgent, /* STRING */
	kOXTBrowserJavaScriptHandlers, /* STRING */
	
	kOXTBrowseriOSDelayRequests, /* BOOLEAN */
	kOXTBrowseriOSAllowsInlineMediaPlayback, /* BOOLEAN */
	kOXTBrowseriOSMediaPlaybackRequiresUserAction, /* BOOLEAN */
	kOXTBrowseriOSAutoFit, /* BOOLEAN */

	kOXTBrowserCanGoForward, /* BOOLEAN */
	kOXTBrowserCanGoBack, /* BOOLEAN */
	kOXTBrowserDataDetectorTypes, /* INTEGER */
	kOXTBrowserScrollEnabled, /* BOOLEAN */
	kOXTBrowserScrollCanBounce, /* BOOLEAN */
};

// Convenience struct for rect properties
struct OXTBrowserRect
{
	int32_t left, top, right, bottom;
};

// Browser interface
class OXTBrowser : public OXTBrowserRefCounted
{
public:
	virtual void SetNavigationRequestHandler(OXTBrowserNavigationRequestHandler *p_handler) = 0;
	virtual void SetEventHandler(OXTBrowserEventHandler *p_handler) = 0;
	virtual void SetJavaScriptHandler(OXTBrowserJavaScriptHandler *p_handler) = 0;
	virtual void SetProgressHandler(OXTBrowserProgressHandler *p_handler) = 0;

	virtual void *GetNativeLayer() = 0;
	
	virtual bool GetRect(OXTBrowserRect &r_rect) = 0;
	virtual bool SetRect(const OXTBrowserRect &p_rect) = 0;
	
	virtual bool GetBoolProperty(OXTBrowserProperty p_property, bool &r_value) = 0;
	virtual bool SetBoolProperty(OXTBrowserProperty p_property, bool p_value) = 0;
	
	virtual bool GetStringProperty(OXTBrowserProperty p_property, char *&r_utf8_string) = 0;
	virtual bool SetStringProperty(OXTBrowserProperty p_property, const char *p_utf8_string) = 0;
	
	virtual bool GetIntegerProperty(OXTBrowserProperty p_property, int32_t &r_value) = 0;
	virtual bool SetIntegerProperty(OXTBrowserProperty p_property, int32_t p_value) = 0;
	
	virtual bool GoBack() = 0;
	virtual bool GoForward() = 0;
	virtual bool GoToURL(const char *p_url) = 0;
	virtual bool LoadHTMLText(const char *p_htmltext, const char *p_base_url) = 0;
	virtual bool StopLoading() = 0;
	virtual bool Reload() = 0;
	virtual bool EvaluateJavaScript(const char *p_script, char *&r_result) = 0;
};

// Browser factory interface
class OXTBrowserFactory : public OXTBrowserRefCounted
{
public:
	virtual bool CreateBrowser(void *p_display, void *p_parent_view, OXTBrowser *&r_browser) = 0;
};

////////////////////////////////////////////////////////////////////////////////
//
//  SYMBOL EXPORTS
//

/* OXT_BROWSER_DLLEXPORT should be applied to declarations.  
 * OXT_BROWSER_DLLEXPORT_DEF should be applied to definitions. These MUST 
 * be applied to functions for which there is a binding in browser.lcb
 * to avoid the symbols being dead stripped. */
#ifdef _WIN32
/* On Windows, declaring something as having "dllexport" storage
 * modifies the naming of the corresponding symbol, so the export
 * attribute must be attached to declarations (and possibly to the
 * definition *as well* if no separate declaration appears) */
#  ifdef _MSC_VER
#    define OXT_BROWSER_DLLEXPORT __declspec(dllexport)
#  else
#    define OXT_BROWSER_DLLEXPORT __attribute__((dllexport))
#  endif
#  define OXT_BROWSER_DLLEXPORT_DEF OXT_BROWSER_DLLEXPORT
#else
/* On non-Windows platforms, the external visibility of a symbol is
 * simply a property of its definition (i.e. whether or not it should
 * appear in the list of exported symbols). */
#  define OXT_BROWSER_DLLEXPORT
#  define OXT_BROWSER_DLLEXPORT_DEF __attribute__((__visibility__("default"), __used__))
#endif

////////////////////////////////////////////////////////////////////////////////
// C API

extern "C"
{
	
OXT_BROWSER_DLLEXPORT bool OXTBrowserLibraryInitialize();
OXT_BROWSER_DLLEXPORT void OXTBrowserLibraryFinalize();
	
typedef bool (*OXTBrowserAllocator)(size_t p_size, void *&r_mem);
typedef void (*OXTBrowserDeallocator)(void *p_mem);
typedef bool (*OXTBrowserReallocator)(void *p_mem, size_t p_new_size, void *&r_new_mem);
typedef bool (*OXTBrowserWaitFunction)(void);
typedef void (*OXTBrowserBreakWaitFunction)(void);
	
OXT_BROWSER_DLLEXPORT void OXTBrowserLibrarySetAllocator(OXTBrowserAllocator p_alloc);
OXT_BROWSER_DLLEXPORT void OXTBrowserLibrarySetDeallocator(OXTBrowserDeallocator p_dealloc);
OXT_BROWSER_DLLEXPORT void OXTBrowserLibrarySetReallocator(OXTBrowserReallocator p_realloc);
OXT_BROWSER_DLLEXPORT void OXTBrowserLibrarySetWaitFunction(OXTBrowserWaitFunction p_wait);
OXT_BROWSER_DLLEXPORT void OXTBrowserLibrarySetBreakWaitFunction(OXTBrowserBreakWaitFunction p_breakwait);

typedef void (*OXTBrowserRunloopCallback)(void *p_context);
	
OXT_BROWSER_DLLEXPORT bool OXTBrowserLibraryGetRunloopCallback(OXTBrowserRunloopCallback &r_callback, void *&r_context);

//////////

typedef class OXTBrowserList *OXTBrowserListRef;
typedef class OXTBrowserDictionary *OXTBrowserDictionaryRef;

enum OXTBrowserValueType
{
	kOXTBrowserValueTypeNone,
	kOXTBrowserValueTypeBoolean,
	kOXTBrowserValueTypeInteger,
	kOXTBrowserValueTypeDouble,
	kOXTBrowserValueTypeUTF8String,
	kOXTBrowserValueTypeList,
	kOXTBrowserValueTypeDictionary,
};
	
OXT_BROWSER_DLLEXPORT bool OXTBrowserListCreate(OXTBrowserListRef &r_browser, uint32_t p_size = 0);
OXT_BROWSER_DLLEXPORT OXTBrowserListRef OXTBrowserListRetain(OXTBrowserListRef p_list);
OXT_BROWSER_DLLEXPORT void OXTBrowserListRelease(OXTBrowserListRef p_list);
	
OXT_BROWSER_DLLEXPORT bool OXTBrowserListGetSize(OXTBrowserListRef p_list, uint32_t &r_size);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListGetType(OXTBrowserListRef p_list, uint32_t p_index, OXTBrowserValueType &r_type);
	
OXT_BROWSER_DLLEXPORT bool OXTBrowserListSetBoolean(OXTBrowserListRef p_list, uint32_t p_index, bool p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListSetInteger(OXTBrowserListRef p_list, uint32_t p_index, int32_t p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListSetDouble(OXTBrowserListRef p_list, uint32_t p_index, double p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListSetUTF8String(OXTBrowserListRef p_list, uint32_t p_index, const char *p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListSetList(OXTBrowserListRef p_list, uint32_t p_index, OXTBrowserListRef p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListSetDictionary(OXTBrowserListRef p_list, uint32_t p_index, OXTBrowserDictionaryRef p_value);
	
OXT_BROWSER_DLLEXPORT bool OXTBrowserListAppendBoolean(OXTBrowserListRef p_list, bool p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListAppendInteger(OXTBrowserListRef p_list, int32_t p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListAppendDouble(OXTBrowserListRef p_list, double p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListAppendUTF8String(OXTBrowserListRef p_list, const char *p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListAppendList(OXTBrowserListRef p_list, OXTBrowserListRef p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListAppendDictionary(OXTBrowserListRef p_list, OXTBrowserDictionaryRef p_value);
	
OXT_BROWSER_DLLEXPORT bool OXTBrowserListGetBoolean(OXTBrowserListRef p_list, uint32_t p_index, bool &r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListGetInteger(OXTBrowserListRef p_list, uint32_t p_index, int32_t &r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListGetDouble(OXTBrowserListRef p_list, uint32_t p_index, double &r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListGetUTF8String(OXTBrowserListRef p_list, uint32_t p_index, char *&r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListGetList(OXTBrowserListRef p_list, uint32_t p_index, OXTBrowserListRef &r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserListGetDictionary(OXTBrowserListRef p_list, uint32_t p_index, OXTBrowserDictionaryRef &r_value);
	
//////////

OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionaryCreate(OXTBrowserDictionaryRef &r_dict, uint32_t p_size = 0);
OXT_BROWSER_DLLEXPORT OXTBrowserDictionaryRef OXTBrowserDictionaryRetain(OXTBrowserDictionaryRef p_dict);
OXT_BROWSER_DLLEXPORT void OXTBrowserDictionaryRelease(OXTBrowserDictionaryRef p_dict);
	
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionaryGetType(OXTBrowserDictionaryRef p_dict, const char *p_key, OXTBrowserValueType &r_type);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionaryGetKeys(OXTBrowserDictionaryRef p_dict, char **&r_keys, uint32_t &r_count);

/* WORKAROUND - Can't currently dereference a Pointer-to-CString at the moment so need to provide key accessor functions */
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionaryGetKeyCount(OXTBrowserDictionaryRef p_dict, uint32_t &r_count);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionaryGetKey(OXTBrowserDictionaryRef p_dict, uint32_t p_index, char *&r_key);

OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionarySetBoolean(OXTBrowserDictionaryRef p_dict, const char *p_key, bool p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionarySetInteger(OXTBrowserDictionaryRef p_dict, const char *p_key, int32_t p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionarySetDouble(OXTBrowserDictionaryRef p_dict, const char *p_key, double p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionarySetUTF8String(OXTBrowserDictionaryRef p_dict, const char *p_key, const char *p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionarySetList(OXTBrowserDictionaryRef p_dict, const char *p_key, OXTBrowserListRef p_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionarySetDictionary(OXTBrowserDictionaryRef p_dict, const char *p_key, OXTBrowserDictionaryRef p_value);
	
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionaryGetBoolean(OXTBrowserDictionaryRef p_dict, const char *p_key, bool &r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionaryGetInteger(OXTBrowserDictionaryRef p_dict, const char *p_key, int32_t &r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionaryGetDouble(OXTBrowserDictionaryRef p_dict, const char *p_key, double &r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionaryGetUTF8String(OXTBrowserDictionaryRef p_dict, const char *p_key, char *&r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionaryGetList(OXTBrowserDictionaryRef p_dict, const char *p_key, OXTBrowserListRef &r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserDictionaryGetDictionary(OXTBrowserDictionaryRef p_dict, const char *p_key, OXTBrowserDictionaryRef &r_value);
	
//////////

typedef class OXTBrowserNavigationRequest *OXTBrowserNavigationRequestRef;

OXT_BROWSER_DLLEXPORT OXTBrowserNavigationRequestRef OXTBrowserNavigationRequestRetain(OXTBrowserNavigationRequestRef p_request);
OXT_BROWSER_DLLEXPORT void OXTBrowserNavigationRequestRelease(OXTBrowserNavigationRequestRef p_request);

OXT_BROWSER_DLLEXPORT bool OXTBrowserNavigationRequestGetURL(OXTBrowserNavigationRequestRef p_request, char* &r_url);
OXT_BROWSER_DLLEXPORT bool OXTBrowserNavigationRequestGetNavigationType(OXTBrowserNavigationRequestRef p_request, OXTBrowserNavigationType &r_type);
OXT_BROWSER_DLLEXPORT bool OXTBrowserNavigationRequestIsFrame(OXTBrowserNavigationRequestRef p_request, bool &r_frame);
OXT_BROWSER_DLLEXPORT bool OXTBrowserNavigationRequestContinue(OXTBrowserNavigationRequestRef p_request);
OXT_BROWSER_DLLEXPORT bool OXTBrowserNavigationRequestCancel(OXTBrowserNavigationRequestRef p_request);

//////////

typedef class OXTBrowser *OXTBrowserRef;
typedef class OXTBrowserFactory *OXTBrowserFactoryRef;

OXT_BROWSER_DLLEXPORT bool OXTBrowserFactoryGet(const char *p_factory_id, OXTBrowserFactoryRef &r_factory);
OXT_BROWSER_DLLEXPORT bool OXTBrowserFactoryCreateBrowser(OXTBrowserFactoryRef p_factory, void *p_display, void *p_parent_view, OXTBrowserRef &r_browser);

OXT_BROWSER_DLLEXPORT OXTBrowserRef OXTBrowserRetain(OXTBrowserRef p_browser);
OXT_BROWSER_DLLEXPORT void OXTBrowserRelease(OXTBrowserRef p_browser);

OXT_BROWSER_DLLEXPORT void *OXTBrowserGetNativeLayer(OXTBrowserRef p_browser);

OXT_BROWSER_DLLEXPORT bool OXTBrowserGetBoolProperty(OXTBrowserRef p_browser, OXTBrowserProperty p_property, bool &r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserSetBoolProperty(OXTBrowserRef p_browser, OXTBrowserProperty p_property, bool p_value);

OXT_BROWSER_DLLEXPORT bool OXTBrowserGetStringProperty(OXTBrowserRef p_browser, OXTBrowserProperty p_property, char *&r_utf8_string);
OXT_BROWSER_DLLEXPORT bool OXTBrowserSetStringProperty(OXTBrowserRef p_browser, OXTBrowserProperty p_property, const char *p_utf8_string);

OXT_BROWSER_DLLEXPORT bool OXTBrowserGetIntegerProperty(OXTBrowserRef p_browser, OXTBrowserProperty p_property, int32_t &r_value);
OXT_BROWSER_DLLEXPORT bool OXTBrowserSetIntegerProperty(OXTBrowserRef p_browser, OXTBrowserProperty p_property, int32_t p_value);

OXT_BROWSER_DLLEXPORT bool OXTBrowserGoBack(OXTBrowserRef p_browser);
OXT_BROWSER_DLLEXPORT bool OXTBrowserGoForward(OXTBrowserRef p_browser);
OXT_BROWSER_DLLEXPORT bool OXTBrowserGoToURL(OXTBrowserRef p_browser, const char *p_url);
OXT_BROWSER_DLLEXPORT bool OXTBrowserLoadHTMLText(OXTBrowserRef p_browser, const char *p_htmltext, const char *p_baseurl);
OXT_BROWSER_DLLEXPORT bool OXTBrowserStopLoading(OXTBrowserRef p_browser);
OXT_BROWSER_DLLEXPORT bool OXTBrowserReload(OXTBrowserRef p_browser);
OXT_BROWSER_DLLEXPORT bool OXTBrowserEvaluateJavaScript(OXTBrowserRef p_browser, const char *p_script, char *&r_result);

enum OXTBrowserNavigationEventType
{
	kOXTBrowserNavigationEventTypeNavigate,
	kOXTBrowserNavigationEventTypeDocumentLoad,
};

enum OXTBrowserNavigationState
{
	kOXTBrowserNavigationStateBegin,
	kOXTBrowserNavigationStateComplete,
	kOXTBrowserNavigationStateFailed,
	kOXTBrowserNavigationStateUnhandled,
};

typedef bool (*OXTBrowserNavigationRequestCallback)(void *p_context, OXTBrowserRef p_browser, OXTBrowserNavigationRequestRef p_request);
typedef void (*OXTBrowserNavigationCallback)(void *p_context, OXTBrowserRef p_browser, OXTBrowserNavigationEventType p_type, OXTBrowserNavigationState p_state, bool p_in_frame, const char *p_url, const char *p_error);
typedef void (*OXTBrowserJavaScriptCallback)(void *p_context, OXTBrowserRef p_browser, const char *p_handler, OXTBrowserListRef p_params);
typedef void (*OXTBrowserProgressCallback)(void *p_context, OXTBrowserRef p_browser, const char *p_url, uint32_t p_progress);

OXT_BROWSER_DLLEXPORT bool OXTBrowserSetNavigationRequestHandler(OXTBrowserRef p_browser, OXTBrowserNavigationRequestCallback p_callback, void *p_context);
OXT_BROWSER_DLLEXPORT bool OXTBrowserSetNavigationHandler(OXTBrowserRef p_browser, OXTBrowserNavigationCallback p_callback, void *p_context);
OXT_BROWSER_DLLEXPORT bool OXTBrowserSetJavaScriptHandler(OXTBrowserRef p_browser, OXTBrowserJavaScriptCallback p_callback, void *p_context);
OXT_BROWSER_DLLEXPORT bool OXTBrowserSetProgressHandler(OXTBrowserRef p_browser, OXTBrowserProgressCallback p_callback, void *p_context);

}

////////////////////////////////////////////////////////////////////////////////

#endif//__LIBBROWSER_H__
