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

#include <foundation.h>
#include <foundation-auto.h>
#include <foundation-objc.h>

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTObjcObjectTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTObjcObjectTypeInfo() { return kOXTObjcObjectTypeInfo; }

OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTObjcIdTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTObjcIdTypeInfo() { return kOXTObjcIdTypeInfo; }

OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTObjcRetainedIdTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTObjcRetainedIdTypeInfo() { return kOXTObjcRetainedIdTypeInfo; }

OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTObjcAutoreleasedIdTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTObjcAutoreleasedIdTypeInfo() { return kOXTObjcAutoreleasedIdTypeInfo; }

struct __OXTObjcObjectImpl
{
    void *object;
};

static __OXTObjcObjectImpl *__OXTObjcObjectGet(OXTValueRef p_obj)
{
    return static_cast<__OXTObjcObjectImpl *>(OXTValueGetExtraBytesPtr(p_obj));
}

static void __OXTObjcObjectDestroy(OXTValueRef p_value)
{
}

static bool __OXTObjcObjectCopy(OXTValueRef p_value, bool p_release, OXTValueRef &r_copy)
{
    if (p_release)
        r_copy = p_value;
    else
        r_copy = OXTValueRetain(p_value);
    
    return true;
}

static bool __OXTObjcObjectEqual(OXTValueRef p_left, OXTValueRef p_right)
{
    if (p_left == p_right)
        return true;
    
    __OXTObjcObjectImpl *t_left_impl = __OXTObjcObjectGet(p_left);
    __OXTObjcObjectImpl *t_right_impl = __OXTObjcObjectGet(p_right);
    
    return t_left_impl->object == t_right_impl->object;
}

static hash_t __OXTObjcObjectHash(OXTValueRef p_value)
{
    __OXTObjcObjectImpl *t_impl = __OXTObjcObjectGet(p_value);
    return OXTHashPointer(t_impl->object);
}

bool __OXTObjcObjectDescribe(OXTValueRef p_value, OXTStringRef &r_desc)
{
    __OXTObjcObjectImpl *t_impl = __OXTObjcObjectGet(p_value);
    return OXTStringFormat(r_desc, "<objc object %p>", t_impl->object);
}

static OXTValueCustomCallbacks kOXTObjcObjectCustomValueCallbacks =
{
    false,
    __OXTObjcObjectDestroy,
    __OXTObjcObjectCopy,
    __OXTObjcObjectEqual,
    __OXTObjcObjectHash,
    __OXTObjcObjectDescribe,
    
    nullptr,
    nullptr,
};

////////////////////////////////////////////////////////////////////////////////

/* The Id foreign value is a unmanaged wrapper around 'id' - basically like
 * Pointer but with a bridge to ObjcObject which explicitly retains its value. */

static void
objc_id_finalize(void *contents)
{
}

static bool
objc_id_move(const OXTForeignTypeDescriptor*, void *from, void *to)
{
    *static_cast<void **>(to) = *static_cast<void **>(from);
    return true;
}

static bool
objc_id_copy(const OXTForeignTypeDescriptor*, void *from, void *to)
{
    *static_cast<void **>(to) = *static_cast<void **>(from);
    return true;
}

static bool
objc_id_equal(const OXTForeignTypeDescriptor*, void *from, void *to, bool& r_equal)
{
    r_equal = *static_cast<void **>(from) == *static_cast<void **>(to);
    return true;
}

static bool
objc_id_hash(const OXTForeignTypeDescriptor*, void *value, hash_t& r_hash)
{
    r_hash = OXTHashPointer(*static_cast<void **>(value));
    return true;
}

static bool
objc_id_describe(const OXTForeignTypeDescriptor*, void *value, OXTStringRef& r_string)
{
    return OXTStringFormat(r_string, "<objc id %p>", *static_cast<void **>(value));
}

static bool
objc_retained_id_describe(const OXTForeignTypeDescriptor*, void *value, OXTStringRef& r_string)
{
    return OXTStringFormat(r_string, "<objc retained id %p>", *static_cast<void **>(value));
}

