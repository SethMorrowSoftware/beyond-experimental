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

#ifndef __OXT_PLATFORM_INTERNAL__
#define __OXT_PLATFORM_INTERNAL__

////////////////////////////////////////////////////////////////////////////////

// MM-2014-07-31: [[ ThreadedRendering ]] Updated to match the new stack surface API.
//  You can now lock/unlock multiple areas of the surface, but need to store the context and raster for those areas locally.
class OXTPlatformSurface
{
public:
	OXTPlatformSurface(void);
	virtual ~OXTPlatformSurface(void);
	
	virtual bool LockGraphics(OXTGIntegerRectangle area, OXTGContextRef& r_context, OXTGRaster &r_raster) = 0;
	virtual void UnlockGraphics(OXTGIntegerRectangle area, OXTGContextRef context, OXTGRaster &raster) = 0;
	
	virtual bool LockPixels(OXTGIntegerRectangle area, OXTGRaster& r_raster, OXTGIntegerRectangle &r_locked_area) = 0;
	virtual void UnlockPixels(OXTGIntegerRectangle area, OXTGRaster& raster) = 0;
	
	virtual bool LockSystemContext(void*& r_context) = 0;
	virtual void UnlockSystemContext(void) = 0;
	
	virtual bool Composite(OXTGRectangle dst_rect, OXTGImageRef src_image, OXTGRectangle src_rect, OXTGFloat opacity, OXTGBlendMode blend) = 0;

	virtual OXTGFloat GetBackingScaleFactor(void) = 0;
};

////////////////////////////////////////////////////////////////////////////////

typedef void (*OXTPlatformWindowAttachmentCallback)(void *object, bool realized);

struct OXTPlatformWindowAttachment
{
	void *object;
	OXTPlatformWindowAttachmentCallback callback;
};

class OXTPlatformWindow
{
public:
	OXTPlatformWindow(void);
	virtual ~OXTPlatformWindow(void);
	
	// Increase the reference count on the window.
	void Retain(void);
	
	// Decrease the reference count on the window.
	void Release(void);
	
	// Returns true if the window is being shown.
	bool IsVisible(void);
	
	// Force an immediate update of the window's dirty region. Assuming there
	// is updates to be made, this will cause an immediate redraw callback.
	void Update(void);
	
	// Add the given region to the window's dirty region.
	void Invalidate(OXTRegionRef region);
	
	// Make the window visible as the given class.
	void Show(void);
	void ShowAsSheet(OXTPlatformWindowRef parent);
	
	// Make the window invisible.
	void Hide(void);
	
	// Set input focus to the window.
	void Focus(void);
	
	// Bring the window to front.
	void Raise(void);
	
	// Minimize / miniturize the window.
	void Iconify(void);
	
	// Deminimize / deminiturize the window.
	void Uniconify(void);
	
	// Manage text input sessions
	void ConfigureTextInput(bool enabled);
	void ResetTextInput(void);
	bool IsTextInputActive(void);
	
	// Set the given window property.
	void SetProperty(OXTPlatformWindowProperty property, OXTPlatformPropertyType type, const void *value);
	
	// Get the given window property.
	void GetProperty(OXTPlatformWindowProperty property, OXTPlatformPropertyType type, void *r_value);
	
	// Map co-ords from window to screen and vice-versa.
	void MapPointFromScreenToWindow(OXTPoint screen_point, OXTPoint& r_window_point);
	void MapPointFromWindowToScreen(OXTPoint window_point, OXTPoint& r_screen_point);
	
	// Attach an object that needs to be notified when the window is realized / unrealized.
	void AttachObject(void *object, OXTPlatformWindowAttachmentCallback callback);
	void DetachObject(void *object);
	
public:
	
	void HandleCloseRequest(void);
	
	void HandleRedraw(OXTPlatformSurfaceRef surface, OXTGRegionRef update_rgn);
	void HandleReshape(OXTRectangle new_content);
	void HandleIconify(void);
	void HandleUniconify(void);
	void HandleFocus(void);
	void HandleUnfocus(void);
	
