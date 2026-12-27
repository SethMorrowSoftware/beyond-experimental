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

#include <core.h>

#include <libbrowser.h>
#include "libbrowser_cef.h"

#include <include/cef_app.h>
#include <include/cef_parser.h>

#include <Windows.h>

#include <algorithm>
#include <list>
#include <string>

#include "libbrowser_win.rc.h"

class MCCefWin32Browser : public MCCefBrowserBase
{
public:
	MCCefWin32Browser(HWND p_parent_window);
	virtual ~MCCefWin32Browser(void);

	virtual void OnNavigationBegin(bool p_in_frame, const char *p_url);
	virtual void OnNavigationComplete(bool p_in_frame, const char *p_url);
	virtual void OnNavigationFailed(bool p_in_frame, const char *p_url, const char *p_error);
	virtual void OnDocumentLoadBegin(bool p_in_frame, const char *p_url);
	virtual void OnDocumentLoadComplete(bool p_in_frame, const char *p_url);
	virtual void OnDocumentLoadFailed(bool p_in_frame, const char *p_url, const char *p_error);
	
	virtual void OnNavigationRequestUnhandled(bool p_in_frame, const char *p_url);
	
	virtual void OnJavaScriptCall(const char *p_handler, MCBrowserListRef p_params);
	
	bool GetHWND(HWND &r_hwnd);

	virtual void PlatformConfigureWindow(CefWindowInfo &r_info);

	virtual bool PlatformGetNativeLayer(void *&r_layer);	

	virtual bool PlatformSetVisible(bool p_visible);
	virtual bool PlatformGetVisible(bool &r_visible);

	virtual bool PlatformGetRect(MCBrowserRect &r_rect);
	virtual bool PlatformSetRect(const MCBrowserRect &p_rect);

	virtual bool PlatformRequestAuthCredentials(const MCCefAuthRequest &p_request);
	virtual void PlatformResetAuthRequests(bool p_page_left);

	virtual bool PlatformGetAllowUserInteraction(bool &r_allow_interaction);
	virtual bool PlatformSetAllowUserInteraction(bool p_allow_interaction);

private:
	bool CreateMessageWindow();
	bool DestroyMessageWindow();

	bool PostBrowserNavigationEvent(MCBrowserNavigationEventType p_type, MCBrowserNavigationState p_state, bool p_frame, const char *p_url, const char *p_error);
	bool PostJavaScriptCall(const char *p_handler, MCBrowserListRef p_params);

	// OXT-Beyond: the login box, used on the engine's thread only
	void AddAuthRequest(const MCCefAuthRequest &p_request);
	void CancelAuthRequests();
	void OpenAuthDialog();
	void CloseAuthDialog();
	void AnswerAuthDialog(bool p_login);
	static INT_PTR CALLBACK AuthDialogProc(HWND p_dialog, UINT p_message, WPARAM p_wparam, LPARAM p_lparam);
	friend LRESULT CALLBACK MCCefWin32MessageWndProc(HWND p_hwnd, UINT p_message, WPARAM p_wparam, LPARAM p_lparam);

	HWND m_parent_window;
	HWND m_message_window;

	// What this browser's pages need a name and a password for. The box, if it
	// is open, asks for the first.
	std::list<MCCefAuthRequest> m_auth_requests;
	// What the user has cancelled the box for on the page that there is
	std::list<MCCefAuthRequest> m_auth_cancelled;
	HWND m_auth_dialog = nil;
	// What had the focus before it
	HWND m_auth_focus = nil;
};

bool MCCefPlatformCreateBrowser(void *p_display, void *p_parent_view, MCCefBrowserBase *&r_browser)
{
	MCCefWin32Browser *t_browser;
	t_browser = new (nothrow) MCCefWin32Browser((HWND)p_parent_view);

	if (t_browser == nil)
		return false;

	r_browser = t_browser;

	return true;
}

void MCCefWin32Browser::PlatformConfigureWindow(CefWindowInfo &r_info)
{
	RECT t_rect;
	//int t_left, t_top, t_right, t_bottom;
	//GetRect(t_left, t_top, t_right, t_bottom);

	//::SetRect(&t_rect, t_left, t_top, t_right, t_bottom);
	::SetRect(&t_rect, 0, 0, 1, 1);

	// CEF 156 takes a CefRect
	r_info.SetAsChild(m_parent_window, CefRect(t_rect.left, t_rect.top, t_rect.right - t_rect.left, t_rect.bottom - t_rect.top));
}

