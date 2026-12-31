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
   Seth Morrow (2026) and Brian Milby (2026); its Git history and
   CHANGELOG.md say what changed. */

#ifndef __OXT_WIDGET__
#define __OXT_WIDGET__

#include "oxtcontrol.h"

#include "libscript/script.h"
#include "module-engine.h"

////////////////////////////////////////////////////////////////////////////////

// The OXTWidgetRef type encapsulates an LCB widget and its state.
//
// There are two variants - a root OXTWidgetRef which takes its embedding state
// from the host OXTWidget*, and a child OXTWidgetRef which contains its own
// embedding state.
//
// The embedding state are properties such as frame, disabled and font and should
// encompass anything which the widget should be given from outside, and not be
// able to directly set itself.

typedef OXTValueRef OXTWidgetRef;

bool OXTWidgetCreateRoot(OXTWidget *host, OXTNameRef kind, OXTWidgetRef& r_widget);
bool OXTWidgetCreateChild(OXTNameRef kind, OXTWidgetRef& r_widget);

OXTNameRef OXTWidgetGetKind(OXTWidgetRef widget);

bool OXTWidgetIsRoot(OXTWidgetRef widget);
OXTWidget *OXTWidgetGetHost(OXTWidgetRef widget);
OXTWidgetRef OXTWidgetGetOwner(OXTWidgetRef widget);

// Returns true if p_widget is p_child, or an ancestor of it.
bool OXTWidgetIsAncestorOf(OXTWidgetRef p_widget, OXTWidgetRef p_child);

OXTGRectangle OXTWidgetGetFrame(OXTWidgetRef widget);
bool OXTWidgetGetDisabled(OXTWidgetRef widget);
bool OXTWidgetCopyFont(OXTWidgetRef widget, OXTFontRef& r_font);

bool OXTWidgetHasProperty(OXTWidgetRef widget, OXTNameRef property);
bool OXTWidgetHasHandler(OXTWidgetRef widget, OXTNameRef handler);

bool OXTWidgetQueryProperty(OXTWidgetRef widget, OXTNameRef property, OXTTypeInfoRef& r_get_type, OXTTypeInfoRef& r_set_type);

bool OXTWidgetSetProperty(OXTWidgetRef widget, OXTNameRef property, OXTValueRef value);
bool OXTWidgetGetProperty(OXTWidgetRef widget, OXTNameRef property, OXTValueRef& r_value);

bool OXTWidgetHasPropertyOfChunk(OXTWidgetRef widget, OXTNameRef p_property, OXTNameRef p_chunk_name, bool p_getter);
bool OXTWidgetQueryPropertyOfChunk(OXTWidgetRef widget, OXTNameRef p_property, OXTNameRef p_chunk_name, bool p_getter, OXTTypeInfoRef& r_type_info);

bool OXTWidgetSetPropertyOfChunk(OXTWidgetRef widget, OXTNameRef p_property, OXTNameRef p_chunk_name, OXTProperListRef p_path, OXTValueRef p_value);
bool OXTWidgetGetPropertyOfChunk(OXTWidgetRef widget, OXTNameRef p_property, OXTNameRef p_chunk_name, OXTProperListRef p_path, OXTValueRef& r_value);

bool OXTWidgetOnLoad(OXTWidgetRef widget, OXTValueRef rep);
bool OXTWidgetOnSave(OXTWidgetRef widget, OXTValueRef& r_rep);
bool OXTWidgetOnOpen(OXTWidgetRef widget);
bool OXTWidgetOnClose(OXTWidgetRef widget);
bool OXTWidgetOnTimer(OXTWidgetRef widget);
bool OXTWidgetOnPaint(OXTWidgetRef widget, OXTGContextRef gcontext);
bool OXTWidgetOnHitTest(OXTWidgetRef widget, OXTGPoint location, OXTWidgetRef& r_target);

