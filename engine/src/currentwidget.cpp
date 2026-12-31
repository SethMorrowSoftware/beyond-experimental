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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "card.h"
#include "currentstacks.h"
#include "module-engine.h"
#include "stack.h"
#include "widget.h"
#include "widget-ref.h"

////////////////////////////////////////////////////////////////////////////////

// The widget whose code runs, if one does: a library's code can be called by it, and so can a
// script. And the object that an extension's code is for: that widget, or the current card.

static OXTWidgetRef s_current_widget = nil;

OXTWidgetBase *OXTWidgetAsBase(OXTWidgetRef self)
{
    OXTAssert(self != nil);
    return (OXTWidgetBase *)OXTValueGetExtraBytesPtr(self);
}

OXTWidgetRef OXTWidgetGetCurrent(void)
{
    return s_current_widget;
}

void *OXTWidgetEnter(OXTScriptInstanceRef p_instance, void *p_host_ptr)
{
    void *t_cookie = s_current_widget;
    
    auto t_widget = static_cast<OXTWidgetRef>(p_host_ptr);
    
	// Make sure the host object's script depth is incremented and
	// decremented appropriately. This prevents script from deleting
	// a widget which has its LCB code on the stack (just as it would if
	// it had its LCS code on the stack).
    OXTWidget *t_host = OXTWidgetAsBase(t_widget)->GetHost();
    if (t_host != nullptr)
        t_host->lockforexecution();
    
    // Update the current widget context
    s_current_widget = t_widget;
    
    return t_cookie;
}

void OXTWidgetLeave(OXTScriptInstanceRef p_instance, void *p_host_ptr, void *p_cookie)
{
    auto t_old_widget = static_cast<OXTWidgetRef>(p_cookie);
    s_current_widget = t_old_widget;

    auto t_widget = static_cast<OXTWidgetRef>(p_host_ptr);
    
    OXTWidget *t_host = OXTWidgetAsBase(t_widget)->GetHost();
    if (t_host != nullptr)
        t_host->unlockforexecution();
}

OXTWidget *OXTWidgetGetHost(OXTWidgetRef self)
{
    return OXTWidgetAsBase(self) -> GetHost();
}

////////////////////////////////////////////////////////////////////////////////

OXTObject* OXTEngineCurrentContextObject(void)
{
    OXTObject *t_object = nullptr;
    if (OXTWidgetGetCurrent())
    {
        t_object = OXTWidgetGetHost(OXTWidgetGetCurrent());
    }
    else if (OXTDefaultStackGet() != nil)
    {
        t_object = OXTDefaultStackGet()->getcurcard();
    }
    
    if (t_object == nullptr)
    {
        OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason", OXTSTR("no default stack"), nil);
        return nullptr;
    }
    
    return t_object;
}

////////////////////////////////////////////////////////////////////////////////
