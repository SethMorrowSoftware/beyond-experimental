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

#ifndef __OXT_EXEC_NATIVECONTROL_PROPERTY__
#define __OXT_EXEC_NATIVECONTROL_PROPERTY__

// The same tables for the native controls of phones, and what these can be told to
// do.

#include "exec-property.h"

////////////////////////////////////////////////////////////////////////////////

class OXTNativeControl;
struct OXTNativeControlPtr
{
    OXTNativeControl *control;
};

template<typename C, typename A, void (C::*Method)(OXTExecContext&, A)> inline void OXTPropertyNativeControlThunk(OXTExecContext& ctxt, OXTNativeControlPtr* ctrl, A arg)
{
	(static_cast<C *>(ctrl -> control) ->* Method)(ctxt, arg);
}

#define OXTPropertyNativeControlThunkImp(ctrl, mth, typ) (void(*)(OXTExecContext&,OXTNativeControlPtr*,typ))OXTPropertyNativeControlThunk<ctrl,typ,&ctrl::mth>

#define OXTPropertyNativeControlThunkGetBool(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, bool&)
#define OXTPropertyNativeControlThunkGetInt16(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, integer_t&)
#define OXTPropertyNativeControlThunkGetInt32(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, integer_t&)
#define OXTPropertyNativeControlThunkGetInt32X2(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, integer_t*)
#define OXTPropertyNativeControlThunkGetInt32X4(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, integer_t*)
#define OXTPropertyNativeControlThunkGetUInt16(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, uinteger_t&)
#define OXTPropertyNativeControlThunkGetUInt32(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, uinteger_t&)
#define OXTPropertyNativeControlThunkGetDouble(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, double&)
#define OXTPropertyNativeControlThunkGetString(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, OXTStringRef&)
#define OXTPropertyNativeControlThunkGetOptionalString(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, OXTStringRef&)
#define OXTPropertyNativeControlThunkGetRectangle(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, OXTRectangle&)
#define OXTPropertyNativeControlThunkGetCustomType(ctrl, mth, typ) OXTPropertyNativeControlThunkImp(ctrl, mth, typ&)
#define OXTPropertyNativeControlThunkGetEnumType(ctrl, mth, typ) OXTPropertyNativeControlThunkImp(ctrl, mth, typ&)
#define OXTPropertyNativeControlThunkGetSetType(ctrl, mth, typ) OXTPropertyNativeControlThunkImp(ctrl, mth, typ&)

#define OXTPropertyNativeControlThunkSetBool(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, bool)
#define OXTPropertyNativeControlThunkSetInt16(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, integer_t)
#define OXTPropertyNativeControlThunkSetInt32(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, integer_t)
#define OXTPropertyNativeControlThunkSetInt32X2(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, integer_t*)
#define OXTPropertyNativeControlThunkSetInt32X4(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, integer_t*)
#define OXTPropertyNativeControlThunkSetUInt16(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, uinteger_t)
#define OXTPropertyNativeControlThunkSetUInt32(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, uinteger_t)
#define OXTPropertyNativeControlThunkSetDouble(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, double)
#define OXTPropertyNativeControlThunkSetString(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, OXTStringRef)
#define OXTPropertyNativeControlThunkSetOptionalString(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, OXTStringRef)
#define OXTPropertyNativeControlThunkSetRectangle(ctrl, mth) OXTPropertyNativeControlThunkImp(ctrl, mth, OXTRectangle)
#define OXTPropertyNativeControlThunkSetCustomType(ctrl, mth, typ) OXTPropertyNativeControlThunkImp(ctrl, mth, const typ&)
#define OXTPropertyNativeControlThunkSetEnumType(ctrl, mth, typ) OXTPropertyNativeControlThunkImp(ctrl, mth, typ)
#define OXTPropertyNativeControlThunkSetSetType(ctrl, mth, typ) OXTPropertyNativeControlThunkImp(ctrl, mth, typ)

