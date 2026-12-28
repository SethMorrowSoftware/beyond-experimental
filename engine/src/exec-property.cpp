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
   Seth Morrow (2026), Mark Wieder (2026), Emily-Elizabeth Howard (2026) and
   Stam Kapetanakis (2026); its Git history and CHANGELOG.md say what
   changed. */

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "mcstring.h"
#include "util.h"

#include "field.h"

#include "exec-context.h"
#include "exec-property.h"
#include "exec-types.h"

// Getting and setting a property by its line in a table (exec-property.h): the value that a
// script has is made into the kind that the property's function takes, and back.

////////////////////////////////////////////////////////////////////////////////

template<typename Formatter, typename Element>
static bool MCPropertyFormatList(Formatter p_format,
                                 Element *p_list,
                                 uindex_t p_count,
                                 char_t p_delimiter,
                                 MCStringRef &r_string)
{
    if (p_count == 0)
        return MCStringCopy(kMCEmptyString, r_string);

    MCAutoListRef t_list;
    if (!MCListCreateMutable(p_delimiter, &t_list))
        return false;

	for (uindex_t i = 0; i < p_count; ++i)
	{
		MCAutoStringRef t_formatted;
		if (!p_format(p_list[i], &t_formatted))
			return false;
		if (!MCListAppend(*t_list, *t_formatted))
			return false;
	}

    return MCListCopyAsString(*t_list, r_string);
}

static bool MCPropertyFormatUIntList(uinteger_t *p_list, uindex_t p_count, char_t p_delimiter, MCStringRef& r_string)
{
    auto t_format =
        [](uinteger_t& x, MCStringRef& s) { return MCStringFormat(s, "%d", x); };
    return MCPropertyFormatList(t_format, p_list, p_count, p_delimiter, r_string);
}

static bool MCPropertyFormatDoubleList(double *p_list, uindex_t p_count, char_t p_delimiter, MCStringRef& r_string)
{
    auto t_format =
        [](double& x, MCStringRef& s) { return MCStringFormat(s, "%f", x); };
    return MCPropertyFormatList(t_format, p_list, p_count, p_delimiter, r_string);
}

static bool MCPropertyFormatStringList(MCStringRef *p_list, uindex_t p_count, char_t p_delimiter, MCStringRef& r_string)
{
    return MCPropertyFormatList(MCStringCopy, p_list, p_count, p_delimiter, r_string);
}

static bool MCPropertyFormatPointList(MCPoint *p_list, uindex_t p_count, char_t p_delimiter, MCStringRef& r_string)
{
	auto t_format = [](MCPoint& p, MCStringRef& s)
	{
		if  (p.x == MININT2 && p.y == MININT2)
		{
			s = MCValueRetain(kMCEmptyString);
			return s != nullptr;
		}
		else
			return MCStringFormat(s, "%d,%d", p.x, p.y);
	};
    return MCPropertyFormatList(t_format, p_list, p_count, p_delimiter, r_string);
}

static bool MCPropertyParseLooseUIntList(MCStringRef p_input, char_t p_delimiter, uindex_t& r_count, uinteger_t*& r_list)
{
    uindex_t t_length;
	t_length = MCStringGetLength(p_input);
    
    if (t_length == 0)
    {
        r_count = 0;
        r_list = nil;
        return true;
    }
    
	MCAutoArray<uinteger_t> t_list;
	
    bool t_success;
    t_success = true;
    
	uindex_t t_old_offset;
	t_old_offset = 0;
	uindex_t t_new_offset;
	t_new_offset = 0;
	
	while (t_success && t_old_offset <= t_length)
	{
		// PM-2015-10-13: [[ Bug 16203 ]] Replace any "empty" elements with 0 in the list, ignoring trailing delimiters
		if (!MCStringFirstIndexOfChar(p_input, p_delimiter, t_old_offset, kMCCompareExact, t_new_offset))
		{
			if (t_old_offset == t_length)
				break;
			t_new_offset = t_length;
		}
		
		if (t_new_offset == t_old_offset)
			t_success = t_list . Push(0);
		else
		{
			MCAutoStringRef t_uint_string;
			uinteger_t t_d;
        
			if (t_success)
				t_success = MCStringCopySubstring(p_input, MCRangeMakeMinMax(t_old_offset, t_new_offset), &t_uint_string);
			
			if (t_success)
				t_success = MCU_stoui4(*t_uint_string, t_d);
			
			if (t_success)
				t_success = t_list . Push(t_d);
		}
		
		t_old_offset = t_new_offset + 1;
	}
	
	if (t_success)
		t_list . Take(r_list, r_count);
	
	return t_success;
}

static bool MCPropertyParseLooseDoubleList(MCStringRef p_input, char_t p_delimiter, uindex_t& r_count, double*& r_list)
{
    uindex_t t_length;
	t_length = MCStringGetLength(p_input);
    
    if (t_length == 0)
    {
        r_count = 0;
        r_list = nil;
        return true;
    }
    
	MCAutoArray<double> t_list;
	
    bool t_success;
    t_success = true;
    
	uindex_t t_old_offset;
	t_old_offset = 0;
	uindex_t t_new_offset;
	t_new_offset = 0;
		
	while (t_success && t_old_offset <= t_length)
	{
		// PM-2015-10-13: [[ Bug 16203 ]] Replace any "empty" elements with 0.0 in the list, ignoring trailing delimiters
		if (!MCStringFirstIndexOfChar(p_input, p_delimiter, t_old_offset, kMCCompareExact, t_new_offset))
		{
			if (t_old_offset == t_length)
			break;
			t_new_offset = t_length;
		}

		if (t_new_offset == t_old_offset)
			t_success = t_list . Push(0.0);
		else
		{
			MCAutoStringRef t_double_string;
			double t_d;
			
            if (t_success)
                t_success = MCStringCopySubstring(p_input, MCRangeMakeMinMax(t_old_offset, t_new_offset), &t_double_string);
            
            if (t_success)
                t_success = MCTypeConvertStringToReal(*t_double_string, t_d);
            
            if (t_success)
                t_success = t_list . Push(t_d);
		}
		
		t_old_offset = t_new_offset + 1;
	}
	
	if (t_success)
		t_list . Take(r_list, r_count);
	
	return t_success;
}

static bool MCPropertyParseStringList(MCStringRef p_input, char_t p_delimiter, uindex_t& r_count, MCStringRef*& r_list)
{
    uindex_t t_length;
	t_length = MCStringGetLength(p_input);
    
    if (t_length == 0)
    {
        r_count = 0;
        r_list = nil;
        return true;
    }
    
	MCAutoArray<MCStringRef> t_list;
    
    bool t_success;
    t_success = true;
    
	uindex_t t_old_offset;
	t_old_offset = 0;
	uindex_t t_new_offset;
	t_new_offset = 0;
	
	while (t_success && t_old_offset <= t_length)
	{
		MCStringRef t_string;
		
		if (!MCStringFirstIndexOfChar(p_input, p_delimiter, t_old_offset, kMCCompareExact, t_new_offset))
			t_new_offset = t_length;
        
		if (t_success)
            t_success = MCStringCopySubstring(p_input, MCRangeMakeMinMax(t_old_offset, t_new_offset), t_string);
		
		if (t_success)
			t_success = t_list . Push(t_string);
		
		t_old_offset = t_new_offset + 1;
	}
	
	if (t_success)
		t_list . Take(r_list, r_count);
	
	return t_success;
}