	void HandleKeyDown(OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint);
	void HandleKeyUp(OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint);
	// OXT-Beyond: a modifier key pressed or let go of alone (modifierRawKeys)
	void HandleModifierKey(OXTPlatformKeyCode key_code, bool is_down);
	
	void HandleDragEnter(class OXTRawClipboard* p_dragboard, OXTPlatformDragOperation& r_operation);
	void HandleDragMove(OXTPoint location, OXTPlatformDragOperation& r_operation);
	void HandleDragLeave(void);
	void HandleDragDrop(bool& r_accepted);
    // Called to tell attachments there is a handle.
    void RealizeAndNotify(void);
	
	//////////
	
	virtual void DoRealize(void) = 0;
	virtual void DoSynchronize(void) = 0;
	
	virtual bool DoSetProperty(OXTPlatformWindowProperty property, OXTPlatformPropertyType type, const void *value) = 0;
	virtual bool DoGetProperty(OXTPlatformWindowProperty property, OXTPlatformPropertyType type, void *r_value) = 0;
	
	virtual void DoShow(void) = 0;
	virtual void DoShowAsSheet(OXTPlatformWindowRef parent) = 0;
	virtual void DoHide(void) = 0;
	virtual void DoFocus(void) = 0;
	virtual void DoRaise(void) = 0;
	virtual void DoUpdate(void) = 0;
	virtual void DoIconify(void) = 0;
	virtual void DoUniconify(void) = 0;
	virtual void DoConfigureTextInput(void) = 0;
	virtual void DoResetTextInput(void) = 0;
	
	virtual void DoMapContentRectToFrameRect(OXTRectangle content, OXTRectangle& r_frame) = 0;
	virtual void DoMapFrameRectToContentRect(OXTRectangle frame, OXTRectangle& r_content) = 0;
	
protected:
	
	// The window's reference count.
	uint32_t m_references;
	
	// Any attachments the window has.
	OXTPlatformWindowAttachment *m_attachments;
	uindex_t m_attachment_count;
	
	// Universal property values.
	struct 
	{
		bool style_changed : 1;
		bool opacity_changed : 1;
		bool mask_changed : 1;
		bool content_changed : 1;
		bool title_changed : 1;
		bool has_title_widget_changed : 1;
		bool has_close_widget_changed : 1;
		bool has_collapse_widget_changed : 1;
		bool has_zoom_widget_changed : 1;
		bool has_size_widget_changed : 1;
		bool has_shadow_changed : 1;
		bool is_opaque_changed : 1;
		bool has_modified_mark_changed : 1;
		bool use_live_resizing_changed : 1;
        
        // MW-2014-04-08: [[ Bug 12073 ]] Changed flag for mouse cursor.
        bool cursor_changed : 1;
        
        bool hides_on_suspend_changed : 1;
        
        // MERG-2014-06-02: [[ IgnoreMouseEvents ]] Changed flag for ignore mouse events.
        bool ignore_mouse_events_changed : 1;
        
        // MERG-2015-10-11: [[ DocumentFilename ]] Changed flag for docuent filename
        bool document_filename_changed : 1;
	} m_changes;
	OXTPlatformWindowStyle m_style;
	OXTStringRef m_title;
	OXTPlatformWindowMaskRef m_mask;
	float m_opacity;
	OXTRectangle m_content;
	OXTCursorRef m_cursor;
    // MERG-2015-10-11: [[ DocumentFilename ]] documentFilename property
    OXTStringRef m_document_filename;
	struct
	{
		bool m_has_title_widget : 1;
		bool m_has_close_widget : 1;
		bool m_has_collapse_widget : 1;
		bool m_has_zoom_widget : 1;
		bool m_has_size_widget : 1;
		bool m_has_shadow : 1;
		bool m_is_opaque : 1;
		bool m_has_modified_mark : 1;
		bool m_use_live_resizing : 1;
        bool m_hides_on_suspend : 1;
        // MERG-2014-06-02: [[ IgnoreMouseEvents ]] ignoreMouseEvents property
        bool m_ignore_mouse_events : 1;
	};
	
