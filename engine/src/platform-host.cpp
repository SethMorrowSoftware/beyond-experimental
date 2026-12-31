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
void OXTPlatformHandleSystemAppearanceChanged(void);

#if defined(FEATURE_PLATFORM_APPLICATION)
void OXTPlatformHandleApplicationStartup(int p_argc, OXTStringRef *p_argv, OXTStringRef *p_envp, int& r_error_code, OXTStringRef& r_error_message);
void OXTPlatformHandleApplicationShutdown(int& r_exit_code);
void OXTPlatformHandleApplicationShutdownRequest(bool& r_terminate);
void OXTPlatformHandleApplicationSuspend(void);
void OXTPlatformHandleApplicationResume(void);
void OXTPlatformHandleApplicationOpenDocument(OXTStringRef path);
void OXTPlatformHandleApplicationRun(bool& r_continue);
void OXTPlatformHandleScreenParametersChanged(void);
#endif

#if defined(FEATURE_PLATFORM_WINDOW)
void OXTPlatformHandleWindowCloseRequest(OXTPlatformWindowRef window);
void OXTPlatformHandleWindowClose(OXTPlatformWindowRef window);
void OXTPlatformHandleWindowCancel(OXTPlatformWindowRef window);
void OXTPlatformHandleWindowIconify(OXTPlatformWindowRef window);
void OXTPlatformHandleWindowUniconify(OXTPlatformWindowRef window);
void OXTPlatformHandleWindowReshape(OXTPlatformWindowRef window);
void OXTPlatformHandleWindowFocus(OXTPlatformWindowRef window);
void OXTPlatformHandleWindowUnfocus(OXTPlatformWindowRef window);
void OXTPlatformHandleWindowRedraw(OXTPlatformWindowRef window, OXTPlatformSurfaceRef surface, OXTGRegionRef dirty_rgn);
void OXTPlatformHandleWindowConstrain(OXTPlatformWindowRef window, OXTPoint proposed_size, OXTPoint& r_wanted_size);
void OXTPlatformHandleModifiersChanged(OXTPlatformModifiers modifiers);
void OXTPlatformHandleRawKeyDown(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint);
void OXTPlatformHandleKeyDown(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint);
void OXTPlatformHandleKeyUp(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint);
void OXTPlatformHandleModifierKey(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, bool is_down);
void OXTPlatformHandleTextInputQueryTextRanges(OXTPlatformWindowRef window, OXTRange& r_marked_range, OXTRange& r_selected_range);
void OXTPlatformHandleTextInputQueryTextIndex(OXTPlatformWindowRef window, OXTPoint location, uindex_t& r_index);
void OXTPlatformHandleTextInputQueryTextRect(OXTPlatformWindowRef window, OXTRange range, OXTRectangle& first_line_rect, OXTRange& r_actual_range);
void OXTPlatformHandleTextInputQueryText(OXTPlatformWindowRef window, OXTRange range, unichar_t*& r_chars, uindex_t& r_char_count, OXTRange& r_actual_range);
void OXTPlatformHandleTextInputInsertText(OXTPlatformWindowRef window, unichar_t *chars, uindex_t char_count, OXTRange replace_range, OXTRange selection_range, bool mark);
void OXTPlatformHandleTextInputAction(OXTPlatformWindowRef window, OXTPlatformTextInputAction action);
void OXTPlatformHandleMouseEnter(OXTPlatformWindowRef window);
void OXTPlatformHandleMouseLeave(OXTPlatformWindowRef window);
void OXTPlatformHandleMouseDown(OXTPlatformWindowRef window, uint32_t button, uint32_t count);
void OXTPlatformHandleMouseUp(OXTPlatformWindowRef window, uint32_t button, uint32_t count);
void OXTPlatformHandleMouseDrag(OXTPlatformWindowRef window, uint32_t button);
void OXTPlatformHandleMouseRelease(OXTPlatformWindowRef window, uint32_t button, bool was_menu);
void OXTPlatformHandleMouseMove(OXTPlatformWindowRef window, OXTPoint location);
void OXTPlatformHandleMouseScroll(OXTPlatformWindowRef window, int dx, int dy);
void OXTPlatformHandleDragEnter(OXTPlatformWindowRef window, class OXTRawClipboard* p_clipboard, OXTPlatformDragOperation& r_operation);
void OXTPlatformHandleDragMove(OXTPlatformWindowRef window, OXTPoint location, OXTPlatformDragOperation& r_operation);
void OXTPlatformHandleDragLeave(OXTPlatformWindowRef window);
void OXTPlatformHandleDragDrop(OXTPlatformWindowRef window, bool& r_accepted);
void OXTPlatformHandleMenuUpdate(OXTPlatformMenuRef menu);
void OXTPlatformHandleMenuSelect(OXTPlatformMenuRef menu, uindex_t index);
void OXTPlatformHandleViewFocusSwitched(OXTPlatformWindowRef window, uint32_t id);
#endif