bool MCCefWin32Browser::PlatformGetNativeLayer(void *&r_layer)
{
	return GetHWND((HWND&)r_layer);
}

MCCefWin32Browser::MCCefWin32Browser(HWND p_parent_window) : MCCefBrowserBase()
{
	m_parent_window = p_parent_window;

	CreateMessageWindow();
}

MCCefWin32Browser::~MCCefWin32Browser(void)
{
	CancelAuthRequests();
	DestroyMessageWindow();
}

bool MCCefWin32Browser::GetHWND(HWND &r_hwnd)
{
	CefRefPtr<CefBrowser> t_browser;
	t_browser = GetCefBrowser();

	if (t_browser == nil)
		return false;

	HWND t_handle;
	t_handle = t_browser->GetHost()->GetWindowHandle();

	if (t_handle == nil)
		return false;

	r_hwnd = t_handle;

	return true;
}

bool MCCefWin32Browser::PlatformGetRect(MCBrowserRect &r_rect)
{
	HWND t_handle;
	if (!GetHWND(t_handle))
		return false;

	RECT t_rect;
	if (!GetWindowRect(t_handle, &t_rect))
		return false;

	POINT t_origin;
	t_origin.x = t_rect.left;
	t_origin.y = t_rect.top;

	if (!ScreenToClient(m_parent_window, &t_origin))
		return false;

	OffsetRect(&t_rect, t_origin.x - t_rect.left, t_origin.y - t_rect.top);

	r_rect.left = t_rect.left;
	r_rect.top = t_rect.top;
	r_rect.right = t_rect.right;
	r_rect.bottom = t_rect.bottom;

	return true;
}

bool MCCefWin32Browser::PlatformSetRect(const MCBrowserRect &p_rect)
{
	HWND t_handle;
	if (!GetHWND(t_handle))
		return false;

	return TRUE == MoveWindow(t_handle, p_rect.left, p_rect.top, p_rect.right - p_rect.left, p_rect.bottom - p_rect.top, FALSE);
}

bool MCCefWin32Browser::PlatformGetVisible(bool &r_visible)
{
	HWND t_handle;
	if (!GetHWND(t_handle))
		return false;

	r_visible = IsWindowVisible(t_handle) == TRUE;

	return true;
}

bool MCCefWin32Browser::PlatformSetVisible(bool p_visible)
{
	HWND t_handle;
	if (!GetHWND(t_handle))
		return false;

	ShowWindow(t_handle, p_visible ? SW_SHOW : SW_HIDE);

	return true;
}

bool MCCefWin32Browser::PlatformGetAllowUserInteraction(bool &r_value)
{
	HWND t_handle;
	if (!GetHWND(t_handle))
		return false;

	r_value = IsWindowEnabled(t_handle) == TRUE;
	return true;
}

bool MCCefWin32Browser::PlatformSetAllowUserInteraction(bool p_value)
{
	HWND t_handle;
	if (!GetHWND(t_handle))
		return false;

	return EnableWindow(t_handle, (p_value) ? TRUE : FALSE) == TRUE;
}

////////////////////////////////////////////////////////////////////////////////

void MCCefWin32Browser::OnNavigationBegin(bool p_in_frame, const char *p_url)
{
	PostBrowserNavigationEvent(kMCBrowserNavigationEventTypeNavigate, kMCBrowserNavigationStateBegin, p_in_frame, p_url, nil);
}

void MCCefWin32Browser::OnNavigationComplete(bool p_in_frame, const char *p_url)
{
	PostBrowserNavigationEvent(kMCBrowserNavigationEventTypeNavigate, kMCBrowserNavigationStateComplete, p_in_frame, p_url, nil);
}

void MCCefWin32Browser::OnNavigationFailed(bool p_in_frame, const char *p_url, const char *p_error)
{
	PostBrowserNavigationEvent(kMCBrowserNavigationEventTypeNavigate, kMCBrowserNavigationStateFailed, p_in_frame, p_url, p_error);
}

void MCCefWin32Browser::OnDocumentLoadBegin(bool p_in_frame, const char *p_url)
{
	PostBrowserNavigationEvent(kMCBrowserNavigationEventTypeDocumentLoad, kMCBrowserNavigationStateBegin, p_in_frame, p_url, nil);
}