	// Universal state.
	OXTRegionRef m_dirty_region;
	struct
	{
		bool m_is_visible : 1;
		bool m_is_focused : 1;
		bool m_is_iconified : 1;
		bool m_use_text_input : 1;
        bool m_is_realized : 1;
	};
};

////////////////////////////////////////////////////////////////////////////////

class OXTPlatformPlayer
{
public:
	OXTPlatformPlayer(void);
	virtual ~OXTPlatformPlayer(void);
	
	void Retain(void);
	void Release(void);
	
	virtual bool GetNativeView(void *&r_view) = 0;
	virtual bool SetNativeParentView(void *p_parent_view) = 0;
	
	virtual bool IsPlaying(void) = 0;
	// PM-2014-05-28: [[ Bug 12523 ]] Take into account the playRate property
	virtual void Start(double rate) = 0;
	virtual void Stop(void) = 0;
	virtual void Step(int amount) = 0;
	
	virtual bool LockBitmap(const OXTGIntegerSize &p_size, OXTImageBitmap*& r_bitmap) = 0;
	virtual void UnlockBitmap(OXTImageBitmap *bitmap) = 0;
	
	virtual void SetProperty(OXTPlatformPlayerProperty property, OXTPlatformPropertyType type, void *value) = 0;
	virtual void GetProperty(OXTPlatformPlayerProperty property, OXTPlatformPropertyType type, void *value) = 0;
	
	virtual void CountTracks(uindex_t& r_count) = 0;
	virtual bool FindTrackWithId(uint32_t id, uindex_t& r_index) = 0;
	virtual void SetTrackProperty(uindex_t index, OXTPlatformPlayerTrackProperty property, OXTPlatformPropertyType type, void *value) = 0;
	virtual void GetTrackProperty(uindex_t index, OXTPlatformPlayerTrackProperty property, OXTPlatformPropertyType type, void *value) = 0;
	
protected:
	virtual void Realize(void) = 0;
	virtual void Unrealize(void) = 0;
	
protected:
	uint32_t m_references;
	
};

////////////////////////////////////////////////////////////////////////////////

void OXTPlatformWindowDeathGrip(OXTPlatformWindowRef window);

////////////////////////////////////////////////////////////////////////////////

void OXTPlatformCallbackSendApplicationStartup(int argc, OXTStringRef *argv, OXTStringRef *envp, int& r_error_code, OXTStringRef& r_error_message);
void OXTPlatformCallbackSendApplicationShutdown(int& r_exit_code);
void OXTPlatformCallbackSendApplicationShutdownRequest(bool& r_terminate);
void OXTPlatformCallbackSendApplicationRun(bool& r_continue);
void OXTPlatformCallbackSendApplicationSuspend(void);
void OXTPlatformCallbackSendApplicationResume(void);
void OXTPlatformCallbackSendApplicationOpenDocument(OXTStringRef path);

void OXTPlatformCallbackSendScreenParametersChanged(void);
void OXTPlatformCallbackSendSystemAppearanceChanged(void);

void OXTPlatformCallbackSendWindowCloseRequest(OXTPlatformWindowRef window);
void OXTPlatformCallbackSendWindowClose(OXTPlatformWindowRef window);
void OXTPlatformCallbackSendWindowCancel(OXTPlatformWindowRef window);
void OXTPlatformCallbackSendWindowReshape(OXTPlatformWindowRef window, OXTRectangle new_content);
void OXTPlatformCallbackSendWindowConstrain(OXTPlatformWindowRef window, OXTPoint proposed_size, OXTPoint& r_wanted_size);
void OXTPlatformCallbackSendWindowRedraw(OXTPlatformWindowRef window, OXTPlatformSurfaceRef surface, OXTGRegionRef dirty_rgn);
void OXTPlatformCallbackSendWindowIconify(OXTPlatformWindowRef window);
void OXTPlatformCallbackSendWindowUniconify(OXTPlatformWindowRef window);
void OXTPlatformCallbackSendWindowFocus(OXTPlatformWindowRef window);
void OXTPlatformCallbackSendWindowUnfocus(OXTPlatformWindowRef window);

