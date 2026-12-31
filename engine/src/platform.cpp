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
   Seth Morrow (2026) and Emily-Elizabeth Howard (2026); its Git history and
   CHANGELOG.md say what changed. */


#include "platform.h"
#include "platform-internal.h"
#include "platform-host.h"


////////////////////////////////////////////////////////////////////////////////

// The rest of the engine, as what the system shows knows it (platform-host.h)
static OXTPlatformHost *s_platform_host = nil;

void OXTPlatformSetHost(OXTPlatformHost *p_host)
{
	s_platform_host = p_host;
}

OXTPlatformHost *OXTPlatformGetHost(void)
{
	return s_platform_host;
}

////////////////////////////////////////////////////////////////////////////////

#if defined(FEATURE_PLATFORM_APPLICATION)

void OXTPlatformCallbackSendApplicationStartup(int p_argc, OXTStringRef *p_argv, OXTStringRef *p_envp, int& r_error_code, OXTStringRef & r_error_message)
{
	s_platform_host -> ApplicationStartup(p_argc, p_argv, p_envp, r_error_code, r_error_message);
}

void OXTPlatformCallbackSendApplicationShutdown(int& r_exit_code)
{
	s_platform_host -> ApplicationShutdown(r_exit_code);
}

void OXTPlatformCallbackSendApplicationShutdownRequest(bool& r_terminate)
{
	s_platform_host -> ApplicationShutdownRequest(r_terminate);
}

void OXTPlatformCallbackSendApplicationRun(bool& r_continue)
{
	s_platform_host -> ApplicationRun(r_continue);
}

void OXTPlatformCallbackSendApplicationSuspend(void)
{
    //OXTLog("Application -> Suspend()", 0);
	s_platform_host -> ApplicationSuspend();
}

void OXTPlatformCallbackSendApplicationResume(void)
{
    //OXTLog("Application -> Resume()", 0);
	s_platform_host -> ApplicationResume();
}

void OXTPlatformCallbackSendApplicationOpenDocument(OXTStringRef p_path)
{
	s_platform_host -> ApplicationOpenDocument(p_path);
}

//////////

void OXTPlatformCallbackSendScreenParametersChanged(void)
{
    //OXTLog("Application -> ScreenParametersChanged()", 0);
	s_platform_host -> ScreenParametersChanged();
}

#endif // FEATURE_PLATFORM_APPLICATION

//////////

void OXTPlatformCallbackSendSystemAppearanceChanged(void)
{
	s_platform_host -> SystemAppearanceChanged();
}

//////////

#if defined(FEATURE_PLATFORM_WINDOW)

void OXTPlatformCallbackSendWindowCloseRequest(OXTPlatformWindowRef p_window)
{
    //OXTLog("Window(%p) -> CloseRequest()", p_window);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowCloseRequest(p_window);
}

void OXTPlatformCallbackSendWindowClose(OXTPlatformWindowRef p_window)
{
    //OXTLog("Window(%p) -> Close()", p_window);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowClose(p_window);
}

void OXTPlatformCallbackSendWindowCancel(OXTPlatformWindowRef p_window)
{
    //OXTLog("Window(%p) -> Cancel()", p_window);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowCancel(p_window);
}

void OXTPlatformCallbackSendWindowReshape(OXTPlatformWindowRef p_window, OXTRectangle p_new_content)
{
    //OXTLog("Window(%p) -> WindowReshape([%d, %d, %d, %d])", p_window, p_new_content . x, p_new_content . y, p_new_content . width, p_new_content . height);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowReshape(p_window);
}

void OXTPlatformCallbackSendWindowConstrain(OXTPlatformWindowRef p_window, OXTPoint p_proposed_size, OXTPoint& r_wanted_size)
{
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowConstrain(p_window, p_proposed_size, r_wanted_size);
}

void OXTPlatformCallbackSendWindowRedraw(OXTPlatformWindowRef p_window, OXTPlatformSurfaceRef p_surface, OXTGRegionRef p_dirty_rgn)
{
	//OXTLog("Window(%p) -> WindowRedraw(%p, %p)", p_window, p_surface);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowRedraw(p_window, p_surface, p_dirty_rgn);
}

void OXTPlatformCallbackSendWindowIconify(OXTPlatformWindowRef p_window)
{
    //OXTLog("Window(%p) -> WindowIconify()", p_window);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowIconify(p_window);
}

void OXTPlatformCallbackSendWindowUniconify(OXTPlatformWindowRef p_window)
{
    //OXTLog("Window(%p) -> WindowUniconify()", p_window);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowUniconify(p_window);
}

