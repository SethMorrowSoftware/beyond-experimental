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
static MCPlatformHost *s_platform_host = nil;

void MCPlatformSetHost(MCPlatformHost *p_host)
{
	s_platform_host = p_host;
}

MCPlatformHost *MCPlatformGetHost(void)
{
	return s_platform_host;
}

////////////////////////////////////////////////////////////////////////////////

#if defined(FEATURE_PLATFORM_APPLICATION)

void MCPlatformCallbackSendApplicationStartup(int p_argc, MCStringRef *p_argv, MCStringRef *p_envp, int& r_error_code, MCStringRef & r_error_message)
{
	s_platform_host -> ApplicationStartup(p_argc, p_argv, p_envp, r_error_code, r_error_message);
}

void MCPlatformCallbackSendApplicationShutdown(int& r_exit_code)
{
	s_platform_host -> ApplicationShutdown(r_exit_code);
}

void MCPlatformCallbackSendApplicationShutdownRequest(bool& r_terminate)
{
	s_platform_host -> ApplicationShutdownRequest(r_terminate);
}

void MCPlatformCallbackSendApplicationRun(bool& r_continue)
{
	s_platform_host -> ApplicationRun(r_continue);
}

void MCPlatformCallbackSendApplicationSuspend(void)
{
    //MCLog("Application -> Suspend()", 0);
	s_platform_host -> ApplicationSuspend();
}

void MCPlatformCallbackSendApplicationResume(void)
{
    //MCLog("Application -> Resume()", 0);
	s_platform_host -> ApplicationResume();
}

void MCPlatformCallbackSendApplicationOpenDocument(MCStringRef p_path)
{
	s_platform_host -> ApplicationOpenDocument(p_path);
}

//////////

void MCPlatformCallbackSendScreenParametersChanged(void)
{
    //MCLog("Application -> ScreenParametersChanged()", 0);
	s_platform_host -> ScreenParametersChanged();
}

#endif // FEATURE_PLATFORM_APPLICATION

//////////

void MCPlatformCallbackSendSystemAppearanceChanged(void)
{
	s_platform_host -> SystemAppearanceChanged();
}

//////////

#if defined(FEATURE_PLATFORM_WINDOW)

void MCPlatformCallbackSendWindowCloseRequest(MCPlatformWindowRef p_window)
{
    //MCLog("Window(%p) -> CloseRequest()", p_window);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowCloseRequest(p_window);
}

void MCPlatformCallbackSendWindowClose(MCPlatformWindowRef p_window)
{
    //MCLog("Window(%p) -> Close()", p_window);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowClose(p_window);
}

void MCPlatformCallbackSendWindowCancel(MCPlatformWindowRef p_window)
{
    //MCLog("Window(%p) -> Cancel()", p_window);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowCancel(p_window);
}

void MCPlatformCallbackSendWindowReshape(MCPlatformWindowRef p_window, MCRectangle p_new_content)
{
    //MCLog("Window(%p) -> WindowReshape([%d, %d, %d, %d])", p_window, p_new_content . x, p_new_content . y, p_new_content . width, p_new_content . height);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowReshape(p_window);
}

void MCPlatformCallbackSendWindowConstrain(MCPlatformWindowRef p_window, MCPoint p_proposed_size, MCPoint& r_wanted_size)
{
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowConstrain(p_window, p_proposed_size, r_wanted_size);
}

void MCPlatformCallbackSendWindowRedraw(MCPlatformWindowRef p_window, MCPlatformSurfaceRef p_surface, MCGRegionRef p_dirty_rgn)
{
	//MCLog("Window(%p) -> WindowRedraw(%p, %p)", p_window, p_surface);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowRedraw(p_window, p_surface, p_dirty_rgn);
}

void MCPlatformCallbackSendWindowIconify(MCPlatformWindowRef p_window)
{
    //MCLog("Window(%p) -> WindowIconify()", p_window);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowIconify(p_window);
}

void MCPlatformCallbackSendWindowUniconify(MCPlatformWindowRef p_window)
{
    //MCLog("Window(%p) -> WindowUniconify()", p_window);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowUniconify(p_window);
}

void MCPlatformCallbackSendWindowFocus(MCPlatformWindowRef p_window)
{
    //MCLog("Window(%p) -> WindowFocus()", p_window);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowFocus(p_window);
}

