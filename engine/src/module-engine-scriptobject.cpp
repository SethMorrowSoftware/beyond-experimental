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

////////////////////////////////////////////////////////////////////////////////

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "handler.h"
#include "hndlrlst.h"
#include "object.h"
#include "variable.h"

#include "module-engine.h"

////////////////////////////////////////////////////////////////////////////////

// The value that is an object of a stack in xTalk Builder code ("resolve script object ..."), and
// what the script of one has.

struct __MCScriptObjectImpl
{
    MCObjectHandle handle;
    uint32_t part_id;
};

MC_DLLEXPORT_DEF MCTypeInfoRef kMCEngineScriptObjectTypeInfo;

extern "C" MC_DLLEXPORT_DEF MCTypeInfoRef MCEngineScriptObjectTypeInfo()
{ return kMCEngineScriptObjectTypeInfo; }

MC_DLLEXPORT_DEF MCTypeInfoRef kMCEngineScriptObjectDoesNotExistErrorTypeInfo = nil;
MC_DLLEXPORT_DEF MCTypeInfoRef kMCEngineScriptObjectNoContextErrorTypeInfo = nil;

////////////////////////////////////////////////////////////////////////////////

static void __MCScriptObjectDestroy(MCValueRef p_value)
{
    __MCScriptObjectImpl *self;
    self = (__MCScriptObjectImpl *)MCValueGetExtraBytesPtr(p_value);
    
    self->~__MCScriptObjectImpl();
}

static bool __MCScriptObjectCopy(MCValueRef p_value, bool p_release, MCValueRef& r_copy)
{
    if (p_release)
        r_copy = p_value;
    else
        r_copy = MCValueRetain(p_value);
    
    return true;
}

static bool __MCScriptObjectEqual(MCValueRef p_left, MCValueRef p_right)
{
	__MCScriptObjectImpl *t_left, *t_right;
	t_left = (__MCScriptObjectImpl *)MCValueGetExtraBytesPtr(p_left);
	t_right = (__MCScriptObjectImpl *)MCValueGetExtraBytesPtr(p_right);
	
	return t_left->handle == t_right->handle && t_left->part_id == t_right->part_id;
}

static hash_t __MCScriptObjectHash(MCValueRef p_value)
{
	__MCScriptObjectImpl *self;
	self = (__MCScriptObjectImpl *)MCValueGetExtraBytesPtr(p_value);

	return MCHashPointer(self->handle) ^ MCHashInteger(self->part_id);
}

static bool __MCScriptObjectDescribe(MCValueRef p_value, MCStringRef& r_description)
{
    auto self =
            reinterpret_cast<__MCScriptObjectImpl *>(MCValueGetExtraBytesPtr(p_value));
    
    if (!self->handle.IsValid())
    {
        return MCStringCopy(MCSTR("<deleted script object>"),
                            r_description);
    }
    
    MCAutoValueRef t_object_name;
    if (!self->handle->names(P_LONG_NAME_NO_FILENAME,
                             &t_object_name))
    {
        return false;
    }
    
    return MCStringFormat(r_description,
                          "<script object %@>",
                          *t_object_name);
}

static MCValueCustomCallbacks kMCScriptObjectCustomValueCallbacks =
{
    false,
    __MCScriptObjectDestroy,
    __MCScriptObjectCopy,
    __MCScriptObjectEqual,
    __MCScriptObjectHash,
    __MCScriptObjectDescribe,
    nil,
    nil,
};

////////////////////////////////////////////////////////////////////////////////

bool MCEngineScriptObjectCreate(MCObject *p_object, uint32_t p_part_id, MCScriptObjectRef& r_script_object)
{
    MCScriptObjectRef t_script_object;
    if (!MCValueCreateCustom(kMCEngineScriptObjectTypeInfo, sizeof(__MCScriptObjectImpl), t_script_object))
        return false;
    
    __MCScriptObjectImpl *t_script_object_imp;
    t_script_object_imp = (__MCScriptObjectImpl *)MCValueGetExtraBytesPtr(t_script_object);
    t_script_object_imp -> handle = p_object != nil ? p_object -> GetHandle() : MCObjectHandle(nil);
    t_script_object_imp -> part_id = p_part_id;
    
    r_script_object = t_script_object;
    
    return true;
}