static bool
objc_autoreleased_id_describe(const OXTForeignTypeDescriptor*, void *value, OXTStringRef& r_string)
{
    return OXTStringFormat(r_string, "<objc autoreleased id %p>", *static_cast<void **>(value));
}

static bool
objc_id_import(const OXTForeignTypeDescriptor*, void *contents, bool p_release, OXTValueRef& r_value)
{
    OXTAssert(!p_release);
    return OXTObjcObjectCreateWithId(*(void **)contents, (OXTObjcObjectRef&)r_value);
}

static bool
objc_id_export(const OXTForeignTypeDescriptor*, OXTValueRef p_value, bool p_release, void *contents)
{
    OXTAssert(!p_release);
    *(void **)contents = OXTObjcObjectGetId((OXTObjcObjectRef)p_value);
    return true;
}

static bool
objc_retained_id_import(const OXTForeignTypeDescriptor*, void *contents, bool p_release, OXTValueRef& r_value)
{
    OXTAssert(!p_release);
    return OXTObjcObjectCreateWithRetainedId(*(void **)contents, (OXTObjcObjectRef&)r_value);
}

static bool
objc_retained_id_export(const OXTForeignTypeDescriptor*, OXTValueRef p_value, bool p_release, void *contents)
{
    OXTAssert(!p_release);
    *(void **)contents = OXTObjcObjectGetRetainedId((OXTObjcObjectRef)p_value);
    return true;
}

static bool
objc_autoreleased_id_import(const OXTForeignTypeDescriptor*, void *contents, bool p_release, OXTValueRef& r_value)
{
    OXTAssert(!p_release);
    return OXTObjcObjectCreateWithAutoreleasedId(*(void **)contents, (OXTObjcObjectRef&)r_value);
}

