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
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#ifndef __OXT_MOBILE_ANDROID_CONTROL__
#define __OXT_MOBILE_ANDROID_CONTROL__

#include "mblcontrol.h"

class OXTAndroidControl : public OXTNativeControl
{
protected:
	static OXTPropertyInfo kProperties[];
	static OXTObjectPropertyTable kPropertyTable;
    static OXTNativeControlActionInfo kActions[];
	static OXTNativeControlActionTable kActionTable;

public:
    OXTAndroidControl(void);
    
    // overridden methods
    virtual bool Create(void);
    virtual void Delete(void);
    virtual const OXTObjectPropertyTable *getpropertytable(void) const { return &kPropertyTable; }
    virtual const OXTNativeControlActionTable *getactiontable(void) const { return &kActionTable; }
    
    void SetRect(OXTExecContext& ctxt, OXTRectangle p_rect);
    void SetVisible(OXTExecContext& ctxt, bool p_visible);
    void SetAlpha(OXTExecContext& ctxt, uinteger_t p_alpha);
    void SetBackgroundColor(OXTExecContext& ctxt, const OXTNativeControlColor& p_color);
    
    void GetRect(OXTExecContext& ctxt, OXTRectangle& r_rect);
    void GetVisible(OXTExecContext& ctxt, bool& r_visible);
    void GetAlpha(OXTExecContext& ctxt, uinteger_t& r_alpha);
    void GetBackgroundColor(OXTExecContext& ctxt, OXTNativeControlColor& r_color);
    
    // standard event handling methods
    void PostNotifyEvent(OXTNameRef p_message);
    virtual void HandleNotifyEvent(OXTNameRef p_message);
    
	// Get the native view of the instance.
	jobject GetView(void);
	
    // Various helper functions
    static bool FindByView(jobject p_view, OXTAndroidControl *&r_control);
    static bool GetViewRect(jobject p_view, int16_t &r_left, int16_t &r_top, int16_t &r_right, int16_t &r_bottom);
    static bool GetViewBackgroundColor(jobject p_view, uint16_t &r_red, uint16_t &r_green, uint16_t &r_blue, uint16_t &r_alpha);
    
protected:
	// Called by the base-class when it needs the view created
	virtual jobject CreateView(void) = 0;
	// Called by the base-class when it needs the view destroyed
	virtual void DeleteView(jobject view) = 0;
    
private:
	// The instance's view
	jobject m_view;
};

#endif //__OXT_MOBILE_ANDROID_CONTROL__