static bool MCEngineThrowScripObjectDoesNotExistError(void)
{
	MCErrorCreateAndThrow(kMCEngineScriptObjectDoesNotExistErrorTypeInfo, nil);
	return false;
}

bool MCEngineEvalObjectOfScriptObject(MCScriptObjectRef p_object, MCObject *&r_object, uint32_t &r_part_id)
{
	__MCScriptObjectImpl *t_script_object_imp;
	t_script_object_imp = (__MCScriptObjectImpl *)MCValueGetExtraBytesPtr(p_object);
	if (!t_script_object_imp->handle.IsValid())
	{
		return MCEngineThrowScripObjectDoesNotExistError();
	}
	
	r_object = t_script_object_imp->handle;
	r_part_id = t_script_object_imp->part_id;
	return true;
}

////////////////////////////////////////////////////////////////////////////////

bool MCEngineThrowNoScriptContextError(void)
{
    MCErrorCreateAndThrow(kMCEngineScriptObjectNoContextErrorTypeInfo, nil);
    return false;
}

////////////////////////////////////////////////////////////////////////////////

static uint32_t s_script_object_access_lock_count;

bool MCEngineEnsureScriptObjectAccessIsAllowed(void)
{
    if (s_script_object_access_lock_count != 0)
    {
        return MCEngineThrowNoScriptContextError();
    }
    
    return true;
}

void MCEngineScriptObjectPreventAccess(void)
{
    s_script_object_access_lock_count += 1;
}

void MCEngineScriptObjectAllowAccess(void)
{
    s_script_object_access_lock_count -= 1;
}

////////////////////////////////////////////////////////////////////////////////

extern "C" MC_DLLEXPORT_DEF void MCEngineEvalScriptObjectExists(MCScriptObjectRef p_object, bool& r_exists)
{
    // This method does't require any script interaction so it always allowed.
    
    __MCScriptObjectImpl *t_script_object_imp;
    t_script_object_imp = (__MCScriptObjectImpl *)MCValueGetExtraBytesPtr(p_object);
    
    r_exists = t_script_object_imp->handle.IsValid();
}

extern "C" MC_DLLEXPORT_DEF void MCEngineEvalScriptObjectDoesNotExist(MCScriptObjectRef p_object, bool& r_not_exists)
{
    // This method does't require any script interaction so it always allowed.
    
    bool t_exists;
    MCEngineEvalScriptObjectExists(p_object, t_exists);
    r_not_exists = !t_exists;
}

////////////////////////////////////////////////////////////////////////////////

static bool
__MCEngineDescribeScriptOfScriptObject_ConstantCallback(void *p_context,
                                                        MCHandlerConstantInfo *p_info)
{
    MCArrayRef t_array = (MCArrayRef)p_context;
    
    if (!MCArrayStoreValue(t_array,
                           false,
                           p_info->name,
                           p_info->value))
    {
        return false;
    }
    
    return true;
}

static bool
__MCEngineDescribeScriptOfScriptObject_VariableCallback(void *p_context,
                                                        MCVariable *p_variable)
{
    MCProperListRef t_list = (MCProperListRef)p_context;
    
    if (!MCProperListPushElementOntoBack(t_list,
                           p_variable->getname()))
    {
        return false;
    }
    
    return true;
}

