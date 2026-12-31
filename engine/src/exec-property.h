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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_PROPERTY__
#define __OXT_EXEC_PROPERTY__

// The tables of properties: what kind of value each property of an object or of the
// engine has, and which functions get and set it. The DEFINE_ macros make a line
// of such a table.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

enum OXTPropertyType
{
	kOXTPropertyTypeAny,
	kOXTPropertyTypeBool,
	kOXTPropertyTypeInt16,
	kOXTPropertyTypeInt32,
    kOXTPropertyTypeUInt8,
	kOXTPropertyTypeUInt16,
	kOXTPropertyTypeUInt16_1_16,
	kOXTPropertyTypeUInt16_1_65535,
	kOXTPropertyTypeUInt32,
	kOXTPropertyTypeDouble,
	kOXTPropertyTypeChar,
	kOXTPropertyTypeString,
	kOXTPropertyTypeBinaryString,
	kOXTPropertyTypeColor,
	kOXTPropertyTypeRectangle,
    kOXTPropertyTypeRectangle32,
	kOXTPropertyTypePoint,
	kOXTPropertyTypeInt16X2,
	kOXTPropertyTypeInt16X4,
    kOXTPropertyTypeInt32X2,
    kOXTPropertyTypeInt32X4,
	kOXTPropertyTypeArray,
	kOXTPropertyTypeSet,
	kOXTPropertyTypeEnum,
	kOXTPropertyTypeCustom,
    kOXTPropertyTypeOptionalBool,
    kOXTPropertyTypeOptionalUInt8,
	kOXTPropertyTypeOptionalInt16,
	kOXTPropertyTypeOptionalUInt16,
	kOXTPropertyTypeOptionalUInt32,
	kOXTPropertyTypeOptionalDouble,
	kOXTPropertyTypeOptionalString,
	kOXTPropertyTypeOptionalRectangle,
    kOXTPropertyTypeOptionalPoint,
    kOXTPropertyTypeOptionalColor,
	kOXTPropertyTypeOptionalEnum,
	kOXTPropertyTypeName,
    kOXTPropertyTypeProperLinesOfString,
    kOXTPropertyTypeLinesOfString,
    kOXTPropertyTypeLinesOfLooseUInt,
    kOXTPropertyTypeLinesOfUIntX2,
    kOXTPropertyTypeLinesOfLooseDouble,
    kOXTPropertyTypeLinesOfPoint,
    kOXTPropertyTypeProperItemsOfString,
    kOXTPropertyTypeItemsOfLooseUInt,
	kOXTPropertyTypeOptionalItemsOfLooseUInt,
    kOXTPropertyTypeItemsOfString,
    kOXTPropertyTypeMixedBool,
	kOXTPropertyTypeMixedInt16,
	kOXTPropertyTypeMixedUInt8,
	kOXTPropertyTypeMixedUInt16,
    kOXTPropertyTypeMixedUInt32,
    kOXTPropertyTypeMixedOptionalBool,
    kOXTPropertyTypeMixedOptionalInt16,
    kOXTPropertyTypeMixedOptionalInt32,
	kOXTPropertyTypeMixedOptionalUInt8,
    kOXTPropertyTypeMixedOptionalUInt16,
    kOXTPropertyTypeMixedOptionalUInt32,
    kOXTPropertyTypeMixedOptionalString,
	kOXTPropertyTypeMixedCustom,
	kOXTPropertyTypeMixedEnum,
	kOXTPropertyTypeMixedOptionalEnum,
	kOXTPropertyTypeMixedItemsOfLooseUInt,
    kOXTPropertyTypeMixedItemsOfString,
    kOXTPropertyTypeMixedLinesOfLooseUInt,
    kOXTPropertyTypeRecord,
    kOXTPropertyTypeLegacyPoints,
};

enum OXTPropertyInfoChunkType
{
	kOXTPropertyInfoChunkTypeNone,
	kOXTPropertyInfoChunkTypeChar,
	kOXTPropertyInfoChunkTypeLine,
};

struct OXTPropertyInfo
{
	Properties property;
	bool effective;
	OXTPropertyType type;
	void *type_info;
	void *getter;
	void *setter;
	bool has_effective;
    bool is_array_prop;
    OXTPropertyInfoChunkType chunk_type;
};

// OXT-Beyond: the entry of an object's property table (or of its parents)
// for a property: the same entry a walk from the start of the table, then
// of each parent, would find first; nil if there is none (objectprops.cpp)
struct OXTObjectPropertyTable;
OXTPropertyInfo *OXTObjectLookupProperty(const OXTObjectPropertyTable *p_table, Properties p_which, bool p_effective, bool p_array_prop, OXTPropertyInfoChunkType p_chunk_type);

// SN-2014-09-02: [[ Bug 13314 ]] Added the mark as a parameter, to allow the changes of a mark to taken in account.
void OXTExecResolveCharsOfObject(OXTExecContext& ctxt, OXTObject *p_object, uint32_t p_part, const OXTMarkedText& p_mark, int32_t& r_start, int32_t& r_finish);

template<typename O, typename A, void (O::*Method)(OXTExecContext&, A)> inline void OXTPropertyObjectThunk(OXTExecContext& ctxt, OXTObjectPtr *obj, A arg)
{
	(static_cast<O *>(obj -> object) ->* Method)(ctxt, arg);
}

template<typename O, typename A, void (O::*Method)(OXTExecContext&, uint32_t, A)> inline void OXTPropertyObjectPartThunk(OXTExecContext& ctxt, OXTObjectPtr *obj, A arg)
{
	(static_cast<O *>(obj -> object) ->* Method)(ctxt, obj -> part_id, arg);
}

template<typename O, typename A, void (O::*Method)(OXTExecContext&, OXTNameRef, A)> inline void OXTPropertyObjectArrayThunk(OXTExecContext& ctxt, OXTObjectIndexPtr *obj, A arg)
{
	(static_cast<O *>(obj -> object) ->* Method)(ctxt, obj -> index, arg);
}

template<typename O, typename A, typename B, void (O::*Method)(OXTExecContext&, B, A)> inline void OXTPropertyObjectListThunk(OXTExecContext& ctxt, OXTObjectPtr *obj, B count, A arg)
{
    (static_cast<O *>(obj -> object) ->* Method)(ctxt, count, arg);
}

template<typename O, typename A, void (O::*Method)(OXTExecContext&, uint32_t, int32_t, int32_t, A)> inline void OXTPropertyObjectChunkThunk(OXTExecContext& ctxt, OXTObjectChunkPtr *obj, A arg)
{
    int32_t t_si, t_ei;
    OXTExecResolveCharsOfObject(ctxt, obj -> object, obj -> part_id, obj -> mark, t_si, t_ei);
	(static_cast<O *>(obj -> object) ->* Method)(ctxt, obj -> part_id, t_si, t_ei, arg);
}

template<typename O, typename A, typename B, void (O::*Method)(OXTExecContext&, uint32_t, int32_t, int32_t, B, A)> inline void OXTPropertyObjectChunkListThunk(OXTExecContext& ctxt, OXTObjectChunkPtr *obj, B count, A arg)
{
    int32_t t_si, t_ei;
    OXTExecResolveCharsOfObject(ctxt, obj -> object, obj -> part_id, obj -> mark, t_si, t_ei);
	(static_cast<O *>(obj -> object) ->* Method)(ctxt, obj -> part_id, t_si, t_ei, count, arg);
}


template<typename O, typename A, typename B, void (O::*Method)(OXTExecContext&, uint32_t, int32_t, int32_t, bool&, A)> inline void OXTPropertyObjectChunkMixedThunk(OXTExecContext& ctxt, OXTObjectChunkPtr *obj, B mixed, A arg)
{
    int32_t t_si, t_ei;
    OXTExecResolveCharsOfObject(ctxt, obj -> object, obj -> part_id, obj -> mark, t_si, t_ei);
	(static_cast<O *>(obj -> object) ->* Method)(ctxt, obj -> part_id, t_si, t_ei, mixed, arg);
}