static bool MCPropertyParsePointList(MCStringRef p_input, char_t p_delimiter, uindex_t& r_count, MCPoint*& r_list)
{
    uindex_t t_length;
	t_length = MCStringGetLength(p_input);
    
    if (t_length == 0)
    {
        r_count = 0;
        r_list = nil;
        return true;
    }
    
	MCAutoArray<MCPoint> t_list;
    
    bool t_success;
    t_success = true;
    
	uindex_t t_old_offset;
	t_old_offset = 0;
	uindex_t t_new_offset;
	t_new_offset = 0;
	
    // AL-2014-05-19: [[ Bug 12428 ]] Don't do the loop if the next offset is after the end of the string.
	while (t_success && t_old_offset < t_length)
	{
		MCAutoStringRef t_point_string;
        MCPoint t_point;
		
		if (!MCStringFirstIndexOfChar(p_input, p_delimiter, t_old_offset, kMCCompareExact, t_new_offset))
			t_new_offset = t_length;
		
        if (t_new_offset < t_old_offset)
            break;
        
        if (t_new_offset == t_old_offset)
        {
            // Special case: we have 2 times in a row the delimiter,
            // the next point is not link to the previous one - we add a
            // {MIN,MIN} point to ensure this information is passed to the property setter
            t_point.x = MININT2;
            t_point.y = MININT2;
        }
        else
        {
            if (t_success)
                t_success = MCStringCopySubstring(p_input, MCRangeMakeMinMax(t_old_offset, t_new_offset), &t_point_string);
            
            if (t_success)
                MCU_stoi2x2(*t_point_string, t_point . x, t_point . y);
        }
        
		if (t_success)
			t_success = t_list . Push(t_point);
		
		t_old_offset = t_new_offset + 1;
	}
	
	if (t_success)
		t_list . Take(r_list, r_count);
	
	return t_success;
}

