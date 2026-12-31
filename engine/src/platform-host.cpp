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

#include "platform.h"
#include "platform-internal.h"
#include "platform-host.h"

////////////////////////////////////////////////////////////////////////////////

// (desktop.cpp, desktop-keyboard.cpp, desktop-menu.cpp and desktop-screens.cpp)
void MCPlatformHandleSystemAppearanceChanged(void);

#if defined(FEATURE_PLATFORM_APPLICATION)
void MCPlatformHandleApplicationStartup(int p_argc, MCStringRef *p_argv, MCStringRef *p_envp, int& r_error_code, MCStringRef& r_error_message);
void MCPlatformHandleApplicationShutdown(int& r_exit_code);
void MCPlatformHandleApplicationShutdownRequest(bool& r_terminate);
void MCPlatformHandleApplicationSuspend(void);
void MCPlatformHandleApplicationResume(void);
void MCPlatformHandleApplicationOpenDocument(MCStringRef path);
void MCPlatformHandleApplicationRun(bool& r_continue);
void MCPlatformHandleScreenParametersChanged(void);
#endif

#if defined(FEATURE_PLATFORM_WINDOW)
void MCPlatformHandleWindowCloseRequest(MCPlatformWindowRef window);
void MCPlatformHandleWindowClose(MCPlatformWindowRef window);
void MCPlatformHandleWindowCancel(MCPlatformWindowRef window);
void MCPlatformHandleWindowIconify(MCPlatformWindowRef window);
void MCPlatformHandleWindowUniconify(MCPlatformWindowRef window);
void MCPlatformHandleWindowReshape(MCPlatformWindowRef window);
void MCPlatformHandleWindowFocus(MCPlatformWindowRef window);
void MCPlatformHandleWindowUnfocus(MCPlatformWindowRef window);
void MCPlatformHandleWindowRedraw(MCPlatformWindowRef window, MCPlatformSurfaceRef surface, MCGRegionRef dirty_rgn);
void MCPlatformHandleWindowConstrain(MCPlatformWindowRef window, MCPoint proposed_size, MCPoint& r_wanted_size);
void MCPlatformHandleModifiersChanged(MCPlatformModifiers modifiers);
void MCPlatformHandleRawKeyDown(MCPlatformWindowRef window, MCPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint);
void MCPlatformHandleKeyDown(MCPlatformWindowRef window, MCPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint);
void MCPlatformHandleKeyUp(MCPlatformWindowRef window, MCPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint);
void MCPlatformHandleModifierKey(MCPlatformWindowRef window, MCPlatformKeyCode key_code, bool is_down);
void MCPlatformHandleTextInputQueryTextRanges(MCPlatformWindowRef window, MCRange& r_marked_range, MCRange& r_selected_range);
void MCPlatformHandleTextInputQueryTextIndex(MCPlatformWindowRef window, MCPoint location, uindex_t& r_index);
void MCPlatformHandleTextInputQueryTextRect(MCPlatformWindowRef window, MCRange range, MCRectangle& first_line_rect, MCRange& r_actual_range);
void MCPlatformHandleTextInputQueryText(MCPlatformWindowRef window, MCRange range, unichar_t*& r_chars, uindex_t& r_char_count, MCRange& r_actual_range);
void MCPlatformHandleTextInputInsertText(MCPlatformWindowRef window, unichar_t *chars, uindex_t char_count, MCRange replace_range, MCRange selection_range, bool mark);
void MCPlatformHandleTextInputAction(MCPlatformWindowRef window, MCPlatformTextInputAction action);
void MCPlatformHandleMouseEnter(MCPlatformWindowRef window);
void MCPlatformHandleMouseLeave(MCPlatformWindowRef window);
void MCPlatformHandleMouseDown(MCPlatformWindowRef window, uint32_t button, uint32_t count);
void MCPlatformHandleMouseUp(MCPlatformWindowRef window, uint32_t button, uint32_t count);
void MCPlatformHandleMouseDrag(MCPlatformWindowRef window, uint32_t button);
void MCPlatformHandleMouseRelease(MCPlatformWindowRef window, uint32_t button, bool was_menu);
void MCPlatformHandleMouseMove(MCPlatformWindowRef window, MCPoint location);
void MCPlatformHandleMouseScroll(MCPlatformWindowRef window, int dx, int dy);
void MCPlatformHandleDragEnter(MCPlatformWindowRef window, class MCRawClipboard* p_clipboard, MCPlatformDragOperation& r_operation);
void MCPlatformHandleDragMove(MCPlatformWindowRef window, MCPoint location, MCPlatformDragOperation& r_operation);
void MCPlatformHandleDragLeave(MCPlatformWindowRef window);
void MCPlatformHandleDragDrop(MCPlatformWindowRef window, bool& r_accepted);
void MCPlatformHandleMenuUpdate(MCPlatformMenuRef menu);
void MCPlatformHandleMenuSelect(MCPlatformMenuRef menu, uindex_t index);
void MCPlatformHandleViewFocusSwitched(MCPlatformWindowRef window, uint32_t id);
#endif