#define DEFINE_RW_CTRL_PROPERTY(prop, type, ctrl, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyNativeControlThunkGet##type(ctrl, Get##tag), (void *)OXTPropertyNativeControlThunkSet##type(ctrl, Set##tag), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_CTRL_PROPERTY(prop, type, ctrl, tag) \
{ prop, false, kOXTPropertyType##type, nil, (void *)OXTPropertyNativeControlThunkGet##type(ctrl, Get##tag), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_CTRL_CUSTOM_PROPERTY(prop, type, ctrl, tag) \
{ prop, false, kOXTPropertyTypeCustom, kOXT##type##TypeInfo, (void *)OXTPropertyNativeControlThunkGetCustomType(ctrl, Get##tag, OXT##type), (void *)OXTPropertyNativeControlThunkSetCustomType(ctrl, Set##tag, OXT##type), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_CTRL_CUSTOM_PROPERTY(prop, type, ctrl, tag) \
{ prop, false, kOXTPropertyTypeCustom, kOXT##type##TypeInfo, (void *)OXTPropertyNativeControlThunkGetCustomType(ctrl, Get##tag, OXT##type), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_CTRL_ENUM_PROPERTY(prop, type, ctrl, tag) \
{ prop, false, kOXTPropertyTypeEnum, kOXT##type##TypeInfo, (void *)OXTPropertyNativeControlThunkGetEnumType(ctrl, Get##tag, OXT##type), nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_CTRL_ENUM_PROPERTY(prop, type, ctrl, tag) \
{ prop, false, kOXTPropertyTypeEnum, kOXT##type##TypeInfo, (void *)OXTPropertyNativeControlThunkGetEnumType(ctrl, Get##tag, OXT##type), (void *)OXTPropertyNativeControlThunkSetEnumType(ctrl, Set##tag, OXT##type), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_UNAVAILABLE_CTRL_PROPERTY(prop) \
{ prop, false, kOXTPropertyTypeAny, nil, nil, nil, false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RW_CTRL_SET_PROPERTY(prop, type, ctrl, tag) \
{ prop, false, kOXTPropertyTypeSet, kOXT##type##TypeInfo, (void *)OXTPropertyNativeControlThunkGetSetType(ctrl, Get##tag, OXT##type), (void *)OXTPropertyNativeControlThunkSetSetType(ctrl, Set##tag, OXT##type), false, false, kOXTPropertyInfoChunkTypeNone },

#define DEFINE_RO_CTRL_SET_PROPERTY(prop, type, ctrl, tag) \
{ prop, false, kOXTPropertyTypeSet, kOXT##type##TypeInfo, (void *)OXTPropertyNativeControlThunkGetSetType(ctrl, Get##tag, OXT##type), nil, false, false, kOXTPropertyInfoChunkTypeNone },

////////////////////////////////////////////////////////////////////////////////

template<typename C, typename X, typename Y, typename Z, void (C::*Method)(OXTExecContext&, X, Y, Z)> inline void OXTExecNativeControlThunk(OXTExecContext& ctxt, OXTNativeControlPtr* ctrl, X param1, Y param2, Z param3)
{
	(static_cast<C *>(ctrl -> control) ->* Method)(ctxt, param1, param2, param3);
}

template<typename C, typename X, typename Y, void (C::*Method)(OXTExecContext&, X, Y)> inline void OXTExecNativeControlThunk(OXTExecContext& ctxt, OXTNativeControlPtr* ctrl, X param1, Y param2)
{
	(static_cast<C *>(ctrl -> control) ->* Method)(ctxt, param1, param2);
}

template<typename C, typename X, void (C::*Method)(OXTExecContext&, X)> inline void OXTExecNativeControlThunk(OXTExecContext& ctxt, OXTNativeControlPtr* ctrl, X param1)
{
	(static_cast<C *>(ctrl -> control) ->* Method)(ctxt, param1);
}

template<typename C, void (C::*Method)(OXTExecContext&)> inline void OXTExecNativeControlThunk(OXTExecContext& ctxt, OXTNativeControlPtr* ctrl)
{
	(static_cast<C *>(ctrl -> control) ->* Method)(ctxt);
}

#define OXTExecNativeControlThunkExec(ctrl, mth) (void(*)(OXTExecContext&,OXTNativeControlPtr*))OXTExecNativeControlThunk<ctrl,&ctrl::mth>

#define OXTExecNativeControlUnaryThunkImp(ctrl, mth, typ) (void(*)(OXTExecContext&,OXTNativeControlPtr*,typ))OXTExecNativeControlThunk<ctrl,typ,&ctrl::mth>
#define OXTExecNativeControlThunkExecString(ctrl, mth) OXTExecNativeControlUnaryThunkImp(ctrl, mth, OXTStringRef)
#define OXTExecNativeControlThunkExecInt32(ctrl, mth) OXTExecNativeControlUnaryThunkImp(ctrl, mth, integer_t)
#define OXTExecNativeControlThunkExecOptionalInt32(ctrl, mth) OXTExecNativeControlUnaryThunkImp(ctrl, mth, integer_t*)

#define OXTExecNativeControlBinaryThunkImp(ctrl, mth, typ1, typ2) (void(*)(OXTExecContext&,OXTNativeControlPtr*,typ1,typ2))OXTExecNativeControlThunk<ctrl,typ1,typ2,&ctrl::mth>
#define OXTExecNativeControlThunkExecStringString(ctrl, mth) OXTExecNativeControlBinaryThunkImp(ctrl, mth, OXTStringRef, OXTStringRef)
#define OXTExecNativeControlThunkExecInt32Int32(ctrl, mth) OXTExecNativeControlBinaryThunkImp(ctrl, mth, integer_t, integer_t)

#define OXTExecNativeControlTernaryThunkImp(ctrl, mth, typ1, typ2, typ3) (void(*)(OXTExecContext&,OXTNativeControlPtr*,typ1,typ2,typ3))OXTExecNativeControlThunk<ctrl,typ1,typ2,typ3,&ctrl::mth>
#define OXTExecNativeControlThunkExecInt32OptionalInt32OptionalInt32(ctrl, mth) OXTExecNativeControlTernaryThunkImp(ctrl, mth, integer_t, integer_t*, integer_t*)

#define DEFINE_CTRL_EXEC_METHOD(act, actsig, ctrl, tag) \
{ false, (OXTNativeControlAction)kOXTNativeControlAction##act, (OXTNativeControlActionSignature)kOXTNativeControlActionSignature_##actsig, (void *)OXTExecNativeControlThunkExec(ctrl, Exec##tag) },

#define DEFINE_CTRL_EXEC_UNARY_METHOD(act, actsig, ctrl, param1, tag) \
{ false, (OXTNativeControlAction)kOXTNativeControlAction##act, (OXTNativeControlActionSignature)kOXTNativeControlActionSignature_##actsig, (void *)OXTExecNativeControlThunkExec##param1(ctrl, Exec##tag) },

#define DEFINE_CTRL_EXEC_BINARY_METHOD(act, actsig, ctrl, param1, param2, tag) \
{ false, (OXTNativeControlAction)kOXTNativeControlAction##act, (OXTNativeControlActionSignature)kOXTNativeControlActionSignature_##actsig, (void *)OXTExecNativeControlThunkExec##param1##param2(ctrl, Exec##tag) },

#define DEFINE_CTRL_EXEC_TERNARY_METHOD(act, actsig, ctrl, param1, param2, param3, tag) \
{ false, (OXTNativeControlAction)kOXTNativeControlAction##act, (OXTNativeControlActionSignature)kOXTNativeControlActionSignature_##actsig, (void *)OXTExecNativeControlThunkExec##param1##param2##param3(ctrl, Exec##tag) },

#define DEFINE_CTRL_WAITABLE_EXEC_METHOD(act, actsig, ctrl, tag) \
{ true, (OXTNativeControlAction)kOXTNativeControlAction##act, (OXTNativeControlActionSignature)kOXTNativeControlActionSignature_##actsig, (void *)OXTExecNativeControlThunkExec(ctrl, Exec##tag) },

#define DEFINE_CTRL_WAITABLE_EXEC_UNARY_METHOD(act, actsig, ctrl, param1, tag) \
{ true, (OXTNativeControlAction)kOXTNativeControlAction##act, (OXTNativeControlActionSignature)kOXTNativeControlActionSignature_##actsig, (void *)OXTExecNativeControlThunkExec##param1(ctrl, Exec##tag) },

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_NATIVECONTROL_PROPERTY__