void MCExecFetchProperty(MCExecContext& ctxt, const MCPropertyInfo *prop, void *mark, MCExecValue& r_value)
{
    MCAssert(prop -> getter != nil);
    
    switch(prop -> type)
    {
        case kMCPropertyTypeAny:
        {
            ((void(*)(MCExecContext&, void *, MCValueRef&))prop -> getter)(ctxt, mark, r_value . valueref_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeValueRef;
            }
        }
            break;
            
        case kMCPropertyTypeBool:
        {
            ((void(*)(MCExecContext&, void *, bool&))prop -> getter)(ctxt, mark, r_value . bool_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeBool;
            }
        }
            break;
            
        case kMCPropertyTypeInt16:
        case kMCPropertyTypeInt32:
        {
            ((void(*)(MCExecContext&, void *, integer_t&))prop -> getter)(ctxt, mark, r_value . int_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeInt;
            }
        }
            break;
            
        case kMCPropertyTypeUInt8:
        case kMCPropertyTypeUInt16:
        case kMCPropertyTypeUInt32:
        {
            ((void(*)(MCExecContext&, void *, uinteger_t&))prop -> getter)(ctxt, mark, r_value . uint_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeUInt;
            }
        }
            break;
            
        case kMCPropertyTypeDouble:
        {
            ((void(*)(MCExecContext&, void *, double&))prop -> getter)(ctxt, mark, r_value . double_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeDouble;
            }
        }
            break;
            
        case kMCPropertyTypeChar:
        {
            ((void(*)(MCExecContext&, void *, char_t&))prop -> getter)(ctxt, mark, r_value . char_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeChar;
            }
        }
            break;
            
        case kMCPropertyTypeString:
        {
            ((void(*)(MCExecContext&, void *, MCStringRef&))prop -> getter)(ctxt, mark, r_value . stringref_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeStringRef;
                if (r_value . stringref_value == nil)
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
            }
        }
            break;
            
        case kMCPropertyTypeBinaryString:
        {
            ((void(*)(MCExecContext&, void *, MCDataRef&))prop -> getter)(ctxt, mark, r_value . dataref_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeDataRef;
            }
        }
            break;
            
        case kMCPropertyTypeName:
        {
            ((void(*)(MCExecContext&, void *, MCNameRef&))prop->getter)(ctxt, mark, r_value . nameref_value);
            if (!ctxt.HasError())
            {
                r_value . type = kMCExecValueTypeNameRef;
            }
        }
        break;
            
        case kMCPropertyTypeColor:
        {
            ((void(*)(MCExecContext&, void *, MCColor&))prop -> getter)(ctxt, mark, r_value . color_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeColor;
            }
        }
            break;
            
        case kMCPropertyTypeRectangle:
        {
            ((void(*)(MCExecContext&, void *, MCRectangle&))prop -> getter)(ctxt, mark, r_value . rectangle_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeRectangle;
            }
        }
            break;
        
        case kMCPropertyTypeRectangle32:
        {
            MCRectangle32 t_value;
            ((void(*)(MCExecContext&, void *, MCRectangle32&))prop -> getter)(ctxt, mark, t_value);
            
            MCAutoStringRef t_string;
            if (!ctxt . HasError())
            {
                if (MCStringFormat(&t_string, "%d,%d,%d,%d", t_value.x, t_value.y, t_value.x + t_value.width, t_value.y + t_value.height))
                {
                    r_value . stringref_value = t_string.Take();
                    r_value . type = kMCExecValueTypeStringRef;
                }
                else
                {
                    ctxt.Throw();
                }
            }
        }
        break;
            
        case kMCPropertyTypePoint:
        {
            ((void(*)(MCExecContext&, void *, MCPoint&))prop -> getter)(ctxt, mark, r_value . point_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypePoint;
            }
        }
            break;
            
        case kMCPropertyTypeInt16X2:
        {
            integer_t t_value[2];
            ((void(*)(MCExecContext&, void *, integer_t[2]))prop -> getter)(ctxt, mark, t_value);
            
            MCAutoStringRef t_string;
            if (!ctxt . HasError())
            {
                MCStringFormat(&t_string, "%d,%d", t_value[0], t_value[1]);
                r_value . stringref_value = MCValueRetain(*t_string);
                r_value . type = kMCExecValueTypeStringRef;
            }
        }
            break;
            
        case kMCPropertyTypeInt16X4:
        case kMCPropertyTypeInt32X4:
        {
            integer_t t_value[4];
            ((void(*)(MCExecContext&, void *, integer_t[4]))prop -> getter)(ctxt, mark, t_value);
            
            MCAutoStringRef t_string;
            if (!ctxt . HasError())
            {
                MCStringFormat(&t_string, "%d,%d,%d,%d", t_value[0], t_value[1], t_value[2], t_value[3]);
                r_value . stringref_value = MCValueRetain(*t_string);
                r_value . type = kMCExecValueTypeStringRef;
            }
        }
            break;
            
        case kMCPropertyTypeArray:
        {
            MCAutoArrayRef t_value;
            ((void(*)(MCExecContext&, void *, MCArrayRef&))prop -> getter)(ctxt, mark, &t_value);
            if (!ctxt . HasError())
            {
                if (*t_value != nil)
                {
                    r_value . arrayref_value = MCValueRetain(*t_value);
                    r_value . type = kMCExecValueTypeArrayRef;
                }
                else
                {
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                    r_value . type = kMCExecValueTypeStringRef;
                }
            }
        }
            break;
            
        case kMCPropertyTypeEnum:
        {
            int t_value;
            ((void(*)(MCExecContext&, void *, int&))prop -> getter)(ctxt, mark, t_value);
            if (!ctxt . HasError())
            {
                MCExecEnumTypeInfo *t_enum_info;
                t_enum_info = (MCExecEnumTypeInfo *)(prop -> type_info);
                MCExecFormatEnum(ctxt, t_enum_info, t_value, r_value);
            }
        }
            break;
            
        case kMCPropertyTypeOptionalEnum:
        {
            int t_value;
            int *t_value_ptr;
            t_value_ptr = &t_value;
            ((void(*)(MCExecContext&, void *, int*&))prop -> getter)(ctxt, mark, t_value_ptr);
            if (!ctxt . HasError())
            {
                if (t_value_ptr == nil)
                {
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                    r_value . type = kMCExecValueTypeStringRef;
                }
                else
                {
                    MCExecEnumTypeInfo *t_enum_info;
                    t_enum_info = (MCExecEnumTypeInfo *)(prop -> type_info);
                    MCExecFormatEnum(ctxt, t_enum_info, t_value, r_value);
                }
            }
        }
            break;
            
        case kMCPropertyTypeSet:
        {
            unsigned int t_value;
            ((void(*)(MCExecContext&, void *, unsigned int&))prop -> getter)(ctxt, mark, t_value);
            if (!ctxt . HasError())
            {
                MCExecSetTypeInfo *t_seprop;
                t_seprop = (MCExecSetTypeInfo *)(prop -> type_info);
                MCExecFormatSet(ctxt, t_seprop, t_value, r_value);
            }
        }
            break;
            
        case kMCPropertyTypeCustom:
        {
            MCExecCustomTypeInfo *t_custom_info;
            t_custom_info = (MCExecCustomTypeInfo *)(prop -> type_info);
            
            MCAssert(t_custom_info -> size <= 64);
            
            char t_value[64];
            ((void(*)(MCExecContext&, void *, void *))prop -> getter)(ctxt, mark, t_value);
            if (!ctxt . HasError())
            {
                ((MCExecCustomTypeFormatProc)t_custom_info -> format)(ctxt, t_value, r_value . stringref_value);
                ((MCExecCustomTypeFreeProc)t_custom_info -> free)(ctxt, t_value);
                if (!ctxt . HasError())
                {
                    r_value . type = kMCExecValueTypeStringRef;
                }
            }
            
        }
            break;
            
        case kMCPropertyTypeOptionalBool:
        {
            bool t_value;
            bool *t_value_ptr;
            t_value_ptr = &t_value;
            ((void(*)(MCExecContext&, void *, bool*&))prop -> getter)(ctxt, mark, t_value_ptr);
            if (!ctxt . HasError())
            {
                if (t_value_ptr != nil)
                {
                    r_value . bool_value = t_value;
                    r_value . type = kMCExecValueTypeBool;
                }
                else
                {
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                    r_value . type = kMCExecValueTypeStringRef;
                }
            }
        }
            break;
            
        case kMCPropertyTypeOptionalInt16:
        {
            integer_t t_value;
            integer_t *t_value_ptr;
            t_value_ptr = &t_value;
            ((void(*)(MCExecContext&, void *, integer_t*&))prop -> getter)(ctxt, mark, t_value_ptr);
            if (!ctxt . HasError())
            {
                if (t_value_ptr != nil)
                {
                    r_value . int_value = t_value;
                    r_value . type = kMCExecValueTypeInt;
                }
                else
                {
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                    r_value . type = kMCExecValueTypeStringRef;
                }
            }
        }
            break;
            
        case kMCPropertyTypeOptionalUInt8:           
        case kMCPropertyTypeOptionalUInt16:
        case kMCPropertyTypeOptionalUInt32:
        {
            uinteger_t t_value;
            uinteger_t *t_value_ptr;
            t_value_ptr = &t_value;
            ((void(*)(MCExecContext&, void *, uinteger_t*&))prop -> getter)(ctxt, mark, t_value_ptr);
            if (!ctxt . HasError())
            {
                if (t_value_ptr != nil)
                {
                    r_value . uint_value = t_value;
                    r_value . type = kMCExecValueTypeUInt;
                }
                else
                {
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                    r_value . type = kMCExecValueTypeStringRef;
                }
            }
        }
            break;
            
		case kMCPropertyTypeOptionalDouble:
		{
			double t_value;
			double *t_value_ptr;
			t_value_ptr = &t_value;
			((void(*)(MCExecContext&, void *, double *&))prop -> getter)(ctxt, mark, t_value_ptr);
			if (!ctxt . HasError())
			{
				if (t_value_ptr != nil)
				{
					r_value . double_value = t_value;
					r_value . type = kMCExecValueTypeDouble;
				}
				else
				{
					r_value . stringref_value = MCValueRetain(kMCEmptyString);
					r_value . type = kMCExecValueTypeStringRef;
				}
			}

		}
			break;

        case kMCPropertyTypeOptionalString:
        {
            MCAutoStringRef t_value;
            ((void(*)(MCExecContext&, void *, MCStringRef&))prop -> getter)(ctxt, mark, &t_value);
            if (!ctxt . HasError())
            {
                if (*t_value != nil)
                    r_value . stringref_value = MCValueRetain(*t_value);
                else
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                
                r_value . type = kMCExecValueTypeStringRef;
            }
        }
            break;
            
        case kMCPropertyTypeOptionalPoint:
        {
            MCPoint t_value;
            MCPoint *t_value_ptr;
            t_value_ptr = &t_value;
            ((void(*)(MCExecContext&, void *, MCPoint*&))prop -> getter)(ctxt, mark, t_value_ptr);
            if (!ctxt . HasError())
            {
                if (t_value_ptr != nil)
                {
                    r_value . point_value = t_value;
                    r_value . type = kMCExecValueTypePoint;
                }
                else
                {
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                    r_value . type = kMCExecValueTypeStringRef;
                }
            }
        }
            break;
            
        case kMCPropertyTypeOptionalRectangle:
        {
            MCRectangle t_value;
            MCRectangle *t_value_ptr;
            t_value_ptr = &t_value;
            ((void(*)(MCExecContext&, void *, MCRectangle*&))prop -> getter)(ctxt, mark, t_value_ptr);
            if (!ctxt . HasError())
            {
                if (t_value_ptr != nil)
                {
                    r_value . rectangle_value = t_value;
                    r_value . type = kMCExecValueTypeRectangle;
                }
                else
                {
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                    r_value . type = kMCExecValueTypeStringRef;
                }
            }
        }
            break;
            
        case kMCPropertyTypeOptionalColor:
        {
            MCColor t_value;
            MCColor *t_value_ptr;
            t_value_ptr = &t_value;
            ((void(*)(MCExecContext&, void *, MCColor*&))prop -> getter)(ctxt, mark, t_value_ptr);
            if (!ctxt . HasError())
            {
                if (t_value_ptr != nil)
                {
                    r_value . color_value = t_value;
                    r_value . type = kMCExecValueTypeColor;
                }
                else
                {
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                    r_value . type = kMCExecValueTypeStringRef;
                }
            }
        }
            break;
            
        case kMCPropertyTypeLinesOfString:
        case kMCPropertyTypeItemsOfString:
        {
            MCStringRef* t_value = nil;
            uindex_t t_count = 0;
            ((void(*)(MCExecContext&, void *, uindex_t&, MCStringRef*&))prop -> getter)(ctxt, mark, t_count, t_value);
            if (!ctxt . HasError())
            {
                if (MCPropertyFormatStringList(t_value, t_count, '\n', r_value . stringref_value))
                {
                    r_value . type = kMCExecValueTypeStringRef;
                }
                for (uindex_t i = 0; i < t_count; ++i)
                    MCValueRelease(t_value[i]);
                if (t_count > 0)
                    MCMemoryDeleteArray(t_value);
            }
        }
            break;
            
        case kMCPropertyTypeLinesOfLooseUInt:
        case kMCPropertyTypeItemsOfLooseUInt:
        {
            uinteger_t* t_value;
            uindex_t t_count;
            // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
            t_count = 0;
            ((void(*)(MCExecContext&, void *, uindex_t&, uinteger_t*&))prop -> getter)(ctxt, mark, t_count, t_value);
            if (!ctxt . HasError())
            {
                char_t t_delimiter;
                t_delimiter = prop -> type == kMCPropertyTypeLinesOfLooseUInt ? '\n' : ',';
                if (MCPropertyFormatUIntList(t_value, t_count, t_delimiter, r_value . stringref_value))
                {
                    r_value . type = kMCExecValueTypeStringRef;
                }
                if (t_count > 0)
                    MCMemoryDeleteArray(t_value);
            }
        }
            break;
            
        case kMCPropertyTypeLinesOfLooseDouble:
        {
            double* t_value;
            uindex_t t_count;
            // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
            t_count = 0;
            ((void(*)(MCExecContext&, void *, uindex_t&, double*&))prop -> getter)(ctxt, mark, t_count, t_value);
            if (!ctxt . HasError())
            {
                char_t t_delimiter;
                t_delimiter = prop -> type == kMCPropertyTypeLinesOfLooseDouble ? '\n' : ',';
                if (MCPropertyFormatDoubleList(t_value, t_count, t_delimiter, r_value . stringref_value))
                {
                    r_value . type = kMCExecValueTypeStringRef;
                }
                if (t_count > 0)
                    MCMemoryDeleteArray(t_value);
            }
        }
            break;
            
        case kMCPropertyTypeLinesOfPoint:
        case kMCPropertyTypeLegacyPoints:
        {
            MCPoint* t_value;
            uindex_t t_count;
            // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
            t_count = 0;
            ((void(*)(MCExecContext&, void *, uindex_t&, MCPoint*&))prop -> getter)(ctxt, mark, t_count, t_value);
            if (!ctxt . HasError())
            {
                if (MCPropertyFormatPointList(t_value, t_count, '\n', r_value . stringref_value))
                {
                    r_value . type = kMCExecValueTypeStringRef;
                }
                if (t_count > 0)
                    MCMemoryDeleteArray(t_value);
            }
        }
            break;
            
        case kMCPropertyTypeMixedBool:
        {
            bool t_mixed;
            bool t_value;
            ((void(*)(MCExecContext&, void *, bool&, bool&))prop -> getter)(ctxt, mark, t_mixed, t_value);
            if (!ctxt . HasError())
            {
                if (t_mixed)
                {
                    r_value . stringref_value = MCSTR(MCmixedstring);
                    r_value . type = kMCExecValueTypeStringRef;
                }
                else
                {
                    r_value . bool_value = t_value;
                    r_value . type = kMCExecValueTypeBool;
                }
            }
        }
            break;
            
        case kMCPropertyTypeMixedUInt8:            
        case kMCPropertyTypeMixedUInt16:
        case kMCPropertyTypeMixedUInt32:
        {
            bool t_mixed;
            uinteger_t t_value;
            ((void(*)(MCExecContext&, void *, bool&, uinteger_t&))prop -> getter)(ctxt, mark, t_mixed, t_value);
            if (!ctxt . HasError())
            {
                if (t_mixed)
                {
                    r_value . stringref_value = MCSTR(MCmixedstring);
                    r_value . type = kMCExecValueTypeStringRef;
                }
                else
                {
                    r_value . uint_value = t_value;
                    r_value . type = kMCExecValueTypeUInt;
                }
            }
        }
            break;
		
		// PM-2016-05-18: [[ Bug 17666 ]] Handle case of kMCPropertyTypeMixedInt16
		case kMCPropertyTypeMixedInt16:
        {
            bool t_mixed;
            integer_t t_value;
            ((void(*)(MCExecContext&, void *, bool&, integer_t&))prop -> getter)(ctxt, mark, t_mixed, t_value);
            if (!ctxt . HasError())
            {
                if (t_mixed)
                {
                    r_value . stringref_value = MCSTR(MCmixedstring);
                    r_value . type = kMCExecValueTypeStringRef;
                }
                else
                {
                    r_value . int_value = t_value;
                    r_value . type = kMCExecValueTypeInt;
                }
            }
        }
            break;
        
        case kMCPropertyTypeMixedOptionalBool:
        {
            bool t_mixed;
            bool t_value;
            bool *t_value_ptr;
            t_value_ptr = &t_value;
            ((void(*)(MCExecContext&, void *, bool&, bool*&))prop -> getter)(ctxt, mark, t_mixed, t_value_ptr);
            if (!ctxt . HasError())
            {
                if (t_mixed)
                {
                    r_value . stringref_value = MCSTR(MCmixedstring);
                    r_value . type = kMCExecValueTypeStringRef;
                }
                else if (t_value_ptr != nil)
                {
                    r_value . bool_value = t_value;
                    r_value . type = kMCExecValueTypeBool;
                }
                else
                {
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                    r_value . type = kMCExecValueTypeStringRef;
                }
            }
        }
            break;
            
        case kMCPropertyTypeMixedOptionalInt16:
        case kMCPropertyTypeMixedOptionalInt32:
        {
            bool t_mixed;
            integer_t t_value;
            integer_t *t_value_ptr;
            t_value_ptr = &t_value;
            ((void(*)(MCExecContext&, void *, bool&, integer_t*&))prop -> getter)(ctxt, mark, t_mixed, t_value_ptr);
            if (!ctxt . HasError())
            {
                if (t_mixed)
                {
                    r_value . stringref_value = MCSTR(MCmixedstring);
                    r_value . type = kMCExecValueTypeStringRef;
                }
                else if (t_value_ptr != nil)
                {
                    r_value . int_value = t_value;
                    r_value . type = kMCExecValueTypeInt;
                }
                else
                {
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                    r_value . type = kMCExecValueTypeStringRef;
                }
            }
        }
            break;
            
        case kMCPropertyTypeMixedOptionalUInt8:
        case kMCPropertyTypeMixedOptionalUInt16:
        case kMCPropertyTypeMixedOptionalUInt32:
        {
            bool t_mixed;
            uinteger_t t_value;
            uinteger_t *t_value_ptr;
            t_value_ptr = &t_value;
            ((void(*)(MCExecContext&, void *, bool&, uinteger_t*&))prop -> getter)(ctxt, mark, t_mixed, t_value_ptr);
            if (!ctxt . HasError())
            {
                if (t_mixed)
                {
                    r_value . stringref_value = MCSTR(MCmixedstring);
                    r_value . type = kMCExecValueTypeStringRef;
                }
                else if (t_value_ptr != nil)
                {
                    r_value . uint_value = t_value;
                    r_value . type = kMCExecValueTypeUInt;
                }
                else
                {
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                    r_value . type = kMCExecValueTypeStringRef;
                }
            }
        }
            break;
            
        case kMCPropertyTypeMixedOptionalString:
        {
            MCAutoStringRef t_value;
            bool t_mixed;
            ((void(*)(MCExecContext&, void *, bool&, MCStringRef&))prop -> getter)(ctxt, mark, t_mixed, &t_value);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeStringRef;
                if (t_mixed)
                    r_value . stringref_value = MCSTR(MCmixedstring);
                else if (*t_value != nil)
                    r_value . stringref_value = MCValueRetain(*t_value);
                else
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
            }
            
        }
            break;
            
        case kMCPropertyTypeMixedCustom:
        {
            MCExecCustomTypeInfo *t_custom_info;
            t_custom_info = (MCExecCustomTypeInfo *)(prop -> type_info);
            
            MCAssert(t_custom_info -> size <= 64);
            
            char t_value[64];
            bool t_mixed;
            ((void(*)(MCExecContext&, void*, bool&, void*))prop -> getter)(ctxt, mark, t_mixed, t_value);
            
            if (!ctxt . HasError())
            {
                if (t_mixed)
                {
                    r_value . type = kMCExecValueTypeStringRef;
                    r_value . stringref_value = MCSTR(MCmixedstring);
                }
                else
                {
                    MCAutoStringRef t_value_ref;
                    ((MCExecCustomTypeFormatProc)t_custom_info -> format)(ctxt, t_value, &t_value_ref);
                    ((MCExecCustomTypeFreeProc)t_custom_info -> free)(ctxt, t_value);
                    if (!ctxt . HasError())
                    {
                        r_value . stringref_value = MCValueRetain(*t_value_ref);
                        r_value . type = kMCExecValueTypeStringRef;
                    }
                }
            }
        }
            break;
            
        case kMCPropertyTypeMixedEnum:
        {
            int t_value;
            bool t_mixed;
            ((void(*)(MCExecContext&, void *, bool&, int&))prop -> getter)(ctxt, mark, t_mixed, t_value);
            if (!ctxt . HasError())
            {
                if (t_mixed)
                {
                    r_value . type = kMCExecValueTypeStringRef;
                    r_value . stringref_value = MCSTR(MCmixedstring);
                }
                else
                {
                    MCExecEnumTypeInfo *t_enum_info;
                    t_enum_info = (MCExecEnumTypeInfo *)(prop -> type_info);
                    MCExecFormatEnum(ctxt, t_enum_info, t_value, r_value);
                }
            }
            
            break;
        }
            
        case kMCPropertyTypeMixedOptionalEnum:
        {
            int t_value;
            int *t_value_ptr;
            bool t_mixed;
            t_value_ptr = &t_value;
            ((void(*)(MCExecContext&, void *, bool&, int*&))prop -> getter)(ctxt, mark, t_mixed, t_value_ptr);
            if (!ctxt . HasError())
            {
                r_value . type = kMCExecValueTypeStringRef;
                if (t_mixed)
                    r_value . stringref_value = MCSTR(MCmixedstring);
                else if (t_value_ptr == nil)
                    r_value . stringref_value = MCValueRetain(kMCEmptyString);
                else
                {
                    MCExecEnumTypeInfo *t_enum_info;
                    t_enum_info = (MCExecEnumTypeInfo *)(prop -> type_info);
                    MCExecFormatEnum(ctxt, t_enum_info, t_value, r_value);
                }
            }
        }
            break;
        
        case kMCPropertyTypeMixedItemsOfString:
        {
            bool t_mixed;
            MCStringRef* t_value;
            uindex_t t_count;
            // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
            t_count = 0;
            ((void(*)(MCExecContext&, void *, bool&, uindex_t&, MCStringRef*&))prop -> getter)(ctxt, mark, t_mixed, t_count, t_value);
            if (!ctxt . HasError())
            {
                if (t_mixed)
                {
                    r_value . type = kMCExecValueTypeStringRef;
                    r_value . stringref_value = MCSTR(MCmixedstring);
                }
                else
                {
                    char_t t_delimiter;
                    t_delimiter = ',';
                    if (MCPropertyFormatStringList(t_value, t_count, t_delimiter, r_value . stringref_value))
                    {
                        r_value . type = kMCExecValueTypeStringRef;
                    }
                }
                for (uinteger_t i = 0; i < t_count; ++i)
                    MCValueRelease(t_value[i]);
                if (t_count > 0)
                    MCMemoryDeleteArray(t_value);
            }
        }
            break;
            
        case kMCPropertyTypeMixedLinesOfLooseUInt:
        case kMCPropertyTypeMixedItemsOfLooseUInt:
        {
            bool t_mixed;
            uinteger_t* t_value;
            uindex_t t_count;
            // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
            t_count = 0;
            ((void(*)(MCExecContext&, void *, bool&, uindex_t&, uinteger_t*&))prop -> getter)(ctxt, mark, t_mixed, t_count, t_value);
            if (!ctxt . HasError())
            {
                if (t_mixed)
                {
                    r_value . type = kMCExecValueTypeStringRef;
                    r_value . stringref_value = MCSTR(MCmixedstring);
                }
                else
                {
                    char_t t_delimiter;
                    t_delimiter = prop -> type == kMCPropertyTypeMixedLinesOfLooseUInt ? '\n' : ',';
                    if (MCPropertyFormatUIntList(t_value, t_count, t_delimiter, r_value . stringref_value))
                    {
                        r_value . type = kMCExecValueTypeStringRef;
                    }
                }
                // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
                if (t_count > 0)
                    MCMemoryDeleteArray(t_value);
            }
        }
            break;    
        
        case kMCPropertyTypeRecord:
        {
            ((void(*)(MCExecContext&, void *, MCExecValue&))prop -> getter)(ctxt, mark, r_value);
        }
            break;
         
        case kMCPropertyTypeProperItemsOfString:
        case kMCPropertyTypeProperLinesOfString:
        {
            MCAutoProperListRef t_proper_list;
            ((void(*)(MCExecContext&, void *, MCProperListRef&))prop -> getter)(ctxt, mark, &t_proper_list);
            if (!ctxt . HasError())
            {
                MCListRef t_list;
                /* UNCHECKED */ MCListCreateMutable(prop -> type == kMCPropertyTypeProperLinesOfString ? '\n' : ',', t_list);
                uintptr_t t_iterator;
                t_iterator = 0;
                MCValueRef t_element;
                while(MCProperListIterate(*t_proper_list, t_iterator, t_element))
                    /* UNCHECKED */ MCListAppend(t_list, t_element);
                
                r_value . type = kMCExecValueTypeStringRef;
                /* UNCHECKED */ MCListCopyAsStringAndRelease(t_list, r_value . stringref_value);
            }
        }
        break;
            
        default:
            ctxt . Unimplemented();
            break;
    }
}

