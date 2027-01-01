/* Copyright (C) 2018 LiveCode Ltd.
 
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

/*
 * Implementation of OXTJSObjectRef custom value type for containing
 * reference to JavaScript objects.
 */

#include <jsobject.h>

////////////////////////////////////////////////////////////////////////////////

struct __OXTJSObjectImpl
{
	OXTJSObjectID obj_id;
	OXTJSObjectReleaseCallback release;
};

////////////////////////////////////////////////////////////////////////////////

// (the header says extern "C")
OXT_DLLEXPORT_DEF
OXTTypeInfoRef kOXTJSObjectTypeInfo = nil;

////////////////////////////////////////////////////////////////////////////////

static void __OXTJSObjectDestroy(OXTValueRef p_value)
{
    __OXTJSObjectImpl *self;
    self = (__OXTJSObjectImpl *)OXTValueGetExtraBytesPtr(p_value);
    
    // release the underlying object reference
    if (self->release)
		self->release(self->obj_id);
    
    self->~__OXTJSObjectImpl();
}

static bool __OXTJSObjectCopy(OXTValueRef p_value, bool p_release, OXTValueRef& r_copy)
{
    if (p_release)
        r_copy = p_value;
    else
        r_copy = OXTValueRetain(p_value);
    
    return true;
}

static bool __OXTJSObjectEqual(OXTValueRef p_left, OXTValueRef p_right)
{
	__OXTJSObjectImpl *t_left, *t_right;
	t_left = (__OXTJSObjectImpl *)OXTValueGetExtraBytesPtr(p_left);
	t_right = (__OXTJSObjectImpl *)OXTValueGetExtraBytesPtr(p_right);
	
	return t_left->obj_id == t_right->obj_id;
}

static hash_t __OXTJSObjectHash(OXTValueRef p_value)
{
	__OXTJSObjectImpl *self;
	self = (__OXTJSObjectImpl *)OXTValueGetExtraBytesPtr(p_value);

	return OXTHashUInteger(self->obj_id);
}

static bool __OXTJSObjectDescribe(OXTValueRef p_value, OXTStringRef& r_description)
{
	__OXTJSObjectImpl *self;
	self = (__OXTJSObjectImpl *)OXTValueGetExtraBytesPtr(p_value);
    
    return OXTStringFormat(r_description,
                          "<javascript object %d>",
                          self->obj_id);
}

static OXTValueCustomCallbacks kOXTJSObjectCustomValueCallbacks =
{
    false,
    __OXTJSObjectDestroy,
    __OXTJSObjectCopy,
    __OXTJSObjectEqual,
    __OXTJSObjectHash,
    __OXTJSObjectDescribe,
    nil,
    nil,
};

////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF
bool OXTJSObjectCreate(OXTJSObjectID p_obj_id, OXTJSObjectReleaseCallback p_release, OXTJSObjectRef& r_js_object)
{
    OXTJSObjectRef t_js_object;
    if (!OXTValueCreateCustom(kOXTJSObjectTypeInfo, sizeof(__OXTJSObjectImpl), t_js_object))
        return false;
    
    __OXTJSObjectImpl *t_js_object_imp;
    t_js_object_imp = (__OXTJSObjectImpl *)OXTValueGetExtraBytesPtr(t_js_object);
    t_js_object_imp->obj_id = p_obj_id;
    t_js_object_imp->release = p_release;
    
    r_js_object = t_js_object;
    
    return true;
}

extern "C" OXT_DLLEXPORT_DEF
OXTJSObjectID OXTJSObjectGetID(OXTJSObjectRef p_value)
{
	__OXTJSObjectImpl *self;
	self = (__OXTJSObjectImpl *)OXTValueGetExtraBytesPtr(p_value);
	
	return self->obj_id;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTJSCreateJSObjectTypeInfo(void)
{
	if (kOXTJSObjectTypeInfo != nil)
		return true;
		
	if (!OXTNamedCustomTypeInfoCreate(OXTNAME("com.livecode.emscripten.JSObject"), kOXTNullTypeInfo, &kOXTJSObjectCustomValueCallbacks, kOXTJSObjectTypeInfo))
		return false;
	
    return true;
}

////////////////////////////////////////////////////////////////////////////////