////////////////////////////////////////////////////////////////////////////////

// The rest of the engine, as what the system shows knows it (platform-host.h)

namespace
{

class EnginePlatformHost : public OXTPlatformHost
{
public:
	void SystemAppearanceChanged(void) override
	{
		OXTPlatformHandleSystemAppearanceChanged();
	}

#if defined(FEATURE_PLATFORM_APPLICATION)
	void ApplicationStartup(int p_argc, OXTStringRef *p_argv, OXTStringRef *p_envp, int& r_error_code, OXTStringRef& r_error_message) override
	{
		OXTPlatformHandleApplicationStartup(p_argc, p_argv, p_envp, r_error_code, r_error_message);
	}

	void ApplicationShutdown(int& r_exit_code) override
	{
		OXTPlatformHandleApplicationShutdown(r_exit_code);
	}

	void ApplicationShutdownRequest(bool& r_terminate) override
	{
		OXTPlatformHandleApplicationShutdownRequest(r_terminate);
	}

	void ApplicationSuspend(void) override
	{
		OXTPlatformHandleApplicationSuspend();
	}

	void ApplicationResume(void) override
	{
		OXTPlatformHandleApplicationResume();
	}

	void ApplicationOpenDocument(OXTStringRef path) override
	{
		OXTPlatformHandleApplicationOpenDocument(path);
	}

	void ApplicationRun(bool& r_continue) override
	{
		OXTPlatformHandleApplicationRun(r_continue);
	}

	void ScreenParametersChanged(void) override
	{
		OXTPlatformHandleScreenParametersChanged();
	}
#endif // FEATURE_PLATFORM_APPLICATION

#if defined(FEATURE_PLATFORM_WINDOW)
	void WindowCloseRequest(OXTPlatformWindowRef window) override
	{
		OXTPlatformHandleWindowCloseRequest(window);
	}

	void WindowClose(OXTPlatformWindowRef window) override
	{
		OXTPlatformHandleWindowClose(window);
	}

	void WindowCancel(OXTPlatformWindowRef window) override
	{
		OXTPlatformHandleWindowCancel(window);
	}

	void WindowIconify(OXTPlatformWindowRef window) override
	{
		OXTPlatformHandleWindowIconify(window);
	}

	void WindowUniconify(OXTPlatformWindowRef window) override
	{
		OXTPlatformHandleWindowUniconify(window);
	}

	void WindowReshape(OXTPlatformWindowRef window) override
	{
		OXTPlatformHandleWindowReshape(window);
	}

	void WindowFocus(OXTPlatformWindowRef window) override
	{
		OXTPlatformHandleWindowFocus(window);
	}

	void WindowUnfocus(OXTPlatformWindowRef window) override
	{
		OXTPlatformHandleWindowUnfocus(window);
	}

	void WindowRedraw(OXTPlatformWindowRef window, OXTPlatformSurfaceRef surface, OXTGRegionRef dirty_rgn) override
	{
		OXTPlatformHandleWindowRedraw(window, surface, dirty_rgn);
	}

	void WindowConstrain(OXTPlatformWindowRef window, OXTPoint proposed_size, OXTPoint& r_wanted_size) override
	{
		OXTPlatformHandleWindowConstrain(window, proposed_size, r_wanted_size);
	}

	void ModifiersChanged(OXTPlatformModifiers modifiers) override
	{
		OXTPlatformHandleModifiersChanged(modifiers);
	}

	void RawKeyDown(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) override
	{
		OXTPlatformHandleRawKeyDown(window, key_code, mapped_codepoint, unmapped_codepoint);
	}

	void KeyDown(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) override
	{
		OXTPlatformHandleKeyDown(window, key_code, mapped_codepoint, unmapped_codepoint);
	}

	void KeyUp(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint) override
	{
		OXTPlatformHandleKeyUp(window, key_code, mapped_codepoint, unmapped_codepoint);
	}