// OXT-Beyond: a part of MCExecStoreProperty, which is on the stack while a
//   handler runs that a property sends a message to, and had this rectangle and
//   a copy of it there for every property, whatever its type. (No property that
//   a script can set has this type now.)
static MC_NOT_DURING_CALLS void MCExecStoreRectangle32Property(MCExecContext& ctxt, const MCPropertyInfo *prop, void *mark, MCExecValue& x_value)
{
    int4 a, b, c, d;
    MCAutoStringRef t_value;
    MCExecTypeConvertAndReleaseAlways(ctxt, x_value . type, &x_value, kMCExecValueTypeStringRef, &(&t_value));
    if (!MCU_stoi4x4(*t_value, a, b, c, d))
        ctxt . LegacyThrow(EE_PROPERTY_NOTAINTQUAD);
    if (!ctxt . HasError())
    {
        MCRectangle32 t_rect;
        t_rect.x = a;
        t_rect.y = b;
        t_rect.width = c - a;
        t_rect.height = d - b;
        ((void(*)(MCExecContext&, void *, MCRectangle32))prop -> setter)(ctxt, mark, t_rect);
    }
}

void MCExecStoreProperty(MCExecContext& ctxt, const MCPropertyInfo *prop, void *mark, MCExecValue p_value)
{
    MCAssert(prop -> setter != nil);
    
    switch(prop -> type)
    {
        case kMCPropertyTypeAny:
        {
            MCAutoValueRef t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeValueRef, &(&t_value));
            ((void(*)(MCExecContext&, void *, MCValueRef))prop -> setter)(ctxt, mark, *t_value);
        }
            break;
            
        case kMCPropertyTypeMixedBool:
        case kMCPropertyTypeBool:
        {
            bool t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeBool, &t_value);
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, bool))prop -> setter)(ctxt, mark, t_value);
        }
            break;
            
        case kMCPropertyTypeMixedInt16:
        case kMCPropertyTypeInt16:
        {
            integer_t t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeInt, &t_value);
            // OXT-Beyond: this error comes first also for a value that is no
            //   number (here and for the four types like it below). t_value is
            //   not set then, and whether the script got it was decided by
            //   what was in memory there: by the compiler, on 64-bit Windows.
            if (ctxt . HasError() || t_value < -32768 || t_value > 32767)
                ctxt . LegacyThrow(EE_PROPERTY_NAN);
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, integer_t))prop -> setter)(ctxt, mark, t_value);
        }
            break;
            
        case kMCPropertyTypeInt32:
        {
            integer_t t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeInt, &t_value);
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, integer_t))prop -> setter)(ctxt, mark, t_value);
        }
            break;
         
        case kMCPropertyTypeMixedUInt16:
        case kMCPropertyTypeUInt16:
        {
            uinteger_t t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeUInt, &t_value);
            if (ctxt . HasError() || t_value > 65535)
                ctxt . LegacyThrow(EE_PROPERTY_NAN);
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, uinteger_t))prop -> setter)(ctxt, mark, t_value);
        }
            break;
            
        case kMCPropertyTypeUInt32:
        {
            uinteger_t t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeUInt, &t_value);
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, uinteger_t))prop -> setter)(ctxt, mark, t_value);
        }
            break;
            
        case kMCPropertyTypeDouble:
        {
            double t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeDouble, &t_value);
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, double))prop -> setter)(ctxt, mark, t_value);
        }
            break;
            
        case kMCPropertyTypeChar:
        {
            char_t t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeChar, &t_value);
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, char_t))prop -> setter)(ctxt, mark, t_value);
        }
            break;
            
        case kMCPropertyTypeString:
        {
            MCAutoStringRef t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeStringRef, &(&t_value));
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, MCStringRef))prop -> setter)(ctxt, mark, *t_value);
        }
            break;
            
        case kMCPropertyTypeBinaryString:
        {
            MCAutoDataRef t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeDataRef, &(&t_value));
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, MCDataRef))prop -> setter)(ctxt, mark, *t_value);
        }
            break;
            
        case kMCPropertyTypeName:
        {
            MCNewAutoNameRef t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeNameRef, &(&t_value));
            if (!ctxt.HasError())
                ((void(*)(MCExecContext&, void *, MCNameRef))prop->setter)(ctxt, mark, *t_value);
        }
            break;
            
        case kMCPropertyTypeColor:
        {
            MCColor t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeColor, &t_value);
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, MCColor))prop -> setter)(ctxt, mark, t_value);
        }
            break;
            
        case kMCPropertyTypeRectangle:
        {
            MCRectangle t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeRectangle, &t_value);
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, MCRectangle))prop -> setter)(ctxt, mark, t_value);
        }
            break;
            
        case kMCPropertyTypeRectangle32:
            MCExecStoreRectangle32Property(ctxt, prop, mark, p_value);
            break;
            
        case kMCPropertyTypePoint:
        {
            MCPoint t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypePoint, &t_value);
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, MCPoint))prop -> setter)(ctxt, mark, t_value);
        }
            break;
            
        case kMCPropertyTypeInt16X2:
        {
            int2 a, b;
            MCAutoStringRef t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeStringRef, &(&t_value));
            if (!MCU_stoi2x2(*t_value, a, b))
                ctxt . LegacyThrow(EE_PROPERTY_NOTAINTPAIR);
            if (!ctxt . HasError())
            {
                integer_t t_int_value[2];
                t_int_value[0] = a;
                t_int_value[1] = b;
                ((void(*)(MCExecContext&, void *, integer_t[2]))prop -> setter)(ctxt, mark, t_int_value);
            }
        }
            break;
            
        case kMCPropertyTypeInt16X4:
        {
            int2 a, b, c, d;
            MCAutoStringRef t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeStringRef, &(&t_value));
            if (!MCU_stoi2x4(*t_value, a, b, c, d))
                ctxt . LegacyThrow(EE_PROPERTY_NOTAINTQUAD);
            if (!ctxt . HasError())
            {
                integer_t t_int_value[4];
                t_int_value[0] = a;
                t_int_value[1] = b;
                t_int_value[2] = c;
                t_int_value[3] = d;
                ((void(*)(MCExecContext&, void *, integer_t[4]))prop -> setter)(ctxt, mark, t_int_value);
            }
        }
            break;
            
        case kMCPropertyTypeInt32X4:
        {
            int4 a, b, c, d;
            MCAutoStringRef t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeStringRef, &(&t_value));
            if (!MCU_stoi4x4(*t_value, a, b, c, d))
                ctxt . LegacyThrow(EE_PROPERTY_NOTAINTQUAD);
            if (!ctxt . HasError())
            {
                integer_t t_int_value[4];
                t_int_value[0] = a;
                t_int_value[1] = b;
                t_int_value[2] = c;
                t_int_value[3] = d;
                ((void(*)(MCExecContext&, void *, integer_t[4]))prop -> setter)(ctxt, mark, t_int_value);
            }
        }
            break;
            
        case kMCPropertyTypeArray:
        {
            MCAutoArrayRef t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeArrayRef, &(&t_value));
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, MCArrayRef))prop -> setter)(ctxt, mark, *t_value);
        }
            break;
            
        case kMCPropertyTypeMixedEnum:
        case kMCPropertyTypeEnum:
        {
            MCExecEnumTypeInfo *t_enum_info;
            t_enum_info = (MCExecEnumTypeInfo *)prop -> type_info;
            
            intenum_t t_value;
            MCExecParseEnum(ctxt, t_enum_info, p_value, t_value);
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, int))prop -> setter)(ctxt, mark, t_value);
        }
            break;
            
        case kMCPropertyTypeMixedOptionalEnum:
        case kMCPropertyTypeOptionalEnum:
        {
            MCExecEnumTypeInfo *t_enum_info;
            t_enum_info = (MCExecEnumTypeInfo *)prop -> type_info;

            intenum_t t_value;
            intenum_t* t_value_ptr;
            if (p_value . type == kMCExecValueTypeValueRef && MCValueIsEmpty(p_value . valueref_value))
                t_value_ptr = nil;
            else
            {
                t_value_ptr = &t_value;
                MCExecParseEnum(ctxt, t_enum_info, p_value, t_value);
            }
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, int*))prop -> setter)(ctxt, mark, t_value_ptr);
        }
            break;
            
        case kMCPropertyTypeSet:
        {
            MCExecSetTypeInfo *t_seprop;
            t_seprop = (MCExecSetTypeInfo *)(prop -> type_info);
            intset_t t_value;
            MCExecParseSet(ctxt, t_seprop, p_value, t_value);
            ((void(*)(MCExecContext&, void *, unsigned int))prop -> setter)(ctxt, mark, t_value);
        }
            break;
            
        case kMCPropertyTypeMixedCustom:
        case kMCPropertyTypeCustom:
        {
            MCExecCustomTypeInfo *t_custom_info;
            t_custom_info = (MCExecCustomTypeInfo *)(prop -> type_info);
            
            MCAssert(t_custom_info -> size <= 64);
            
            MCAutoStringRef t_input_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeStringRef, &(&t_input_value));
            
            char t_value[64];
            ((MCExecCustomTypeParseProc)t_custom_info -> parse)(ctxt, *t_input_value, t_value);
            if (!ctxt . HasError())
            {
                ((void(*)(MCExecContext&, void *, void *))prop -> setter)(ctxt, mark, t_value);
                ((MCExecCustomTypeFreeProc)t_custom_info -> free)(ctxt, t_value);
            }
        }
            break;
            
        case kMCPropertyTypeMixedOptionalBool:
        case kMCPropertyTypeOptionalBool:
        {
            bool t_value;
            bool *t_value_ptr;
            if (p_value . type == kMCExecValueTypeValueRef && MCValueIsEmpty(p_value . valueref_value))
                t_value_ptr = nil;
            else
            {
                t_value_ptr = &t_value;
                MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeBool, &t_value);
            }
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, bool*))prop -> setter)(ctxt, mark, t_value_ptr);
        }
            break;
            
        case kMCPropertyTypeMixedOptionalUInt8:
        case kMCPropertyTypeOptionalUInt8:
        {
            uinteger_t t_value;
            uinteger_t *t_value_ptr;
            if (p_value . type == kMCExecValueTypeValueRef && MCValueIsEmpty(p_value . valueref_value))
                t_value_ptr = nil;
            else
            {
                t_value_ptr = &t_value;
                MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeUInt, &t_value);
                if (ctxt . HasError() || t_value > 255)
                    ctxt . LegacyThrow(EE_PROPERTY_NAN);
            }
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, uinteger_t*))prop -> setter)(ctxt, mark, t_value_ptr);
        }
            break;
            
        case kMCPropertyTypeMixedOptionalInt16:
        case kMCPropertyTypeOptionalInt16:
        {
            integer_t t_value;
            integer_t *t_value_ptr;
            if (p_value . type == kMCExecValueTypeValueRef && MCValueIsEmpty(p_value . valueref_value))
                t_value_ptr = nil;
            else
            {
                t_value_ptr = &t_value;
                MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeInt, &t_value);
                if (ctxt . HasError() || t_value < -32768 || t_value > 32767)
                    ctxt . LegacyThrow(EE_PROPERTY_NAN);
            }
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, integer_t*))prop -> setter)(ctxt, mark, t_value_ptr);
        }
            break;
            
        case kMCPropertyTypeMixedOptionalUInt16:
        case kMCPropertyTypeOptionalUInt16:
        {
            uinteger_t t_value;
            uinteger_t *t_value_ptr;
            if (p_value . type == kMCExecValueTypeValueRef && MCValueIsEmpty(p_value . valueref_value))
                t_value_ptr = nil;
            else
            {
                t_value_ptr = &t_value;
                MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeUInt, &t_value);
                if (ctxt . HasError() || t_value > 65535)
                    ctxt . LegacyThrow(EE_PROPERTY_NAN);
            }
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, uinteger_t*))prop -> setter)(ctxt, mark, t_value_ptr);
        }
            break;
            
        case kMCPropertyTypeMixedOptionalUInt32:
        case kMCPropertyTypeOptionalUInt32:
        {
            uinteger_t t_value;
            uinteger_t *t_value_ptr;
            if (p_value . type == kMCExecValueTypeValueRef && MCValueIsEmpty(p_value . valueref_value))
                t_value_ptr = nil;
            else
            {
                t_value_ptr = &t_value;
                MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeUInt, &t_value);
            }
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, uinteger_t*))prop -> setter)(ctxt, mark, t_value_ptr);
        }
            break;
            
		case kMCPropertyTypeOptionalDouble:
		{
			double t_value;
			double *t_value_ptr;
			if (p_value . type == kMCExecValueTypeValueRef && MCValueIsEmpty(p_value . valueref_value))
				t_value_ptr = nil;
			else
			{
				t_value_ptr = &t_value;
				MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeDouble, &t_value);
			}

			if (!ctxt . HasError())
				((void(*)(MCExecContext&, void *, double*))prop -> setter)(ctxt, mark, t_value_ptr);
		}
			break;

        case kMCPropertyTypeMixedOptionalString:
        case kMCPropertyTypeOptionalString:
        {
            MCAutoStringRef t_value;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeStringRef, &(&t_value));
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, MCStringRef))prop -> setter)(ctxt, mark, *t_value);
        }
            break;
            
        case kMCPropertyTypeOptionalPoint:
        {
            MCPoint t_value;
            MCPoint *t_value_ptr;
            if (p_value . type == kMCExecValueTypeValueRef && MCValueIsEmpty(p_value . valueref_value))
                t_value_ptr = nil;
            else
            {
                t_value_ptr = &t_value;
                MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypePoint, &t_value);
            }
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, MCPoint*))prop -> setter)(ctxt, mark, t_value_ptr);
        }
            break;
            
        case kMCPropertyTypeOptionalRectangle:
        {
            MCRectangle t_value;
            MCRectangle *t_value_ptr;
            if (p_value . type == kMCExecValueTypeValueRef && MCValueIsEmpty(p_value . valueref_value))
                t_value_ptr = nil;
            else
            {
                t_value_ptr = &t_value;
                MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeRectangle, &t_value);
            }
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, MCRectangle*))prop -> setter)(ctxt, mark, t_value_ptr);
        }
            break;
            
        case kMCPropertyTypeOptionalColor:
        {
            MCColor t_value;
            MCColor *t_value_ptr;
            if (p_value . type == kMCExecValueTypeValueRef && MCValueIsEmpty(p_value . valueref_value))
                t_value_ptr = nil;
            else
            {
                t_value_ptr = &t_value;
                MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeColor, &t_value);
            }
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, MCColor*))prop -> setter)(ctxt, mark, t_value_ptr);
        }
            break;
            
        case kMCPropertyTypeMixedItemsOfString:
        case kMCPropertyTypeLinesOfString:
        case kMCPropertyTypeItemsOfString:
        {
            MCAutoStringRef t_input;
            MCStringRef *t_value;
            uindex_t t_count;
            // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
            t_count = 0;
            
            char_t t_delimiter;
            t_delimiter = prop -> type == kMCPropertyTypeLinesOfString ? '\n' : ',';
            
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeStringRef, &(&t_input));
            
            if (!MCPropertyParseStringList(*t_input, t_delimiter, t_count, t_value))
                ctxt . LegacyThrow(EE_PROPERTY_NAS);
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, uindex_t, MCStringRef*))prop -> setter)(ctxt, mark, t_count, t_value);
            
            for(uindex_t i = 0; i < t_count; i++)
                MCValueRelease(t_value[i]);
            // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
            if (t_count > 0)
                MCMemoryDeleteArray(t_value);
        }
            break;
                      
        case kMCPropertyTypeLinesOfLooseUInt:
        case kMCPropertyTypeItemsOfLooseUInt:
        // AL-2014-09-24: [[ Bug 13529 ]] Handle mixed items of uint case
        case kMCPropertyTypeMixedItemsOfLooseUInt:
        {
            MCAutoStringRef t_input;
            uinteger_t* t_value;
            uindex_t t_count;
            // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
            t_count = 0;
            
            char_t t_delimiter;
            t_delimiter = prop -> type == kMCPropertyTypeLinesOfLooseUInt ? '\n' : ',';
            
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeStringRef, &(&t_input));
            if (!MCPropertyParseLooseUIntList(*t_input, t_delimiter, t_count, t_value))
                ctxt . LegacyThrow(EE_PROPERTY_NAN);
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, uindex_t, uinteger_t*))prop -> setter)(ctxt, mark, t_count, t_value);
            
            // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
            if (t_count > 0)
                MCMemoryDeleteArray(t_value);
        }
            break;
            
        case kMCPropertyTypeLinesOfLooseDouble:
        {
            MCAutoStringRef t_input;
            double* t_value;
            uindex_t t_count;
            // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
            t_count = 0;
            
            char_t t_delimiter;
            t_delimiter = prop -> type == kMCPropertyTypeLinesOfLooseDouble ? '\n' : ',';
            
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeStringRef, &(&t_input));
            if (!MCPropertyParseLooseDoubleList(*t_input, t_delimiter, t_count, t_value))
                ctxt . LegacyThrow(EE_PROPERTY_NAN);
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, uindex_t, double*))prop -> setter)(ctxt, mark, t_count, t_value);
            
            // SN-2014-07-25: [[ Bug 12945 ]] Make sure not to deallocate un-allocated memory
            if (t_count > 0)
                MCMemoryDeleteArray(t_value);
        }
            break;
            
        case kMCPropertyTypeLinesOfPoint:
        {
            MCAutoStringRef t_input;
            MCPoint *t_value;
            uindex_t t_count = 0;
        
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeStringRef, &(&t_input));
            
            if (!MCPropertyParsePointList(*t_input, '\n', t_count, t_value))
                ctxt . LegacyThrow(EE_PROPERTY_NAS);
            
            if (!ctxt . HasError())
                ((void(*)(MCExecContext&, void *, uindex_t, MCPoint*))prop -> setter)(ctxt, mark, t_count, t_value);
            
            if (t_count > 0)
                MCMemoryDeleteArray(t_value);
        }
            break;
            
        case kMCPropertyTypeRecord:
        {
            ((void(*)(MCExecContext&, void *, MCExecValue))prop -> setter)(ctxt, mark, p_value);
        }
            break;
            
        case kMCPropertyTypeLegacyPoints:
        {
            MCAutoStringRef t_input;
            MCExecTypeConvertAndReleaseAlways(ctxt, p_value . type, &p_value, kMCExecValueTypeStringRef, &(&t_input));
            if (!ctxt . HasError())
            {
                MCPoint *t_value;
                uindex_t t_count;
                t_value = nil;
                t_count = 0;
                MCU_parsepoints(t_value, t_count, *t_input);
                
                ((void(*)(MCExecContext&, void *, uindex_t, MCPoint*))prop -> setter)(ctxt, mark, t_count, t_value);
                
                MCMemoryDeleteArray(t_value);
            }
        }
        break;
            
        default:
            ctxt . Unimplemented();
            break;
    }
}

