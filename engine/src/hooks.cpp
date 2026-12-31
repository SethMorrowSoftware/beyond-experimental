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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "scriptcalls.h"

#include "hooks.h"

////////////////////////////////////////////////////////////////////////////////

struct OXTHook
{
    OXTHook *next;
    OXTHookType type;
    void *descriptor;
};

static OXTHook *OXThooks = nil;

void OXTHooksInitialize(void)
{
    OXThooks = nil;
}

bool OXTHookRegister(OXTHookType p_type, void *p_descriptor)
{
    OXTHook *t_hook;
    if (!OXTMemoryNew(t_hook))
        return false;
    
    t_hook -> next = OXThooks;
    t_hook -> type = p_type;
    t_hook -> descriptor = p_descriptor;
    
    OXThooks = t_hook;
    
    return true;
}

void OXTHookUnregister(OXTHookType p_type, void *p_descriptor)
{
    OXTHook *t_hook, *t_previous;
    for(t_previous = nil, t_hook = OXThooks; t_hook != nil; t_previous = t_hook, t_hook = t_hook -> next)
        if (t_hook -> type == p_type &&
            t_hook -> descriptor == p_descriptor)
            break;
    
    if (t_hook != nil)
    {
        if (t_previous != nil)
            t_previous -> next = t_hook -> next;
        else
            OXThooks = t_hook -> next;
        
        OXTMemoryDelete(t_hook);
    }
}

bool OXTHookForEach(OXTHookType p_type, OXTHookForEachCallback p_callback, void *p_context)
{
    for(OXTHook *t_hook = OXThooks; t_hook != nil; t_hook = t_hook -> next)
        if (t_hook -> type == p_type)
            if (p_callback(p_context, t_hook -> descriptor))
                return true;
    
    return false;
}

////////////////////////////////////////////////////////////////////////////////

struct __OXTIsGlobalHandlerContext
{
    OXTNameRef name;
};

static bool __OXTIsGlobalHandlerCallback(void *p_context, void *p_descriptor)
{
    __OXTIsGlobalHandlerContext *ctxt;
    ctxt = (__OXTIsGlobalHandlerContext *)p_context;
    
    OXTHookGlobalHandlersDescriptor *t_desc;
    t_desc = (OXTHookGlobalHandlersDescriptor *)p_descriptor;
    
    return t_desc -> can_handle(ctxt -> name);
}

bool OXTIsGlobalHandler(OXTNameRef message)
{
    __OXTIsGlobalHandlerContext ctxt;
    ctxt . name = message;
    return OXTHookForEach(kOXTHookGlobalHandlers, __OXTIsGlobalHandlerCallback, &ctxt);
}

//////////

struct __OXTRunGlobalHandlerContext
{
    OXTNameRef name;
    OXTParameter *parameters;
    Exec_stat *result;
};

static bool __OXTRunGlobalHandlerCallback(void *p_context, void *p_descriptor)
{
    __OXTRunGlobalHandlerContext *ctxt;
    ctxt = (__OXTRunGlobalHandlerContext *)p_context;
    
    OXTHookGlobalHandlersDescriptor *t_desc;
    t_desc = (OXTHookGlobalHandlersDescriptor *)p_descriptor;
 
    return t_desc -> handle(ctxt -> name, ctxt -> parameters, *(ctxt -> result));
}

bool OXTRunGlobalHandler(OXTNameRef message, OXTParameter *parameters, Exec_stat& r_result)
{
    __OXTRunGlobalHandlerContext ctxt;
    ctxt . name = message;
    ctxt . parameters = parameters;
    ctxt . result = &r_result;
    return OXTHookForEach(kOXTHookGlobalHandlers, __OXTRunGlobalHandlerCallback, &ctxt);
}

////////////////////////////////////////////////////////////////////////////////

struct __OXTLookupNativeControlContext
{
    OXTStringRef name;
    intenum_t *type;
};

static bool __OXTLookupNativeControlTypeCallback(void *p_context, void *p_descriptor)
{
    __OXTLookupNativeControlContext *ctxt;
    ctxt = (__OXTLookupNativeControlContext *)p_context;
    
    OXTHookNativeControlsDescriptor *t_desc;
    t_desc = (OXTHookNativeControlsDescriptor *)p_descriptor;
    
    return t_desc -> lookup_type(ctxt -> name, *(ctxt -> type));
}