void OXTPlatformCallbackSendWindowFocus(OXTPlatformWindowRef p_window)
{
    //OXTLog("Window(%p) -> WindowFocus()", p_window);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowFocus(p_window);
}

void OXTPlatformCallbackSendWindowUnfocus(OXTPlatformWindowRef p_window)
{
    //OXTLog("Window(%p) -> WindowUnfocus()", p_window);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowUnfocus(p_window);
}

//////////

void OXTPlatformCallbackSendModifiersChanged(OXTPlatformModifiers p_modifiers)
{
    //OXTLog("ModifiersChanged()", 0);
	s_platform_host -> ModifiersChanged(p_modifiers);
}

//////////

void OXTPlatformCallbackSendMouseEnter(OXTPlatformWindowRef p_window)
{
    //OXTLog("Window(%p) -> MouseEnter()", p_window);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseEnter(p_window);
}

void OXTPlatformCallbackSendMouseLeave(OXTPlatformWindowRef p_window)
{
    //OXTLog("Window(%p) -> MouseLeave()", p_window);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseLeave(p_window);
}

void OXTPlatformCallbackSendMouseDown(OXTPlatformWindowRef p_window, uint32_t p_button, uint32_t p_count)
{
    //OXTLog("Window(%p) -> MouseDown(%d, %d)", p_window, p_button, p_count);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseDown(p_window, p_button, p_count);
}

void OXTPlatformCallbackSendMouseUp(OXTPlatformWindowRef p_window, uint32_t p_button, uint32_t p_count)
{
    //OXTLog("Window(%p) -> MouseUp(%d, %d)", p_window, p_button, p_count);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseUp(p_window, p_button, p_count);
}

void OXTPlatformCallbackSendMouseDrag(OXTPlatformWindowRef p_window, uint32_t p_button)
{
    //OXTLog("Window(%p) -> MouseDrag(%d)", p_window, p_button);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseDrag(p_window, p_button);
}
									 
void OXTPlatformCallbackSendMouseRelease(OXTPlatformWindowRef p_window, uint32_t p_button, bool p_was_menu)
{
    //OXTLog("Window(%p) -> MouseRelease(%d, %d)", p_window, p_button, p_was_menu);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseRelease(p_window, p_button, p_was_menu);
}

void OXTPlatformCallbackSendMouseMove(OXTPlatformWindowRef p_window, OXTPoint p_location)
{
    //OXTLog("Window(%p) -> MouseMove([%d, %d])", p_window, p_location . x, p_location . y);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseMove(p_window, p_location);
}

void OXTPlatformCallbackSendMouseScroll(OXTPlatformWindowRef p_window, int dx, int dy)
{
    //OXTLog("Window(%p) -> MouseScroll(%d, %d)", p_window, dx, dy);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseScroll(p_window, dx, dy);
}

//////////

void OXTPlatformCallbackSendDragEnter(OXTPlatformWindowRef p_window, OXTRawClipboard* p_dragboard, OXTPlatformDragOperation& r_operation)
{
    //OXTLog("Window(%p) -> DragEnter(%p)", p_window, p_dragboard);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> DragEnter(p_window, p_dragboard, r_operation);
}

void OXTPlatformCallbackSendDragLeave(OXTPlatformWindowRef p_window)
{
    //OXTLog("Window(%p) -> DragLeave()", p_window);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> DragLeave(p_window);
}

void OXTPlatformCallbackSendDragMove(OXTPlatformWindowRef p_window, OXTPoint p_location, OXTPlatformDragOperation& r_operation)
{
    //OXTLog("Window(%p) -> DragMove([%d, %d])", p_window, p_location . x, p_location . y);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> DragMove(p_window, p_location, r_operation);
}

void OXTPlatformCallbackSendDragDrop(OXTPlatformWindowRef p_window, bool& r_accepted)
{
    //OXTLog("Window(%p) -> DragDrop()", p_window);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> DragDrop(p_window, r_accepted);
}

//////////

void OXTPlatformCallbackSendRawKeyDown(OXTPlatformWindowRef p_window, OXTPlatformKeyCode p_key_code, codepoint_t p_mapped_codepoint, codepoint_t p_unmapped_codepoint)
{
    //OXTLog("Window(%p) -> RawKeyDown(%d)", p_window, p_key_code);
    OXTPlatformWindowDeathGrip(p_window);
    s_platform_host -> RawKeyDown(p_window, p_key_code, p_mapped_codepoint, p_unmapped_codepoint);
}

