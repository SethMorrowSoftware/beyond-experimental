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

#ifndef __OXT_WIDGET_IMP__
#define __OXT_WIDGET_IMP__

////////////////////////////////////////////////////////////////////////////////

class OXTWidgetBase
{
public:
    OXTWidgetBase(void);
    virtual ~OXTWidgetBase(void);
    
    bool Create(OXTNameRef kind);
    void Destroy(void);
    
    OXTWidgetRef AsWidget(void);
    
    OXTNameRef GetKind(void) const;
    
    //// NORMAL METHODS
    
    bool HasProperty(OXTNameRef property);
    bool HasHandler(OXTNameRef handler);
    
    bool QueryProperty(OXTNameRef property, OXTTypeInfoRef& r_get_type, OXTTypeInfoRef& r_set_type);
    bool QueryHandler(OXTNameRef handler, OXTTypeInfoRef& r_signature);
    
    bool SetProperty(OXTNameRef property, OXTValueRef value);
    bool GetProperty(OXTNameRef property, OXTValueRef& r_value);

    bool HasPropertyOfChunk(OXTNameRef p_property, OXTNameRef p_chunk_name, bool p_is_getter);
    
    bool QueryPropertyOfChunk(OXTNameRef p_property, OXTNameRef p_chunk_name, bool p_is_getter, OXTTypeInfoRef& r_type_info);
    bool SetPropertyOfChunk(OXTNameRef property, OXTNameRef p_chunk_name, OXTProperListRef p_path, OXTValueRef value);
    bool GetPropertyOfChunk(OXTNameRef property, OXTNameRef p_chunk_name, OXTProperListRef p_path, OXTValueRef& r_value);

    bool OnLoad(OXTValueRef rep);
    bool OnSave(OXTValueRef& r_rep);
    
    bool OnOpen(void);
    bool OnClose(void);
    
    bool OnAttach();
    bool OnDetach();
    
    bool OnTimer(void);
    
    bool OnPaint(OXTGContextRef gcontext);
    bool OnHitTest(OXTGPoint location, OXTWidgetRef& r_target);
    
    bool OnMouseEnter(bool& r_bubble);
    bool OnMouseLeave(bool& r_bubble);
    bool OnMouseMove(bool& r_bubble);
    
    bool OnMouseDown(bool& r_bubble);
    bool OnMouseUp(bool& r_bubble);
    bool OnMouseCancel(bool& r_bubble);
    
    bool OnMouseScroll(coord_t delta_x, coord_t delta_y, bool& r_bubble);
    
    bool OnClick(bool& r_bubble);
    
    bool HandlesTouchEvents(void);
    bool OnTouchStart(bool& r_bubble);
    bool OnTouchMove(bool& r_bubble);
    bool OnTouchFinish(bool& r_bubble);
    bool OnTouchCancel(bool& r_bubble);
    
    bool OnGeometryChanged(void);
    bool OnLayerChanged();
    bool OnParentPropertyChanged(void);
    bool OnToolChanged(Tool tool);
    bool OnVisibilityChanged(bool p_visible);
    
    bool CopyAnnotation(OXTNameRef annotation, OXTValueRef& r_value);
    bool SetAnnotation(OXTNameRef annotation, OXTValueRef value);
    
    bool Post(OXTNameRef event, OXTProperListRef args);
    
    void ScheduleTimerIn(double timeout);
    void CancelTimer(void);
    void RedrawRect(OXTGRectangle *area);
    void TriggerAll();
    
    bool CopyChildren(OXTProperListRef& r_children);
    void PlaceWidget(OXTWidgetRef child, OXTWidgetRef relative_to, bool put_below);
    void UnplaceWidget(OXTWidgetRef child);
    
    OXTGPoint MapPointToGlobal(OXTGPoint point);
    OXTGPoint MapPointFromGlobal(OXTGPoint point);
    
    OXTGRectangle MapRectToGlobal(OXTGRectangle rect);
    OXTGRectangle MapRectFromGlobal(OXTGRectangle rect);
    
    //// VIRTUAL METHODS
    
    // Returns true if the widget is a root widget.
    virtual bool IsRoot(void) const = 0;
    
    // Returns the widget's host OXTControl.
    virtual OXTWidget *GetHost(void) const = 0;
    
    // Returns the widget's owning widget (if any).
    virtual OXTWidgetRef GetOwner(void) const = 0;
    
    // Returns the frame of the widget in the owner's coord system.
    virtual OXTGRectangle GetFrame(void) const = 0;
    
    // Returns the enabled state of the widget.
    virtual bool GetDisabled(void) const = 0;
    