bool OXTLookupNativeControlType(OXTStringRef p_name, intenum_t& r_type)
{
    __OXTLookupNativeControlContext ctxt;
    ctxt . name = p_name;
    ctxt . type = &r_type;
    return OXTHookForEach(kOXTHookNativeControls, __OXTLookupNativeControlTypeCallback, &ctxt);
}

////

static bool __OXTLookupNativeControlPropertyCallback(void *p_context, void *p_descriptor)
{
    __OXTLookupNativeControlContext *ctxt;
    ctxt = (__OXTLookupNativeControlContext *)p_context;
    
    OXTHookNativeControlsDescriptor *t_desc;
    t_desc = (OXTHookNativeControlsDescriptor *)p_descriptor;
    
    return t_desc -> lookup_property(ctxt -> name, *(ctxt -> type));
}

bool OXTLookupNativeControlProperty(OXTStringRef p_name, intenum_t& r_type)
{
    __OXTLookupNativeControlContext ctxt;
    ctxt . name = p_name;
    ctxt . type = &r_type;
    return OXTHookForEach(kOXTHookNativeControls, __OXTLookupNativeControlPropertyCallback, &ctxt);
}

////

static bool __OXTLookupNativeControlActionCallback(void *p_context, void *p_descriptor)
{
    __OXTLookupNativeControlContext *ctxt;
    ctxt = (__OXTLookupNativeControlContext *)p_context;
    
    OXTHookNativeControlsDescriptor *t_desc;
    t_desc = (OXTHookNativeControlsDescriptor *)p_descriptor;
    
    return t_desc -> lookup_action(ctxt -> name, *(ctxt -> type));
}

bool OXTLookupNativeControlAction(OXTStringRef p_name, intenum_t& r_type)
{
    __OXTLookupNativeControlContext ctxt;
    ctxt . name = p_name;
    ctxt . type = &r_type;
    return OXTHookForEach(kOXTHookNativeControls, __OXTLookupNativeControlActionCallback, &ctxt);
}

////

struct __OXTCreateNativeControlContext
{
    intenum_t type;
    void **control;
};

static bool __OXTCreateNativeControlCallback(void *p_context, void *p_descriptor)
{
    __OXTCreateNativeControlContext *ctxt;
    ctxt = (__OXTCreateNativeControlContext *)p_context;
    
    OXTHookNativeControlsDescriptor *t_desc;
    t_desc = (OXTHookNativeControlsDescriptor *)p_descriptor;
    
    return t_desc -> create(ctxt -> type, *(ctxt -> control));
}

bool OXTCreateNativeControl(intenum_t p_type, void *& r_control)
{
    __OXTCreateNativeControlContext ctxt;
    ctxt . type = p_type;
    ctxt . control = &r_control;
    return OXTHookForEach(kOXTHookNativeControls, __OXTCreateNativeControlCallback, &ctxt);
}

////

struct __OXTPerformNativeControlActionContext
{
    intenum_t action;
    void *control;
    OXTValueRef *arguments;
    uindex_t argument_count;
};

static bool __OXTPerformNativeControlActionCallback(void *p_context, void *p_descriptor)
{
    __OXTPerformNativeControlActionContext *ctxt;
    ctxt = (__OXTPerformNativeControlActionContext *)p_context;
    
    OXTHookNativeControlsDescriptor *t_desc;
    t_desc = (OXTHookNativeControlsDescriptor *)p_descriptor;
    
    if (t_desc -> action == nil)
        return false;
    
    return t_desc -> action(ctxt -> action, ctxt -> control, ctxt -> arguments, ctxt -> argument_count);
}

bool OXTPerformNativeControlAction(intenum_t p_action, void *p_control, OXTValueRef *p_arguments, uindex_t p_argument_count)
{
    __OXTPerformNativeControlActionContext ctxt;
    ctxt . action = p_action;
    ctxt . control = p_control;
    ctxt . arguments = p_arguments;
    ctxt . argument_count = p_argument_count;
    return OXTHookForEach(kOXTHookNativeControls, __OXTPerformNativeControlActionCallback, &ctxt);
}

////////////////////////////////////////////////////////////////////////////////