void MCCefWin32Browser::OnDocumentLoadComplete(bool p_in_frame, const char *p_url)
{
	PostBrowserNavigationEvent(kMCBrowserNavigationEventTypeDocumentLoad, kMCBrowserNavigationStateComplete, p_in_frame, p_url, nil);
}

void MCCefWin32Browser::OnDocumentLoadFailed(bool p_in_frame, const char *p_url, const char *p_error)
{
	PostBrowserNavigationEvent(kMCBrowserNavigationEventTypeDocumentLoad, kMCBrowserNavigationStateFailed, p_in_frame, p_url, p_error);
}

void MCCefWin32Browser::OnNavigationRequestUnhandled(bool p_in_frame, const char *p_url)
{
	PostBrowserNavigationEvent(kMCBrowserNavigationEventTypeNavigate, kMCBrowserNavigationStateUnhandled, p_in_frame, p_url, nil);
}

void MCCefWin32Browser::OnJavaScriptCall(const char *p_handler, MCBrowserListRef p_params)
{
	PostJavaScriptCall(p_handler, p_params);
}
	
////////////////////////////////////////////////////////////////////////////////

HINSTANCE MCWin32BrowserGetHINSTANCE();

#define MCCEFWIN32_MSGWNDCLASS "MCCEFWIN32MSGWINDOW"
#define MCCEFWIN32_MESSAGE_BROWSER_NAVIGATION_EVENT (WM_USER + 0)
#define MCCEFWIN32_MESSAGE_JAVASCRIPT_CALL (WM_USER + 1)
#define MCCEFWIN32_MESSAGE_AUTH_REQUEST (WM_USER + 2)
#define MCCEFWIN32_MESSAGE_RESET_AUTH_REQUESTS (WM_USER + 3)
#define MCCEFWIN32_MESSAGE_OPEN_AUTH_DIALOG (WM_USER + 4)
// (to the box itself: a dialog has messages of its own from WM_USER on)
#define MCCEFWIN32_MESSAGE_CLOSE_AUTH_DIALOG (WM_APP + 0)

LRESULT CALLBACK MCCefWin32MessageWndProc(HWND p_hwnd, UINT p_message, WPARAM p_wparam, LPARAM p_lparam);
bool MCCefWin32Browser::CreateMessageWindow()
{
	HINSTANCE t_hinstance;
	t_hinstance = MCWin32BrowserGetHINSTANCE();

	WNDCLASSEX t_wnd_class;
	MCBrowserMemoryClear(t_wnd_class);
	t_wnd_class.cbSize = sizeof(WNDCLASSEX);
	t_wnd_class.lpfnWndProc = MCCefWin32MessageWndProc;
	t_wnd_class.hInstance = t_hinstance;
	t_wnd_class.lpszClassName = MCCEFWIN32_MSGWNDCLASS;
	RegisterClassEx(&t_wnd_class);

	m_message_window = CreateWindow(MCCEFWIN32_MSGWNDCLASS, 0, 0, 0, 0, 0, 0, HWND_MESSAGE, 0, t_hinstance, 0);

	if (m_message_window == nil)
		return false;

	SetWindowLongPtr(m_message_window, GWLP_USERDATA, (LONG_PTR)this);

	return m_message_window != nil;
}

bool MCCefWin32Browser::DestroyMessageWindow()
{
	if (m_message_window == nil)
		return true;

	// OXT-Beyond: requests that came too late. Letting go of one cancels it.
	MSG t_message;
	while (PeekMessageW(&t_message, m_message_window, MCCEFWIN32_MESSAGE_AUTH_REQUEST, MCCEFWIN32_MESSAGE_AUTH_REQUEST, PM_REMOVE | PM_QS_POSTMESSAGE))
		delete reinterpret_cast<MCCefAuthRequest*>(t_message.wParam);

	if (!DestroyWindow(m_message_window))
		return false;

	m_message_window = nil;
	return true;
}

struct MCCefBrowserNavigationEvent
{
	MCBrowserNavigationEventType type;
	MCBrowserNavigationState state;
	bool frame;
	char *url;
	char *error;
};

struct MCCefBrowserJavaScriptCallEvent
{
	char *handler;
	MCBrowserListRef params;
};

void MCCefBrowserNavigationEventDestroy(MCCefBrowserNavigationEvent *p_event)
{
	if (p_event != nil)
	{
		if (p_event->url != nil)
			MCCStringFree(p_event->url);
		if (p_event->error != nil)
			MCCStringFree(p_event->error);

		MCBrowserMemoryDelete(p_event);
	}
}

