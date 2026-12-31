/* Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
   (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
   Seth Morrow (2026); its Git history and CHANGELOG.md say what changed. */

#ifndef libfoundation_foundation_java_private_h
#define libfoundation_foundation_java_private_h

bool initialise_jvm();
// OXT-Beyond: what the last failed initialise_jvm() tried, or nil/empty
OXTStringRef OXTJavaPrivateInitialiseFailure();
void finalise_jvm();

enum OXTJavaCallType {
    OXTJavaCallTypeInstance,
    OXTJavaCallTypeStatic,
    OXTJavaCallTypeNonVirtual,
    OXTJavaCallTypeConstructor,
    OXTJavaCallTypeInterfaceProxy,
    OXTJavaCallTypeGetter,
    OXTJavaCallTypeSetter,
    OXTJavaCallTypeStaticGetter,
    OXTJavaCallTypeStaticSetter
};

enum OXTJavaType {
    kOXTJavaTypeUnknown,
    kOXTJavaTypeVoid,
    kOXTJavaTypeBoolean,
    kOXTJavaTypeByte,
    kOXTJavaTypeChar,
    kOXTJavaTypeShort,
    kOXTJavaTypeInt,
    kOXTJavaTypeLong,
    kOXTJavaTypeFloat,
    kOXTJavaTypeDouble,
    kOXTJavaTypeArray,
    kOXTJavaTypeObject,
};

typedef struct
{
    const char *name;
    OXTJavaType type;
}
java_type_map;

static const java_type_map type_map[] =
{
    {"V", kOXTJavaTypeVoid},
    {"Z", kOXTJavaTypeBoolean},
    {"B", kOXTJavaTypeByte},
    {"C", kOXTJavaTypeChar},
    {"S", kOXTJavaTypeShort},
    {"I", kOXTJavaTypeInt},
    {"J", kOXTJavaTypeLong},
    {"F", kOXTJavaTypeFloat},
    {"D", kOXTJavaTypeDouble},
    {"[", kOXTJavaTypeArray},
    {"L", kOXTJavaTypeObject}
};

typedef struct __OXTJavaObject *OXTJavaObjectRef;


bool OXTJavaPrivateCallJNIMethod(OXTNameRef p_class_name, void *p_method_id, int p_call_type, OXTTypeInfoRef p_signature, void *r_return, void **p_args, uindex_t p_arg_count);
bool OXTJavaPrivateCallJNIMethodOnEnv(void *p_env, OXTNameRef p_class_name, void *p_method_id, int p_call_type, OXTTypeInfoRef p_signature, void *r_return, void **p_args, uindex_t p_arg_count);
bool OXTJavaPrivateObjectDescribe(OXTValueRef p_value, OXTStringRef &r_desc);
bool OXTJavaPrivateConvertJStringToStringRef(OXTJavaObjectRef p_object, OXTStringRef &r_string);
bool OXTJavaPrivateConvertStringRefToJString(OXTStringRef p_string, OXTJavaObjectRef &r_object);
bool OXTJavaPrivateConvertDataRefToJByteArray(OXTDataRef p_string, OXTJavaObjectRef &r_object);
bool OXTJavaPrivateConvertJByteArrayToDataRef(OXTJavaObjectRef p_object, OXTDataRef &r_string);

void* OXTJavaPrivateGetMethodId(OXTNameRef p_class_name, OXTStringRef p_method_name, OXTStringRef p_arguments, OXTStringRef p_return, int p_call_type);
void OXTJavaPrivateDestroyObject(OXTJavaObjectRef p_object);
bool OXTJavaPrivateCheckSignature(OXTTypeInfoRef p_signature, OXTStringRef p_args, OXTStringRef p_return, int p_call_type);
bool OXTJavaPrivateGetJObjectClassName(OXTJavaObjectRef p_object, OXTStringRef &r_name);

void* OXTJavaPrivateGlobalRef(void *p_object);

bool OXTJavaPrivateErrorThrow(OXTTypeInfoRef p_error);
bool OXTJavaPrivateErrorsInitialize();
void OXTJavaPrivateErrorsFinalize();

extern OXTTypeInfoRef kOXTJavaNativeMethodIdErrorTypeInfo;
extern OXTTypeInfoRef kOXTJavaNativeMethodCallErrorTypeInfo;
extern OXTTypeInfoRef kOXTJavaBindingStringSignatureErrorTypeInfo;
extern OXTTypeInfoRef kOXTJavaCouldNotInitialiseJREErrorTypeInfo;
extern OXTTypeInfoRef kOXTJavaJRENotSupportedErrorTypeInfo;
extern OXTTypeInfoRef kOXTJavaInterfaceCallbackSignatureErrorTypeInfo;

#endif
