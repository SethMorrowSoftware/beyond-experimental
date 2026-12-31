/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#ifndef __OXT_PLATFORM_HOST__
#define __OXT_PLATFORM_HOST__

#include "platform.h"

// What the system tells the engine about the application, its windows and its menus, on the Mac.
// platform.cpp passes on what the code for Cocoa has (mac-window.mm, mac-mouse.mm). Windows has
// only the colours of the system from here. The engine's own is in platform-host.cpp: each of
// these is the function with that name there, OXTPlatformHandleMouseDown() for MouseDown()
// (desktop.cpp, desktop-keyboard.cpp, desktop-menu.cpp and desktop-screens.cpp).
class OXTPlatformHost
{
public:
	// The colours of the system have changed, between light and dark
	virtual void SystemAppearanceChanged(void) = 0;

#if defined(FEATURE_PLATFORM_APPLICATION)
	virtual void ApplicationStartup(int p_argc, OXTStringRef *p_argv, OXTStringRef *p_envp, int& r_error_code, OXTStringRef& r_error_message) = 0;
	virtual void ApplicationShutdown(int& r_exit_code) = 0;
	virtual void ApplicationShutdownRequest(bool& r_terminate) = 0;
	virtual void ApplicationSuspend(void) = 0;
	virtual void ApplicationResume(void) = 0;
	virtual void ApplicationOpenDocument(OXTStringRef path) = 0;
	virtual void ApplicationRun(bool& r_continue) = 0;
	virtual void ScreenParametersChanged(void) = 0;
#endif

#if defined(FEATURE_PLATFORM_WINDOW)
	virtual void WindowCloseRequest(OXTPlatformWindowRef window) = 0;
	virtual void WindowClose(OXTPlatformWindowRef window) = 0;
	virtual void WindowCancel(OXTPlatformWindowRef window) = 0;
	virtual void WindowIconify(OXTPlatformWindowRef window) = 0;
	virtual void WindowUniconify(OXTPlatformWindowRef window) = 0;
	virtual void WindowReshape(OXTPlatformWindowRef window) = 0;
	virtual void WindowFocus(OXTPlatformWindowRef window) = 0;
	virtual void WindowUnfocus(OXTPlatformWindowRef window) = 0;
	virtual void WindowRedraw(OXTPlatformWindowRef window, OXTPlatformSurfaceRef surface, OXTGRegionRef dirty_rgn) = 0;
	virtual void WindowConstrain(OXTPlatformWindowRef window, OXTPoint proposed_size, OXTPoint& r_wanted_size) = 0;

	virtual void ModifiersChanged(OXTPlatformModifiers modifiers) = 0;
	virtual void RawKeyDown(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) = 0;
	virtual void KeyDown(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) = 0;
	virtual void KeyUp(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) = 0;
	virtual void ModifierKey(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, bool is_down) = 0;

	// What an input method asks and does while someone types with it
	virtual void TextInputQueryTextRanges(OXTPlatformWindowRef window, OXTRange& r_marked_range, OXTRange& r_selected_range) = 0;
	virtual void TextInputQueryTextIndex(OXTPlatformWindowRef window, OXTPoint location, uindex_t& r_index) = 0;
	virtual void TextInputQueryTextRect(OXTPlatformWindowRef window, OXTRange range, OXTRectangle& first_line_rect, OXTRange& r_actual_range) = 0;
	virtual void TextInputQueryText(OXTPlatformWindowRef window, OXTRange range, unichar_t*& r_chars, uindex_t& r_char_count, OXTRange& r_actual_range) = 0;
	virtual void TextInputInsertText(OXTPlatformWindowRef window, unichar_t *chars, uindex_t char_count, OXTRange replace_range, OXTRange selection_range, bool mark) = 0;
	virtual void TextInputAction(OXTPlatformWindowRef window, OXTPlatformTextInputAction action) = 0;

	virtual void MouseEnter(OXTPlatformWindowRef window) = 0;
	virtual void MouseLeave(OXTPlatformWindowRef window) = 0;
	virtual void MouseDown(OXTPlatformWindowRef window, uint32_t button, uint32_t count) = 0;
	virtual void MouseUp(OXTPlatformWindowRef window, uint32_t button, uint32_t count) = 0;
	virtual void MouseDrag(OXTPlatformWindowRef window, uint32_t button) = 0;
	virtual void MouseRelease(OXTPlatformWindowRef window, uint32_t button, bool was_menu) = 0;
	virtual void MouseMove(OXTPlatformWindowRef window, OXTPoint location) = 0;
	virtual void MouseScroll(OXTPlatformWindowRef window, int dx, int dy) = 0;

	virtual void DragEnter(OXTPlatformWindowRef window, class OXTRawClipboard* p_clipboard, OXTPlatformDragOperation& r_operation) = 0;
	virtual void DragMove(OXTPlatformWindowRef window, OXTPoint location, OXTPlatformDragOperation& r_operation) = 0;
	virtual void DragLeave(OXTPlatformWindowRef window) = 0;
	virtual void DragDrop(OXTPlatformWindowRef window, bool& r_accepted) = 0;

	virtual void MenuUpdate(OXTPlatformMenuRef menu) = 0;
	virtual void MenuSelect(OXTPlatformMenuRef menu, uindex_t index) = 0;

	// The view of a window that has the keyboard is another one now: that of the stack (0) or one
	// of the system's own that is in it
	virtual void ViewFocusSwitched(OXTPlatformWindowRef window, uint32_t id) = 0;
#endif

protected:
	// (nobody deletes one)
	~OXTPlatformHost(void) = default;
};

void OXTPlatformSetHost(OXTPlatformHost *p_host);
OXTPlatformHost *OXTPlatformGetHost(void);

// The engine puts its own there. platform_main calls this on the Mac, as the system may tell
// something before the engine starts, and X_clear_globals everywhere
void OXTEngineConnectPlatform(void);

#endif