bool MCCefBrowserNavigationEventCreate(MCBrowserNavigationEventType p_type, MCBrowserNavigationState p_state, bool p_frame, const char *p_url, const char *p_error, MCCefBrowserNavigationEvent *&r_event)
{
	bool t_success;
	t_success = true;

	MCCefBrowserNavigationEvent *t_event;
	t_event = nil;

	t_success = MCBrowserMemoryNew(t_event);

	if (t_success && p_url != nil)
		t_success = MCCStringClone(p_url, t_event->url);

	if (t_success && p_error != nil)
		t_success = MCCStringClone(p_error, t_event->error);

	if (t_success)
	{
		t_event->type = p_type;
		t_event->state = p_state;
		t_event->frame = p_frame;

		r_event = t_event;
	}
	else
		MCCefBrowserNavigationEventDestroy(t_event);

	return t_success;
}

void MCCefBrowserJavaScriptCallEventDestroy(MCCefBrowserJavaScriptCallEvent *p_event)
{
	if (p_event != nil)
	{
		if (p_event->handler != nil)
			MCCStringFree(p_event->handler);
		if (p_event->params != nil)
			MCBrowserListRelease(p_event->params);

		MCBrowserMemoryDelete(p_event);
	}
}

bool MCCefBrowserJavaScriptCallEventCreate(const char *p_handler, MCBrowserListRef p_params, MCCefBrowserJavaScriptCallEvent *&r_event)
{
	bool t_success;
	t_success = true;

	MCCefBrowserJavaScriptCallEvent *t_event;
	t_event = nil;

	t_success = MCBrowserMemoryNew(t_event);

	if (t_success)
		t_success = MCCStringClone(p_handler, t_event->handler);

	if (t_success)
	{
		t_event->params = MCBrowserListRetain(p_params);
		r_event = t_event;
	}
	else
		MCCefBrowserJavaScriptCallEventDestroy(t_event);

	return t_success;
}

bool MCCefWin32Browser::PostBrowserNavigationEvent(MCBrowserNavigationEventType p_type, MCBrowserNavigationState p_state, bool p_frame, const char *p_url, const char *p_error)
{
	MCCefBrowserNavigationEvent *t_event;
	t_event = nil;
	if (!MCCefBrowserNavigationEventCreate(p_type, p_state, p_frame, p_url, p_error, t_event))
		return false;

	if (!PostMessage(m_message_window, MCCEFWIN32_MESSAGE_BROWSER_NAVIGATION_EVENT, (WPARAM)t_event, 0))
	{
		MCCefBrowserNavigationEventDestroy(t_event);
		return false;
	}

	return true;
}

bool MCCefWin32Browser::PostJavaScriptCall(const char *p_handler, MCBrowserListRef p_params)
{
	MCCefBrowserJavaScriptCallEvent *t_event;
	t_event = nil;
	if (!MCCefBrowserJavaScriptCallEventCreate(p_handler, p_params, t_event))
		return false;

	if (!PostMessage(m_message_window, MCCEFWIN32_MESSAGE_JAVASCRIPT_CALL, (WPARAM)t_event, 0))
	{
		MCCefBrowserJavaScriptCallEventDestroy(t_event);
		return false;
	}

	return true;
}

