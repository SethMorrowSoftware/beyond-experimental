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

#ifndef __MC_PLATFORM_HOST__
#define __MC_PLATFORM_HOST__

#include "platform.h"

// What the system tells the engine about the application, its windows and its menus, on the Mac.
// platform.cpp passes on what the code for Cocoa has (mac-window.mm, mac-mouse.mm). Windows has
// only the colours of the system from here. The engine's own is in platform-host.cpp: each of
// these is the function with that name there, MCPlatformHandleMouseDown() for MouseDown()
// (desktop.cpp, desktop-keyboard.cpp, desktop-menu.cpp and desktop-screens.cpp).
class MCPlatformHost
{
public:
	// The colours of the system have changed, between light and dark
	virtual void SystemAppearanceChanged(void) = 0;

#if defined(FEATURE_PLATFORM_APPLICATION)
	virtual void ApplicationStartup(int p_argc, MCStringRef *p_argv, MCStringRef *p_envp, int& r_error_code, MCStringRef& r_error_message) = 0;
	virtual void ApplicationShutdown(int& r_exit_code) = 0;
	virtual void ApplicationShutdownRequest(bool& r_terminate) = 0;
	virtual void ApplicationSuspend(void) = 0;
	virtual void ApplicationResume(void) = 0;
	virtual void ApplicationOpenDocument(MCStringRef path) = 0;
	virtual void ApplicationRun(bool& r_continue) = 0;
	virtual void ScreenParametersChanged(void) = 0;
#endif

#if defined(FEATURE_PLATFORM_WINDOW)
	virtual void WindowCloseRequest(MCPlatformWindowRef window) = 0;
	virtual void WindowClose(MCPlatformWindowRef window) = 0;
	virtual void WindowCancel(MCPlatformWindowRef window) = 0;
	virtual void WindowIconify(MCPlatformWindowRef window) = 0;
	virtual void WindowUniconify(MCPlatformWindowRef window) = 0;
	virtual void WindowReshape(MCPlatformWindowRef window) = 0;
	virtual void WindowFocus(MCPlatformWindowRef window) = 0;
	virtual void WindowUnfocus(MCPlatformWindowRef window) = 0;
	virtual void WindowRedraw(MCPlatformWindowRef window, MCPlatformSurfaceRef surface, MCGRegionRef dirty_rgn) = 0;
	virtual void WindowConstrain(MCPlatformWindowRef window, MCPoint proposed_size, MCPoint& r_wanted_size) = 0;

	virtual void ModifiersChanged(MCPlatformModifiers modifiers) = 0;
	virtual void RawKeyDown(MCPlatformWindowRef window, MCPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) = 0;
	virtual void KeyDown(MCPlatformWindowRef window, MCPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) = 0;
	virtual void KeyUp(MCPlatformWindowRef window, MCPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) = 0;
	virtual void ModifierKey(MCPlatformWindowRef window, MCPlatformKeyCode key_code, bool is_down) = 0;

	// What an input method asks and does while someone types with it
	virtual void TextInputQueryTextRanges(MCPlatformWindowRef window, MCRange& r_marked_range, MCRange& r_selected_range) = 0;
	virtual void TextInputQueryTextIndex(MCPlatformWindowRef window, MCPoint location, uindex_t& r_index) = 0;
	virtual void TextInputQueryTextRect(MCPlatformWindowRef window, MCRange range, MCRectangle& first_line_rect, MCRange& r_actual_range) = 0;
	virtual void TextInputQueryText(MCPlatformWindowRef window, MCRange range, unichar_t*& r_chars, uindex_t& r_char_count, MCRange& r_actual_range) = 0;
	virtual void TextInputInsertText(MCPlatformWindowRef window, unichar_t *chars, uindex_t char_count, MCRange replace_range, MCRange selection_range, bool mark) = 0;
	virtual void TextInputAction(MCPlatformWindowRef window, MCPlatformTextInputAction action) = 0;

	virtual void MouseEnter(MCPlatformWindowRef window) = 0;
	virtual void MouseLeave(MCPlatformWindowRef window) = 0;
	virtual void MouseDown(MCPlatformWindowRef window, uint32_t button, uint32_t count) = 0;
	virtual void MouseUp(MCPlatformWindowRef window, uint32_t button, uint32_t count) = 0;
	virtual void MouseDrag(MCPlatformWindowRef window, uint32_t button) = 0;
	virtual void MouseRelease(MCPlatformWindowRef window, uint32_t button, bool was_menu) = 0;
	virtual void MouseMove(MCPlatformWindowRef window, MCPoint location) = 0;
	virtual void MouseScroll(MCPlatformWindowRef window, int dx, int dy) = 0;

	virtual void DragEnter(MCPlatformWindowRef window, class MCRawClipboard* p_clipboard, MCPlatformDragOperation& r_operation) = 0;
	virtual void DragMove(MCPlatformWindowRef window, MCPoint location, MCPlatformDragOperation& r_operation) = 0;
	virtual void DragLeave(MCPlatformWindowRef window) = 0;
	virtual void DragDrop(MCPlatformWindowRef window, bool& r_accepted) = 0;

	virtual void MenuUpdate(MCPlatformMenuRef menu) = 0;
	virtual void MenuSelect(MCPlatformMenuRef menu, uindex_t index) = 0;

	// The view of a window that has the keyboard is another one now: that of the stack (0) or one
	// of the system's own that is in it
	virtual void ViewFocusSwitched(MCPlatformWindowRef window, uint32_t id) = 0;
#endif

protected:
	// (nobody deletes one)
	~MCPlatformHost(void) = default;
};

void MCPlatformSetHost(MCPlatformHost *p_host);
MCPlatformHost *MCPlatformGetHost(void);

// The engine puts its own there. platform_main calls this on the Mac, as the system may tell
// something before the engine starts, and X_clear_globals everywhere
void MCEngineConnectPlatform(void);

#endif