bool OXTWidgetOnMouseEnter(OXTWidgetRef widget, bool& r_bubble);
bool OXTWidgetOnMouseLeave(OXTWidgetRef widget, bool& r_bubble);
bool OXTWidgetOnMouseMove(OXTWidgetRef widget, bool& r_bubble);
bool OXTWidgetOnMouseDown(OXTWidgetRef widget, bool& r_bubble);
bool OXTWidgetOnMouseUp(OXTWidgetRef widget, bool& r_bubble);
bool OXTWidgetOnMouseCancel(OXTWidgetRef widget, bool& r_bubble);
bool OXTWidgetOnClick(OXTWidgetRef widget, bool& r_bubble);

bool OXTWidgetOnMouseScroll(OXTWidgetRef widget, real32_t delta_x, real32_t delta_y, bool& r_bubble);

bool OXTWidgetHandlesTouchEvents(OXTWidgetRef p_widget);
bool OXTWidgetOnTouchStart(OXTWidgetRef p_widget, bool& r_bubble);
bool OXTWidgetOnTouchMove(OXTWidgetRef p_widget, bool& r_bubble);
bool OXTWidgetOnTouchFinish(OXTWidgetRef p_widget, bool& r_bubble);
bool OXTWidgetOnTouchCancel(OXTWidgetRef p_widget, bool& r_bubble);

bool OXTWidgetOnGeometryChanged(OXTWidgetRef widget);
bool OXTWidgetOnLayerChanged(OXTWidgetRef widget);
bool OXTWidgetOnParentPropertyChanged(OXTWidgetRef widget);
bool OXTWidgetOnToolChanged(OXTWidgetRef widget, Tool p_tool);
bool OXTWidgetOnVisibilityChanged(OXTWidgetRef widget, bool p_visible);

bool OXTWidgetCopyAnnotation(OXTWidgetRef widget, OXTNameRef annotation, OXTValueRef& r_value);
bool OXTWidgetSetAnnotation(OXTWidgetRef widget, OXTNameRef annotation, OXTValueRef value);

bool OXTWidgetPost(OXTWidgetRef widget, OXTNameRef event, OXTProperListRef args);

void OXTWidgetRedrawAll(OXTWidgetRef widget);
void OXTWidgetScheduleTimerIn(OXTWidgetRef widget, double timeout);
void OXTWidgetCancelTimer(OXTWidgetRef widget);
void OXTWidgetTriggerAll(OXTWidgetRef widget);

void OXTWidgetCopyChildren(OXTWidgetRef widget, OXTProperListRef& r_children);
void OXTWidgetPlaceWidget(OXTWidgetRef widget, OXTWidgetRef child, OXTWidgetRef relative_to, bool put_below);
void OXTWidgetUnplaceWidget(OXTWidgetRef widget,  OXTWidgetRef child);

OXTGPoint OXTWidgetMapPointToGlobal(OXTWidgetRef widget, OXTGPoint point);
OXTGPoint OXTWidgetMapPointFromGlobal(OXTWidgetRef widget, OXTGPoint point);

OXTGRectangle OXTWidgetMapRectToGlobal(OXTWidgetRef widget, OXTGRectangle point);
OXTGRectangle OXTWidgetMapRectFromGlobal(OXTWidgetRef widget, OXTGRectangle point);

////

bool OXTChildWidgetSetFrame(OXTWidgetRef widget, OXTGRectangle frame);
bool OXTChildWidgetSetDisabled(OXTWidgetRef widget, bool disabled);

////////////////////////////////////////////////////////////////////////////////

// The OXTWidget control now wraps a (root) OXTWidgetRef and passes all events
// through OXTWidgetEventManager which modulates them to appropriate calls on
// the appropriate (nested) OXTWidgetRef.

class OXTNativeLayer;

typedef OXTObjectProxy<OXTWidget>::Handle OXTWidgetHandle;

class OXTWidget: public OXTControl, public OXTMixinObjectHandle<OXTWidget>
{
public:
    
    enum { kObjectType = CT_WIDGET };
    using OXTMixinObjectHandle<OXTWidget>::GetHandle;
    
	OXTWidget(void);
	OXTWidget(const OXTWidget& p_other);
	virtual ~OXTWidget(void);

	virtual Chunk_term gettype(void) const;
	virtual const char *gettypestring(void);

	virtual const OXTObjectPropertyTable *getpropertytable(void) const { return &kPropertyTable; }
    