////////////////////////////////////////////////////////////////////////////////

// The rest of the engine, as what the system shows knows it (platform-host.h)

namespace
{

class EnginePlatformHost : public MCPlatformHost
{
public:
	void SystemAppearanceChanged(void) override
	{
		MCPlatformHandleSystemAppearanceChanged();
	}

#if defined(FEATURE_PLATFORM_APPLICATION)
	void ApplicationStartup(int p_argc, MCStringRef *p_argv, MCStringRef *p_envp, int& r_error_code, MCStringRef& r_error_message) override
	{
		MCPlatformHandleApplicationStartup(p_argc, p_argv, p_envp, r_error_code, r_error_message);
	}

	void ApplicationShutdown(int& r_exit_code) override
	{
		MCPlatformHandleApplicationShutdown(r_exit_code);
	}

	void ApplicationShutdownRequest(bool& r_terminate) override
	{
		MCPlatformHandleApplicationShutdownRequest(r_terminate);
	}

	void ApplicationSuspend(void) override
	{
		MCPlatformHandleApplicationSuspend();
	}

	void ApplicationResume(void) override
	{
		MCPlatformHandleApplicationResume();
	}

	void ApplicationOpenDocument(MCStringRef path) override
	{
		MCPlatformHandleApplicationOpenDocument(path);
	}

	void ApplicationRun(bool& r_continue) override
	{
		MCPlatformHandleApplicationRun(r_continue);
	}

	void ScreenParametersChanged(void) override
	{
		MCPlatformHandleScreenParametersChanged();
	}
#endif // FEATURE_PLATFORM_APPLICATION

#if defined(FEATURE_PLATFORM_WINDOW)
	void WindowCloseRequest(MCPlatformWindowRef window) override
	{
		MCPlatformHandleWindowCloseRequest(window);
	}

	void WindowClose(MCPlatformWindowRef window) override
	{
		MCPlatformHandleWindowClose(window);
	}

	void WindowCancel(MCPlatformWindowRef window) override
	{
		MCPlatformHandleWindowCancel(window);
	}

	void WindowIconify(MCPlatformWindowRef window) override
	{
		MCPlatformHandleWindowIconify(window);
	}

	void WindowUniconify(MCPlatformWindowRef window) override
	{
		MCPlatformHandleWindowUniconify(window);
	}

	void WindowReshape(MCPlatformWindowRef window) override
	{
		MCPlatformHandleWindowReshape(window);
	}

	void WindowFocus(MCPlatformWindowRef window) override
	{
		MCPlatformHandleWindowFocus(window);
	}

	void WindowUnfocus(MCPlatformWindowRef window) override
	{
		MCPlatformHandleWindowUnfocus(window);
	}

	void WindowRedraw(MCPlatformWindowRef window, MCPlatformSurfaceRef surface, MCGRegionRef dirty_rgn) override
	{
		MCPlatformHandleWindowRedraw(window, surface, dirty_rgn);
	}

	void WindowConstrain(MCPlatformWindowRef window, MCPoint proposed_size, MCPoint& r_wanted_size) override
	{
		MCPlatformHandleWindowConstrain(window, proposed_size, r_wanted_size);
	}

	void ModifiersChanged(MCPlatformModifiers modifiers) override
	{
		MCPlatformHandleModifiersChanged(modifiers);
	}

	void RawKeyDown(MCPlatformWindowRef window, MCPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) override
	{
		MCPlatformHandleRawKeyDown(window, key_code, mapped_codepoint, unmapped_codepoint);
	}

	void KeyDown(MCPlatformWindowRef window, MCPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) override
	{
		MCPlatformHandleKeyDown(window, key_code, mapped_codepoint, unmapped_codepoint);
	}

