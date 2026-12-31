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

#include "foundation-private.h"
#include "foundation-hash.h"

#include <limits>
#include <type_traits>

////////////////////////////////////////////////////////////////////////////////

/* Machine Types
 *
 * These types are what may be considered 'independent of any language'.
 */

/* The fundamental bool type - this is considered to be 1 byte in size. */
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTBoolTypeInfo;

/* The fundamental sized integer types */
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTUInt8TypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTSInt8TypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTUInt16TypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTSInt16TypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTUInt32TypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTSInt32TypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTUInt64TypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTSInt64TypeInfo;

/* The fundamental binary floating-point types. */
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTFloatTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTDoubleTypeInfo;

/* The size_t and ssize_t types which are architecture / platform dependent. */
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTUIntSizeTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTSIntSizeTypeInfo;

/* The uintptr_t and intptr_t types which are architecture / platform
 * dependent. */
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTUIntPtrTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTSIntPtrTypeInfo;

/* The fundamental unmanaged pointer type (equivalent to void * in C). This
 * uses the initialize and defined members of a foreign value description to 
 * provide an element of safety against nullptr vs non-nullptr. */
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTPointerTypeInfo;

/* The natural int and float types are 32-bit wide on 32-bit processors and
 * 64-bit wide on 64-bit processors. */
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTNaturalUIntTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTNaturalSIntTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTNaturalFloatTypeInfo;

/* C Types
 *
 * These types represent the C types which are relative to the compiler,
 * platform and architecture the engine is compiled against. We have a distinct
 * type for CBool as (in theory) it could be any length, and not just a byte.
 */

OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCBoolTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCCharTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCUCharTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCSCharTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCUShortTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCSShortTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCUIntTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCSIntTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCULongTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCSLongTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCULongLongTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTCSLongLongTypeInfo;

// The uinteger_t and integer_t types, which are engine dependent
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTUIntTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTSIntTypeInfo;

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignBoolTypeInfo() { return kOXTBoolTypeInfo; }

OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignUInt8TypeInfo() { return kOXTUInt8TypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignSInt8TypeInfo() { return kOXTSInt8TypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignUInt16TypeInfo() { return kOXTUInt16TypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignSInt16TypeInfo() { return kOXTSInt16TypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignUInt32TypeInfo() { return kOXTUInt32TypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignSInt32TypeInfo() { return kOXTSInt32TypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignUInt64TypeInfo() { return kOXTUInt64TypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignSInt64TypeInfo() { return kOXTSInt64TypeInfo; }

OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignFloatTypeInfo() { return kOXTFloatTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignDoubleTypeInfo() { return kOXTDoubleTypeInfo; }

OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignPointerTypeInfo() { return kOXTPointerTypeInfo; }

OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignUIntSizeTypeInfo() { return kOXTUIntSizeTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignSIntSizeTypeInfo() { return kOXTSIntSizeTypeInfo; }

OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignUIntPtrTypeInfo() { return kOXTUIntPtrTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignSIntPtrTypeInfo() { return kOXTSIntPtrTypeInfo; }

OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignNaturalUIntTypeInfo() { return kOXTNaturalUIntTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignNaturalSIntTypeInfo() { return kOXTNaturalSIntTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignNaturalFloatTypeInfo() { return kOXTNaturalFloatTypeInfo; }

/**/

OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCBoolTypeInfo() { return kOXTCBoolTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCCharTypeInfo() { return kOXTCSCharTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCUCharTypeInfo() { return kOXTCUCharTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCSCharTypeInfo() { return kOXTCSCharTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCUShortTypeInfo() { return kOXTCUShortTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCSShortTypeInfo() { return kOXTCSShortTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCUIntTypeInfo() { return kOXTCUIntTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCSIntTypeInfo() { return kOXTCSIntTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCULongTypeInfo() { return kOXTCULongTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCSLongTypeInfo() { return kOXTCSLongTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCULongLongTypeInfo() { return kOXTCULongLongTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignCSLongLongTypeInfo() { return kOXTCSLongLongTypeInfo; }

/**/

OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignUIntTypeInfo() { return kOXTUIntTypeInfo; }
OXT_DLLEXPORT_DEF OXTTypeInfoRef OXTForeignSIntTypeInfo() { return kOXTSIntTypeInfo; }

////////////////////////////////////////////////////////////////////////////////

#if defined(__32_BIT__)
typedef uint32_t natural_uint_t;
typedef int32_t natural_sint_t;
typedef float natural_float_t;
#elif defined(__64_BIT__)
typedef uint64_t natural_uint_t;
typedef int64_t natural_sint_t;
typedef double natural_float_t;
#else
#error Bitness of target not defined
#endif

static_assert(sizeof(int) == 4,
              "Assumption that int is 4 bytes in size not valid");

static_assert(sizeof(bool) == 1,
              "Assumption that bool is 1 byte in size not valid");

static_assert(sizeof(uintptr_t) == sizeof(natural_uint_t),
              "Assumption that natural_uint_t is the same width as uintptr_t not valid");

static_assert(sizeof(intptr_t) == sizeof(natural_sint_t),
              "Assumption that natural_uint_t is the same width as uintptr_t not valid");

template <typename CType, typename Enable = void>
struct compute_primitive_type
{
    static_assert(sizeof(CType) == 0,
                  "No mapping from CType to primitive type");
};

template <typename CType>
struct compute_primitive_type<
    CType,
    typename std::enable_if<std::is_integral<CType>::value &&
                            std::is_signed<CType>::value>::type>
{
    static_assert(sizeof(CType) != 1 || sizeof(CType) != 2 ||
                  sizeof(CType) != 4 || sizeof(CType) != 8,
                  "Unsupported signed integer size");
    static constexpr auto value =
        sizeof(CType) == 1 ? kOXTForeignPrimitiveTypeSInt8 :
        sizeof(CType) == 2 ? kOXTForeignPrimitiveTypeSInt16 :
        sizeof(CType) == 4 ? kOXTForeignPrimitiveTypeSInt32 :
        sizeof(CType) == 8 ? kOXTForeignPrimitiveTypeSInt64 :
        kOXTForeignPrimitiveTypeVoid;
};

template <typename CType>
struct compute_primitive_type<
    CType,
    typename std::enable_if<std::is_integral<CType>::value &&
                            !std::is_signed<CType>::value>::type>
{
    static_assert(sizeof(CType) != 1 || sizeof(CType) != 2 ||
                  sizeof(CType) != 4 || sizeof(CType) != 8,
                  "Unsupported unsigned integer size");
    static constexpr auto value =
        sizeof(CType) == 1 ? kOXTForeignPrimitiveTypeUInt8 :
        sizeof(CType) == 2 ? kOXTForeignPrimitiveTypeUInt16 :
        sizeof(CType) == 4 ? kOXTForeignPrimitiveTypeUInt32 :
        sizeof(CType) == 8 ? kOXTForeignPrimitiveTypeUInt64 :
        kOXTForeignPrimitiveTypeVoid;
};

template <> struct compute_primitive_type<float>
{
    static constexpr auto value = kOXTForeignPrimitiveTypeFloat32;
};

template <> struct compute_primitive_type<double>
{
    static constexpr auto value = kOXTForeignPrimitiveTypeFloat64;
};

template<typename CType>
struct numeric_type_desc_t {
    using c_type = CType;
    static constexpr auto primitive_type = compute_primitive_type<CType>::value;
    static constexpr OXTTypeInfoRef& base_type_info() { return kOXTNullTypeInfo; }
    static constexpr auto is_optional = false;
    static constexpr auto is_bridgable = true;
    using bridge_type = OXTNumberRef;
    static constexpr OXTTypeInfoRef& bridge_type_info() { return kOXTNumberTypeInfo; }
};

template<typename CType>
struct integral_type_desc_t: public numeric_type_desc_t<CType> {
    static constexpr auto& hash_func = OXTHashInt<CType>;
};

/**/

struct bool_type_desc_t {
    using c_type = bool;
    static constexpr auto primitive_type = kOXTForeignPrimitiveTypeBool;
    static constexpr OXTTypeInfoRef& base_type_info() { return kOXTNullTypeInfo; }
    static constexpr OXTTypeInfoRef& type_info() { return kOXTBoolTypeInfo; }
    static constexpr auto is_optional = false;
    static constexpr auto is_bridgable = true;
    using bridge_type = OXTBooleanRef;
    static constexpr OXTTypeInfoRef& bridge_type_info() { return kOXTBooleanTypeInfo; }
    static constexpr auto& hash_func = OXTHashBool;
    
    static constexpr auto is_promotable = true;
    static constexpr OXTTypeInfoRef& promoted_type_info() { return kOXTUInt32TypeInfo; }
};

struct uint8_type_desc_t: public integral_type_desc_t<uint8_t> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTUInt8TypeInfo; }
    static constexpr auto describe_format = "<foreign 8-bit unsigned integer %u>";
    static constexpr auto is_promotable = true;
    static constexpr OXTTypeInfoRef& promoted_type_info() { return kOXTUInt32TypeInfo; }
};
struct sint8_type_desc_t: public integral_type_desc_t<int8_t> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTSInt8TypeInfo; }
    static constexpr auto describe_format = "<foreign 8-bit signed integer %d>";
    static constexpr auto is_promotable = true;
    static constexpr OXTTypeInfoRef& promoted_type_info() { return kOXTSInt32TypeInfo; }
};
struct uint16_type_desc_t: public integral_type_desc_t<uint16_t> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTUInt16TypeInfo; }
    static constexpr auto describe_format = "<foreign 16-bit unsigned integer %u>";
    static constexpr auto is_promotable = true;
    static constexpr OXTTypeInfoRef& promoted_type_info() { return kOXTUInt32TypeInfo; }
};
struct sint16_type_desc_t: public integral_type_desc_t<int16_t> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTSInt16TypeInfo; }
    static constexpr auto describe_format = "<foreign 16-bit signed integer %d>";
    static constexpr auto is_promotable = true;
    static constexpr OXTTypeInfoRef& promoted_type_info() { return kOXTSInt32TypeInfo; }
};
struct uint32_type_desc_t: public integral_type_desc_t<uint32_t> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTUInt32TypeInfo; }
    static constexpr auto describe_format = "<foreign 32-bit unsigned integer %u>";
    static constexpr auto is_promotable = false;
};
struct sint32_type_desc_t: public integral_type_desc_t<int32_t> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTSInt32TypeInfo; }
    static constexpr auto describe_format = "<foreign 32-bit signed integer %d>";
    static constexpr auto is_promotable = false;
};
struct uint64_type_desc_t: public integral_type_desc_t<uint64_t> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTUInt64TypeInfo; }
    static constexpr auto describe_format = "<foreign 64-bit unsigned integer %llu>";
    static constexpr auto is_promotable = false;
};
struct sint64_type_desc_t: public integral_type_desc_t<int64_t> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTSInt64TypeInfo; }
    static constexpr auto describe_format = "<foreign 64-bit signed integer %lld>";
    static constexpr auto is_promotable = false;
};

struct float_type_desc_t: public numeric_type_desc_t<float> {
    using c_type = float;
    static constexpr auto primitive_type = kOXTForeignPrimitiveTypeFloat32;
    static constexpr OXTTypeInfoRef& type_info() { return kOXTFloatTypeInfo; }
    static constexpr auto describe_format = "<foreign float %lg>";
    static constexpr auto& hash_func = OXTHashDouble;
    static constexpr auto is_promotable = true;
    static constexpr OXTTypeInfoRef& promoted_type_info() { return kOXTDoubleTypeInfo; }
};
struct double_type_desc_t: public numeric_type_desc_t<double> {
    using c_type = double;
    static constexpr auto primitive_type = kOXTForeignPrimitiveTypeFloat64;
    static constexpr OXTTypeInfoRef& type_info() { return kOXTDoubleTypeInfo; }
    static constexpr auto describe_format = "<foreign double %lg>";
    static constexpr auto& hash_func = OXTHashDouble;
    static constexpr auto is_promotable = false;
};

struct pointer_type_desc_t {
    using c_type = void*;
    static constexpr auto primitive_type = kOXTForeignPrimitiveTypePointer;
    static constexpr auto is_optional = true;
    static constexpr auto is_bridgable = false;
    static constexpr OXTTypeInfoRef& type_info() { return kOXTPointerTypeInfo; }
    static constexpr auto describe_format = "<foreign pointer %p>";
    static constexpr OXTTypeInfoRef& base_type_info() { return kOXTNullTypeInfo; }
    static constexpr auto& hash_func = OXTHashPointer;
    static constexpr auto is_promotable = false;
};

struct uintsize_type_desc_t: public integral_type_desc_t<size_t>  {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTUIntSizeTypeInfo; }
    static constexpr auto describe_format = "<foreign unsigned size %zu>";
    static constexpr auto is_promotable = false;
};
struct sintsize_type_desc_t: public integral_type_desc_t<ssize_t>  {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTSIntSizeTypeInfo; }
    static constexpr auto describe_format = "<foreign signed size %zd>";
    static constexpr auto is_promotable = false;
};

struct uintptr_type_desc_t: public integral_type_desc_t<uintptr_t>  {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTUIntPtrTypeInfo; }
    static constexpr auto describe_format = "<foreign unsigned intptr %zu>";
    static constexpr auto is_promotable = false;
};
struct sintptr_type_desc_t: public integral_type_desc_t<intptr_t>  {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTSIntPtrTypeInfo; }
    static constexpr auto describe_format = "<foreign signed intptr %zd>";
    static constexpr auto is_promotable = false;
};

/**/

struct naturaluint_type_desc_t: public integral_type_desc_t<natural_uint_t> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTNaturalUIntTypeInfo; }
    static constexpr auto describe_format = "<foreign natural unsigned integer %zu>";
    static constexpr auto is_promotable = false;
};

struct naturalsint_type_desc_t: public integral_type_desc_t<natural_sint_t> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTNaturalSIntTypeInfo; }
    static constexpr auto describe_format = "<foreign natural signed integer %zd>";
    static constexpr auto is_promotable = false;
};

#if defined(__32_BIT__)
struct naturalfloat_type_desc_t: public float_type_desc_t {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTNaturalFloatTypeInfo; }
    static constexpr auto describe_format = "<foreign natural float %lg>";
};
#elif defined(__64_BIT__)
struct naturalfloat_type_desc_t: public double_type_desc_t {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTNaturalFloatTypeInfo; }
    static constexpr auto describe_format = "<foreign natural float %lg>";
};
#endif