	virtual bool visit_self(OXTObjectVisitor *p_visitor);
	
	virtual void kfocus(void);
	virtual void kunfocus(void);
	virtual Boolean kdown(OXTStringRef p_key_string, KeySym p_key);
	virtual Boolean kup(OXTStringRef p_key_string, KeySym p_key);

	virtual Boolean mdown(uint2 p_which);
	virtual Boolean mup(uint2 p_which, bool p_release);
	virtual Boolean mfocus(int2 p_x, int2 p_y);
	virtual void munfocus(void);

    virtual void mdrag(void);
    
	virtual Boolean doubledown(uint2 p_which);
	virtual Boolean doubleup(uint2 p_which);
	
    virtual OXTObject* hittest(int32_t x, int32_t y);
    
	virtual void timer(OXTNameRef p_message, OXTParameter *p_parameters);

	virtual void recompute(void);
    
	virtual Exec_stat handle(Handler_type, OXTNameRef, OXTParameter *, OXTObject *pass_from);

	// IM-2016-07-07: [[ Bug 17690 ]] Override - widgets not available before v8.0
	virtual uint32_t getminimumstackfileversion(void);
	
	virtual IO_stat save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version);
	virtual IO_stat load(IO_handle stream, uint32_t p_version);

	virtual OXTControl *clone(Boolean p_attach, Object_pos p_position, bool invisible);

	virtual void draw(OXTDC *p_dc, const OXTRectangle& p_dirty, bool p_isolated, bool p_sprite);
	virtual Boolean maskrect(const OXTRectangle& p_rect);
	
    virtual bool getprop(OXTExecContext& ctxt, uint32_t p_part_id, Properties p_which, OXTNameRef p_index, Boolean p_effective, OXTExecValue& r_value);
	virtual bool setprop(OXTExecContext& ctxt, uint32_t p_part_id, Properties p_which, OXTNameRef p_index, Boolean p_effective, OXTExecValue p_value);
    virtual bool getcustomprop(OXTExecContext& ctxt, OXTNameRef set_name, OXTNameRef prop_name, OXTProperListRef p_path, OXTExecValue& r_value);
	virtual bool setcustomprop(OXTExecContext& ctxt, OXTNameRef set_name, OXTNameRef prop_name, OXTProperListRef p_path, OXTExecValue p_value);
    
    virtual void toolchanged(Tool p_new_tool);
    virtual void visibilitychanged(bool p_visible);
    virtual void layerchanged();
	virtual void geometrychanged(const OXTRectangle &p_rect);
    
    virtual Boolean del(bool p_check_flag);
    
    virtual void undo(Ustruct *us);
    virtual Boolean delforundo(bool p_check_flag);
    
	virtual void OnOpen();
	virtual void OnClose();
	
    virtual void SetName(OXTExecContext& ctxt, OXTStringRef p_name);
    virtual void SetDisabled(OXTExecContext& ctxt, uint32_t part, bool flag);
    
    void GetKind(OXTExecContext& ctxt, OXTNameRef& r_kind);
    void GetState(OXTExecContext& ctxt, OXTArrayRef& r_state);
    
    // Bind a widget to a kind and rep.
    void bind(OXTNameRef p_kind, OXTValueRef p_rep);
    
    OXTWidgetRef getwidget(void) const;
    
    void CatchError(OXTExecContext& ctxt);
    void SendError(void);
    
    bool isInRunMode();
    
    void SetFocused(bool p_setting);
    
protected:
	static OXTPropertyInfo kProperties[];
	static OXTObjectPropertyTable kPropertyTable;
    
private:
    // The kind of the widget.
    OXTNameRef m_kind;
    
    // The rep of the widget - this is non-nil if the widget kind is unresolved
    // after loading.
    OXTValueRef m_rep;
    
    // The LCB Widget object.
    OXTWidgetRef m_widget;
};

////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT OXTTypeInfoRef kOXTWidgetNoCurrentWidgetErrorTypeInfo;
extern "C" OXT_DLLEXPORT OXTTypeInfoRef kOXTWidgetSizeFormatErrorTypeInfo;

////////////////////////////////////////////////////////////////////////////////

#endif