LRESULT CALLBACK MCCefWin32MessageWndProc(HWND p_hwnd, UINT p_message, WPARAM p_wparam, LPARAM p_lparam)
{
	MCCefWin32Browser *t_browser;
	t_browser = reinterpret_cast<MCCefWin32Browser*>(GetWindowLongPtr(p_hwnd, GWLP_USERDATA));

	switch (p_message)
	{
	case MCCEFWIN32_MESSAGE_BROWSER_NAVIGATION_EVENT:
		{
			MCCefBrowserNavigationEvent *t_event;
			t_event = reinterpret_cast<MCCefBrowserNavigationEvent*>(p_wparam);

			MCBrowserEventHandler *t_event_handler;
			t_event_handler = t_browser->GetEventHandler();

			if (t_event_handler != nil)
			{
				switch (t_event->type)
				{
				case kMCBrowserNavigationEventTypeNavigate:
					switch (t_event->state)
					{
					case kMCBrowserNavigationStateBegin:
						t_event_handler->OnNavigationBegin(t_browser, t_event->frame, t_event->url);
						break;

					case kMCBrowserNavigationStateComplete:
						t_event_handler->OnNavigationComplete(t_browser, t_event->frame, t_event->url);
						break;

					case kMCBrowserNavigationStateFailed:
						t_event_handler->OnNavigationFailed(t_browser, t_event->frame, t_event->url, t_event->error);
						break;

					case kMCBrowserNavigationStateUnhandled:
						t_event_handler->OnNavigationRequestUnhandled(t_browser, t_event->frame, t_event->url);
						break;
					}
					break;

				case kMCBrowserNavigationEventTypeDocumentLoad:
					switch (t_event->state)
					{
					case kMCBrowserNavigationStateBegin:
						t_event_handler->OnDocumentLoadBegin(t_browser, t_event->frame, t_event->url);
						break;

					case kMCBrowserNavigationStateComplete:
						t_event_handler->OnDocumentLoadComplete(t_browser, t_event->frame, t_event->url);
						break;

					case kMCBrowserNavigationStateFailed:
						t_event_handler->OnDocumentLoadFailed(t_browser, t_event->frame, t_event->url, t_event->error);
						break;
					}
					break;
				}
			}

			MCCefBrowserNavigationEventDestroy(t_event);
		}
		break;

	case MCCEFWIN32_MESSAGE_JAVASCRIPT_CALL:
		{
			MCCefBrowserJavaScriptCallEvent *t_event;
			t_event = reinterpret_cast<MCCefBrowserJavaScriptCallEvent*>(p_wparam);

			MCBrowserJavaScriptHandler *t_handler;
			t_handler = t_browser->GetJavaScriptHandler();

			if (t_handler != nil)
			{
				t_handler->OnJavaScriptCall(t_browser, t_event->handler, t_event->params);
			}

			MCCefBrowserJavaScriptCallEventDestroy(t_event);
		}
		break;

	case MCCEFWIN32_MESSAGE_AUTH_REQUEST:
		{
			MCCefAuthRequest *t_request;
			t_request = reinterpret_cast<MCCefAuthRequest*>(p_wparam);

			t_browser->AddAuthRequest(*t_request);

			delete t_request;
		}
		break;

	case MCCEFWIN32_MESSAGE_RESET_AUTH_REQUESTS:
		t_browser->m_auth_cancelled.clear();
		if (p_wparam)
			t_browser->CancelAuthRequests();
		break;

	case MCCEFWIN32_MESSAGE_OPEN_AUTH_DIALOG:
		t_browser->OpenAuthDialog();
		break;

	default:
		break;
	}

	return DefWindowProc(p_hwnd, p_message, p_wparam, p_lparam);
}

////////////////////////////////////////////////////////////////////////////////

// IM-2014-01-28: [[ HiDPI ]] Weak-linked IsProcessDPIAware function
typedef BOOL (WINAPI *IsProcessDPIAwarePtr)(VOID);
bool MCCefWin32IsProcessDPIAware(BOOL &r_result)
{
	static IsProcessDPIAwarePtr s_IsProcessDPIAware = NULL;
	static bool s_init = true;

	if (s_init)
	{
		s_IsProcessDPIAware = (IsProcessDPIAwarePtr)GetProcAddress(GetModuleHandleA("user32.dll"), "IsProcessDPIAware");
		s_init = false;
	}

	if (s_IsProcessDPIAware == NULL)
		return false;

	r_result = s_IsProcessDPIAware();

	return true;
}

bool MCCefPlatformGetHiDPIEnabled()
{
	BOOL t_result;
	if (!MCCefWin32IsProcessDPIAware(t_result))
		return false;

	return t_result;
}

////////////////////////////////////////////////////////////////////////////////

HINSTANCE MCWin32BrowserGetHINSTANCE()
{
	HINSTANCE t_instance;
	t_instance = nil;
	GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)MCWin32BrowserGetHINSTANCE, &t_instance);

	return t_instance;
}

////////////////////////////////////////////////////////////////////////////////
// The login box
//
// OXT-Beyond: CEF asks for a name and a password on a thread of its own, and
// takes the answer whenever it comes. So the box is a window of the engine's
// thread, as the stacks are, and nothing waits for it: the scripts, this
// browser and the others all go on while it is open. It closes with the
// browser, and when the browser goes to another page.