template<typename O, typename A, typename B, typename C, void (O::*Method)(OXTExecContext&, uint32_t, int32_t, int32_t, bool&, B, A)> inline void OXTPropertyObjectChunkMixedListThunk(OXTExecContext& ctxt, OXTObjectChunkPtr *obj, C mixed, B count, A arg)
{
    int32_t t_si, t_ei;
    OXTExecResolveCharsOfObject(ctxt, obj -> object, obj -> part_id, obj -> mark, t_si, t_ei);
	(static_cast<O *>(obj -> object) ->* Method)(ctxt, obj -> part_id, t_si, t_ei, mixed, count, arg);
}

template<typename O, typename A, typename B, void (O::*Method)(OXTExecContext&, OXTNameRef, uint32_t, int32_t, int32_t, bool&, A)> inline void OXTPropertyObjectChunkMixedArrayThunk(OXTExecContext& ctxt, OXTObjectChunkIndexPtr *obj, B mixed, A arg)
{
    int32_t t_si, t_ei;
    OXTExecResolveCharsOfObject(ctxt, obj -> object, obj -> part_id, obj -> mark, t_si, t_ei);
	(static_cast<O *>(obj -> object) ->* Method)(ctxt, obj -> index, obj -> part_id, t_si, t_ei, mixed, arg);
}

template<typename O, typename A, void (O::*Method)(OXTExecContext&, OXTNameRef, uint32_t, int32_t, int32_t, A)> inline void OXTPropertyObjectChunkArrayThunk(OXTExecContext& ctxt, OXTObjectChunkIndexPtr *obj, A arg)
{
    int32_t t_si, t_ei;
    OXTExecResolveCharsOfObject(ctxt, obj -> object, obj -> part_id, obj -> mark, t_si, t_ei);
	(static_cast<O *>(obj -> object) ->* Method)(ctxt, obj -> index, obj -> part_id, t_si, t_ei, arg);
}

template<typename A, void Method(OXTExecContext&, OXTNameRef, A)> inline void OXTPropertyArrayThunk(OXTExecContext& ctxt, OXTNameRef index, A arg)
{
    Method(ctxt, index, arg);
}

template<typename A, void Method(OXTExecContext&, A)> inline void OXTPropertyThunk(OXTExecContext& ctxt, void *, A arg)
{
    Method(ctxt, arg);
}

template<typename A, typename B, void Method(OXTExecContext&, B, A)> inline void OXTPropertyListThunk(OXTExecContext& ctxt, void *, B count, A arg)
{
    Method(ctxt, count, arg);
}

#define OXTPropertyThunkImp(mth,typ) (void(*)(OXTExecContext&, void *,typ))OXTPropertyThunk<typ,mth>
#define OXTPropertyArrayThunkImp(mth,index,typ) (void(*)(OXTExecContext&, OXTNameRef, typ))OXTPropertyArrayThunk<typ,mth>
#define OXTPropertyListThunkImp(mth,count,typ) (void(*)(OXTExecContext&,void *,count,typ))OXTPropertyListThunk<typ,count,mth>

#define OXTPropertyThunkArrayGetBinaryString(mth) OXTPropertyArrayThunkImp(mth, OXTNameRef, OXTDataRef&)
#define OXTPropertyThunkArraySetBinaryString(mth) OXTPropertyArrayThunkImp(mth, OXTNameRef, OXTDataRef)
#define OXTPropertyThunkArrayGetString(mth) OXTPropertyArrayThunkImp(mth, OXTNameRef, OXTStringRef&)
#define OXTPropertyThunkArraySetString(mth) OXTPropertyArrayThunkImp(mth, OXTNameRef, OXTStringRef)
#define OXTPropertyThunkArrayGetArray(mth) OXTPropertyArrayThunkImp(mth, OXTNameRef, OXTArrayRef&)
#define OXTPropertyThunkArrayGetAny(mth) OXTPropertyArrayThunkImp(mth, OXTNameRef, OXTValueRef&)
#define OXTPropertyThunkArraySetAny(mth) OXTPropertyArrayThunkImp(mth, OXTNameRef, OXTValueRef)

#define OXTPropertyThunkGetAny(mth) OXTPropertyThunkImp(mth, OXTValueRef&)
#define OXTPropertyThunkGetBool(mth) OXTPropertyThunkImp(mth, bool&)
#define OXTPropertyThunkGetInt16(mth) OXTPropertyThunkImp(mth, integer_t&)
#define OXTPropertyThunkGetInt16X2(mth) OXTPropertyThunkImp(mth, integer_t*)
#define OXTPropertyThunkGetInt16X4(mth) OXTPropertyThunkImp(mth, integer_t*)
#define OXTPropertyThunkGetInt32(mth) OXTPropertyThunkImp(mth, integer_t&)
#define OXTPropertyThunkGetUInt16(mth) OXTPropertyThunkImp(mth, uinteger_t&)
#define OXTPropertyThunkGetUInt32(mth) OXTPropertyThunkImp(mth, uinteger_t&)
#define OXTPropertyThunkGetOptionalInt16(mth) OXTPropertyThunkImp(mth, integer_t*&)
#define OXTPropertyThunkGetOptionalUInt16(mth) OXTPropertyThunkImp(mth, uinteger_t*&)
#define OXTPropertyThunkGetOptionalUInt32(mth) OXTPropertyThunkImp(mth, uinteger_t*&)
#define OXTPropertyThunkGetDouble(mth) OXTPropertyThunkImp(mth, double&)
#define OXTPropertyThunkGetOptionalDouble(mth) OXTPropertyThunkImp(mth, double *&)
#define OXTPropertyThunkGetChar(mth) OXTPropertyThunkImp(mth, char_t&)
#define OXTPropertyThunkGetString(mth) OXTPropertyThunkImp(mth, OXTStringRef&)
#define OXTPropertyThunkGetBinaryString(mth) OXTPropertyThunkImp(mth, OXTDataRef&)
#define OXTPropertyThunkGetOptionalString(mth) OXTPropertyThunkImp(mth, OXTStringRef&)
#define OXTPropertyThunkGetRectangle(mth) OXTPropertyThunkImp(mth, OXTRectangle&)
#define OXTPropertyThunkGetOptionalRectangle(mth) OXTPropertyThunkImp(mth, OXTRectangle*&)
#define OXTPropertyThunkGetPoint(mth) OXTPropertyThunkImp(mth, OXTPoint&)
#define OXTPropertyThunkGetOptionalPoint(mth) OXTPropertyThunkImp(mth, OXTPoint*&)
#define OXTPropertyThunkGetCustomType(mth, typ) OXTPropertyThunkImp(mth, typ&)
#define OXTPropertyThunkGetEnumType(mth) OXTPropertyThunkImp(mth, intenum_t&)
#define OXTPropertyThunkGetSetType(mth) OXTPropertyThunkImp(mth, intset_t&)
#define OXTPropertyThunkGetOptionalCustomType(mth, typ) OXTPropertyThunkImp(mth, typ*&)
#define OXTPropertyThunkGetOptionalEnumType(mth) OXTPropertyThunkImp(mth, intenum_t*&)
#define OXTPropertyThunkGetArray(mth) OXTPropertyThunkImp(mth, OXTArrayRef&)
#define OXTPropertyThunkGetName(mth) OXTPropertyThunkImp(mth, OXTNameRef&)
#define OXTPropertyThunkGetProperLinesOfString(mth) OXTPropertyThunkImp(mth, OXTProperListRef&)
#define OXTPropertyThunkGetProperItemsOfString(mth) OXTPropertyThunkImp(mth, OXTProperListRef&)
#define OXTPropertyThunkGetItemsOfLooseUInt(mth) OXTPropertyListThunkImp(mth,uindex_t&,uinteger_t*&)
#define OXTPropertyThunkGetLinesOfString(mth) OXTPropertyListThunkImp(mth,uindex_t&,OXTStringRef*&)
#define OXTPropertyThunkGetLinesOfLooseDouble(mth) OXTPropertyListThunkImp(mth,uindex_t&,double*&)
#define OXTPropertyThunkGetItemsOfString(mth) OXTPropertyListThunkImp(mth,uindex_t*,OXTStringRef*&)

