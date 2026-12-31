/* Copyright (C) 2003-2016 LiveCode Ltd.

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

#include "foundation-private.h"
#include "foundation-java-private.h"

bool __OXTJavaInitialize()
{
    return OXTJavaPrivateErrorsInitialize();
}

void __OXTJavaFinalize()
{
    OXTJavaPrivateErrorsFinalize();
}

static bool s_java_initialised = false;
OXT_DLLEXPORT_DEF
bool OXTJavaVMInitialize()
{
    if (s_java_initialised)
        return true;
    
    s_java_initialised = initialise_jvm();
    
    if (!s_java_initialised)
    {
        // OXT-Beyond: say what was tried and why it failed, after the
        // message the error always had, which stays its first words
        OXTStringRef t_failure = OXTJavaPrivateInitialiseFailure();
        if (t_failure != nullptr && !OXTStringIsEmpty(t_failure))
        {
            OXTAutoArrayRef t_info;
            OXTAutoErrorRef t_error;
            if (OXTArrayCreateMutable(&t_info) &&
                OXTArrayStoreValue(*t_info, false, OXTNAME("reason"), t_failure) &&
                OXTErrorCreateWithMessage(kOXTJavaCouldNotInitialiseJREErrorTypeInfo,
                                         OXTSTR("Could not initialise Java Runtime Environment: %{reason}"),
                                         *t_info, &t_error))
                return OXTErrorThrow(*t_error);
        }
        return OXTJavaPrivateErrorThrow(kOXTJavaCouldNotInitialiseJREErrorTypeInfo);
    }
    
    return s_java_initialised;
}

OXT_DLLEXPORT_DEF
void OXTJavaVMFinalize()
{
    finalise_jvm();
}

OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTJavaObjectTypeInfo;

OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTJavaGetObjectTypeInfo() { return kOXTJavaObjectTypeInfo; }

struct __OXTJavaObjectImpl
{
    void *object;
};

__OXTJavaObjectImpl *OXTJavaObjectGet(OXTJavaObjectRef p_obj)
{
    return static_cast<__OXTJavaObjectImpl *>(OXTValueGetExtraBytesPtr(p_obj));
}

static inline __OXTJavaObjectImpl OXTJavaObjectImplMake(void* p_obj)
{
    __OXTJavaObjectImpl t_obj;
    t_obj.object = p_obj;
    return t_obj;
}

static void __OXTJavaObjectDestroy(OXTValueRef p_value)
{
    OXTJavaObjectRef t_obj = static_cast<OXTJavaObjectRef>(p_value);
    OXTJavaPrivateDestroyObject(t_obj);
}

static bool __OXTJavaObjectCopy(OXTValueRef p_value, bool p_release, OXTValueRef &r_copy)
{
    if (p_release)
        r_copy = p_value;
    else
        r_copy = OXTValueRetain(p_value);
    return true;
}

static bool __OXTJavaObjectEqual(OXTValueRef p_left, OXTValueRef p_right)
{
    if (p_left == p_right)
        return true;
    
    return OXTMemoryCompare(OXTValueGetExtraBytesPtr(p_left), OXTValueGetExtraBytesPtr(p_right), sizeof(__OXTJavaObjectImpl)) == 0;
}

static hash_t __OXTJavaObjectHash(OXTValueRef p_value)
{
    return OXTHashBytes(OXTValueGetExtraBytesPtr(p_value), sizeof(__OXTJavaObjectImpl));
}

bool __OXTJavaObjectDescribe(OXTValueRef p_value, OXTStringRef &r_desc)
{
    if (!s_java_initialised)
        return false;

    return OXTJavaPrivateObjectDescribe(p_value, r_desc);
}

static OXTValueCustomCallbacks kOXTJavaObjectCustomValueCallbacks =
{
    false,
    __OXTJavaObjectDestroy,
    __OXTJavaObjectCopy,
    __OXTJavaObjectEqual,
    __OXTJavaObjectHash,
    __OXTJavaObjectDescribe,
    
    nullptr,
    nullptr,
};

OXT_DLLEXPORT_DEF bool OXTJavaObjectCreate(void *p_object, OXTJavaObjectRef &r_object)
{

    OXTJavaObjectRef t_obj;
    if (!OXTValueCreateCustom(kOXTJavaObjectTypeInfo,
                             sizeof(__OXTJavaObjectImpl), t_obj))
        return false;
    
    void *t_global_ref = nullptr;
    if (p_object != nullptr)
        t_global_ref = OXTJavaPrivateGlobalRef(p_object);
    
    *OXTJavaObjectGet(t_obj) = OXTJavaObjectImplMake(t_global_ref);
    r_object = t_obj;

    return true;
}

bool OXTJavaCreateJavaObjectTypeInfo()
{
    return OXTNamedCustomTypeInfoCreate(OXTNAME("com.livecode.java.JavaObject"), kOXTNullTypeInfo, &kOXTJavaObjectCustomValueCallbacks, kOXTJavaObjectTypeInfo);
}

OXT_DLLEXPORT_DEF void *OXTJavaObjectGetObject(const OXTJavaObjectRef p_obj)
{
    __OXTJavaObjectImpl *t_impl = OXTJavaObjectGet(p_obj);
    return t_impl -> object;
}

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTJavaCheckSignature(OXTTypeInfoRef p_signature, OXTStringRef p_args, OXTStringRef p_return, int p_call_type)
{
    if (!OXTJavaPrivateCheckSignature(p_signature, p_args, p_return, p_call_type))
        return OXTJavaPrivateErrorThrow(kOXTJavaBindingStringSignatureErrorTypeInfo);
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTJavaCallJNIMethod(OXTNameRef p_class_name, void *p_method_id, int p_call_type, OXTTypeInfoRef p_signature, void *r_return, void **p_args, uindex_t p_arg_count)
{
    if (!s_java_initialised)
        return OXTJavaPrivateErrorThrow(kOXTJavaJRENotSupportedErrorTypeInfo);
    
    return OXTJavaPrivateCallJNIMethod(p_class_name, p_method_id, p_call_type,  p_signature, r_return, p_args, p_arg_count);
}

OXT_DLLEXPORT_DEF bool OXTJavaConvertJStringToStringRef(OXTJavaObjectRef p_object, OXTStringRef &r_string)
{
    if (!s_java_initialised)
        return OXTJavaPrivateErrorThrow(kOXTJavaJRENotSupportedErrorTypeInfo);
    
    return OXTJavaPrivateConvertJStringToStringRef(p_object, r_string);
}

OXT_DLLEXPORT_DEF bool OXTJavaConvertStringRefToJString(OXTStringRef p_string, OXTJavaObjectRef &r_object)
{
    if (!s_java_initialised)
        return OXTJavaPrivateErrorThrow(kOXTJavaJRENotSupportedErrorTypeInfo);
    
    return OXTJavaPrivateConvertStringRefToJString(p_string, r_object);
}

OXT_DLLEXPORT_DEF bool OXTJavaConvertJByteArrayToDataRef(OXTJavaObjectRef p_object, OXTDataRef &r_data)
{
    if (!s_java_initialised)
        return OXTJavaPrivateErrorThrow(kOXTJavaJRENotSupportedErrorTypeInfo);
    
    return OXTJavaPrivateConvertJByteArrayToDataRef(p_object, r_data);
}

OXT_DLLEXPORT_DEF bool OXTJavaConvertDataRefToJByteArray(OXTDataRef p_data, OXTJavaObjectRef &r_object)
{
    if (!s_java_initialised)
        return OXTJavaPrivateErrorThrow(kOXTJavaJRENotSupportedErrorTypeInfo);
    
    return OXTJavaPrivateConvertDataRefToJByteArray(p_data, r_object);
}

OXT_DLLEXPORT_DEF void *OXTJavaGetMethodId(OXTNameRef p_class_name, OXTStringRef p_method_name, OXTStringRef p_arguments, OXTStringRef p_return, int p_call_type)
{
    if (!s_java_initialised)
    {
        OXTJavaPrivateErrorThrow(kOXTJavaJRENotSupportedErrorTypeInfo);
        return nullptr;
    }

    return OXTJavaPrivateGetMethodId(p_class_name, p_method_name, p_arguments, p_return, p_call_type);
}

OXT_DLLEXPORT bool OXTJavaGetJObjectClassName(OXTJavaObjectRef p_object, OXTStringRef &r_name)
{
    if (!s_java_initialised)
        return OXTJavaPrivateErrorThrow(kOXTJavaJRENotSupportedErrorTypeInfo);
    
    return OXTJavaPrivateGetJObjectClassName(p_object, r_name);
}
