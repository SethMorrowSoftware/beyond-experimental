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

#ifndef _MODULE_ENGINE_H_
#define _MODULE_ENGINE_H_

#include <foundation.h>

////////////////////////////////////////////////////////////////////////////////

typedef struct __OXTScriptObject *OXTScriptObjectRef;

extern "C"
{
    extern OXT_DLLEXPORT OXTTypeInfoRef kOXTEngineScriptObjectTypeInfo;

	extern OXT_DLLEXPORT OXTTypeInfoRef kOXTEngineScriptObjectDoesNotExistErrorTypeInfo;
	extern OXT_DLLEXPORT OXTTypeInfoRef kOXTEngineScriptObjectNoContextErrorTypeInfo;

    extern OXT_DLLEXPORT OXTArrayRef OXTEngineExecDescribeScriptOfScriptObject(OXTScriptObjectRef p_object, bool p_include_all = true);
    
    extern OXT_DLLEXPORT void OXTEngineRunloopBreakWait(void);
}

bool OXTEngineScriptObjectInitialize(void);
void OXTEngineScriptObjectFinalize(void);

bool OXTEngineScriptObjectCreate(OXTObject *p_object, uint32_t p_part_id, OXTScriptObjectRef& r_object);

// The object that it is, and which part of that. False, with an error, when that has been deleted
bool OXTEngineEvalObjectOfScriptObject(OXTScriptObjectRef p_object, OXTObject *&r_object, uint32_t &r_part_id);

// While a widget draws, its code may not ask an object of a stack for anything. (These count.) The
// last says whether it may now, and leaves an error if it may not
void OXTEngineScriptObjectPreventAccess(void);

void OXTEngineScriptObjectAllowAccess(void);

bool OXTEngineEnsureScriptObjectAccessIsAllowed(void);

bool OXTEngineThrowNoScriptContextError(void);

// The error of a script that such code ran, as an error of its own: the first of those that a text
// of a script has (p_parse_errors), or of those that running it left. Always false
bool OXTEngineThrowScriptError(OXTStringRef p_parse_errors = nil);

// The property with that name: one that the engine has, or a custom property. If it can't be had
// or set, there is an error after it, and the value is nil
OXTValueRef OXTEngineGetPropertyOfObject(OXTExecContext& ctxt, OXTStringRef p_property, OXTObject *p_object, uint32_t p_part_id);

void OXTEngineSetPropertyOfObject(OXTExecContext& ctxt, OXTStringRef p_property, OXTObject *p_object, uint32_t p_part_id, OXTValueRef p_value);

OXTObject* OXTEngineCurrentContextObject(void);

////////////////////////////////////////////////////////////////////////////////

#endif