#define OXTPropertyThunkSetAny(mth) OXTPropertyThunkImp(mth, OXTValueRef)
#define OXTPropertyThunkSetBool(mth) OXTPropertyThunkImp(mth, bool)
#define OXTPropertyThunkSetInt16(mth) OXTPropertyThunkImp(mth, integer_t)
#define OXTPropertyThunkSetInt16X2(mth) OXTPropertyThunkImp(mth, integer_t*)
#define OXTPropertyThunkSetInt16X4(mth) OXTPropertyThunkImp(mth, integer_t*)
#define OXTPropertyThunkSetInt32(mth) OXTPropertyThunkImp(mth, integer_t)
#define OXTPropertyThunkSetUInt16(mth) OXTPropertyThunkImp(mth, uinteger_t)
#define OXTPropertyThunkSetUInt32(mth) OXTPropertyThunkImp(mth, uinteger_t)
#define OXTPropertyThunkSetOptionalInt16(mth) OXTPropertyThunkImp(mth, integer_t*)
#define OXTPropertyThunkSetOptionalUInt16(mth) OXTPropertyThunkImp(mth, uinteger_t*)
#define OXTPropertyThunkSetOptionalUInt32(mth) OXTPropertyThunkImp(mth, uinteger_t*)
#define OXTPropertyThunkSetDouble(mth) OXTPropertyThunkImp(mth, double)
#define OXTPropertyThunkSetOptionalDouble(mth) OXTPropertyThunkImp(mth, double*)
#define OXTPropertyThunkSetChar(mth) OXTPropertyThunkImp(mth, char_t)
#define OXTPropertyThunkSetString(mth) OXTPropertyThunkImp(mth, OXTStringRef)
#define OXTPropertyThunkSetBinaryString(mth) OXTPropertyThunkImp(mth, OXTDataRef)
#define OXTPropertyThunkSetOptionalString(mth) OXTPropertyThunkImp(mth, OXTStringRef)
#define OXTPropertyThunkSetRectangle(mth) OXTPropertyThunkImp(mth, OXTRectangle)
#define OXTPropertyThunkSetOptionalRectangle(mth) OXTPropertyThunkImp(mth, OXTRectangle*)
#define OXTPropertyThunkSetPoint(mth) OXTPropertyThunkImp(mth, OXTPoint)
#define OXTPropertyThunkSetOptionalPoint(mth) OXTPropertyThunkImp(mth, OXTPoint*)
#define OXTPropertyThunkSetCustomType(mth, typ) OXTPropertyThunkImp(mth, const typ&)
#define OXTPropertyThunkSetEnumType(mth) OXTPropertyThunkImp(mth, intenum_t)
#define OXTPropertyThunkSetSetType(mth) OXTPropertyThunkImp(mth, intset_t)
#define OXTPropertyThunkSetOptionalCustomType(mth, typ) OXTPropertyThunkImp(mth, const typ*&)
#define OXTPropertyThunkSetOptionalEnumType(mth) OXTPropertyThunkImp(mth, intenum_t*)
#define OXTPropertyThunkSetArray(mth) OXTPropertyThunkImp(mth, OXTArrayRef)
#define OXTPropertyThunkSetName(mth) OXTPropertyThunkImp(mth, OXTNameRef)
#define OXTPropertyThunkSetItemsOfLooseUInt(mth) OXTPropertyListThunkImp(mth,uindex_t,uinteger_t*)
#define OXTPropertyThunkSetLinesOfString(mth) OXTPropertyListThunkImp(mth,uindex_t,OXTStringRef*)
#define OXTPropertyThunkSetLinesOfLooseDouble(mth) OXTPropertyListThunkImp(mth,uindex_t,double*)
#define OXTPropertyThunkSetItemsOfString(mth) OXTPropertyListThunkImp(mth,uindex_t,OXTStringRef*)

#define OXTPropertyObjectThunkImp(obj, mth, typ) (void(*)(OXTExecContext&,OXTObjectPtr*,typ))OXTPropertyObjectThunk<obj,typ,&obj::mth>
#define OXTPropertyObjectPartThunkImp(obj, mth, typ) (void(*)(OXTExecContext&,OXTObjectPtr*,typ))OXTPropertyObjectPartThunk<obj,typ,&obj::mth>
#define OXTPropertyObjectArrayThunkImp(obj, mth, typ) (void(*)(OXTExecContext&,OXTObjectIndexPtr*,typ))OXTPropertyObjectArrayThunk<obj,typ,&obj::mth>
#define OXTPropertyObjectListThunkImp(obj, mth, count, typ) (void(*)(OXTExecContext&,OXTObjectPtr*,count,typ))OXTPropertyObjectListThunk<obj,typ,count,&obj::mth>
#define OXTPropertyObjectChunkThunkImp(obj, mth, typ) (void(*)(OXTExecContext&,OXTObjectChunkPtr*,typ))OXTPropertyObjectChunkThunk<obj,typ,&obj::mth>
#define OXTPropertyObjectChunkListThunkImp(obj, mth, count, typ) (void(*)(OXTExecContext&,OXTObjectChunkPtr*,count,typ))OXTPropertyObjectChunkListThunk<obj,typ,count,&obj::mth>
#define OXTPropertyObjectChunkMixedThunkImp(obj, mth, mixed, typ) (void(*)(OXTExecContext&,OXTObjectChunkPtr*,mixed,typ))OXTPropertyObjectChunkMixedThunk<obj,typ,mixed,&obj::mth>
#define OXTPropertyObjectChunkMixedListThunkImp(obj, mth, mixed, count, typ) (void(*)(OXTExecContext&,OXTObjectChunkPtr*,mixed,count,typ))OXTPropertyObjectChunkMixedListThunk<obj,typ,count,mixed,&obj::mth>

#define OXTPropertyObjectChunkMixedArrayThunkImp(obj, mth, mixed, typ) (void(*)(OXTExecContext&,OXTObjectChunkIndexPtr*,mixed,typ))OXTPropertyObjectChunkMixedArrayThunk<obj,typ,mixed,&obj::mth>
#define OXTPropertyObjectChunkArrayThunkImp(obj, mth, typ) (void(*)(OXTExecContext&,OXTObjectChunkIndexPtr*,typ))OXTPropertyObjectChunkArrayThunk<obj,typ,&obj::mth>