void MCPlatformCallbackSendWindowUnfocus(MCPlatformWindowRef p_window)
{
    //MCLog("Window(%p) -> WindowUnfocus()", p_window);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> WindowUnfocus(p_window);
}

//////////

void MCPlatformCallbackSendModifiersChanged(MCPlatformModifiers p_modifiers)
{
    //MCLog("ModifiersChanged()", 0);
	s_platform_host -> ModifiersChanged(p_modifiers);
}

//////////

void MCPlatformCallbackSendMouseEnter(MCPlatformWindowRef p_window)
{
    //MCLog("Window(%p) -> MouseEnter()", p_window);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseEnter(p_window);
}

void MCPlatformCallbackSendMouseLeave(MCPlatformWindowRef p_window)
{
    //MCLog("Window(%p) -> MouseLeave()", p_window);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseLeave(p_window);
}

void MCPlatformCallbackSendMouseDown(MCPlatformWindowRef p_window, uint32_t p_button, uint32_t p_count)
{
    //MCLog("Window(%p) -> MouseDown(%d, %d)", p_window, p_button, p_count);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseDown(p_window, p_button, p_count);
}

void MCPlatformCallbackSendMouseUp(MCPlatformWindowRef p_window, uint32_t p_button, uint32_t p_count)
{
    //MCLog("Window(%p) -> MouseUp(%d, %d)", p_window, p_button, p_count);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseUp(p_window, p_button, p_count);
}

void MCPlatformCallbackSendMouseDrag(MCPlatformWindowRef p_window, uint32_t p_button)
{
    //MCLog("Window(%p) -> MouseDrag(%d)", p_window, p_button);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseDrag(p_window, p_button);
}
									 
void MCPlatformCallbackSendMouseRelease(MCPlatformWindowRef p_window, uint32_t p_button, bool p_was_menu)
{
    //MCLog("Window(%p) -> MouseRelease(%d, %d)", p_window, p_button, p_was_menu);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseRelease(p_window, p_button, p_was_menu);
}

void MCPlatformCallbackSendMouseMove(MCPlatformWindowRef p_window, MCPoint p_location)
{
    //MCLog("Window(%p) -> MouseMove([%d, %d])", p_window, p_location . x, p_location . y);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseMove(p_window, p_location);
}

void MCPlatformCallbackSendMouseScroll(MCPlatformWindowRef p_window, int dx, int dy)
{
    //MCLog("Window(%p) -> MouseScroll(%d, %d)", p_window, dx, dy);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> MouseScroll(p_window, dx, dy);
}

//////////

void MCPlatformCallbackSendDragEnter(MCPlatformWindowRef p_window, MCRawClipboard* p_dragboard, MCPlatformDragOperation& r_operation)
{
    //MCLog("Window(%p) -> DragEnter(%p)", p_window, p_dragboard);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> DragEnter(p_window, p_dragboard, r_operation);
}

void MCPlatformCallbackSendDragLeave(MCPlatformWindowRef p_window)
{
    //MCLog("Window(%p) -> DragLeave()", p_window);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> DragLeave(p_window);
}

void MCPlatformCallbackSendDragMove(MCPlatformWindowRef p_window, MCPoint p_location, MCPlatformDragOperation& r_operation)
{
    //MCLog("Window(%p) -> DragMove([%d, %d])", p_window, p_location . x, p_location . y);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> DragMove(p_window, p_location, r_operation);
}

void MCPlatformCallbackSendDragDrop(MCPlatformWindowRef p_window, bool& r_accepted)
{
    //MCLog("Window(%p) -> DragDrop()", p_window);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> DragDrop(p_window, r_accepted);
}

//////////

void MCPlatformCallbackSendRawKeyDown(MCPlatformWindowRef p_window, MCPlatformKeyCode p_key_code, codepoint_t p_mapped_codepoint, codepoint_t p_unmapped_codepoint)
{
    //MCLog("Window(%p) -> RawKeyDown(%d)", p_window, p_key_code);
    MCPlatformWindowDeathGrip(p_window);
    s_platform_host -> RawKeyDown(p_window, p_key_code, p_mapped_codepoint, p_unmapped_codepoint);
}

void MCPlatformCallbackSendKeyDown(MCPlatformWindowRef p_window, MCPlatformKeyCode p_key_code, codepoint_t p_mapped_codepoint, codepoint_t p_unmapped_codepoint)
{
    //MCLog("Window(%p) -> KeyDown(%04x, %06x, %06x)", p_window, p_key_code, p_mapped_codepoint, p_unmapped_codepoint);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> KeyDown(p_window, p_key_code, p_mapped_codepoint, p_unmapped_codepoint);
}