void OXTPlatformCallbackSendModifiersChanged(OXTPlatformModifiers modifiers);
											
void OXTPlatformCallbackSendMouseDown(OXTPlatformWindowRef window, uint32_t button, uint32_t count);
void OXTPlatformCallbackSendMouseUp(OXTPlatformWindowRef window, uint32_t button, uint32_t count);
void OXTPlatformCallbackSendMouseDrag(OXTPlatformWindowRef window, uint32_t button);
void OXTPlatformCallbackSendMouseRelease(OXTPlatformWindowRef window, uint32_t button, bool was_menu);
void OXTPlatformCallbackSendMouseEnter(OXTPlatformWindowRef window);
void OXTPlatformCallbackSendMouseLeave(OXTPlatformWindowRef window);
void OXTPlatformCallbackSendMouseMove(OXTPlatformWindowRef window, OXTPoint location);
void OXTPlatformCallbackSendMouseScroll(OXTPlatformWindowRef window, int32_t dx, int32_t dy);

void OXTPlatformCallbackSendDragEnter(OXTPlatformWindowRef window, class OXTRawClipboard* p_dragboard, OXTPlatformDragOperation& r_operation);
void OXTPlatformCallbackSendDragLeave(OXTPlatformWindowRef window);
void OXTPlatformCallbackSendDragMove(OXTPlatformWindowRef window, OXTPoint location, OXTPlatformDragOperation& r_operation);
void OXTPlatformCallbackSendDragDrop(OXTPlatformWindowRef window, bool& r_accepted);

void OXTPlatformCallbackSendRawKeyDown(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint);

void OXTPlatformCallbackSendKeyDown(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint);
void OXTPlatformCallbackSendKeyUp(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, codepoint_t mapped_codepoint, codepoint_t unmapped_codepoint);
void OXTPlatformCallbackSendModifierKey(OXTPlatformWindowRef window, OXTPlatformKeyCode key_code, bool is_down);

void OXTPlatformCallbackSendTextInputQueryTextRanges(OXTPlatformWindowRef window, OXTRange& r_marked_range, OXTRange& r_selected_range);
void OXTPlatformCallbackSendTextInputQueryTextIndex(OXTPlatformWindowRef window, OXTPoint location, uindex_t& r_index);
void OXTPlatformCallbackSendTextInputQueryTextRect(OXTPlatformWindowRef window, OXTRange range, OXTRectangle& first_line_rect, OXTRange& r_actual_range);
void OXTPlatformCallbackSendTextInputQueryText(OXTPlatformWindowRef window, OXTRange range, unichar_t*& r_chars, uindex_t& r_char_count, OXTRange& r_actual_range);
void OXTPlatformCallbackSendTextInputInsertText(OXTPlatformWindowRef window, unichar_t *chars, uindex_t char_count, OXTRange replace_range, OXTRange selection_range, bool mark);
void OXTPlatformCallbackSendTextInputAction(OXTPlatformWindowRef window, OXTPlatformTextInputAction action);

void OXTPlatformCallbackSendMenuUpdate(OXTPlatformMenuRef menu);
void OXTPlatformCallbackSendMenuSelect(OXTPlatformMenuRef menu, uindex_t item);

void OXTPlatformCallbackSendViewFocusSwitched(OXTPlatformWindowRef window, uint32_t view_id);

void OXTPlatformCallbackSendPlayerFrameChanged(OXTPlatformPlayerRef player);
void OXTPlatformCallbackSendPlayerMarkerChanged(OXTPlatformPlayerRef player, OXTPlatformPlayerDuration time);
void OXTPlatformCallbackSendPlayerCurrentTimeChanged(OXTPlatformPlayerRef player);
void OXTPlatformCallbackSendPlayerFinished(OXTPlatformPlayerRef player);
void OXTPlatformCallbackSendPlayerBufferUpdated(OXTPlatformPlayerRef player);
void OXTPlatformPlayerWaitForEvent(void);

////////////////////////////////////////////////////////////////////////////////

#endif