#define OXTPropertyObjectThunkGetAny(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTValueRef&)
#define OXTPropertyObjectThunkGetBool(obj, mth) OXTPropertyObjectThunkImp(obj, mth, bool&)
#define OXTPropertyObjectThunkGetOptionalBool(obj, mth) OXTPropertyObjectThunkImp(obj, mth, bool*&)
#define OXTPropertyObjectThunkGetInt16(obj, mth) OXTPropertyObjectThunkImp(obj, mth, integer_t&)
#define OXTPropertyObjectThunkGetInt32(obj, mth) OXTPropertyObjectThunkImp(obj, mth, integer_t&)
#define OXTPropertyObjectThunkGetInt32X4(obj, mth) OXTPropertyObjectThunkImp(obj, mth, integer_t*)
#define OXTPropertyObjectThunkGetUInt16(obj, mth) OXTPropertyObjectThunkImp(obj, mth, uinteger_t&)
#define OXTPropertyObjectThunkGetUInt32(obj, mth) OXTPropertyObjectThunkImp(obj, mth, uinteger_t&)
#define OXTPropertyObjectThunkGetOptionalInt16(obj, mth) OXTPropertyObjectThunkImp(obj, mth, integer_t*&)
#define OXTPropertyObjectThunkGetOptionalUInt16(obj, mth) OXTPropertyObjectThunkImp(obj, mth, uinteger_t*&)
#define OXTPropertyObjectThunkGetOptionalUInt32(obj, mth) OXTPropertyObjectThunkImp(obj, mth, uinteger_t*&)
#define OXTPropertyObjectThunkGetDouble(obj, mth) OXTPropertyObjectThunkImp(obj, mth, double&)
#define OXTPropertyObjectThunkGetOptionalDouble(obj, mth) OXTPropertyObjectThunkImp(obj, mth, double*&)
#define OXTPropertyObjectThunkGetString(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTStringRef&)
#define OXTPropertyObjectThunkGetBinaryString(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTDataRef&)
#define OXTPropertyObjectThunkGetOptionalString(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTStringRef&)
#define OXTPropertyObjectThunkGetRectangle(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTRectangle&)
#define OXTPropertyObjectThunkGetOptionalRectangle(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTRectangle*&)
#define OXTPropertyObjectThunkGetPoint(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTPoint&)
#define OXTPropertyObjectThunkGetCustomType(obj, mth, typ) OXTPropertyObjectThunkImp(obj, mth, typ&)
#define OXTPropertyObjectThunkGetEnumType(obj, mth) OXTPropertyObjectThunkImp(obj, mth, intenum_t&)
#define OXTPropertyObjectThunkGetSetType(obj, mth) OXTPropertyObjectThunkImp(obj, mth, intset_t&)
#define OXTPropertyObjectThunkGetOptionalCustomType(obj, mth, typ) OXTPropertyObjectThunkImp(obj, mth, typ*&)
#define OXTPropertyObjectThunkGetOptionalEnumType(obj, mth) OXTPropertyObjectThunkImp(obj, mth, intenum_t*&)
#define OXTPropertyObjectThunkGetArray(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTArrayRef&)
#define OXTPropertyObjectThunkGetName(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTNameRef&)
#define OXTPropertyObjectThunkGetColor(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTColor&)

#define OXTPropertyObjectListThunkGetLinesOfString(obj, mth) OXTPropertyObjectListThunkImp(obj, mth, uindex_t&, OXTStringRef*&)
#define OXTPropertyObjectListThunkGetLinesOfLooseUInt(obj, mth) OXTPropertyObjectListThunkImp(obj, mth, uindex_t&, uinteger_t*&)
#define OXTPropertyObjectListThunkGetLinesOfPoint(obj, mth) OXTPropertyObjectListThunkImp(obj, mth, uindex_t&, OXTPoint*&)
#define OXTPropertyObjectListThunkGetItemsOfLooseUInt(obj, mth) OXTPropertyObjectListThunkImp(obj, mth, uindex_t&, uinteger_t*&)
#define OXTPropertyObjectListThunkGetItemsOfString(obj, mth) OXTPropertyObjectListThunkImp(obj, mth, uindex_t&, OXTStringRef*&)

#define OXTPropertyObjectListThunkGetLegacyPoints(obj, mth) OXTPropertyObjectListThunkImp(obj, mth, uindex_t&, OXTPoint*&)

#define OXTPropertyObjectThunkSetAny(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTValueRef)
#define OXTPropertyObjectThunkSetBool(obj, mth) OXTPropertyObjectThunkImp(obj, mth, bool)
#define OXTPropertyObjectThunkSetOptionalBool(obj, mth) OXTPropertyObjectThunkImp(obj, mth, bool*)
#define OXTPropertyObjectThunkSetInt16(obj, mth) OXTPropertyObjectThunkImp(obj, mth, integer_t)
#define OXTPropertyObjectThunkSetInt32(obj, mth) OXTPropertyObjectThunkImp(obj, mth, integer_t)
#define OXTPropertyObjectThunkSetInt32X4(obj, mth) OXTPropertyObjectThunkImp(obj, mth, integer_t*)
#define OXTPropertyObjectThunkSetUInt16(obj, mth) OXTPropertyObjectThunkImp(obj, mth, uinteger_t)
#define OXTPropertyObjectThunkSetUInt32(obj, mth) OXTPropertyObjectThunkImp(obj, mth, uinteger_t)
#define OXTPropertyObjectThunkSetOptionalInt16(obj, mth) OXTPropertyObjectThunkImp(obj, mth, integer_t*)
#define OXTPropertyObjectThunkSetOptionalUInt16(obj, mth) OXTPropertyObjectThunkImp(obj, mth, uinteger_t*)
#define OXTPropertyObjectThunkSetOptionalUInt32(obj, mth) OXTPropertyObjectThunkImp(obj, mth, uinteger_t*)
#define OXTPropertyObjectThunkSetDouble(obj, mth) OXTPropertyObjectThunkImp(obj, mth, double)
#define OXTPropertyObjectThunkSetOptionalDouble(obj, mth) OXTPropertyObjectThunkImp(obj, mth, double*)
#define OXTPropertyObjectThunkSetString(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTStringRef)
#define OXTPropertyObjectThunkSetBinaryString(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTDataRef)
#define OXTPropertyObjectThunkSetOptionalString(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTStringRef)
#define OXTPropertyObjectThunkSetRectangle(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTRectangle)
#define OXTPropertyObjectThunkSetOptionalRectangle(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTRectangle*)
#define OXTPropertyObjectThunkSetPoint(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTPoint)
#define OXTPropertyObjectThunkSetCustomType(obj, mth, typ) OXTPropertyObjectThunkImp(obj, mth, const typ&)
#define OXTPropertyObjectThunkSetEnumType(obj, mth) OXTPropertyObjectThunkImp(obj, mth, intenum_t)
#define OXTPropertyObjectThunkSetSetType(obj, mth) OXTPropertyObjectThunkImp(obj, mth, intset_t)
#define OXTPropertyObjectThunkSetOptionalCustomType(obj, mth, typ) OXTPropertyObjectThunkImp(obj, mth, const typ*&)
#define OXTPropertyObjectThunkSetOptionalEnumType(obj, mth) OXTPropertyObjectThunkImp(obj, mth, intenum_t*)
#define OXTPropertyObjectThunkSetArray(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTArrayRef)
#define OXTPropertyObjectThunkSetName(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTNameRef)
#define OXTPropertyObjectThunkSetColor(obj, mth) OXTPropertyObjectThunkImp(obj, mth, OXTColor)

#define OXTPropertyObjectListThunkSetLinesOfString(obj, mth) OXTPropertyObjectListThunkImp(obj, mth, uindex_t, OXTStringRef*)
#define OXTPropertyObjectListThunkSetLinesOfLooseUInt(obj, mth) OXTPropertyObjectListThunkImp(obj, mth, uindex_t, uinteger_t*)
#define OXTPropertyObjectListThunkSetLinesOfPoint(obj, mth) OXTPropertyObjectListThunkImp(obj, mth, uindex_t, OXTPoint*)
#define OXTPropertyObjectListThunkSetItemsOfLooseUInt(obj, mth) OXTPropertyObjectListThunkImp(obj, mth, uindex_t, uinteger_t*)
#define OXTPropertyObjectListThunkSetItemsOfString(obj, mth), OXTPropertyObjectListThunkImp(obj, mth, uindex_t, OXTStringRef*)

#define OXTPropertyObjectListThunkSetLegacyPoints(obj, mth) OXTPropertyObjectListThunkImp(obj, mth, uindex_t, OXTPoint*)