void MCPlatformCallbackSendKeyUp(MCPlatformWindowRef p_window, MCPlatformKeyCode p_key_code, codepoint_t p_mapped_codepoint, codepoint_t p_unmapped_codepoint)
{
    //MCLog("Window(%p) -> KeyUp(%04x, %06x, %06x)", p_window, p_key_code, p_mapped_codepoint, p_unmapped_codepoint);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> KeyUp(p_window, p_key_code, p_mapped_codepoint, p_unmapped_codepoint);
}

void MCPlatformCallbackSendModifierKey(MCPlatformWindowRef p_window, MCPlatformKeyCode p_key_code, bool p_is_down)
{
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> ModifierKey(p_window, p_key_code, p_is_down);
}

//////////

void MCPlatformCallbackSendTextInputQueryTextRanges(MCPlatformWindowRef p_window, MCRange& r_marked_range, MCRange& r_selected_range)
{
	s_platform_host -> TextInputQueryTextRanges(p_window, r_marked_range, r_selected_range);
	MCPlatformWindowDeathGrip(p_window);
    //MCLog("Window(%p) -> QueryTextRanges(-> [%u, %u], [%u, %u])", p_window, r_marked_range . offset, r_marked_range . length, r_selected_range . offset, r_selected_range . length);
}
 
void MCPlatformCallbackSendTextInputQueryTextIndex(MCPlatformWindowRef p_window, MCPoint p_location, uindex_t& r_index)
{
	s_platform_host -> TextInputQueryTextIndex(p_window, p_location, r_index);
	MCPlatformWindowDeathGrip(p_window);
    //MCLog("Window(%p) -> QueryTextIndex([%d, %d] -> %d)", p_window, p_location . x, p_location . y, r_index);
}

void MCPlatformCallbackSendTextInputQueryTextRect(MCPlatformWindowRef p_window, MCRange p_range, MCRectangle& r_first_line_rect, MCRange& r_actual_range)
{
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> TextInputQueryTextRect(p_window, p_range, r_first_line_rect, r_actual_range);
}

void MCPlatformCallbackSendTextInputQueryText(MCPlatformWindowRef p_window, MCRange p_range, unichar_t*& r_chars, uindex_t& r_char_count, MCRange& r_actual_range)
{
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> TextInputQueryText(p_window, p_range, r_chars, r_char_count, r_actual_range);
}

void MCPlatformCallbackSendTextInputInsertText(MCPlatformWindowRef p_window, unichar_t *p_chars, uindex_t p_char_count, MCRange p_replace_range, MCRange p_selection_range, bool p_mark)
{
    //MCLog("Window(%p) -> InsertText('', [%u, %u], [%u, %u], %d)", p_window, p_replace_range . offset, p_replace_range . length, p_selection_range . offset, p_selection_range . length, p_mark);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> TextInputInsertText(p_window, p_chars, p_char_count, p_replace_range, p_selection_range, p_mark);
}

void MCPlatformCallbackSendTextInputAction(MCPlatformWindowRef p_window, MCPlatformTextInputAction p_action)
{
    //MCLog("Window(%p) -> Action(%d)", p_window, p_action);
	MCPlatformWindowDeathGrip(p_window);
	s_platform_host -> TextInputAction(p_window, p_action);
}

//////////

void MCPlatformCallbackSendMenuUpdate(MCPlatformMenuRef p_menu)
{
    //MCLog("Menu(%p) -> Update()", p_menu);
	s_platform_host -> MenuUpdate(p_menu);
}

void MCPlatformCallbackSendMenuSelect(MCPlatformMenuRef p_menu, uindex_t p_index)
{
    //MCLog("Menu(%p) -> Select(%d)", p_menu, p_index);
	s_platform_host -> MenuSelect(p_menu, p_index);
}

//////////

void MCPlatformCallbackSendViewFocusSwitched(MCPlatformWindowRef p_window, uint32_t p_view_id)
{
    //MCLog("Window(%p) -> ViewFocusSwitched(%d)", p_window, p_view_id);
	s_platform_host -> ViewFocusSwitched(p_window, p_view_id);
}

#endif // FEATURE_PLATFORM_WINDOW

////////////////////////////////////////////////////////////////////////////////
