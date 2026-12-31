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

static bool TryToInitializeJava()
{
	if (!OXTJavaVMInitialize())
		return OXTErrorCreateAndThrow(kOXTGenericErrorTypeInfo, "reason",
                                     OXTSTR("could not initialize java"),
                                     nullptr);

	return true;
}

extern "C" OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTJavaObjectTypeInfo() { return OXTJavaGetObjectTypeInfo(); }

bool OXTJavaErrorThrow(OXTTypeInfoRef p_error_type)
{
    OXTAutoErrorRef t_error;
    if (!OXTErrorCreate(p_error_type, nil, &t_error))
        return false;
    
    return OXTErrorThrow(*t_error);
}

OXT_DLLEXPORT OXTTypeInfoRef kOXTJavaCouldNotConvertStringToJStringErrorTypeInfo;
OXT_DLLEXPORT OXTTypeInfoRef kOXTJavaCouldNotConvertJStringToStringErrorTypeInfo;
OXT_DLLEXPORT OXTTypeInfoRef kOXTJavaCouldNotConvertDataToJByteArrayErrorTypeInfo;
OXT_DLLEXPORT OXTTypeInfoRef kOXTJavaCouldNotConvertJByteArrayToDataErrorTypeInfo;
OXT_DLLEXPORT OXTTypeInfoRef kOXTJavaCouldNotGetObjectClassNameErrorTypeInfo;
OXT_DLLEXPORT OXTTypeInfoRef kOXTJavaCouldNotCreateJObjectErrorTypeInfo;

////////////////////////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF void OXTJavaStringFromJString(OXTJavaObjectRef p_object, OXTStringRef &r_string)
{
	if (!TryToInitializeJava())
		return;
	
    if (!OXTJavaConvertJStringToStringRef(p_object, r_string))
        OXTJavaErrorThrow(kOXTJavaCouldNotConvertJStringToStringErrorTypeInfo);
}

extern "C" OXT_DLLEXPORT_DEF void OXTJavaStringToJString(OXTStringRef p_string, OXTJavaObjectRef &r_object)
{
	if (!TryToInitializeJava())
		return;
	
    if (!OXTJavaConvertStringRefToJString(p_string, r_object))
        OXTJavaErrorThrow(kOXTJavaCouldNotConvertStringToJStringErrorTypeInfo);
}

extern "C" OXT_DLLEXPORT_DEF void OXTJavaDataFromJByteArray(OXTJavaObjectRef p_object, OXTDataRef &r_data)
{
    if (!TryToInitializeJava())
        return;
    
    if (!OXTJavaConvertJByteArrayToDataRef(p_object, r_data))
        OXTJavaErrorThrow(kOXTJavaCouldNotConvertJByteArrayToDataErrorTypeInfo);
}

extern "C" OXT_DLLEXPORT_DEF void OXTJavaDataToJByteArray(OXTDataRef p_data, OXTJavaObjectRef &r_object)
{
    if (!TryToInitializeJava())
        return;
    
    if (!OXTJavaConvertDataRefToJByteArray(p_data, r_object))
        OXTJavaErrorThrow(kOXTJavaCouldNotConvertDataToJByteArrayErrorTypeInfo);
}

extern "C" OXT_DLLEXPORT_DEF void OXTJavaGetClassName(OXTJavaObjectRef p_obj, OXTStringRef &r_string)
{
    if (!TryToInitializeJava())
        return;
    
    if (!OXTJavaGetJObjectClassName(p_obj, r_string))
        OXTJavaErrorThrow(kOXTJavaCouldNotGetObjectClassNameErrorTypeInfo);
}

extern "C" OXT_DLLEXPORT_DEF void OXTJavaUnwrapJObject(OXTJavaObjectRef p_obj, void*&r_pointer)
{
    r_pointer = OXTJavaObjectGetObject(p_obj);
}

extern "C" OXT_DLLEXPORT_DEF void OXTJavaWrapJObject(void *p_pointer, OXTJavaObjectRef& r_obj)
{
    if (!OXTJavaObjectCreate(p_pointer, r_obj))
        OXTJavaErrorThrow(kOXTJavaCouldNotCreateJObjectErrorTypeInfo);
}

////////////////////////////////////////////////////////////////////////////////////////////////////

bool OXTJavaErrorsInitialize()
{
    if (!OXTNamedErrorTypeInfoCreate(OXTNAME("com.livecode.java.ConvertFromStringError"), OXTNAME("java"), OXTSTR("Could not convert String to Java string"), kOXTJavaCouldNotConvertStringToJStringErrorTypeInfo))
        return false;
    
    if (!OXTNamedErrorTypeInfoCreate(OXTNAME("com.livecode.java.ConvertToStringError"), OXTNAME("java"), OXTSTR("Could not convert Java byte array to Data"), kOXTJavaCouldNotConvertJStringToStringErrorTypeInfo))
        return false;
    
    if (!OXTNamedErrorTypeInfoCreate(OXTNAME("com.livecode.java.ConvertFromDataError"), OXTNAME("java"), OXTSTR("Could not convert Java byte array to Data"), kOXTJavaCouldNotConvertDataToJByteArrayErrorTypeInfo))
        return false;
    
    if (!OXTNamedErrorTypeInfoCreate(OXTNAME("com.livecode.java.ConvertToDataError"), OXTNAME("java"), OXTSTR("Could not convert Java byte array to Data"), kOXTJavaCouldNotConvertJByteArrayToDataErrorTypeInfo))
        return false;
        
    if (!OXTNamedErrorTypeInfoCreate(OXTNAME("com.livecode.java.FetchJavaClassNameError"), OXTNAME("java"), OXTSTR("Could not get Java object class name"), kOXTJavaCouldNotGetObjectClassNameErrorTypeInfo))
        return false;

    if (!OXTNamedErrorTypeInfoCreate(OXTNAME("com.livecode.java.CreateJObjectError"), OXTNAME("java"), OXTSTR("Could not create JObject from Pointer"), kOXTJavaCouldNotCreateJObjectErrorTypeInfo))
        return false;
    
    return true;
}

void OXTJavaErrorsFinalize()
{
    OXTValueRelease(kOXTJavaCouldNotConvertStringToJStringErrorTypeInfo);
    OXTValueRelease(kOXTJavaCouldNotConvertJStringToStringErrorTypeInfo);
    OXTValueRelease(kOXTJavaCouldNotConvertDataToJByteArrayErrorTypeInfo);
    OXTValueRelease(kOXTJavaCouldNotConvertJByteArrayToDataErrorTypeInfo);
    OXTValueRelease(kOXTJavaCouldNotGetObjectClassNameErrorTypeInfo);
    OXTValueRelease(kOXTJavaCouldNotCreateJObjectErrorTypeInfo);
}

extern "C" bool com_livecode_java_Initialize(void)
{
    if (!OXTJavaErrorsInitialize())
        return false;
    
    if (!OXTJavaCreateJavaObjectTypeInfo())
        return false;
    
    return true;
}

extern "C" void com_livecode_java_Finalize(void)
{
    OXTJavaErrorsFinalize();
}

////////////////////////////////////////////////////////////////////////////////////////////////////