#define OXTPropertyObjectPartThunkGetAny(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTValueRef&)
#define OXTPropertyObjectPartThunkGetBool(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, bool&)
#define OXTPropertyObjectPartThunkGetInt16(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, integer_t&)
#define OXTPropertyObjectPartThunkGetInt32(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, integer_t&)
#define OXTPropertyObjectPartThunkGetUInt16(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, uinteger_t&)
#define OXTPropertyObjectPartThunkGetUInt32(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, uinteger_t&)
#define OXTPropertyObjectPartThunkGetOptionalInt16(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, integer_t*&)
#define OXTPropertyObjectPartThunkGetOptionalUInt16(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, uinteger_t*&)
#define OXTPropertyObjectPartThunkGetOptionalUInt32(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, uinteger_t*&)
#define OXTPropertyObjectPartThunkGetDouble(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, double&)
#define OXTPropertyObjectPartThunkGetOptionalDouble(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, double*&)
#define OXTPropertyObjectPartThunkGetString(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTStringRef&)
#define OXTPropertyObjectPartThunkGetBinaryString(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTDataRef&)
#define OXTPropertyObjectPartThunkGetOptionalString(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTStringRef&)
#define OXTPropertyObjectPartThunkGetRectangle(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTRectangle&)
#define OXTPropertyObjectPartThunkGetOptionalRectangle(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTRectangle*&)
#define OXTPropertyObjectPartThunkGetPoint(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTPoint&)
#define OXTPropertyObjectPartThunkGetCustomType(obj, mth, typ) OXTPropertyObjectPartThunkImp(obj, mth, typ&)
#define OXTPropertyObjectPartThunkGetEnumType(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, intenum_t&)
#define OXTPropertyObjectPartThunkGetSetType(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, intset_t&)
#define OXTPropertyObjectPartThunkGetOptionalCustomType(obj, mth, typ) OXTPropertyObjectPartThunkImp(obj, mth, typ*&)
#define OXTPropertyObjectPartThunkGetOptionalEnumType(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, intenum_t*&)
#define OXTPropertyObjectPartThunkGetArray(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTArrayRef&)

#define OXTPropertyObjectPartThunkSetAny(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTValueRef)
#define OXTPropertyObjectPartThunkSetBool(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, bool)
#define OXTPropertyObjectPartThunkSetInt16(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, integer_t)
#define OXTPropertyObjectPartThunkSetInt32(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, integer_t)
#define OXTPropertyObjectPartThunkSetUInt16(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, uinteger_t)
#define OXTPropertyObjectPartThunkSetUInt32(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, uinteger_t)
#define OXTPropertyObjectPartThunkSetOptionalInt16(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, integer_t*)
#define OXTPropertyObjectPartThunkSetOptionalUInt16(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, uinteger_t*)
#define OXTPropertyObjectPartThunkSetOptionalUInt32(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, uinteger_t*)
#define OXTPropertyObjectPartThunkSetDouble(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, double)
#define OXTPropertyObjectPartThunkSetOptionalDouble(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, double*)
#define OXTPropertyObjectPartThunkSetString(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTStringRef)
#define OXTPropertyObjectPartThunkSetBinaryString(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTDataRef)
#define OXTPropertyObjectPartThunkSetOptionalString(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTStringRef)
#define OXTPropertyObjectPartThunkSetRectangle(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTRectangle)
#define OXTPropertyObjectPartThunkSetOptionalRectangle(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTRectangle*)
#define OXTPropertyObjectPartThunkSetPoint(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTPoint)
#define OXTPropertyObjectPartThunkSetCustomType(obj, mth, typ) OXTPropertyObjectPartThunkImp(obj, mth, const typ&)
#define OXTPropertyObjectPartThunkSetEnumType(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, intenum_t)
#define OXTPropertyObjectPartThunkSetSetType(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, intset_t)
#define OXTPropertyObjectPartThunkSetOptionalCustomType(obj, mth, typ) OXTPropertyObjectPartThunkImp(obj, mth, const typ*&)
#define OXTPropertyObjectPartThunkSetOptionalEnumType(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, intenum_t*)
#define OXTPropertyObjectPartThunkSetArray(obj, mth) OXTPropertyObjectPartThunkImp(obj, mth, OXTArrayRef)

#define OXTPropertyObjectArrayThunkGetAny(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, OXTValueRef&)
#define OXTPropertyObjectArrayThunkGetBool(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, bool&)
#define OXTPropertyObjectArrayThunkGetString(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, OXTStringRef&)
#define OXTPropertyObjectArrayThunkGetOptionalEnum(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, intenum_t*&)
#define OXTPropertyObjectArrayThunkGetOptionalColor(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, OXTColor*&)
#define OXTPropertyObjectArrayThunkGetOptionalUInt16(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, uinteger_t*&)

#define OXTPropertyObjectArrayThunkSetAny(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, OXTValueRef)
#define OXTPropertyObjectArrayThunkSetBool(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, bool)
#define OXTPropertyObjectArrayThunkSetString(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, OXTStringRef)
#define OXTPropertyObjectArrayThunkSetOptionalEnum(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, intenum_t*)
#define OXTPropertyObjectArrayThunkSetOptionalColor(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, OXTColor*)
#define OXTPropertyObjectArrayThunkSetOptionalUInt16(obj, mth) OXTPropertyObjectArrayThunkImp(obj, mth, uinteger_t*)

#define OXTPropertyObjectChunkThunkGetAny(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTValueRef&)
#define OXTPropertyObjectChunkThunkGetBool(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, bool&)
#define OXTPropertyObjectChunkThunkGetString(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTStringRef&)
#define OXTPropertyObjectChunkThunkGetBinaryString(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTDataRef&)
#define OXTPropertyObjectChunkThunkGetArray(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTArrayRef&)
#define OXTPropertyObjectChunkThunkGetUInt32(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, uinteger_t&)
#define OXTPropertyObjectChunkThunkGetInt32(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, integer_t&)
#define OXTPropertyObjectChunkThunkGetRectangle(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTRectangle&)
#define OXTPropertyObjectChunkThunkGetRectangle32(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTRectangle32&)
#define OXTPropertyObjectChunkThunkGetEnumType(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, intenum_t&)
#define OXTPropertyObjectChunkThunkGetCustomType(obj, mth, typ) OXTPropertyObjectChunkThunkImp(obj, mth, typ&)
#define OXTPropertyObjectChunkThunkGetOptionalEnumType(obj, mth, typ) OXTPropertyObjectChunkThunkImp(obj, mth, intenum_t*&)

#define OXTPropertyObjectChunkThunkSetAny(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTValueRef)
#define OXTPropertyObjectChunkThunkSetBool(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, bool)
#define OXTPropertyObjectChunkThunkSetString(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTStringRef)
#define OXTPropertyObjectChunkThunkSetBinaryString(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTDataRef)
#define OXTPropertyObjectChunkThunkSetArray(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTArrayRef)
#define OXTPropertyObjectChunkThunkSetUInt32(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, uinteger_t)
#define OXTPropertyObjectChunkThunkSetInt32(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, integer_t)
#define OXTPropertyObjectChunkThunkSetRectangle(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTRectangle)
#define OXTPropertyObjectChunkThunkSetRectangle32(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTRectangle32)
#define OXTPropertyObjectChunkThunkSetEnumType(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, intenum_t)
#define OXTPropertyObjectChunkThunkSetCustomType(obj, mth, typ) OXTPropertyObjectChunkThunkImp(obj, mth, const typ&)
#define OXTPropertyObjectChunkThunkSetOptionalEnumType(obj, mth, typ) OXTPropertyObjectChunkThunkImp(obj, mth, intenum_t*&)

#define OXTPropertyObjectChunkMixedThunkGetBool(obj, mth) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, bool&)
#define OXTPropertyObjectChunkMixedThunkGetEnumType(obj, mth) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, intenum_t&)
#define OXTPropertyObjectChunkMixedThunkGetCustomType(obj, mth, typ) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, typ&)
#define OXTPropertyObjectChunkMixedThunkGetInt16(obj, mth) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, integer_t&)
#define OXTPropertyObjectChunkMixedThunkGetUInt8(obj, mth) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, uinteger_t&)
#define OXTPropertyObjectChunkMixedThunkGetUInt16(obj, mth) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, uinteger_t&)
#define OXTPropertyObjectChunkMixedThunkGetOptionalBool(obj, mth) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, bool*&)
#define OXTPropertyObjectChunkMixedThunkGetOptionalInt16(obj, mth) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, integer_t*&)
#define OXTPropertyObjectChunkMixedThunkGetOptionalUInt8(obj, mth) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, uinteger_t*&)
#define OXTPropertyObjectChunkMixedThunkGetOptionalUInt16(obj, mth) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, uinteger_t*&)
#define OXTPropertyObjectChunkMixedThunkGetOptionalEnumType(obj, mth) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, intenum_t*&)
#define OXTPropertyObjectChunkMixedThunkGetOptionalString(obj, mth) OXTPropertyObjectChunkMixedThunkImp(obj, mth, bool&, OXTStringRef&)
#define OXTPropertyObjectChunkMixedListThunkGetItemsOfLooseUInt(obj, mth) OXTPropertyObjectChunkMixedListThunkImp(obj, mth, bool&, uindex_t&, uinteger_t*&)
#define OXTPropertyObjectChunkMixedListThunkGetItemsOfString(obj, mth), OXTPropertyObjectChunkMixedListThunkImp(obj, mth, bool&, uindex_t&, OXTStringRef*&)