	void KeyUp(MCPlatformWindowRef window, MCPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) override
	{
		MCPlatformHandleKeyUp(window, key_code, mapped_codepoint, unmapped_codepoint);
	}

	void ModifierKey(MCPlatformWindowRef window, MCPlatformKeyCode key_code, bool is_down) override
	{
		MCPlatformHandleModifierKey(window, key_code, is_down);
	}

	void TextInputQueryTextRanges(MCPlatformWindowRef window, MCRange& r_marked_range, MCRange& r_selected_range) override
	{
		MCPlatformHandleTextInputQueryTextRanges(window, r_marked_range, r_selected_range);
	}

	void TextInputQueryTextIndex(MCPlatformWindowRef window, MCPoint location, uindex_t& r_index) override
	{
		MCPlatformHandleTextInputQueryTextIndex(window, location, r_index);
	}

	void TextInputQueryTextRect(MCPlatformWindowRef window, MCRange range, MCRectangle& first_line_rect, MCRange& r_actual_range) override
	{
		MCPlatformHandleTextInputQueryTextRect(window, range, first_line_rect, r_actual_range);
	}

	void TextInputQueryText(MCPlatformWindowRef window, MCRange range, unichar_t*& r_chars, uindex_t& r_char_count, MCRange& r_actual_range) override
	{
		MCPlatformHandleTextInputQueryText(window, range, r_chars, r_char_count, r_actual_range);
	}

	void TextInputInsertText(MCPlatformWindowRef window, unichar_t *chars, uindex_t char_count, MCRange replace_range, MCRange selection_range, bool mark) override
	{
		MCPlatformHandleTextInputInsertText(window, chars, char_count, replace_range, selection_range, mark);
	}

	void TextInputAction(MCPlatformWindowRef window, MCPlatformTextInputAction action) override
	{
		MCPlatformHandleTextInputAction(window, action);
	}

	void MouseEnter(MCPlatformWindowRef window) override
	{
		MCPlatformHandleMouseEnter(window);
	}

	void MouseLeave(MCPlatformWindowRef window) override
	{
		MCPlatformHandleMouseLeave(window);
	}

	void MouseDown(MCPlatformWindowRef window, uint32_t button, uint32_t count) override
	{
		MCPlatformHandleMouseDown(window, button, count);
	}

	void MouseUp(MCPlatformWindowRef window, uint32_t button, uint32_t count) override
	{
		MCPlatformHandleMouseUp(window, button, count);
	}

	void MouseDrag(MCPlatformWindowRef window, uint32_t button) override
	{
		MCPlatformHandleMouseDrag(window, button);
	}

	void MouseRelease(MCPlatformWindowRef window, uint32_t button, bool was_menu) override
	{
		MCPlatformHandleMouseRelease(window, button, was_menu);
	}

	void MouseMove(MCPlatformWindowRef window, MCPoint location) override
	{
		MCPlatformHandleMouseMove(window, location);
	}

	void MouseScroll(MCPlatformWindowRef window, int dx, int dy) override
	{
		MCPlatformHandleMouseScroll(window, dx, dy);
	}

	void DragEnter(MCPlatformWindowRef window, class MCRawClipboard* p_clipboard, MCPlatformDragOperation& r_operation) override
	{
		MCPlatformHandleDragEnter(window, p_clipboard, r_operation);
	}

	void DragMove(MCPlatformWindowRef window, MCPoint location, MCPlatformDragOperation& r_operation) override
	{
		MCPlatformHandleDragMove(window, location, r_operation);
	}

	void DragLeave(MCPlatformWindowRef window) override
	{
		MCPlatformHandleDragLeave(window);
	}

	void DragDrop(MCPlatformWindowRef window, bool& r_accepted) override
	{
		MCPlatformHandleDragDrop(window, r_accepted);
	}

	void MenuUpdate(MCPlatformMenuRef menu) override
	{
		MCPlatformHandleMenuUpdate(menu);
	}

	void MenuSelect(MCPlatformMenuRef menu, uindex_t index) override
	{
		MCPlatformHandleMenuSelect(menu, index);
	}

	void ViewFocusSwitched(MCPlatformWindowRef window, uint32_t id) override
	{
		MCPlatformHandleViewFocusSwitched(window, id);
	}
#endif // FEATURE_PLATFORM_WINDOW
};

} // namespace

void MCEngineConnectPlatform(void)
{
	static EnginePlatformHost s_platform;
	MCPlatformSetHost(&s_platform);
}

////////////////////////////////////////////////////////////////////////////////
