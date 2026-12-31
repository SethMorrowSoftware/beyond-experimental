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

#ifndef __OXT_EXEC_TYPES__
#define __OXT_EXEC_TYPES__

// The words that stand for a value in a script: one of several (an enum), any of
// several (a set), or what a property writes in a way of its own (a custom type).

#include "exec-value.h"

class OXTExecContext;

////////////////////////////////////////////////////////////////////////////////

enum OXTExecType
{
	/* A */ kOXTExecTypeAny,
	/* B */ kOXTExecTypeBoolean,
	/* N */ kOXTExecTypeNumber,
	/* S */ kOXTExecTypeString,
	/* M */ kOXTExecTypeName,
	/* R */ kOXTExecTypeArray,
	
	/* b */ kOXTExecTypeBool,
	/* i */ kOXTExecTypeInt,
	/* j */ kOXTExecTypeInt64,
	/* u */ kOXTExecTypeUInt,
	/* v */ kOXTExecTypeUInt64,
	/* f */ kOXTExecTypeFloat,
	/* d */ kOXTExecTypeDouble,
	/* c */ kOXTExecTypeNativeChar,
	
	/* X */ kOXTExecTypeLegacyColor,
	/* Y */ kOXTExecTypeLegacyPoint,
	/* Z */ kOXTExecTypeLegacyRectangle,
	
	/* E */ kOXTExecTypeEnum,
	/* T */ kOXTExecTypeSet,
	/* C */ kOXTExecTypeCustom,
};

struct OXTExecSetTypeElementInfo
{
	const char *tag;
	uindex_t bit;
};

struct OXTExecSetTypeInfo
{
	const char *name;
	uindex_t count;
	OXTExecSetTypeElementInfo *elements;
};

struct OXTExecEnumTypeElementInfo
{
	const char *tag;
	intenum_t value;
	bool read_only;
};

struct OXTExecEnumTypeInfo
{
	const char *name;
	uindex_t count;
	OXTExecEnumTypeElementInfo *elements;
};

void OXTExecParseSet(OXTExecContext& ctxt, OXTExecSetTypeInfo *p_info, OXTExecValue& x_value, intset_t& r_value);
void OXTExecParseEnum(OXTExecContext& ctxt, OXTExecEnumTypeInfo *p_info, OXTExecValue p_value, intenum_t& r_value);
void OXTExecFormatSet(OXTExecContext& ctxt, OXTExecSetTypeInfo *p_info, intset_t t_value, OXTExecValue& r_value);
void OXTExecFormatEnum(OXTExecContext& ctxt, OXTExecEnumTypeInfo *p_info, intenum_t p_value, OXTExecValue& r_value);

typedef void (*OXTExecCustomTypeParseProc)(OXTExecContext& ctxt, OXTStringRef input, void *r_output);
typedef void (*OXTExecCustomTypeFormatProc)(OXTExecContext& ctxt, const void *input, OXTStringRef& r_output);
typedef void (*OXTExecCustomTypeFreeProc)(OXTExecContext& ctxt, void *input);

struct OXTExecCustomTypeInfo
{
	const char *name;
	uindex_t size;
	void *parse;
	void *format;
	void *free;
};

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_TYPES__