#define OXTPropertyObjectChunkMixedThunkSetBool(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, bool)
#define OXTPropertyObjectChunkMixedThunkSetEnumType(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, intenum_t)
#define OXTPropertyObjectChunkMixedThunkSetCustomType(obj, mth, typ) OXTPropertyObjectChunkThunkImp(obj, mth, const typ&)
#define OXTPropertyObjectChunkMixedThunkSetInt16(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, integer_t)
#define OXTPropertyObjectChunkMixedThunkSetUInt8(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, uinteger_t)
#define OXTPropertyObjectChunkMixedThunkSetUInt16(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, uinteger_t)
#define OXTPropertyObjectChunkMixedThunkSetOptionalBool(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, bool*)
#define OXTPropertyObjectChunkMixedThunkSetOptionalInt16(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, integer_t*)
#define OXTPropertyObjectChunkMixedThunkSetOptionalUInt8(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, uinteger_t*)
#define OXTPropertyObjectChunkMixedThunkSetOptionalUInt16(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, uinteger_t*)
#define OXTPropertyObjectChunkMixedThunkSetOptionalEnumType(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, intenum_t*)
#define OXTPropertyObjectChunkMixedThunkSetOptionalString(obj, mth) OXTPropertyObjectChunkThunkImp(obj, mth, OXTStringRef)
#define OXTPropertyObjectChunkMixedListThunkSetItemsOfLooseUInt(obj, mth) OXTPropertyObjectChunkListThunkImp(obj, mth, uindex_t, uinteger_t*)
#define OXTPropertyObjectChunkMixedListThunkSetItemsOfString(obj, mth) OXTPropertyObjectChunkListThunkImp(obj, mth, uindex_t, OXTStringRef*)

#define OXTPropertyObjectChunkMixedArrayThunkGetOptionalBool(obj, mth) OXTPropertyObjectChunkMixedArrayThunkImp(obj, mth, bool&, bool*&)
#define OXTPropertyObjectChunkMixedArrayThunkGetBool(obj, mth) OXTPropertyObjectChunkMixedArrayThunkImp(obj, mth, bool&, bool&)
#define OXTPropertyObjectChunkMixedArrayThunkSetOptionalBool(obj, mth) OXTPropertyObjectChunkArrayThunkImp(obj, mth, bool*)

//////////

#define DEFINE_RW_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyThunkGet##type(OXT##module##Get##tag), (void *)OXTPropertyThunkSet##type(OXT##module##Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_SET_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyTypeSet, kOXT##type##TypeInfo, (void *)OXTPropertyThunkGetSetType(OXT##module##Get##tag), (void *)OXTPropertyThunkSetSetType(OXT##module##Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_ENUM_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyTypeEnum, kOXT##type##TypeInfo, (void *)OXTPropertyThunkGetEnumType(OXT##module##Get##tag), (void *)OXTPropertyThunkSetEnumType(OXT##module##Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_CUSTOM_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyTypeCustom, kOXT##type##TypeInfo, (void *)OXTPropertyThunkGetCustomType(OXT##module##Get##tag, OXT##type), (void *)OXTPropertyThunkSetCustomType(OXT##module##Set##tag, OXT##type), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_ARRAY_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyThunkArrayGet##type(OXT##module##Get##tag), (void *)OXTPropertyThunkArraySet##type(OXT##module##Set##tag), false, true, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyThunkGet##type(OXT##module##Get##tag), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_SET_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyTypeSet, kOXT##type##TypeInfo, (void *)OXTPropertyThunkGetSetType(OXT##module##Get##tag), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_ENUM_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyTypeEnum, kOXT##type##TypeInfo, (void *)OXTPropertyThunkGetEnumType(OXT##module##Get##tag), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_CUSTOM_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyTypeCustom, kOXT##type##TypeInfo, (void *)OXTPropertyThunkGetCustomType(OXT##module##Get##tag, OXT##type), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_NON_EFFECTIVE_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyThunkGet##type(OXT##module##Get##tag), (void *)OXTPropertyThunkSet##type(OXT##module##Set##tag), true, false, kOXTPropertyInfoChunkTypeNone },