bool MCCefWin32Browser::PlatformRequestAuthCredentials(const MCCefAuthRequest &p_request)
{
	MCCefAuthRequest *t_request;
	t_request = new (nothrow) MCCefAuthRequest(p_request);
	if (t_request == nil)
		return false;

	if (!PostMessage(m_message_window, MCCEFWIN32_MESSAGE_AUTH_REQUEST, (WPARAM)t_request, 0))
	{
		delete t_request;
		return false;
	}

	return true;
}

void MCCefWin32Browser::PlatformResetAuthRequests(bool p_page_left)
{
	PostMessage(m_message_window, MCCEFWIN32_MESSAGE_RESET_AUTH_REQUESTS, p_page_left, 0);
}

// Whether what opens the one opens the other
static bool MCCefAuthRequestsMatch(const MCCefAuthRequest &p_left, const MCCefAuthRequest &p_right)
{
	return p_left.is_proxy == p_right.is_proxy &&
		p_left.host == p_right.host &&
		p_left.port == p_right.port &&
		p_left.realm == p_right.realm &&
		p_left.scheme == p_right.scheme;
}

void MCCefWin32Browser::AddAuthRequest(const MCCefAuthRequest &p_request)
{
	// Once the user has cancelled the box, a page does not ask for the same
	// login again: it can have a hundred pictures that need it, of which six
	// are loaded at a time, or one that it loads anew every second
	for (const MCCefAuthRequest &t_cancelled : m_auth_cancelled)
	{
		if (MCCefAuthRequestsMatch(t_cancelled, p_request))
		{
			p_request.callback->Cancel();
			return;
		}
	}

	m_auth_requests.push_back(p_request);

	OpenAuthDialog();
}

void MCCefWin32Browser::CancelAuthRequests()
{
	for (MCCefAuthRequest &t_request : m_auth_requests)
		t_request.callback->Cancel();
	m_auth_requests.clear();

	CloseAuthDialog();
}

void MCCefWin32Browser::OpenAuthDialog()
{
	if (m_auth_dialog != nil || m_auth_requests.empty())
		return;

	// The window the browser is in now: a stack can get another one than the
	// one it had when the browser was made
	HWND t_browser_window, t_owner;
	if (GetHWND(t_browser_window))
		t_owner = GetAncestor(t_browser_window, GA_ROOT);
	else
		t_owner = m_parent_window;

	HWND t_dialog;
	t_dialog = CreateDialogParamW(MCWin32BrowserGetHINSTANCE(), MAKEINTRESOURCEW(IDD_AUTH_DIALOG), t_owner, AuthDialogProc, (LPARAM)this);
	if (t_dialog == nil)
	{
		// The page then goes on without a login, as when the user cancels
		AnswerAuthDialog(false);
		return;
	}

	m_auth_dialog = t_dialog;

	m_auth_focus = GetFocus();

	// Nothing of this object after this: the stack loses the focus to the box,
	// and a handler that runs as it does can close the browser, or the stack
	// and the box with it
	ShowWindow(t_dialog, SW_SHOW);
	if (IsWindow(t_dialog))
		SetFocus(GetDlgItem(t_dialog, IDC_AUTH_USERNAME));
}

// The box is no longer this browser's, and closes when the engine next handles
// messages: the stack gets the focus back then, and a handler that runs as it
// does must not find the browser half closed
void MCCefWin32Browser::CloseAuthDialog()
{
	if (m_auth_dialog == nil)
		return;

	SetWindowLongPtrW(m_auth_dialog, DWLP_USER, 0);
	PostMessageW(m_auth_dialog, MCCEFWIN32_MESSAGE_CLOSE_AUTH_DIALOG, (WPARAM)m_auth_focus, 0);
	m_auth_dialog = nil;
}

static CefString GetDlgItemTextAsCefString(HWND p_dialog, int p_item)
{
	HWND t_item;
	t_item = GetDlgItem(p_dialog, p_item);

	std::wstring t_text(GetWindowTextLengthW(t_item) + 1, L'\0');
	t_text.resize(GetWindowTextW(t_item, &t_text[0], (int)t_text.size()));

	return CefString(t_text);
}