/**/

struct cbool_type_desc_t: public bool_type_desc_t
{
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCBoolTypeInfo; }
};
struct cchar_type_desc_t: public integral_type_desc_t<char> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCCharTypeInfo; }
    static constexpr auto describe_format = "<foreign c char '%c'>";
    static constexpr auto is_promotable = true;
    static constexpr OXTTypeInfoRef& promoted_type_info() { return kOXTSInt32TypeInfo; }
};
struct cuchar_type_desc_t: public integral_type_desc_t<unsigned char> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCUCharTypeInfo; }
    static constexpr auto describe_format = "<foreign c unsigned char %u>";
    static constexpr auto is_promotable = true;
    static constexpr OXTTypeInfoRef& promoted_type_info() { return kOXTUInt32TypeInfo; }
};
struct cschar_type_desc_t: public integral_type_desc_t<signed char> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCSCharTypeInfo; }
    static constexpr auto describe_format = "<foreign c signed char %d>";
    static constexpr auto is_promotable = true;
    static constexpr OXTTypeInfoRef& promoted_type_info() { return kOXTSInt32TypeInfo; }
};
struct cushort_type_desc_t: public integral_type_desc_t<unsigned short> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCUShortTypeInfo; }
    static constexpr auto describe_format = "<foreign c unsigned short %u>";
    static constexpr auto is_promotable = true;
    static constexpr OXTTypeInfoRef& promoted_type_info() { return kOXTUInt32TypeInfo; }
};
struct csshort_type_desc_t: public integral_type_desc_t<signed short> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCSShortTypeInfo; }
    static constexpr auto describe_format = "<foreign c signed short %d>";
    static constexpr auto is_promotable = true;
    static constexpr OXTTypeInfoRef& promoted_type_info() { return kOXTSInt32TypeInfo; }
};
struct cuint_type_desc_t: public integral_type_desc_t<unsigned int> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCUIntTypeInfo; }
    static constexpr auto describe_format = "<foreign c unsigned int %u>";
    static constexpr auto is_promotable = false;
};
struct csint_type_desc_t: public integral_type_desc_t<signed int> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCSIntTypeInfo; }
    static constexpr auto describe_format = "<foreign c signed int %d>";
    static constexpr auto is_promotable = false;
};
struct culong_type_desc_t: public integral_type_desc_t<unsigned long> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCULongTypeInfo; }
    static constexpr auto describe_format = "<foreign c unsigned long %lu>";
    static constexpr auto is_promotable = false;
};
struct cslong_type_desc_t: public integral_type_desc_t<long> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCSLongTypeInfo; }
    static constexpr auto describe_format = "<foreign c signed long %ld>";
    static constexpr auto is_promotable = false;
};
struct culonglong_type_desc_t: public integral_type_desc_t<unsigned long long> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCULongLongTypeInfo; }
    static constexpr auto describe_format = "<foreign c unsigned long long %llu>";
    static constexpr auto is_promotable = false;
};
struct cslonglong_type_desc_t: public integral_type_desc_t<long long> {
    static constexpr OXTTypeInfoRef& type_info() { return kOXTCSLongLongTypeInfo; }
    static constexpr auto describe_format = "<foreign c signed long long %lld>";
    static constexpr auto is_promotable = false;
};

struct uint_type_desc_t: public integral_type_desc_t<uinteger_t> {
    static_assert(UINTEGER_MAX == UINT32_MAX,
                  "Unsupported size for uinteger_t");
    static constexpr auto primitive_type = kOXTForeignPrimitiveTypeUInt32;
    static constexpr OXTTypeInfoRef& type_info() { return kOXTUIntTypeInfo; }
    static constexpr auto describe_format = "<foreign unsigned integer %u>";
    static constexpr auto is_promotable = false;
};
struct sint_type_desc_t: public integral_type_desc_t<integer_t> {
    static_assert(INTEGER_MAX == INT32_MAX,
                  "Unsupported size for integer_t");
    static constexpr auto primitive_type = kOXTForeignPrimitiveTypeSInt32;
    static constexpr OXTTypeInfoRef& type_info() { return kOXTSIntTypeInfo; }
    static constexpr auto describe_format = "<foreign signed integer %d>";
    static constexpr auto& hash_func = OXTHashInteger;
    static constexpr auto is_promotable = false;
};


OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTForeignImportErrorTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTForeignExportErrorTypeInfo;
OXT_DLLEXPORT_DEF OXTTypeInfoRef kOXTForeignAggregateExportErrorTypeInfo;

////////////////////////////////////////////////////////////////////////////////