	void ModifierKey(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, bool is_down) override
	{
		OXTPlatformHandleModifierKey(window, key_code, is_down);
	}

	void TextInputQueryTextRanges(OXTPlatformWindowRef window, OXTRange& r_marked_range, OXTRange& r_selected_range) override
	{
		OXTPlatformHandleTextInputQueryTextRanges(window, r_marked_range, r_selected_range);
	}

	void TextInputQueryTextIndex(OXTPlatformWindowRef window, OXTPoint location, uindex_t& r_index) override
	{
		OXTPlatformHandleTextInputQueryTextIndex(window, location, r_index);
	}

	void TextInputQueryTextRect(OXTPlatformWindowRef window, OXTRange range, OXTRectangle& first_line_rect, OXTRange& r_actual_range) override
	{
		OXTPlatformHandleTextInputQueryTextRect(window, range, first_line_rect, r_actual_range);
	}

	void TextInputQueryText(OXTPlatformWindowRef window, OXTRange range, unichar_t*& r_chars, uindex_t& r_char_count, OXTRange& r_actual_range) override
	{
		OXTPlatformHandleTextInputQueryText(window, range, r_chars, r_char_count, r_actual_range);
	}

	void TextInputInsertText(OXTPlatformWindowRef window, unichar_t *chars, uindex_t char_count, OXTRange replace_range, OXTRange selection_range, bool mark) override
	{
		OXTPlatformHandleTextInputInsertText(window, chars, char_count, replace_range, selection_range, mark);
	}

	void TextInputAction(OXTPlatformWindowRef window, OXTPlatformTextInputAction action) override
	{
		OXTPlatformHandleTextInputAction(window, action);
	}

	void MouseEnter(OXTPlatformWindowRef window) override
	{
		OXTPlatformHandleMouseEnter(window);
	}

	void MouseLeave(OXTPlatformWindowRef window) override
	{
		OXTPlatformHandleMouseLeave(window);
	}

	void MouseDown(OXTPlatformWindowRef window, uint32_t button, uint32_t count) override
	{
		OXTPlatformHandleMouseDown(window, button, count);
	}

	void MouseUp(OXTPlatformWindowRef window, uint32_t button, uint32_t count) override
	{
		OXTPlatformHandleMouseUp(window, button, count);
	}

	void MouseDrag(OXTPlatformWindowRef window, uint32_t button) override
	{
		OXTPlatformHandleMouseDrag(window, button);
	}

	void MouseRelease(OXTPlatformWindowRef window, uint32_t button, bool was_menu) override
	{
		OXTPlatformHandleMouseRelease(window, button, was_menu);
	}

	void MouseMove(OXTPlatformWindowRef window, OXTPoint location) override
	{
		OXTPlatformHandleMouseMove(window, location);
	}

	void MouseScroll(OXTPlatformWindowRef window, int dx, int dy) override
	{
		OXTPlatformHandleMouseScroll(window, dx, dy);
	}

	void DragEnter(OXTPlatformWindowRef window, class OXTRawClipboard* p_clipboard, OXTPlatformDragOperation& r_operation) override
	{
		OXTPlatformHandleDragEnter(window, p_clipboard, r_operation);
	}

	void DragMove(OXTPlatformWindowRef window, OXTPoint location, OXTPlatformDragOperation& r_operation) override
	{
		OXTPlatformHandleDragMove(window, location, r_operation);
	}

	void DragLeave(OXTPlatformWindowRef window) override
	{
		OXTPlatformHandleDragLeave(window);
	}

	void DragDrop(OXTPlatformWindowRef window, bool& r_accepted) override
	{
		OXTPlatformHandleDragDrop(window, r_accepted);
	}

	void MenuUpdate(OXTPlatformMenuRef menu) override
	{
		OXTPlatformHandleMenuUpdate(menu);
	}

	void MenuSelect(OXTPlatformMenuRef menu, uindex_t index) override
	{
		OXTPlatformHandleMenuSelect(menu, index);
	}

	void ViewFocusSwitched(OXTPlatformWindowRef window, uint32_t id) override
	{
		OXTPlatformHandleViewFocusSwitched(window, id);
	}
#endif // FEATURE_PLATFORM_WINDOW
};

} // namespace

void OXTEngineConnectPlatform(void)
{
	static EnginePlatformHost s_platform;
	OXTPlatformSetHost(&s_platform);
}

////////////////////////////////////////////////////////////////////////////////