static bool
__MCEngineDescribeScriptOfScriptObject_HandlerCallback(void *p_context,
                                                       Handler_type p_type,
                                                       MCHandler* p_handler,
                                                       bool p_include_all)
{
    
    if (!p_include_all && p_handler->isprivate())
    {
        // skip
        return true;
    }
    
    MCArrayRef t_array = (MCArrayRef)p_context;
    
    MCAutoArrayRef t_entry;
    if (!MCArrayCreateMutable(&t_entry))
    {
        return false;
    }
    
    MCValueRef t_value;
    switch(p_type)
    {
        case HT_MESSAGE:
            t_value = MCNameGetString(MCNAME("command"));
            break;
        case HT_FUNCTION:
            t_value = MCNameGetString(MCNAME("function"));
            break;
        case HT_GETPROP:
            t_value = MCNameGetString(MCNAME("getprop"));
            break;
        case HT_SETPROP:
            t_value = MCNameGetString(MCNAME("setprop"));
            break;
        case HT_BEFORE:
            t_value = MCNameGetString(MCNAME("before"));
            break;
        case HT_AFTER:
            t_value = MCNameGetString(MCNAME("after"));
            break;
        default:
            MCUnreachable();
            break;
    }
    
    if (!MCArrayStoreValue(*t_entry,
                           false,
                           MCNAME("type"),
                           t_value))
    {
        return false;
    }
    
    if (!MCArrayStoreValue(*t_entry,
                           false,
                           MCNAME("is_private"),
                           p_handler->isprivate() ? kMCTrue : kMCFalse))
    {
        return false;
    }
    
    MCAutoProperListRef t_param_names;
    if (!p_handler->getparamnames_as_properlist(&t_param_names))
    {
        return false;
    }
    
    if (!MCArrayStoreValue(*t_entry,
                           false,
                           MCNAME("parameters"),
                           *t_param_names))
    {
        return false;
    }
    
    MCAutoNumberRef t_start_line;
    if (!MCNumberCreateWithInteger(p_handler->getstartline(), &t_start_line))
    {
        return false;
    }
    
    if (!MCArrayStoreValue(*t_entry,
                           false,
                           MCNAME("start_line"),
                           *t_start_line))
    {
        return false;
    }
    
    MCAutoNumberRef t_end_line;
    if (!MCNumberCreateWithInteger(p_handler->getendline(), &t_end_line))
    {
        return false;
    }
    
    if (!MCArrayStoreValue(*t_entry,
                           false,
                           MCNAME("end_line"),
                           *t_end_line))
    {
        return false;
    }
    
    if (p_include_all)
    {
        MCAutoProperListRef t_global_names;
        if (!p_handler->getglobalnames_as_properlist(&t_global_names))
        {
            return false;
        }
        
        if (!MCArrayStoreValue(*t_entry,
                               false,
                               MCNAME("globals"),
                               *t_global_names))
        {
            return false;
        }
        
        MCAutoProperListRef t_variable_names;
        if (!p_handler->getvariablenames_as_properlist(&t_variable_names))
        {
            return false;
        }
        
        if (!MCArrayStoreValue(*t_entry,
                               false,
                               MCNAME("locals"),
                               *t_variable_names))
        {
            return false;
        }
        
        MCAutoProperListRef t_constant_names;
        if (!p_handler->getconstantnames_as_properlist(&t_constant_names))
        {
            return false;
        }
        
        if (!MCArrayStoreValue(*t_entry,
                               false,
                               MCNAME("constants"),
                               *t_constant_names))
        {
            return false;
        }
        
    }
    
    if (!MCArrayStoreValue(t_array,
                           false,
                           p_handler->getname(),
                           *t_entry))
    {
        return false;
    }
    
    return true;
}