OXT_DLLEXPORT_DEF
bool OXTForeignValueCreate(OXTTypeInfoRef p_typeinfo, void *p_contents, OXTForeignValueRef& r_value)
{
    OXTAssert(OXTTypeInfoIsNamed(p_typeinfo) || OXTTypeInfoIsForeign(p_typeinfo));
    
    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(p_typeinfo);
    
    __OXTForeignValue *t_value;
    if (!__OXTValueCreateExtended(kOXTValueTypeCodeForeignValue,
                                 t_resolved_typeinfo -> foreign . descriptor . size,
                                 t_value))
        return false;
    
    if (!t_resolved_typeinfo->foreign.descriptor.copy(&t_resolved_typeinfo->foreign.descriptor, p_contents, t_value + 1))
    {
        OXTMemoryDelete(t_value);
        return false;
    }
    
    t_value -> typeinfo = OXTValueRetain(p_typeinfo);
    
    r_value = t_value;
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTForeignValueCreateAndRelease(OXTTypeInfoRef p_typeinfo, void *p_contents, OXTForeignValueRef& r_value)
{
    OXTAssert(OXTTypeInfoIsNamed(p_typeinfo) || OXTTypeInfoIsForeign(p_typeinfo));
    
    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(p_typeinfo);
    
    __OXTForeignValue *t_value;
    if (!__OXTValueCreateExtended(kOXTValueTypeCodeForeignValue,
                                 t_resolved_typeinfo -> foreign . descriptor . size,
                                 t_value))
        return false;
    
    if (!t_resolved_typeinfo->foreign.descriptor.move(&t_resolved_typeinfo->foreign.descriptor, p_contents, t_value + 1))
    {
        OXTMemoryDelete(t_value);
        return false;
    }
    
    t_value -> typeinfo = OXTValueRetain(p_typeinfo);
    
    r_value = t_value;
    
    return true;
}

OXT_DLLEXPORT_DEF
bool OXTForeignValueExport(OXTTypeInfoRef p_typeinfo, OXTValueRef p_value, OXTForeignValueRef& r_value)
{
    OXTAssert(OXTTypeInfoIsNamed(p_typeinfo) || OXTTypeInfoIsForeign(p_typeinfo));
    
    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(p_typeinfo);
    
    __OXTForeignValue *t_value;
    if (!__OXTValueCreateExtended(kOXTValueTypeCodeForeignValue,
                                 t_resolved_typeinfo -> foreign . descriptor . size,
                                 t_value))
        return false;

    if (t_resolved_typeinfo->foreign.descriptor.doexport == nil ||
        !t_resolved_typeinfo->foreign.descriptor.doexport(&t_resolved_typeinfo->foreign.descriptor, p_value, false, t_value + 1))
    {
        OXTMemoryDelete(t_value);
        return false;
    }
    
    t_value -> typeinfo = OXTValueRetain(p_typeinfo);
    
    r_value = t_value;
    
    return true;
}

OXT_DLLEXPORT_DEF
void *OXTForeignValueGetContentsPtr(OXTValueRef self)
{
    return ((__OXTForeignValue *)self) + 1;
}

////////////////////////////////////////////////////////////////////////////////

void __OXTForeignValueDestroy(__OXTForeignValue *self)
{
    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(self -> typeinfo);
    
    t_resolved_typeinfo->foreign.descriptor.finalize(self + 1);
	
	OXTValueRelease(self -> typeinfo);
}

hash_t __OXTForeignValueHash(__OXTForeignValue *self)
{
    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(self -> typeinfo);
    
    hash_t t_hash;
    if (!t_resolved_typeinfo->foreign.descriptor.hash(&t_resolved_typeinfo->foreign.descriptor, self + 1, t_hash))
        return 0;
    return t_hash;
}

bool __OXTForeignValueIsEqualTo(__OXTForeignValue *self, __OXTForeignValue *other_self)
{
    OXTTypeInfoRef t_resolved_typeinfo;
    t_resolved_typeinfo = __OXTTypeInfoResolve(self -> typeinfo);
    
    bool t_result;
    if (!t_resolved_typeinfo->foreign.descriptor.equal(&t_resolved_typeinfo->foreign.descriptor, self + 1, other_self + 1, t_result))
        return false;
    
    return t_result;
}

bool __OXTForeignValueCopyDescription(__OXTForeignValue *self, OXTStringRef& r_description)
{
	OXTTypeInfoRef t_resolved_typeinfo;
	t_resolved_typeinfo = __OXTTypeInfoResolve(self->typeinfo);

	bool (*t_describe_func)(const OXTForeignTypeDescriptor*, void *, OXTStringRef &);
	t_describe_func = t_resolved_typeinfo->foreign.descriptor.describe;

	if (NULL != t_describe_func)
		return t_describe_func (&t_resolved_typeinfo->foreign.descriptor,
                                OXTForeignValueGetContentsPtr (self),
		                        r_description);
	else
		return OXTStringFormat(r_description, "<foreign: %p>", self);
}

////////////////////////////////////////////////////////////////////////////////

template <typename OverflowedType>
static bool
__throw_numeric_overflow(OXTTypeInfoRef p_error)
{
    return OXTErrorCreateAndThrow(p_error,
                                 "type", OverflowedType::type_info(),
                                 "reason", OXTSTR("numeric overflow"),
                                 nil);
}

/* ----------------------------------------------------------------
 * Generic implementations
 * ---------------------------------------------------------------- */

namespace /* anonymous */ {

/* We need to be able to partially specialize describe(), doimport()
 * and doexport() as they have very type specific requirements.
 * Unfortunately, you can't partially specialize a function template.
 * The correct thing to do in this case is to have a single function
 * template that hands off to a functor template -- because struct
 * templates _can_ be partially specialized.
 *
 * See also "Why not specialize function templates?"
 * http://gotw.ca/publications/mill17.htm
 */

template<typename TypeDesc>
struct Describe
{
    static bool describe(typename TypeDesc::c_type p_value, OXTStringRef& r_description)
    {
        return OXTStringFormat(r_description, TypeDesc::describe_format, p_value);
    }
};

template<typename TypeDesc, typename Enable = void>
struct DoExport
{
    static_assert(sizeof(typename TypeDesc::c_type) == 0, "Missing export specialization");
    static bool doexport(typename TypeDesc::bridge_type p_boxed_value, typename TypeDesc::c_type& r_value)
    {
        return false;
    }
};

template<typename TypeDesc, typename Enable = void>
struct DoImport
{
    static_assert(sizeof(typename TypeDesc::c_type) == 0, "Missing import specialization");
    static bool doimport(typename TypeDesc::c_type p_value, typename TypeDesc::bridge_type& r_boxed_value)
    {
        return false;
    }
};

template<typename TypeDesc, typename Enable = void>
struct DoPromote
{
    static_assert(sizeof(typename TypeDesc::c_type) == 0, "Missing promote specialization");
    static bool promote(void *contents)
    {
        return false;
    }
};

template <typename TypeDesc>
bool initialize(void *contents)
{
    static_assert(TypeDesc::is_optional, "This type is not optional");
    *static_cast<typename TypeDesc::c_type *>(contents) = typename TypeDesc::c_type();
    return true;
}

template <typename TypeDesc>
void finalize(void *contents)
{
}

template <typename TypeDesc>
bool defined(void *contents)
{
    static_assert(TypeDesc::is_optional, "This type is not optional");
    return *static_cast<typename TypeDesc::c_type *>(contents) != typename TypeDesc::c_type();
}

template <typename TypeDesc>
bool equal(const OXTForeignTypeDescriptor* desc, void *left, void *right, bool& r_equal)
{
    r_equal = *static_cast<typename TypeDesc::c_type *>(left) == *static_cast<typename TypeDesc::c_type *>(right);
    return true;
}

template <typename TypeDesc>
bool copy(const OXTForeignTypeDescriptor* desc, void *from, void *to)
{
    *static_cast<typename TypeDesc::c_type *>(to) = *static_cast<typename TypeDesc::c_type *>(from);
    return true;
}

template <typename TypeDesc>
bool move(const OXTForeignTypeDescriptor* desc, void *from, void *to)
{
    return copy<TypeDesc>(desc, from, to);
}

template <typename TypeDesc>
bool hash(const OXTForeignTypeDescriptor* desc, void *value, hash_t& r_hash)
{
    r_hash = TypeDesc::hash_func(*static_cast<typename TypeDesc::c_type *>(value));
    return true;
}

template <typename TypeDesc>
bool describe(const OXTForeignTypeDescriptor* desc, void *contents, OXTStringRef& r_string)
{
    return Describe<TypeDesc>::describe(*static_cast<typename TypeDesc::c_type *>(contents), r_string);
}

template <typename TypeDesc>
bool doexport(const OXTForeignTypeDescriptor* desc, OXTValueRef p_value, bool p_release, void *contents)
{
    static_assert(TypeDesc::is_bridgable, "This type is not bridgable");
    
    if (!DoExport<TypeDesc>::doexport(static_cast<typename TypeDesc::bridge_type>(p_value),
                                      *static_cast<typename TypeDesc::c_type *>(contents)))
    {
        return false;
    }
    
    if (p_release)
    {
        OXTValueRelease(p_value);
    }
    
    return true;
}

template <typename TypeDesc>
bool doimport(const OXTForeignTypeDescriptor* desc, void *contents, bool p_release, OXTValueRef& r_value)
{
    static_assert(TypeDesc::is_bridgable, "This type is not bridgable");
    return DoImport<TypeDesc>::doimport(*static_cast<typename TypeDesc::c_type *>(contents),
                                        reinterpret_cast<typename TypeDesc::bridge_type&>(r_value));
}

template <typename TypeDesc>
void promote(void *contents)
{
    static_assert(TypeDesc::is_promotable, "This type is not promotable");
    return DoPromote<TypeDesc>::promote(contents);
}

/* ---------- bool specializations */


/* We need to specialize describe for bool because it returns fixed
 * strings instead of using a format string. */
template <>
struct Describe<bool_type_desc_t>
{
    static bool describe(bool p_value, OXTStringRef& r_string)
    {
        return OXTStringFormat(r_string, p_value ? "<foreign bool true>" : "<foreign bool false>");
    }
};

template <>
struct DoImport<bool_type_desc_t>
{
    static bool doimport(bool p_value, OXTBooleanRef& r_boxed_value)
    {
        r_boxed_value = OXTValueRetain(p_value ? kOXTTrue : kOXTFalse);
        return true;
    }
};

template <>
struct DoExport<bool_type_desc_t>
{
    static bool doexport(OXTValueRef p_boxed_value, bool& r_value)
    {
        r_value = (p_boxed_value == kOXTTrue);
        return true;
    }
};

/* We need to specialize describe for cbool because it returns fixed
 * strings instead of using a format string. */
template <>
struct Describe<cbool_type_desc_t>
{
    static bool describe(bool p_value, OXTStringRef& r_string)
    {
        return OXTStringFormat(r_string, p_value ? "<foreign c bool true>" : "<foreign c bool false>");
    }
};

template <>
struct DoImport<cbool_type_desc_t>
{
    static bool doimport(bool p_value, OXTBooleanRef& r_boxed_value)
    {
        r_boxed_value = OXTValueRetain(p_value ? kOXTTrue : kOXTFalse);
        return true;
    }
};

template <>
struct DoExport<cbool_type_desc_t>
{
    static bool doexport(OXTValueRef p_boxed_value, bool& r_value)
    {
        r_value = (p_boxed_value == kOXTTrue);
        return true;
    }
};

/* ---------- pointer specializations */

/* ---------- floating-point numeric specializations */

template <typename RealType>
struct DoExport<
    RealType, typename std::enable_if<std::is_floating_point<typename RealType::c_type>::value>::type>
{
    static bool doexport(OXTNumberRef p_boxed_value, typename RealType::c_type& r_value)
    {
        r_value = typename RealType::c_type(OXTNumberFetchAsReal(p_boxed_value));
        return true;
    }
};

template <typename RealType>
struct DoImport<
    RealType, typename std::enable_if<std::is_floating_point<typename RealType::c_type>::value>::type>
{
    static bool doimport(typename RealType::c_type& p_value, OXTNumberRef& r_boxed_value)
    {
        return OXTNumberCreateWithReal(p_value, r_boxed_value);
    }
};

template <typename RealType>
struct DoPromote<
    RealType, typename std::enable_if<std::is_floating_point<typename RealType::c_type>::value>::type>
{
    static void promote(void *contents)
    {
        *(double *)contents = *(typename RealType::c_type *)contents;
    }
};

/* ---------- integer numeric specializations */

template <typename IntType>
struct DoExport<
    IntType, typename std::enable_if<std::is_integral<typename IntType::c_type>::value>::type>
{
    static bool doexport(OXTNumberRef p_boxed_value, typename IntType::c_type& r_value)
    {
        // Fetch the number as a double
        double t_value = OXTNumberFetchAsReal(p_boxed_value);

        // First check that the value is within the contiguous integer range
        // of doubles. If that succeeds, then check it fits within the target
        // integer type.
        if (t_value < double(DBL_INT_MIN) ||
            t_value > double(DBL_INT_MAX) ||
            t_value < double(std::numeric_limits<typename IntType::c_type>::min()) ||
            t_value > double(std::numeric_limits<typename IntType::c_type>::max()))
        {
            return __throw_numeric_overflow<IntType>(kOXTForeignExportErrorTypeInfo);
        }

        r_value = typename IntType::c_type(t_value);

        return true;
    }
};

template <typename IntType>
struct DoImport<
    IntType, typename std::enable_if<std::is_integral<typename IntType::c_type>::value &&
                                     std::is_signed<typename IntType::c_type>::value>::type>
{
    static bool doimport(typename IntType::c_type p_value, OXTNumberRef& r_boxed_value)
    {
        if (p_value >= INTEGER_MIN && p_value <= INTEGER_MAX)
        {
            return OXTNumberCreateWithInteger(integer_t(p_value), r_boxed_value);
        }
        else if (p_value >= DBL_INT_MIN &&
                 p_value <= (DBL_INT_MAX))
        {
            return OXTNumberCreateWithReal(double(p_value), r_boxed_value);
        }
        else
        {
            return __throw_numeric_overflow<IntType>(kOXTForeignImportErrorTypeInfo);
        }
    }
};

template <typename UIntType>
struct DoImport<
    UIntType, typename std::enable_if<std::is_integral<typename UIntType::c_type>::value &&
                                      std::is_unsigned<typename UIntType::c_type>::value>::type>
{
    static bool doimport(typename UIntType::c_type p_value, OXTNumberRef& r_boxed_value)
    {
        if (p_value <= UINTEGER_MAX)
        {
            return OXTNumberCreateWithUnsignedInteger(uinteger_t(p_value), r_boxed_value);
        }
        else if (p_value <= (1ULL << std::numeric_limits<double>::digits))
        {
            return OXTNumberCreateWithReal(double(p_value), r_boxed_value);
        }
        else
        {
            return __throw_numeric_overflow<UIntType>(kOXTForeignImportErrorTypeInfo);
        }
    }
};

template <typename IntType>
struct DoPromote<
    IntType, typename std::enable_if<std::is_integral<typename IntType::c_type>::value &&
                                     std::is_signed<typename IntType::c_type>::value>::type>
{
    static void promote(void *contents)
    {
        *(int *)contents = *(typename IntType::c_type *)contents;
    }
};

template <typename UIntType>
struct DoPromote<
    UIntType, typename std::enable_if<std::is_integral<typename UIntType::c_type>::value &&
                                      std::is_unsigned<typename UIntType::c_type>::value>::type>
{
    static void promote(void *contents)
    {
        *(unsigned int *)contents = *(typename UIntType::c_type *)contents;
    }
};

template <typename TypeDesc>
class DescriptorBuilder {
public:
    static bool create(const char *p_name)
    {
        OXTTypeInfoRef& destination = TypeDesc::type_info();

        OXTForeignPrimitiveType primitive =
            TypeDesc::primitive_type;

        /* TODO[C++17] Some of the fields in here are left empty, and
         * are filled in by calling setup_optional() and
         * setup_bridge().  We could use constexpr if instead (see
         * below). */
        OXTForeignTypeDescriptor d = {
            sizeof(typename TypeDesc::c_type),
            TypeDesc::base_type_info(),
            nullptr, /* bridgetype */
            &primitive, /* layout */
            1, /* layout_size */
            nullptr, /* initialize */
            finalize<TypeDesc>,
            nullptr, /* defined */
            move<TypeDesc>,
            copy<TypeDesc>,
            equal<TypeDesc>,
            hash<TypeDesc>,
            nullptr, /* doimport */
            nullptr, /* doexport */
            describe<TypeDesc>,
            nullptr, /* promotedtype */
            nullptr, /* promote */
        };

        setup_optional<TypeDesc>(d);
        setup_bridge<TypeDesc>(d);
        setup_promote<TypeDesc>(d);

        OXTAutoStringRef t_name_string;
        if (!OXTStringCreateWithCString(p_name, &t_name_string))
            return false;
        OXTNewAutoNameRef t_name_name;
        if (!OXTNameCreate(*t_name_string, &t_name_name))
            return false;

        if (!OXTNamedForeignTypeInfoCreate(*t_name_name, &d, destination))
            return false;

        return true;
    }

private:

    /* TODO[C++17] We need to use the setup_optional() and
     * setup_bridge() methods as separate templates because it's
     * important not to try to instantiate the callback functions for
     * types for which they are invalid (e.g. doimport<void*>() will
     * fail to compile).  This can easily be replaced with constexpr
     * if. */

    /* Setup the initialize() and defined() methods depending on
     * whether the ValueType is optional or not. */
    template <typename OptionalType,
              typename std::enable_if<
                  OptionalType::is_optional, int>::type = 0>
    static void setup_optional(OXTForeignTypeDescriptor& d)
    {
        d.initialize = initialize<OptionalType>;
        d.defined = defined<OptionalType>;
    }

    template <typename RequiredType,
              typename std::enable_if<
                  !RequiredType::is_optional, int>::type = 0>
    static void setup_optional(OXTForeignTypeDescriptor& d)
    {
        d.initialize = nullptr;
        d.defined = nullptr;
    }

    /* Setup the doimport() and doexport() methods depending on
     * whether the ValueType is bridgeable or not. */
    template <typename BridgableType,
              typename std::enable_if<
                  BridgableType::is_bridgable, int>::type = 0>
    static void setup_bridge(OXTForeignTypeDescriptor& d)
    {
        d.bridgetype = BridgableType::bridge_type_info();
        d.doimport = doimport<BridgableType>;
        d.doexport = doexport<BridgableType>;
    }

    template <typename UnbridgeableType,
              typename std::enable_if<
                  !UnbridgeableType::is_bridgable, int>::type = 0>
    static void setup_bridge(OXTForeignTypeDescriptor& d)
    {
        d.bridgetype = kOXTNullTypeInfo;
        d.doimport = nullptr;
        d.doexport = nullptr;
    }
    
    /* Setup the promote() methods depending on whether the ValueType is
     * promoteable or not. */
    template <typename PromotableType,
              typename std::enable_if<
                  PromotableType::is_promotable, int>::type = 0>
    static void setup_promote(OXTForeignTypeDescriptor& d)
    {
        d.promotedtype = PromotableType::promoted_type_info();
        d.promote = promote<PromotableType>;
    }

    template <typename UnpromotableType,
              typename std::enable_if<
                  !UnpromotableType::is_promotable, int>::type = 0>
    static void setup_promote(OXTForeignTypeDescriptor& d)
    {
        d.promotedtype = kOXTNullTypeInfo;
        d.promote = nullptr;
    }
};

} /* anonymous namespace */

/* ---------------------------------------------------------------- */

static bool _aggregate_query_prim_type(OXTForeignPrimitiveType p_type, OXTTypeInfoRef& r_typeinfo, size_t& r_size, size_t& r_alignment)
{
    switch(p_type)
    {
        case kOXTForeignPrimitiveTypeVoid:
            OXTUnreachableReturn(false);
        case kOXTForeignPrimitiveTypeBool:
            r_typeinfo = kOXTBoolTypeInfo;
            r_size = sizeof(uint8_t);
            r_alignment = alignof(uint8_t);
            break;
        case kOXTForeignPrimitiveTypeUInt8:
            r_typeinfo = kOXTUInt8TypeInfo;
            r_size = sizeof(uint8_t);
            r_alignment = alignof(uint8_t);
            break;
        case kOXTForeignPrimitiveTypeSInt8:
            r_typeinfo = kOXTSInt8TypeInfo;
            r_size = sizeof(int8_t);
            r_alignment = alignof(int8_t);
            break;
        case kOXTForeignPrimitiveTypeUInt16:
            r_typeinfo = kOXTUInt16TypeInfo;
            r_size = sizeof(uint16_t);
            r_alignment = alignof(uint16_t);
            break;
        case kOXTForeignPrimitiveTypeSInt16:
            r_typeinfo = kOXTSInt16TypeInfo;
            r_size = sizeof(int16_t);
            r_alignment = alignof(int16_t);
            break;
        case kOXTForeignPrimitiveTypeUInt32:
            r_typeinfo = kOXTUInt32TypeInfo;
            r_size = sizeof(uint32_t);
            r_alignment = alignof(uint32_t);
            break;
        case kOXTForeignPrimitiveTypeSInt32:
            r_typeinfo = kOXTSInt32TypeInfo;
            r_size = sizeof(int32_t);
            r_alignment = alignof(int32_t);
            break;
        case kOXTForeignPrimitiveTypeUInt64:
            r_typeinfo = kOXTUInt64TypeInfo;
            r_size = sizeof(uint64_t);
            r_alignment = alignof(uint64_t);
            break;
        case kOXTForeignPrimitiveTypeSInt64:
            r_typeinfo = kOXTSInt64TypeInfo;
            r_size = sizeof(int64_t);
            r_alignment = alignof(int64_t);
            break;
        case kOXTForeignPrimitiveTypeFloat32:
            r_typeinfo = kOXTFloatTypeInfo;
            r_size = sizeof(float);
            r_alignment = alignof(float);
            break;
        case kOXTForeignPrimitiveTypeFloat64:
            r_typeinfo = kOXTDoubleTypeInfo;
            r_size = sizeof(double);
            r_alignment = alignof(double);
            break;
        case kOXTForeignPrimitiveTypePointer:
            r_typeinfo = kOXTPointerTypeInfo;
            r_size = sizeof(void*);
            r_alignment = alignof(void*);
            break;
    }
    
    return true;
}

static bool _aggregate_initialize(void *contents)
{
    return true;
}

static void _aggregate_finalize(void *contents)
{
}

static bool _aggregate_move(const OXTForeignTypeDescriptor* desc, void *source, void *target)
{
    memcpy(target, source, desc->size);
    return true;
}

static bool _aggregate_copy(const OXTForeignTypeDescriptor* desc, void *source, void *target)
{
    memmove(target, source, desc->size);
    return true;
}

static bool _aggregate_equal(const OXTForeignTypeDescriptor* desc, void *left, void *right, bool& r_equal)
{
    r_equal = (memcmp(left, right, desc->size) == 0);
    return true;
}

static bool _aggregate_hash(const OXTForeignTypeDescriptor* desc, void *contents, hash_t& r_hash)
{
    r_hash = OXTHashBytes(contents, desc->size);
    return true;
}

static bool _aggregate_describe(const OXTForeignTypeDescriptor* desc, void *contents, OXTStringRef& r_desc)
{
    return OXTStringFormat(r_desc, "<foreign aggregate>");
}

static bool _aggregate_import(const OXTForeignTypeDescriptor* desc, void *contents, bool p_release, OXTValueRef& r_value)
{
    OXTAssert(!p_release);
    
    OXTAutoProperListRef t_list;
    if (!OXTProperListCreateMutable(&t_list))
    {
        return false;
    }
    
    void *t_ptr = contents;
    
    for(uindex_t i = 0; i < desc->layout_size; i++)
    {
        OXTTypeInfoRef t_field_type = nullptr;
        size_t t_size = 0, t_align = 0;
        if (!_aggregate_query_prim_type(desc->layout[i], t_field_type, t_size, t_align))
        {
            OXTUnreachableReturn(false);
        }
        
        t_ptr = (void*)(((uintptr_t)t_ptr + (t_align - 1)) & ~(t_align - 1));
        
        const OXTForeignTypeDescriptor *t_field_desc = OXTForeignTypeInfoGetDescriptor(t_field_type);
        
        OXTAutoValueRef t_field;
        if (t_field_desc->bridgetype != kOXTNullTypeInfo)
        {
            if (!t_field_desc->doimport(t_field_desc, t_ptr, false, &t_field))
            {
                return false;
            }
        }
        else
        {
            if (t_field_desc->defined != nullptr &&
                !t_field_desc->defined(t_ptr))
            {
                t_field = kOXTNull;
            }
            else
            {
                if (!OXTForeignValueCreate(t_field_type, t_ptr, (OXTForeignValueRef&)&t_field))
                {
                    return false;
                }
            }
        }
        
        if (!OXTProperListPushElementOntoBack(*t_list, *t_field))
        {
            return false;
        }
        
        t_ptr = (void *)((uintptr_t)t_ptr + t_size);
    }

    if (!t_list.MakeImmutable())
    {
        return false;
    }
    
    r_value = t_list.Take();
    
    return true;
}

static bool _aggregate_export(const OXTForeignTypeDescriptor* desc, OXTValueRef p_value, bool p_release, void *contents)
{
    OXTAssert(!p_release);

    OXTProperListRef t_list = static_cast<OXTProperListRef>(p_value);
    
    if (OXTProperListGetLength(t_list) != desc->layout_size)
    {
        return false;
    }
    
    void *t_ptr = contents;
    for(uindex_t i = 0; i < desc->layout_size; i++)
    {
        OXTValueRef t_element = OXTProperListFetchElementAtIndex(t_list, i);
        OXTTypeInfoRef t_element_type = OXTValueGetTypeInfo(t_element);
        
        OXTTypeInfoRef t_field_type = nullptr;
        size_t t_size = 0, t_align = 0;
        if (!_aggregate_query_prim_type(desc->layout[i], t_field_type, t_size, t_align))
        {
            return false;
        }
        
        t_ptr = (void*)(((uintptr_t)t_ptr + (t_align - 1)) & ~(t_align - 1));
        
        if (t_element_type == t_field_type)
        {
            memcpy(t_ptr, OXTForeignValueGetContentsPtr(t_element), t_size);
        }
        else
        {
            bool t_success = true;
            
            const OXTForeignTypeDescriptor *t_field_desc = OXTForeignTypeInfoGetDescriptor(t_field_type);
            if (t_element_type == t_field_desc->bridgetype)
            {
                if (t_element_type == kOXTNullTypeInfo)
                {
                     OXTMemoryClear(t_ptr, t_size);
                }
                else
                {
                    if (!t_field_desc->doexport(t_field_desc, t_element, false, t_ptr))
                    {
                        t_success = false;
                    }
                }
            }
            else if (OXTTypeInfoIsForeign(t_element_type))
            {
                const OXTForeignTypeDescriptor *t_element_desc = OXTForeignTypeInfoGetDescriptor(t_element_type);
                if (t_element_desc->bridgetype == t_field_desc->bridgetype)
                {
                    OXTAutoValueRef t_pivot;
                    if (!t_element_desc->doimport(t_element_desc, OXTForeignValueGetContentsPtr(t_element), false, &t_pivot))
                    {
                        t_success = false;
                    }
                    if (!t_field_desc->doexport(t_field_desc, *t_pivot, false, t_ptr))
                    {
                        t_success = false;
                    }
                }
                else
                {
                    t_success = false;
                }
            }
            else
            {
                t_success = false;
            }
            
            if (!t_success)
            {
                OXTAutoErrorRef t_error;
                OXTAutoStringRef t_reason;
                if (!OXTErrorCatch(&t_error))
                {
                    t_reason = OXTSTR("type mismatch");
                }
                else
                {
                    t_reason = OXTErrorGetMessage(*t_error);
                }
                
                OXTAutoNumberRef t_field_index;
                if (!OXTNumberCreateWithInteger(i + 1, &t_field_index))
                {
                    return false;
                }
                
                return OXTErrorCreateAndThrow(kOXTForeignAggregateExportErrorTypeInfo,
                                             "field", *t_field_index,
                                             "reason", *t_reason,
                                             nil);
            }
        }
        
        t_ptr = (void *)((uintptr_t)t_ptr + t_size);
    }
    
    return true;
}

static bool _aggregate_compute(OXTStringRef p_binding, OXTForeignPrimitiveType* p_type, size_t& r_size)
{
    size_t t_offset = 0;
    for(uindex_t i = 0; i < OXTStringGetLength(p_binding); i++)
    {
        size_t t_size, t_align;
        OXTForeignPrimitiveType t_prim_type;
#define FORMAT(Char, Type) \
            case Char: \
                t_align = alignof(Type##_type_desc_t::c_type); \
                t_size = sizeof(Type##_type_desc_t::c_type); \
                t_prim_type = Type##_type_desc_t::primitive_type; \
                break;
        switch(OXTStringGetCharAtIndex(p_binding, i))
        {
                FORMAT('a', cbool)
                FORMAT('b', cchar)
                FORMAT('c', cuchar)
                FORMAT('C', cschar)
                FORMAT('d', cushort)
                FORMAT('D', csshort)
                FORMAT('e', cuint)
                FORMAT('E', csint)
                FORMAT('f', culong)
                FORMAT('F', cslong)
                FORMAT('g', culonglong)
                FORMAT('G', cslonglong)
                FORMAT('h', uint8)
                FORMAT('H', sint8)
                FORMAT('i', uint16)
                FORMAT('I', sint16)
                FORMAT('j', uint32)
                FORMAT('J', sint32)
                FORMAT('k', uint64)
                FORMAT('K', sint64)
                FORMAT('l', uintptr)
                FORMAT('L', sintptr)
                FORMAT('m', uintsize)
                FORMAT('M', sintsize)
                FORMAT('n', float)
                FORMAT('N', double)
                FORMAT('o', uint)
                FORMAT('O', sint)
                FORMAT('p', naturaluint)
                FORMAT('P', naturalsint)
                FORMAT('q', naturalfloat)
                FORMAT('r', pointer)
            default:
                return false;
        }
#undef FORMAT
        
        p_type[i] = t_prim_type;
        
        t_offset = (t_offset + (t_align - 1)) & ~(t_align - 1);
        t_offset += t_size;
    }
    
    r_size = t_offset;
    
    return true;
}

extern "C" OXT_DLLEXPORT_DEF
bool OXTAggregateTypeInfo(OXTStringRef p_binding, OXTTypeInfoRef& r_typeinfo)
{
    OXTForeignTypeDescriptor d;
    
    OXTAutoArray<OXTForeignPrimitiveType> t_layout;
    if (!t_layout.Resize(OXTStringGetLength(p_binding)))
    {
        return false;
    }
    
    if (!_aggregate_compute(p_binding, t_layout.Ptr(), d.size))
    {
        return false;
    }

    d.layout = t_layout.Ptr();
    d.layout_size = OXTStringGetLength(p_binding);
    d.basetype = kOXTNullTypeInfo;
    d.bridgetype = kOXTProperListTypeInfo;
    d.promotedtype = kOXTNullTypeInfo;
    d.initialize = nullptr;
    d.finalize = _aggregate_finalize;
    d.defined = nullptr;
    d.move = _aggregate_move;
    d.copy = _aggregate_copy;
    d.equal = _aggregate_equal;
    d.hash = _aggregate_hash;
    d.doimport = _aggregate_import;
    d.doexport = _aggregate_export;
    d.describe = _aggregate_describe;
    d.promote = nullptr;
    
    return OXTForeignTypeInfoCreate(&d, r_typeinfo);
}

/* ---------------------------------------------------------------- */

bool __OXTForeignValueInitialize(void)
{
    /* We must initialized uint32, sint32 and double first as they are used as
     * promotions. */
    if (!(DescriptorBuilder<uint32_type_desc_t>::create("__builtin__.uint32") &&
          DescriptorBuilder<sint32_type_desc_t>::create("__builtin__.sint32") &&
          DescriptorBuilder<double_type_desc_t>::create("__builtin__.double") &&
          DescriptorBuilder<bool_type_desc_t>::create("__builtin__.bool") &&
          DescriptorBuilder<float_type_desc_t>::create("__builtin__.float") &&
          DescriptorBuilder<uint8_type_desc_t>::create("__builtin__.uint8") &&
          DescriptorBuilder<sint8_type_desc_t>::create("__builtin__.sint8") &&
          DescriptorBuilder<uint16_type_desc_t>::create("__builtin__.uint16") &&
          DescriptorBuilder<sint16_type_desc_t>::create("__builtin__.sint16") &&
          DescriptorBuilder<uint64_type_desc_t>::create("__builtin__.uint64") &&
          DescriptorBuilder<sint64_type_desc_t>::create("__builtin__.sint64") &&
          DescriptorBuilder<uintsize_type_desc_t>::create("__builtin__.uintsize") &&
          DescriptorBuilder<sintsize_type_desc_t>::create("__builtin__.sintsize") &&
          DescriptorBuilder<uintptr_type_desc_t>::create("__builtin__.uintptr") &&
          DescriptorBuilder<sintptr_type_desc_t>::create("__builtin__.sintptr") &&
          DescriptorBuilder<pointer_type_desc_t>::create("__builtin__.pointer") &&
          DescriptorBuilder<naturaluint_type_desc_t>::create("__builtin__.naturaluint") &&
          DescriptorBuilder<naturalsint_type_desc_t>::create("__builtin__.naturalsint") &&
          DescriptorBuilder<naturalfloat_type_desc_t>::create("__builtin__.naturalfloat") &&
          DescriptorBuilder<cbool_type_desc_t>::create("__builtin__.cbool") &&
          DescriptorBuilder<cuchar_type_desc_t>::create("__builtin__.cuchar") &&
          DescriptorBuilder<cschar_type_desc_t>::create("__builtin__.cschar") &&
          DescriptorBuilder<cchar_type_desc_t>::create("__builtin__.cchar") &&
          DescriptorBuilder<cushort_type_desc_t>::create("__builtin__.cushort") &&
          DescriptorBuilder<csshort_type_desc_t>::create("__builtin__.csshort") &&
          DescriptorBuilder<cuint_type_desc_t>::create("__builtin__.cuint") &&
          DescriptorBuilder<csint_type_desc_t>::create("__builtin__.csint") &&
          DescriptorBuilder<culong_type_desc_t>::create("__builtin__.culong") &&
          DescriptorBuilder<cslong_type_desc_t>::create("__builtin__.cslong") &&
          DescriptorBuilder<culonglong_type_desc_t>::create("__builtin__.culonglong") &&
          DescriptorBuilder<cslonglong_type_desc_t>::create("__builtin__.cslonglong") &&
          DescriptorBuilder<uint_type_desc_t>::create("__builtin__.uint") &&
          DescriptorBuilder<sint_type_desc_t>::create("__builtin__.sint")))
        return false;

    /* ---------- */

    if (!OXTNamedErrorTypeInfoCreate (OXTNAME("livecode.lang.ForeignTypeImportError"), OXTNAME("runtime"), OXTSTR("error importing foreign '%{type}' value: %{reason}"), kOXTForeignImportErrorTypeInfo))
        return false;
    if (!OXTNamedErrorTypeInfoCreate (OXTNAME("livecode.lang.ForeignTypeExportError"), OXTNAME("runtime"), OXTSTR("error exporting foreign '%{type}' value: %{reason}"), kOXTForeignExportErrorTypeInfo))
        return false;
    if (!OXTNamedErrorTypeInfoCreate (OXTNAME("livecode.lang.ForeignAggregateExportError"), OXTNAME("runtime"), OXTSTR("error exporting aggregate field %{field}: %{reason}"), kOXTForeignAggregateExportErrorTypeInfo))
        return false;

    return true;
}

void __OXTForeignValueFinalize(void)
{
    OXTValueRelease(kOXTBoolTypeInfo);
    OXTValueRelease(kOXTUInt8TypeInfo);
    OXTValueRelease(kOXTSInt8TypeInfo);
    OXTValueRelease(kOXTUInt16TypeInfo);
    OXTValueRelease(kOXTSInt16TypeInfo);
    OXTValueRelease(kOXTUInt32TypeInfo);
    OXTValueRelease(kOXTSInt32TypeInfo);
    OXTValueRelease(kOXTUInt64TypeInfo);
    OXTValueRelease(kOXTSInt64TypeInfo);
    OXTValueRelease(kOXTFloatTypeInfo);
    OXTValueRelease(kOXTDoubleTypeInfo);
	OXTValueRelease(kOXTUIntSizeTypeInfo);
	OXTValueRelease(kOXTSIntSizeTypeInfo);
	OXTValueRelease(kOXTUIntPtrTypeInfo);
	OXTValueRelease(kOXTSIntPtrTypeInfo);
    OXTValueRelease(kOXTPointerTypeInfo);
	OXTValueRelease(kOXTNaturalUIntTypeInfo);
	OXTValueRelease(kOXTNaturalSIntTypeInfo);
    OXTValueRelease(kOXTNaturalFloatTypeInfo);
    
	OXTValueRelease(kOXTCCharTypeInfo);
	OXTValueRelease(kOXTCUCharTypeInfo);
	OXTValueRelease(kOXTCSCharTypeInfo);
	OXTValueRelease(kOXTCUShortTypeInfo);
	OXTValueRelease(kOXTCSShortTypeInfo);
	OXTValueRelease(kOXTCUIntTypeInfo);
	OXTValueRelease(kOXTCSIntTypeInfo);
	OXTValueRelease(kOXTCULongTypeInfo);
	OXTValueRelease(kOXTCSLongTypeInfo);
	OXTValueRelease(kOXTCULongLongTypeInfo);
	OXTValueRelease(kOXTCSLongLongTypeInfo);
    
    OXTValueRelease(kOXTUIntTypeInfo);
    OXTValueRelease(kOXTSIntTypeInfo);

	OXTValueRelease (kOXTForeignImportErrorTypeInfo);
	OXTValueRelease (kOXTForeignExportErrorTypeInfo);
}

////////////////////////////////////////////////////////////////////////////////