void MCCefWin32Browser::AnswerAuthDialog(bool p_login)
{
	CefString t_user, t_password;
	if (p_login)
	{
		t_user = GetDlgItemTextAsCefString(m_auth_dialog, IDC_AUTH_USERNAME);
		t_password = GetDlgItemTextAsCefString(m_auth_dialog, IDC_AUTH_PASSWORD);
	}

	// The answer is for all that wait for the same login (the pictures of a
	// page, say), so that the user gives it once
	MCCefAuthRequest t_answered;
	t_answered = m_auth_requests.front();
	if (!p_login)
		m_auth_cancelled.push_back(t_answered);

	std::list<MCCefAuthRequest>::iterator t_iter;
	t_iter = m_auth_requests.begin();
	while (t_iter != m_auth_requests.end())
	{
		if (!MCCefAuthRequestsMatch(*t_iter, t_answered))
		{
			++t_iter;
			continue;
		}

		if (p_login)
			t_iter->callback->Continue(t_user, t_password);
		else
			t_iter->callback->Cancel();

		t_iter = m_auth_requests.erase(t_iter);
	}

	CloseAuthDialog();

	// And now the next, once this box is closed
	if (!m_auth_requests.empty())
		PostMessage(m_message_window, MCCEFWIN32_MESSAGE_OPEN_AUTH_DIALOG, 0, 0);
}

////////////////////////////////////////////////////////////////////////////////

// The open boxes. IsDialogMessage makes Tab, Return and Escape do in them what
// they do in every dialog, but the engine's loop, which gets their messages,
// does not call it. A hook does, for as long as there is a box.
static std::list<HWND> s_auth_dialogs;
static HHOOK s_auth_dialogs_hook = nil;

static LRESULT CALLBACK AuthDialogsHook(int p_code, WPARAM p_wparam, LPARAM p_lparam)
{
	MSG *t_message;
	t_message = reinterpret_cast<MSG*>(p_lparam);

	if (p_code == HC_ACTION && (p_wparam & PM_REMOVE) != 0 &&
		t_message->message >= WM_KEYFIRST && t_message->message <= WM_KEYLAST)
	{
		HWND t_window;
		t_window = GetAncestor(t_message->hwnd, GA_ROOT);

		if (std::find(s_auth_dialogs.begin(), s_auth_dialogs.end(), t_window) != s_auth_dialogs.end() &&
			IsDialogMessageW(t_window, t_message))
			t_message->message = WM_NULL;
	}

	return CallNextHookEx(s_auth_dialogs_hook, p_code, p_wparam, p_lparam);
}

// Puts p_server in p_item after p_before. If it is too long for a line of its
// own it loses its start, not its end: what a server's name ends with says
// whose it is.
static void SetDlgItemServer(HWND p_dialog, int p_item, const wchar_t *p_before, const std::wstring &p_server)
{
	HWND t_item;
	t_item = GetDlgItem(p_dialog, p_item);

	RECT t_rect;
	GetClientRect(t_item, &t_rect);

	HDC t_dc;
	t_dc = GetDC(t_item);

	HGDIOBJ t_old_font;
	t_old_font = SelectObject(t_dc, (HGDIOBJ)SendMessageW(t_item, WM_GETFONT, 0, 0));

	std::wstring t_server(p_server);
	size_t t_left_out;
	t_left_out = 0;

	SIZE t_size;
	while (t_left_out < p_server.size() &&
		GetTextExtentPoint32W(t_dc, t_server.c_str(), (int)t_server.size(), &t_size) && t_size.cx > t_rect.right)
		t_server = L"..." + p_server.substr(++t_left_out);

	SelectObject(t_dc, t_old_font);
	ReleaseDC(t_item, t_dc);

	SetWindowTextW(t_item, (p_before + t_server).c_str());
}

static void AuthDialogSetTexts(HWND p_dialog, const MCCefAuthRequest &p_request)
{
	CefURLParts t_url_parts;
	bool t_https;
	t_https = CefParseURL(p_request.url, t_url_parts) && CefString(&t_url_parts.scheme) == "https";

	// With the port, unless it is the usual one
	std::wstring t_server;
	t_server = p_request.host.ToWString();
	if (p_request.is_proxy || p_request.port != (t_https ? 443 : 80))
		t_server += L":" + std::to_wstring(p_request.port);

	SetDlgItemServer(p_dialog, IDC_AUTH_REASON,
		p_request.is_proxy ? L"To view this page, you must log into the proxy server " : L"To view this page, you must log into this area on ",
		t_server);

	SetDlgItemTextW(p_dialog, IDC_AUTH_REALM, p_request.realm.empty() ? L"(unknown)" : p_request.realm.ToWString().c_str());

	// A proxy gets the password before anything is encrypted. All but the basic
	// scheme send none, only a proof that the user knows it.
	bool t_secure;
	t_secure = (t_https && !p_request.is_proxy) ||
		p_request.scheme == kMCCefAuthDigest || p_request.scheme == kMCCefAuthNegotiate || p_request.scheme == kMCCefAuthNTLM;

	SetDlgItemTextW(p_dialog, IDC_AUTH_SECURE, t_secure ? L"Your password will be sent securely." : L"Your password will be sent unencrypted.");
}

