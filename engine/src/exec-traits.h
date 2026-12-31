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

#ifndef __OXT_EXEC_TRAITS__
#define __OXT_EXEC_TRAITS__

// How a value of a C++ type becomes an OXTExecValue, for the templates of express.h
// and operator.h.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

template<typename T> struct OXTExecValueTraits
{
};

template<> struct OXTExecValueTraits<OXTValueRef>
{
    typedef OXTValueRef in_type;
    typedef OXTValueRef& out_type;
	
	static const OXTExecValueType type_enum = kOXTExecValueTypeValueRef;

    inline static void set(OXTExecValue& self, OXTValueRef p_value)
    {
        OXTExecTypeSetValueRef(self, p_value);
    }

    inline static void release(OXTValueRef& self) { OXTValueRelease(self); }
    inline static OXTValueRef retain(OXTValueRef& self) {	return OXTValueRetain(self); }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, OXTValueRef& r_value)
    {
        return ctxt . EvalExprAsValueRef(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<OXTBooleanRef>
{
    typedef OXTBooleanRef in_type;
    typedef OXTBooleanRef& out_type;
	
	static const OXTExecValueType type_enum = kOXTExecValueTypeBooleanRef;

    inline static void set(OXTExecValue& self, OXTBooleanRef p_value)
    {
        self . type = type_enum;
        self . booleanref_value = p_value;
    }

    inline static void release(OXTBooleanRef& self) { OXTValueRelease(self); }
    inline static OXTBooleanRef retain(OXTBooleanRef self) { return OXTValueRetain(self); }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, OXTBooleanRef& r_value)
    {
        return ctxt . EvalExprAsBooleanRef(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<OXTNameRef>
{
    typedef OXTNameRef in_type;
    typedef OXTNameRef& out_type;
	
	static const OXTExecValueType type_enum = kOXTExecValueTypeNameRef;

    inline static void set(OXTExecValue& self, OXTNameRef p_value)
    {
        self . type = type_enum;
        self . nameref_value = p_value;
    }

    inline static void release(OXTNameRef& self) { OXTValueRelease(self); }
    inline static OXTNameRef retain(OXTNameRef& self) { return OXTValueRetain(self); } 

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, OXTNameRef& r_value)
    {
        return ctxt . EvalExprAsNameRef(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<OXTDataRef>
{
    typedef OXTDataRef in_type;
    typedef OXTDataRef& out_type;
	
	static const OXTExecValueType type_enum = kOXTExecValueTypeDataRef;

    inline static void set(OXTExecValue& self, OXTDataRef p_value)
    {
        self . type = type_enum;
        self . dataref_value = p_value;
    }

    inline static void release(OXTDataRef& self) { OXTValueRelease(self); }
    inline static OXTDataRef retain(OXTDataRef& self) { return OXTValueRetain(self); }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, OXTDataRef& r_value)
    {
        return ctxt . EvalExprAsDataRef(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<OXTArrayRef>
{
    typedef OXTArrayRef in_type;
    typedef OXTArrayRef& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypeArrayRef;

    inline static void set(OXTExecValue& self, OXTArrayRef p_value)
    {
        self . type = type_enum;
        self . arrayref_value = p_value;
    }

    inline static void release(OXTArrayRef& self) { OXTValueRelease(self); }
    inline static OXTArrayRef retain(OXTArrayRef& self) { return OXTValueRetain(self); }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, OXTArrayRef& r_value)
    {
        return ctxt . EvalExprAsArrayRef(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<OXTNumberRef>
{
    typedef OXTNumberRef in_type;
    typedef OXTNumberRef& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypeNumberRef;

    inline static void set(OXTExecValue& self, OXTNumberRef p_value)
    {
        self . type = type_enum;
        self . numberref_value = p_value;
    }

    inline static void release(OXTNumberRef& self) { OXTValueRelease(self); }
    inline static OXTNumberRef retain(OXTNumberRef& self) { return OXTValueRetain(self); }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, OXTNumberRef& r_value)
    {
        return ctxt . EvalExprAsNumberRef(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<OXTStringRef>
{
    typedef OXTStringRef in_type;
    typedef OXTStringRef& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypeStringRef;

	inline static void set(OXTExecValue& self, OXTStringRef p_value)
    {
        self . type = type_enum;
        self . stringref_value = p_value;
    }

    inline static void release(OXTStringRef& self) { OXTValueRelease(self); }
    inline static OXTStringRef retain(OXTStringRef& self) { return OXTValueRetain(self); }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, OXTStringRef& r_value)
    {
        return ctxt . EvalExprAsStringRef(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<integer_t>
{
    typedef integer_t in_type;
    typedef integer_t& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypeInt;
	
    inline static void set(OXTExecValue& self, integer_t p_value)
    {
        self . type = type_enum;
        self . int_value = p_value;
    }

    inline static void release(integer_t& self){}
    inline static integer_t retain(integer_t& self) { return self; }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, integer_t& r_value)
    {
        return ctxt . EvalExprAsInt(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<uinteger_t>
{
    typedef uinteger_t in_type;
    typedef uinteger_t& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypeUInt;
	
    inline static void set(OXTExecValue& self, uinteger_t p_value)
    {
        self . type = type_enum;
        self . uint_value = p_value;
    }

    inline static void release(uinteger_t& self){}
    inline static uinteger_t retain(uinteger_t& self) { return self; }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, uinteger_t& r_value)
    {
        return ctxt . EvalExprAsUInt(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<bool>
{
    typedef bool in_type;
    typedef bool& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypeBool;
	
    inline static void set(OXTExecValue& self, bool p_value)
    {
        self . type = type_enum;
        self . bool_value = p_value;
    }

    inline static void release(bool& self){}
	inline static bool retain(bool& self) { return self; }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, bool& r_value)
    {
        return ctxt . EvalExprAsBool(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<double>
{
    typedef double in_type;
    typedef double& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypeDouble;

	inline static void set(OXTExecValue& self, double p_value)
    {
        self . type = type_enum;
        self . double_value = p_value;
    }

    inline static void release(double& self){}
    inline static double retain(double& self) { return self; }
    
    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, double& r_value)
    {
        return ctxt . EvalExprAsDouble(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<char_t>
{
    typedef char_t in_type;
    typedef char_t& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypeChar;

	inline static void set(OXTExecValue& self, char_t p_value)
    {
        self . type = type_enum;
        self . char_value = p_value;
    }

    inline static void release(char_t& self){}
	inline static char_t retain(char_t& self) { return self; }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, char_t& r_value)
    {
        return ctxt . EvalExprAsChar(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<OXTPoint>
{
    typedef OXTPoint in_type;
    typedef OXTPoint& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypePoint;

	inline static void set(OXTExecValue& self, OXTPoint p_value)
    {
        self . type = type_enum;
        self . point_value = p_value;
    }

    inline static void release(OXTPoint& self){}
    inline static OXTPoint retain(OXTPoint& self) { return self; }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, OXTPoint& r_value)
    {
        return ctxt . EvalExprAsPoint(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<OXTColor>
{
    typedef OXTColor in_type;
    typedef OXTColor& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypeColor;

	inline static void set(OXTExecValue& self, OXTColor p_value)
    {
        self . type = type_enum;
        self . color_value = p_value;
    }

    inline static void release(OXTColor& self){}
	inline static OXTColor retain(OXTColor& self) { return self; }


    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, OXTColor& r_value)
    {
        return ctxt . EvalExprAsColor(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<OXTRectangle>
{
    typedef OXTRectangle in_type;
    typedef OXTRectangle& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypeRectangle;

	inline static void set(OXTExecValue& self, OXTRectangle p_value)
    {
        self . type = type_enum;
        self . rectangle_value = p_value;
    }

    inline static void release(OXTRectangle& self){}
	inline static OXTRectangle retain(OXTRectangle& self) { return self; }

    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, OXTRectangle& r_value)
    {
        return ctxt . EvalExprAsRectangle(p_expr, p_error, r_value);
    }
};

template<> struct OXTExecValueTraits<float>
{
    typedef float in_type;
    typedef float& out_type;

	static const OXTExecValueType type_enum = kOXTExecValueTypeFloat;

	inline static void set(OXTExecValue& self, float p_value)
    {
        self . type = type_enum;
        self . float_value = p_value;
    }

    inline static void release(float& self){}
    inline static float retain(float& self) { return self; }


    inline static bool eval(OXTExecContext &ctxt, OXTExpression* p_expr, Exec_errors p_error, float& r_value)
    {
        double t_double;
        if (!ctxt . EvalExprAsDouble(p_expr, p_error, t_double))
            return false;
        r_value = (float)t_double;
        return true;
    }
};

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_TRAITS__