////////////////////////////////////////////////////////////////////////////////

// SN-2014-09-02: [[ Bug 13314 ]] Resolving the chars of a field should also take in account the changes brought
// to the marked text (chiefly being chunk delimiters added).
void MCExecResolveCharsOfObject(MCExecContext& ctxt, MCObject *p_object, uint32_t p_part, const MCMarkedText& p_mark, int32_t& r_start, int32_t& r_finish)
{
    r_start = p_mark . start;
    r_finish = p_mark . finish;
    
    // MCMarkedText::changed is only accessed by Interface / Variable-setting function.
    // Putting the replacement of the field content should not interleave with another
    if (p_object -> gettype() == CT_FIELD && p_mark.changed != 0)
    {
        MCAutoStringRef t_mark_as_string;
        if (!ctxt . ConvertToString(p_mark . text, &t_mark_as_string))
            ctxt . Throw();
        else
        {
            // We only want to append the forced delimiters added, not to reset the whole field's string
            // which leads to a loss of all the blocks.
            MCAutoStringRef t_forced_delimiters;
            /* UNCHECKED */ MCStringCopySubstring(*t_mark_as_string, MCRangeMake(MCStringGetLength(*t_mark_as_string) - p_mark . changed, p_mark . changed), &t_forced_delimiters);
            
            // INT32_MAX is PARAGRAPH_MAX_LEN (asking settextindex to append to the field)
            static_cast<MCField *>(p_object) -> settextindex(p_part, INT32_MAX, INT32_MAX, *t_forced_delimiters, false);
        }
    }
    
    /*
    findex_t t_start = x_start;
    findex_t t_finish = x_finish;
    p_field -> resolvechars(p_part, t_start, t_finish, p_start, p_count);
    x_start = t_start;
    x_finish = t_finish; */
}