// In the middle of the stack, and all of it on the screen: a stack can be
// partly off it, or minimized
static void AuthDialogSetPosition(HWND p_dialog)
{
	HWND t_owner;
	t_owner = GetWindow(p_dialog, GW_OWNER);

	MONITORINFO t_monitor;
	t_monitor.cbSize = sizeof(t_monitor);
	if (!GetMonitorInfoW(MonitorFromWindow(t_owner, MONITOR_DEFAULTTONEAREST), &t_monitor))
		return;

	const RECT &t_screen = t_monitor.rcWork;

	RECT t_middle, t_rect;
	if (IsIconic(t_owner) || !GetWindowRect(t_owner, &t_middle))
		t_middle = t_screen;
	GetWindowRect(p_dialog, &t_rect);

	LONG t_width, t_height;
	t_width = t_rect.right - t_rect.left;
	t_height = t_rect.bottom - t_rect.top;

	LONG t_left, t_top;
	t_left = (t_middle.left + t_middle.right - t_width) / 2;
	t_top = (t_middle.top + t_middle.bottom - t_height) / 2;
	t_left = std::max(t_screen.left, std::min(t_left, t_screen.right - t_width));
	t_top = std::max(t_screen.top, std::min(t_top, t_screen.bottom - t_height));

	SetWindowPos(p_dialog, nil, t_left, t_top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

INT_PTR CALLBACK MCCefWin32Browser::AuthDialogProc(HWND p_dialog, UINT p_message, WPARAM p_wparam, LPARAM p_lparam)
{
	MCCefWin32Browser *t_browser;
	t_browser = reinterpret_cast<MCCefWin32Browser*>(GetWindowLongPtrW(p_dialog, DWLP_USER));

	switch (p_message)
	{
	case WM_INITDIALOG:
		SetWindowLongPtrW(p_dialog, DWLP_USER, (LONG_PTR)p_lparam);
		t_browser = reinterpret_cast<MCCefWin32Browser*>(p_lparam);

		if (s_auth_dialogs.empty())
			s_auth_dialogs_hook = SetWindowsHookExW(WH_GETMESSAGE, AuthDialogsHook, nil, GetCurrentThreadId());
		s_auth_dialogs.push_back(p_dialog);

		AuthDialogSetTexts(p_dialog, t_browser->m_auth_requests.front());
		AuthDialogSetPosition(p_dialog);

		// OpenAuthDialog gives the box the focus
		return FALSE;

	case WM_COMMAND:
		if (LOWORD(p_wparam) != IDOK && LOWORD(p_wparam) != IDCANCEL)
			return FALSE;
		if (t_browser != nil)
			t_browser->AnswerAuthDialog(LOWORD(p_wparam) == IDOK);
		return TRUE;

	case MCCEFWIN32_MESSAGE_CLOSE_AUTH_DIALOG:
		// Back to what had the focus, which is mostly the page: the stack
		// would get it
		if (GetActiveWindow() == p_dialog && IsWindow((HWND)p_wparam))
			SetFocus((HWND)p_wparam);
		DestroyWindow(p_dialog);
		return TRUE;

	case WM_DESTROY:
		s_auth_dialogs.remove(p_dialog);
		if (s_auth_dialogs.empty())
		{
			UnhookWindowsHookEx(s_auth_dialogs_hook);
			s_auth_dialogs_hook = nil;
		}

		// Not by CloseAuthDialog: the stack's window is destroyed, and the box
		// with it. If the stack gets another, so does the box.
		if (t_browser != nil)
		{
			t_browser->m_auth_dialog = nil;
			PostMessage(t_browser->m_message_window, MCCEFWIN32_MESSAGE_OPEN_AUTH_DIALOG, 0, 0);
		}
		return FALSE;
	}

	return FALSE;
}

////////////////////////////////////////////////////////////////////////////////