    // Copies the widget's font.
    virtual bool CopyFont(OXTFontRef& r_font) = 0;
    
private:
    enum DispatchOrder
    {
        kDispatchOrderBeforeBottomUp,
        kDispatchOrderBottomUpAfter,
        kDispatchOrderBeforeTopDown,
        kDispatchOrderTopDownAfter,
        kDispatchOrderBottomUp,
        kDispatchOrderTopDown,
	};
	
	// Inner method for dispatching an event.
	bool DoDispatch(OXTNameRef event, OXTValueRef *x_args = nil, uindex_t arg_count = 0, OXTValueRef *r_result = nil);
	
    // Dispatch an event to the widget allowing script access.
	// Any errors are sent to the host (if any).
    bool Dispatch(OXTNameRef event, OXTValueRef *x_args = nil, uindex_t arg_count = 0, OXTValueRef *r_result = nil);
    
	// Dispatch an event to the widget but don't allow script access.
	// Any errors are sent to the host (if any).
    bool DispatchRestricted(OXTNameRef event, OXTValueRef *args = nil, uindex_t arg_count = 0, OXTValueRef *r_result = nil);
    
    // Dispatch an event to the widget, don't allow script access and swallow
    // any errors.
    void DispatchRestrictedNoThrow(OXTNameRef event, OXTValueRef *args = nil, uindex_t arg_count = 0, OXTValueRef *r_result = nil);
    
    // Disatpch to the widget and/or its children in the given order.
    bool DispatchRecursive(DispatchOrder order, OXTNameRef event, OXTValueRef *args = nil, uindex_t arg_count = 0, OXTValueRef *r_result = nil);
    
    // Dispatch a potential bubbling event to the widget. Bubbling events can return
    // a boolean value to indicate whether the event should be passed up the owner
    // chain.
    bool DispatchBubbly(OXTNameRef event, OXTValueRef *args, uindex_t arg_count, bool& r_bubble);
    
    // The instance of this widget.
    OXTScriptInstanceRef m_instance;
    
    // The children of this widget (a mutable list - or nil if no children).
    OXTProperListRef m_children;
    
    // The annotations of this widget (a mutable array - or nil if none).
    OXTArrayRef m_annotations;
    
    // If true, then the widget has an active timer that should be cancelled.
    bool m_has_timer : 1;
    
    // If true, then the widget has deferred a timer until browse mode is entered.
    bool m_timer_deferred : 1;
};

class OXTWidgetRoot: public OXTWidgetBase
{
public:
    OXTWidgetRoot(OXTWidget *p_host);
    virtual ~OXTWidgetRoot(void);
    
    virtual bool IsRoot(void) const;
    virtual OXTWidget *GetHost(void) const;
    virtual OXTWidgetRef GetOwner(void) const;
    virtual OXTGRectangle GetFrame(void) const;
    virtual bool GetDisabled(void) const;
    virtual bool CopyFont(OXTFontRef& r_font);
    
private:
    OXTWidgetHandle m_host;
};

class OXTWidgetChild: public OXTWidgetBase
{
public:
    OXTWidgetChild(void);
    virtual ~OXTWidgetChild(void);
    
    void SetOwner(OXTWidgetRef owner);
    bool SetFrame(OXTGRectangle frame);
    bool SetDisabled(bool disabled);
    
    virtual bool IsRoot(void) const;
    virtual OXTWidget *GetHost(void) const;
    virtual OXTWidgetRef GetOwner(void) const;
    virtual OXTGRectangle GetFrame(void) const;
    virtual bool GetDisabled(void) const;
    virtual bool CopyFont(OXTFontRef& r_font);
    
private:
    OXTGRectangle m_frame;
    OXTWidgetRef m_owner;
    bool m_disabled : 1;
};

OXTWidgetBase *OXTWidgetAsBase(OXTWidgetRef widget);
OXTWidgetRoot *OXTWidgetAsRoot(OXTWidgetRef widget);
OXTWidgetChild *OXTWidgetAsChild(OXTWidgetRef widget);

void *OXTWidgetEnter(OXTScriptInstanceRef instance, void *host_ptr);
void OXTWidgetLeave(OXTScriptInstanceRef instance, void *host_ptr, void *cookie);

////////////////////////////////////////////////////////////////////////////////

// The widget whose LCB code runs, one placed in another included: nil when none does. It is
// what "my" and "the target" are in that code.
OXTWidgetRef OXTWidgetGetCurrent(void);

extern "C"
{
extern OXT_DLLEXPORT OXTTypeInfoRef kOXTWidgetTypeInfo;
}

bool OXTWidgetThrowNoCurrentWidgetError(void);
bool OXTWidgetThrowNotSupportedInChildWidgetError(void);
bool OXTWidgetThrowNotAChildOfThisWidgetError(void);
bool OXTWidgetEnsureCurrentWidget(void);

#endif