static bool
objc_autoreleased_id_export(const OXTForeignTypeDescriptor*, OXTValueRef p_value, bool p_release, void *contents)
{
    OXTAssert(!p_release);
    *(void **)contents = OXTObjcObjectGetAutoreleasedId((OXTObjcObjectRef)p_value);
    return true;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF bool OXTObjcObjectCreateWithId(void *p_object, OXTObjcObjectRef &r_object)
{
    OXTObjcObjectRef t_obj;
    if (!OXTValueCreateCustom(kOXTObjcObjectTypeInfo,
                             sizeof(__OXTObjcObjectImpl),
                             t_obj))
    {
        return false;
    }
    
    __OXTObjcObjectImpl *t_impl = __OXTObjcObjectGet(t_obj);
    t_impl->object = nullptr;
    
    r_object = t_obj;

    return true;
}

OXT_DLLEXPORT_DEF bool OXTObjcObjectCreateWithRetainedId(void *p_object, OXTObjcObjectRef &r_object)
{
    OXTObjcObjectRef t_obj;
    if (!OXTValueCreateCustom(kOXTObjcObjectTypeInfo,
                             sizeof(__OXTObjcObjectImpl),
                             t_obj))
    {
        return false;
    }
    
    __OXTObjcObjectImpl *t_impl = __OXTObjcObjectGet(t_obj);
    t_impl->object = nullptr;

    r_object = t_obj;
    
    return true;
}

OXT_DLLEXPORT_DEF bool OXTObjcObjectCreateWithAutoreleasedId(void *p_object, OXTObjcObjectRef &r_object)
{
    return OXTObjcObjectCreateWithId(p_object, r_object);
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF void *OXTObjcObjectGetId(const OXTObjcObjectRef p_obj)
{
    __OXTObjcObjectImpl *t_impl = __OXTObjcObjectGet(p_obj);
    return t_impl->object;
}

OXT_DLLEXPORT_DEF void *OXTObjcObjectGetRetainedId(const OXTObjcObjectRef p_obj)
{
    return nullptr;
}

OXT_DLLEXPORT_DEF void *OXTObjcObjectGetAutoreleasedId(const OXTObjcObjectRef p_obj)
{
    return nullptr;
}

////////////////////////////////////////////////////////////////////////////////

extern "C"
OXT_DLLEXPORT_DEF OXTObjcObjectRef OXTObjcObjectCreateActionProxy(OXTHandlerRef p_handler, OXTValueRef p_context)
{
    OXTObjcObjectRef t_proxy_object = nullptr;
    if (!OXTObjcObjectCreateWithRetainedId(nullptr, t_proxy_object))
    {
        return nullptr;
    }
    
    return t_proxy_object;
}

extern "C"
OXT_DLLEXPORT_DEF uintptr_t OXTObjcObjectGetActionProxySelector(void)
{
    return 0;
}

////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF
bool OXTObjcCreateDelegateWithContext(OXTStringRef p_protocol_name, OXTArrayRef p_handler_mapping, OXTValueRef p_context, OXTObjcObjectRef& r_object)
{
    return false;
}

extern "C" OXT_DLLEXPORT_DEF
bool OXTObjcCreateDelegate(OXTStringRef p_protocol_name, OXTArrayRef p_handler_mapping, OXTObjcObjectRef& r_object)
{
    return false;
}

extern "C" OXT_DLLEXPORT_DEF
bool OXTObjcCreateInformalDelegateWithContext(OXTProperListRef p_foreign_handlers, OXTArrayRef p_handler_mapping, OXTValueRef p_context, OXTObjcObjectRef& r_object)
{
	return false;
}

extern "C" OXT_DLLEXPORT_DEF
bool OXTObjcCreateInformalDelegate(OXTProperListRef p_foreign_handlers, OXTArrayRef p_handler_mapping, OXTObjcObjectRef& r_object)
{
    return false;
}

////////////////////////////////////////////////////////////////////////////////

bool __OXTObjcInitialize(void)
{
    if (!OXTNamedCustomTypeInfoCreate(OXTNAME("com.livecode.objc.ObjcObject"),
                                     kOXTNullTypeInfo,
                                     &kOXTObjcObjectCustomValueCallbacks,
                                     kOXTObjcObjectTypeInfo))
    {
        return false;
    }
    
    OXTForeignPrimitiveType p = kOXTForeignPrimitiveTypePointer;
    
    OXTForeignTypeDescriptor d =
    {
        sizeof(void*),
        kOXTNullTypeInfo,
        kOXTObjcObjectTypeInfo,
        &p,
        1,
        nullptr, /* initialize */
        objc_id_finalize, /* finalize */
        nullptr, /* defined */
        objc_id_move,
        objc_id_copy,
        objc_id_equal,
        objc_id_hash,
        objc_id_import,
        objc_id_export,
        objc_id_describe,
        
        kOXTNullTypeInfo,
        nullptr, /* promote */
    };
    if (!OXTNamedForeignTypeInfoCreate(OXTNAME("com.livecode.objc.Id"),
                                      &d,
                                      kOXTObjcIdTypeInfo))
    {
        return false;
    }
    
    d.doimport = objc_retained_id_import;
    d.doexport = objc_retained_id_export;
    d.describe = objc_retained_id_describe;
    if (!OXTNamedForeignTypeInfoCreate(OXTNAME("com.livecode.objc.RetainedId"),
                                      &d,
                                      kOXTObjcRetainedIdTypeInfo))
    {
        return false;
    }
    
    d.doimport = objc_autoreleased_id_import;
    d.doexport = objc_autoreleased_id_export;
    d.describe = objc_autoreleased_id_describe;
    if (!OXTNamedForeignTypeInfoCreate(OXTNAME("com.livecode.objc.AutoreleasedId"),
                                      &d,
                                      kOXTObjcAutoreleasedIdTypeInfo))
    {
        return false;
    }
    
    return true;
}

void __OXTObjcFinalize(void)
{
    OXTValueRelease(kOXTObjcIdTypeInfo);
    OXTValueRelease(kOXTObjcRetainedIdTypeInfo);
    OXTValueRelease(kOXTObjcAutoreleasedIdTypeInfo);
    OXTValueRelease(kOXTObjcObjectTypeInfo);
}

extern "C" bool com_livecode_objc_Initialize(void)
{
    return true;
}

extern "C" void com_livecode_objc_Finalize(void)
{
}

////////////////////////////////////////////////////////////////////////////////