void OXTPlatformCallbackSendKeyDown(OXTPlatformWindowRef p_window, OXTPlatformKeyCode p_key_code, codepoint_t p_mapped_codepoint, codepoint_t p_unmapped_codepoint)
{
    //OXTLog("Window(%p) -> KeyDown(%04x, %06x, %06x)", p_window, p_key_code, p_mapped_codepoint, p_unmapped_codepoint);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> KeyDown(p_window, p_key_code, p_mapped_codepoint, p_unmapped_codepoint);
}

void OXTPlatformCallbackSendKeyUp(OXTPlatformWindowRef p_window, OXTPlatformKeyCode p_key_code, codepoint_t p_mapped_codepoint, codepoint_t p_unmapped_codepoint)
{
    //OXTLog("Window(%p) -> KeyUp(%04x, %06x, %06x)", p_window, p_key_code, p_mapped_codepoint, p_unmapped_codepoint);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> KeyUp(p_window, p_key_code, p_mapped_codepoint, p_unmapped_codepoint);
}

void OXTPlatformCallbackSendModifierKey(OXTPlatformWindowRef p_window, OXTPlatformKeyCode p_key_code, bool p_is_down)
{
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> ModifierKey(p_window, p_key_code, p_is_down);
}

//////////

void OXTPlatformCallbackSendTextInputQueryTextRanges(OXTPlatformWindowRef p_window, OXTRange& r_marked_range, OXTRange& r_selected_range)
{
	s_platform_host -> TextInputQueryTextRanges(p_window, r_marked_range, r_selected_range);
	OXTPlatformWindowDeathGrip(p_window);
    //OXTLog("Window(%p) -> QueryTextRanges(-> [%u, %u], [%u, %u])", p_window, r_marked_range . offset, r_marked_range . length, r_selected_range . offset, r_selected_range . length);
}
 
void OXTPlatformCallbackSendTextInputQueryTextIndex(OXTPlatformWindowRef p_window, OXTPoint p_location, uindex_t& r_index)
{
	s_platform_host -> TextInputQueryTextIndex(p_window, p_location, r_index);
	OXTPlatformWindowDeathGrip(p_window);
    //OXTLog("Window(%p) -> QueryTextIndex([%d, %d] -> %d)", p_window, p_location . x, p_location . y, r_index);
}

void OXTPlatformCallbackSendTextInputQueryTextRect(OXTPlatformWindowRef p_window, OXTRange p_range, OXTRectangle& r_first_line_rect, OXTRange& r_actual_range)
{
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> TextInputQueryTextRect(p_window, p_range, r_first_line_rect, r_actual_range);
}

void OXTPlatformCallbackSendTextInputQueryText(OXTPlatformWindowRef p_window, OXTRange p_range, unichar_t*& r_chars, uindex_t& r_char_count, OXTRange& r_actual_range)
{
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> TextInputQueryText(p_window, p_range, r_chars, r_char_count, r_actual_range);
}

void OXTPlatformCallbackSendTextInputInsertText(OXTPlatformWindowRef p_window, unichar_t *p_chars, uindex_t p_char_count, OXTRange p_replace_range, OXTRange p_selection_range, bool p_mark)
{
    //OXTLog("Window(%p) -> InsertText('', [%u, %u], [%u, %u], %d)", p_window, p_replace_range . offset, p_replace_range . length, p_selection_range . offset, p_selection_range . length, p_mark);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> TextInputInsertText(p_window, p_chars, p_char_count, p_replace_range, p_selection_range, p_mark);
}

void OXTPlatformCallbackSendTextInputAction(OXTPlatformWindowRef p_window, OXTPlatformTextInputAction p_action)
{
    //OXTLog("Window(%p) -> Action(%d)", p_window, p_action);
	OXTPlatformWindowDeathGrip(p_window);
	s_platform_host -> TextInputAction(p_window, p_action);
}

//////////

void OXTPlatformCallbackSendMenuUpdate(OXTPlatformMenuRef p_menu)
{
    //OXTLog("Menu(%p) -> Update()", p_menu);
	s_platform_host -> MenuUpdate(p_menu);
}

void OXTPlatformCallbackSendMenuSelect(OXTPlatformMenuRef p_menu, uindex_t p_index)
{
    //OXTLog("Menu(%p) -> Select(%d)", p_menu, p_index);
	s_platform_host -> MenuSelect(p_menu, p_index);
}

//////////

void OXTPlatformCallbackSendViewFocusSwitched(OXTPlatformWindowRef p_window, uint32_t p_view_id)
{
    //OXTLog("Window(%p) -> ViewFocusSwitched(%d)", p_window, p_view_id);
	s_platform_host -> ViewFocusSwitched(p_window, p_view_id);
}

#endif // FEATURE_PLATFORM_WINDOW

////////////////////////////////////////////////////////////////////////////////