extern "C" MC_DLLEXPORT_DEF MCArrayRef MCEngineExecDescribeScriptOfScriptObject(MCScriptObjectRef p_object, bool p_include_all)
{
    // This does not require script access.
    
    MCObject *t_object = nil;
    uint32_t t_part_id = 0;
    if (!MCEngineEvalObjectOfScriptObject(p_object, t_object, t_part_id))
    {
        return nil;
    }
    
    MCAutoArrayRef t_description;
    if (!MCArrayCreateMutable(&t_description))
    {
        return nil;
    }
    
    bool t_valid = t_object->parsescript(False);
    
    if (!MCArrayStoreValue(*t_description,
                           false,
                           MCNAME("valid"),
                           t_valid ? kMCTrue : kMCFalse))
    {
        return nil;
    }
    
    if (t_valid)
    {
        MCHandlerlist *t_hlist = t_object->gethandlers();
        
        if (p_include_all)
        {
            MCAutoArrayRef t_constants;
            if (!MCArrayCreateMutable(&t_constants) ||
                (t_hlist != nil &&
                 !t_hlist->listconstants(__MCEngineDescribeScriptOfScriptObject_ConstantCallback,
                                         *t_constants)) ||
                !t_constants.MakeImmutable() ||
                !MCArrayStoreValue(*t_description,
                                   false,
                                   MCNAME("constants"),
                                   *t_constants))
            {
                return nil;
            }
        
            MCAutoProperListRef t_variables;
            if (!MCProperListCreateMutable(&t_variables) ||
                (t_hlist != nil &&
                 !t_hlist->listvariables(__MCEngineDescribeScriptOfScriptObject_VariableCallback,
                                         *t_variables)) ||
                !t_variables.MakeImmutable() ||
                !MCArrayStoreValue(*t_description,
                                   false,
                                   MCNAME("locals"),
                                   *t_variables))
            {
                return nil;
            }

            MCAutoProperListRef t_globals;
            if (!MCProperListCreateMutable(&t_globals) ||
                (t_hlist != nil &&
                 !t_hlist->listglobals(__MCEngineDescribeScriptOfScriptObject_VariableCallback,
                                         *t_globals)) ||
                !t_globals.MakeImmutable() ||
                !MCArrayStoreValue(*t_description,
                                   false,
                                   MCNAME("globals"),
                                   *t_globals))
            {
                return nil;
            }
        }
        
        MCAutoArrayRef t_handlers;
        if (!MCArrayCreateMutable(&t_handlers) ||
            (t_hlist != nil &&
             !t_hlist->listhandlers(__MCEngineDescribeScriptOfScriptObject_HandlerCallback,
                                    *t_handlers, p_include_all)) ||
            !t_handlers.MakeImmutable() ||
            !MCArrayStoreValue(*t_description,
                               false,
                               MCNAME("handlers"),
                               *t_handlers))
        {
            return nil;
        }
    }
    
    if (!t_description.MakeImmutable())
    {
        return nil;
    }
    
    return t_description.Take();
}

////////////////////////////////////////////////////////////////////////////////

bool MCEngineScriptObjectInitialize(void)
{
	s_script_object_access_lock_count = 0;
	
	if (!MCNamedErrorTypeInfoCreate(MCNAME("com.livecode.engine.ScriptObjectNoContextError"), MCNAME("engine"), MCSTR("script access not allowed"), kMCEngineScriptObjectNoContextErrorTypeInfo))
		return false;
	
	if (!MCNamedErrorTypeInfoCreate(MCNAME("com.livecode.engine.ScriptObjectDoesNotExistError"), MCNAME("engine"), MCSTR("object does not exist"), kMCEngineScriptObjectDoesNotExistErrorTypeInfo))
		return false;
	
	return MCNamedCustomTypeInfoCreate(MCNAME("com.livecode.engine.ScriptObject"), kMCNullTypeInfo, &kMCScriptObjectCustomValueCallbacks, kMCEngineScriptObjectTypeInfo);
}

void MCEngineScriptObjectFinalize(void)
{
	MCValueRelease(kMCEngineScriptObjectTypeInfo);
	MCValueRelease(kMCEngineScriptObjectDoesNotExistErrorTypeInfo);
	MCValueRelease(kMCEngineScriptObjectNoContextErrorTypeInfo);
}

////////////////////////////////////////////////////////////////////////////////