// (To set the effective one is to set the property)
#define DEFINE_RW_EFFECTIVE_PROPERTY(prop, type, module, tag) \
{ prop, true, kOXTPropertyType##type, nil, (void *)OXTPropertyThunkGet##type(OXT##module##GetEffective##tag), (void *)OXTPropertyThunkSet##type(OXT##module##Set##tag), true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_ARRAY_PROPERTY(prop, type, module, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyThunkArrayGet##type(OXT##module##Get##tag), nil, false, true, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectThunkGet##type(obj, Get##tag), (void *)OXTPropertyObjectThunkSet##type(obj, Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectThunkGet##type(obj, Get##tag), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_NON_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectThunkGet##type(obj, Get##tag), (void *)OXTPropertyObjectThunkSet##type(obj, Set##tag), true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_NON_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectThunkGet##type(obj, Get##tag), nil, true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectThunkGet##type(obj, GetEffective##tag), (void *)OXTPropertyObjectThunkSet##type(obj, SetEffective##tag), true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectThunkGet##type(obj, GetEffective##tag), nil, true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_PART_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectPartThunkGet##type(obj, Get##tag), (void *)OXTPropertyObjectPartThunkSet##type(obj, Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_PART_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectPartThunkGet##type(obj, Get##tag), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_WO_OBJ_PART_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, nil, (void *)OXTPropertyObjectPartThunkSet##type(obj, Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_PART_NON_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectPartThunkGet##type(obj, Get##tag), (void *)OXTPropertyObjectPartThunkSet##type(obj, Set##tag), true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_PART_NON_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectPartThunkGet##type(obj, Get##tag), nil, true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_PART_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectPartThunkGet##type(obj, GetEffective##tag), (void *)OXTPropertyObjectPartThunkSet##type(obj, SetEffective##tag), true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_PART_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectPartThunkGet##type(obj, GetEffective##tag), nil, true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetCustomType(obj, Get##tag, OXT##type), (void *)OXTPropertyObjectThunkSetCustomType(obj, Set##tag, OXT##type), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetCustomType(obj, Get##tag, OXT##type), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_NON_EFFECTIVE_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetCustomType(obj, Get##tag, OXT##type), (void *)OXTPropertyObjectThunkSetCustomType(obj, Set##tag, OXT##type), true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_NON_EFFECTIVE_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetCustomType(obj, Get##tag, OXT##type), nil, true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_EFFECTIVE_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyTypeCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetCustomType(obj, GetEffective##tag, OXT##type), nil, true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_PART_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectPartThunkGetCustomType(obj, Get##tag, OXT##type), (void *)OXTPropertyObjectPartThunkSetCustomType(obj, Set##tag, OXT##type), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetEnumType(obj, Get##tag), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetEnumType(obj, Get##tag), (void *)OXTPropertyObjectThunkSetEnumType(obj, Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_PART_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectPartThunkGetEnumType(obj, Get##tag), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_OPTIONAL_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeOptionalEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetOptionalEnumType(obj, Get##tag), (void *)OXTPropertyObjectThunkSetOptionalEnumType(obj, Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_NON_EFFECTIVE_OPTIONAL_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeOptionalEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetOptionalEnumType(obj, Get##tag), (void *)OXTPropertyObjectThunkSetOptionalEnumType(obj, Set##tag), true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_NON_EFFECTIVE_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetEnumType(obj, Get##tag), (void *)OXTPropertyObjectThunkSetEnumType(obj, Set##tag), true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_EFFECTIVE_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyTypeEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetEnumType(obj, GetEffective##tag), nil, true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_UNAVAILABLE_OBJ_PROPERTY(prop) \
{ prop, false, kOXTPropertyTypeAny, nil, nil, nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_SET_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeSet, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetSetType(obj, Get##tag), (void *)OXTPropertyObjectThunkSetSetType(obj, Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_SET_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeSet, kOXT##type##TypeInfo, (void *)OXTPropertyObjectThunkGetSetType(obj, Get##tag), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_ARRAY_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectArrayThunkGet##type(obj, Get##tag), (void *)OXTPropertyObjectArrayThunkSet##type(obj, Set##tag), false, true, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_ARRAY_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectArrayThunkGet##type(obj, Get##tag), nil, false, true, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_LIST_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectListThunkGet##type(obj, Get##tag), (void *)OXTPropertyObjectListThunkSet##type(obj, Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_LIST_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectListThunkGet##type(obj, Get##tag), nil, false, false, kOXTPropertyInfoChunkTypeNone },


#define DEFINE_RO_OBJ_NON_EFFECTIVE_LIST_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectListThunkGet##type(obj, Get##tag), nil, true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_EFFECTIVE_LIST_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectListThunkGet##type(obj, GetEffective##tag), nil, true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_OBJ_NON_EFFECTIVE_LIST_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectListThunkGet##type(obj, Get##tag), (void *)OXTPropertyObjectListThunkSet##type(obj, Set##tag), true, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_WO_OBJ_CHUNK_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, nil, (void *)OXTPropertyObjectChunkThunkSet##type(obj, Set##tag##OfCharChunk), false, false, true },

#define DEFINE_RW_OBJ_NON_EFFECTIVE_MIXED_CHUNK_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedThunkGetOptional##type(obj, Get##tag##OfCharChunk), (void *)OXTPropertyObjectChunkMixedThunkSetOptional##type(obj, Set##tag##OfCharChunk), true, false, true },

#define DEFINE_RO_OBJ_EFFECTIVE_MIXED_CHUNK_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedThunkGetOptional##type(obj, GetEffective##tag##OfCharChunk), nil, true, false, true },

/////

#define DEFINE_RW_OBJ_CHAR_CHUNK_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectChunkThunkGet##type(obj, Get##tag##OfCharChunk), (void *)OXTPropertyObjectChunkThunkSet##type(obj, Set##tag##OfCharChunk), false, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RO_OBJ_CHAR_CHUNK_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectChunkThunkGet##type(obj, Get##tag##OfCharChunk), nil, false, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RW_OBJ_CHAR_CHUNK_NON_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectChunkThunkGet##type(obj, Get##tag##OfCharChunk), (void *)OXTPropertyObjectChunkThunkSet##type(obj, Set##tag##OfCharChunk), true, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RO_OBJ_CHAR_CHUNK_NON_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectChunkThunkGet##type(obj, Get##tag##OfCharChunk), nil, true, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RO_OBJ_CHAR_CHUNK_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectChunkThunkGet##type(obj, Get##tag##OfCharChunk), nil, true, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_WO_OBJ_CHAR_CHUNK_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, nil, (void *)OXTPropertyObjectChunkThunkSet##type(obj, Set##tag##OfCharChunk), false, false, kOXTPropertyInfoChunkTypeChar },

//

#define DEFINE_RW_OBJ_CHAR_CHUNK_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkThunkGetCustomType(obj, Get##tag##OfCharChunk, OXT##type), (void *)OXTPropertyObjectChunkThunkSetCustomType(obj, Set##tag##OfCharChunk, OXT##type), false, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RW_OBJ_CHAR_CHUNK_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkThunkGetEnumType(obj, Get##tag##OfCharChunk), (void *)OXTPropertyObjectChunkThunkSetEnumType(obj, Set##tag##OfCharChunk), false, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RO_OBJ_CHAR_CHUNK_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkThunkGetEnumType(obj, Get##tag##OfCharChunk), nil, false, false, kOXTPropertyInfoChunkTypeChar },

//

#define DEFINE_RW_OBJ_CHAR_CHUNK_MIXED_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedThunkGet##type(obj, Get##tag##OfCharChunk), (void *)OXTPropertyObjectChunkMixedThunkSet##type(obj, Set##tag##OfCharChunk), false, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RO_OBJ_CHAR_CHUNK_MIXED_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedThunkGet##type(obj, Get##tag##OfCharChunk), nil, false, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RW_OBJ_CHAR_CHUNK_NON_EFFECTIVE_MIXED_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedThunkGet##type(obj, Get##tag##OfCharChunk), (void *)OXTPropertyObjectChunkMixedThunkSet##type(obj, Set##tag##OfCharChunk), true, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RO_OBJ_CHAR_CHUNK_EFFECTIVE_MIXED_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedThunkGet##type(obj, GetEffective##tag##OfCharChunk), nil, true, false, kOXTPropertyInfoChunkTypeChar },

//

#define DEFINE_RW_OBJ_CHAR_CHUNK_NON_EFFECTIVE_MIXED_ARRAY_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedArrayThunkGet##type(obj, Get##tag##OfCharChunk), (void *)OXTPropertyObjectChunkMixedArrayThunkSet##type(obj, Set##tag##OfCharChunk), true, true, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RO_OBJ_CHAR_CHUNK_EFFECTIVE_MIXED_ARRAY_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedArrayThunkGet##type(obj, GetEffective##tag##OfCharChunk), nil, true, true, kOXTPropertyInfoChunkTypeChar },

//

#define DEFINE_RW_OBJ_CHAR_CHUNK_MIXED_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixedCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetCustomType(obj, Get##tag##OfCharChunk, OXT##type), (void *)OXTPropertyObjectChunkMixedThunkSetCustomType(obj, Set##tag##OfCharChunk, OXT##type), false, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RO_OBJ_CHAR_CHUNK_MIXED_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixedCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetCustomType(obj, Get##tag##OfCharChunk, OXT##type), nil, false, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RW_OBJ_CHAR_CHUNK_NON_EFFECTIVE_MIXED_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixedCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetCustomType(obj, Get##tag##OfCharChunk, OXT##type), (void *)OXTPropertyObjectChunkMixedThunkSetCustomType(obj, Set##tag##OfCharChunk, OXT##type), true, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RO_OBJ_CHAR_CHUNK_EFFECTIVE_MIXED_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyTypeMixedCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetCustomType(obj, GetEffective##tag##OfCharChunk, OXT##type), nil, true, false, kOXTPropertyInfoChunkTypeChar },

//

#define DEFINE_RW_OBJ_CHAR_CHUNK_MIXED_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixedEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetEnumType(obj, Get##tag##OfCharChunk), (void *)OXTPropertyObjectChunkMixedThunkSetEnumType(obj, Set##tag##OfCharChunk), false, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RO_OBJ_CHAR_CHUNK_MIXED_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixedEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetEnumType(obj, Get##tag##OfCharChunk), nil, false, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RW_OBJ_CHAR_CHUNK_NON_EFFECTIVE_MIXED_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixedEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetEnumType(obj, Get##tag##OfCharChunk), (void *)OXTPropertyObjectChunkMixedThunkSetEnumType(obj, Set##tag##OfCharChunk), true, false, kOXTPropertyInfoChunkTypeChar },

#define DEFINE_RO_OBJ_CHAR_CHUNK_EFFECTIVE_MIXED_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyTypeMixedEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetEnumType(obj, GetEffective##tag##OfCharChunk), nil, true, false, kOXTPropertyInfoChunkTypeChar },


/////

#define DEFINE_RW_OBJ_LINE_CHUNK_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectChunkThunkGet##type(obj, Get##tag##OfLineChunk), (void *)OXTPropertyObjectChunkThunkSet##type(obj, Set##tag##OfLineChunk), false, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RO_OBJ_LINE_CHUNK_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectChunkThunkGet##type(obj, Get##tag##OfLineChunk), nil, false, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RW_OBJ_LINE_CHUNK_NON_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectChunkThunkGet##type(obj, Get##tag##OfLineChunk), (void *)OXTPropertyObjectChunkThunkSet##type(obj, Set##tag##OfLineChunk), true, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RO_OBJ_LINE_CHUNK_NON_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectChunkThunkGet##type(obj, Get##tag##OfLineChunk), nil, true, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RO_OBJ_LINE_CHUNK_EFFECTIVE_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyType##type, nil, (void *)OXTPropertyObjectChunkThunkGet##type(obj, Get##tag##OfLineChunk), nil, true, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_WO_OBJ_LINE_CHUNK_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyType##type, nil, nil, (void *)OXTPropertyObjectChunkThunkSet##type(obj, Set##tag##OfLineChunk), false, false, kOXTPropertyInfoChunkTypeLine },

////

#define DEFINE_RW_OBJ_LINE_CHUNK_MIXED_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedThunkGet##type(obj, Get##tag##OfLineChunk), (void *)OXTPropertyObjectChunkMixedThunkSet##type(obj, Set##tag##OfLineChunk), false, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RW_OBJ_LINE_CHUNK_MIXED_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixedCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetCustomType(obj, Get##tag##OfLineChunk, OXT##type), (void *)OXTPropertyObjectChunkMixedThunkSetCustomType(obj, Set##tag##OfLineChunk, OXT##type), false, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RW_OBJ_LINE_CHUNK_NON_EFFECTIVE_MIXED_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixedCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetCustomType(obj, Get##tag##OfLineChunk, OXT##type), (void *)OXTPropertyObjectChunkMixedThunkSetCustomType(obj, Set##tag##OfLineChunk, OXT##type), true, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RO_OBJ_LINE_CHUNK_EFFECTIVE_MIXED_CUSTOM_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyTypeMixedCustom, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetCustomType(obj, GetEffective##tag##OfLineChunk, OXT##type), nil, true, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RW_OBJ_LINE_CHUNK_MIXED_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixedEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetEnumType(obj, Get##tag##OfLineChunk), (void *)OXTPropertyObjectChunkMixedThunkSetEnumType(obj, Set##tag##OfLineChunk), false, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RW_OBJ_LINE_CHUNK_NON_EFFECTIVE_MIXED_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedThunkGet##type(obj, Get##tag##OfLineChunk), (void *)OXTPropertyObjectChunkMixedThunkSet##type(obj, Set##tag##OfLineChunk), true, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RW_OBJ_LINE_CHUNK_NON_EFFECTIVE_MIXED_LIST_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedListThunkGet##type(obj, Get##tag##OfLineChunk), (void *)OXTPropertyObjectChunkMixedListThunkSet##type(obj, Set##tag##OfLineChunk), true, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RW_OBJ_LINE_CHUNK_NON_EFFECTIVE_MIXED_OPTIONAL_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, false, kOXTPropertyTypeMixedOptionalEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetOptionalEnumType(obj, Get##tag##OfLineChunk), (void *)OXTPropertyObjectChunkMixedThunkSetOptionalEnumType(obj, Set##tag##OfLineChunk), true, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RO_OBJ_LINE_CHUNK_EFFECTIVE_MIXED_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedThunkGet##type(obj, GetEffective##tag##OfLineChunk), nil, true, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RO_OBJ_LINE_CHUNK_EFFECTIVE_MIXED_ENUM_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyTypeMixedEnum, kOXT##type##TypeInfo, (void *)OXTPropertyObjectChunkMixedThunkGetEnumType(obj, GetEffective##tag##OfLineChunk), nil, true, false, kOXTPropertyInfoChunkTypeLine },

#define DEFINE_RO_OBJ_LINE_CHUNK_EFFECTIVE_MIXED_LIST_PROPERTY(prop, type, obj, tag) \
{ prop, true, kOXTPropertyTypeMixed##type, nil, (void *)OXTPropertyObjectChunkMixedListThunkGet##type(obj, GetEffective##tag##OfLineChunk), nil, true, false, kOXTPropertyInfoChunkTypeLine },

////

template<typename O, typename A, void (O::*Method)(OXTExecContext&, OXTNameRef, A)> inline void OXTPropertyObjectRecordPropThunk(OXTExecContext& ctxt, OXTObjectIndexPtr *obj, A arg)
{
    if (obj -> index == nil)
        (static_cast<O *>(obj -> object) ->*Method)(ctxt, kOXTEmptyName, arg);
    else
        (static_cast<O *>(obj -> object) ->*Method)(ctxt, obj -> index, arg);
}

template<typename O, typename A, void (O::*Method)(OXTExecContext&, OXTNameRef, A)> inline void OXTPropertyObjectRecordThunk(OXTExecContext& ctxt, OXTObjectPtr *obj, A arg)
{
    (static_cast<O *>(obj -> object) ->*Method)(ctxt, kOXTEmptyName, arg);
}

#define OXTPropertyObjectGetRecordPropThunkImp(obj, mth) (void(*)(OXTExecContext&,OXTObjectIndexPtr*,OXTExecValue&))OXTPropertyObjectRecordPropThunk<obj,OXTExecValue&, &obj::mth>
#define OXTPropertyObjectSetRecordPropThunkImp(obj,mth) (void(*)(OXTExecContext&,OXTObjectIndexPtr*,OXTExecValue))OXTPropertyObjectRecordPropThunk<obj,OXTExecValue, &obj::mth>
#define OXTPropertyObjectGetRecordThunkImp(obj, mth) (void(*)(OXTExecContext&,OXTObjectPtr*,OXTExecValue&))OXTPropertyObjectRecordThunk<obj,OXTExecValue&, &obj::mth>
#define OXTPropertyObjectSetRecordThunkImp(obj,mth) (void(*)(OXTExecContext&,OXTObjectPtr*,OXTExecValue))OXTPropertyObjectRecordThunk<obj,OXTExecValue, &obj::mth>

#define DEFINE_RW_OBJ_RECORD_PROPERTY(prop, obj, tag) \
{ prop, false, kOXTPropertyTypeRecord, nil, (void *)OXTPropertyObjectGetRecordPropThunkImp(obj, Get##tag##Property), (void *)OXTPropertyObjectSetRecordPropThunkImp(obj, Set##tag##Property), false, true, kOXTPropertyInfoChunkTypeNone }, { prop, false, kOXTPropertyTypeRecord, nil, (void *)OXTPropertyObjectGetRecordThunkImp(obj, Get##tag##Property), (void *)OXTPropertyObjectSetRecordThunkImp(obj, Set##tag##Property), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_OBJ_RECORD_PROPERTY(prop, obj, tag) \
{ prop, false, kOXTPropertyTypeRecord, nil, (void *)OXTPropertyObjectGetRecordPropThunkImp(obj, Get##tag##Property), nil, false, true, kOXTPropertyInfoChunkTypeNone }, { prop, false, kOXTPropertyTypeRecord, nil, (void *)OXTPropertyObjectGetRecordThunkImp(obj, Get##tag##Property), nil, false, false, kOXTPropertyInfoChunkTypeNone },

////////////////////////////////////////////////////////////////////////////////

void OXTExecFetchProperty(OXTExecContext& ctxt, const OXTPropertyInfo *prop, void *mark, OXTExecValue& r_value);
void OXTExecStoreProperty(OXTExecContext& ctxt, const OXTPropertyInfo *prop, void *mark, OXTExecValue p_value);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_PROPERTY__
