/* Copyright (C) 2018 LiveCode Ltd.
 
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

/*
 * Interface to JavaScript:
 *     Evaluating JS scripts.
 *     Referencing JS objects, properties & methods.
 *     Value type conversion.
 */

#include <em-javascript.h>

////////////////////////////////////////////////////////////////////////////////

// Implemented in JavaScript
extern "C" bool OXTEmscriptenSystemEvaluateJavaScriptWithArguments(OXTStringRef p_script, OXTProperListRef p_args, OXTValueRef *r_result);
extern "C" void OXTEmscriptenUtilReleaseObject(uintptr_t pObjectID);
extern "C" OXTJSObjectRef OXTEmscriptenSystemWrapHandler(OXTHandlerRef pHandler);

////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF
bool OXTEmscriptenJSEvaluateScriptWithArguments(OXTStringRef p_script, OXTProperListRef p_args, OXTValueRef &r_result)
{
	bool t_success = true;
	OXTAutoValueRef t_result;
	t_success = OXTEmscriptenSystemEvaluateJavaScriptWithArguments(p_script, p_args, &(&t_result));
	
	if (!t_success)
		return OXTErrorThrowGeneric((OXTStringRef)*t_result);
	
	r_result = t_result.Take();
	return true;
}

extern "C" OXT_DLLEXPORT_DEF
bool OXTEmscriptenJSEvaluateScript(OXTStringRef p_script, OXTValueRef &r_result)
{
	return OXTEmscriptenJSEvaluateScriptWithArguments(p_script, kOXTEmptyProperList, r_result);
}

////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF
bool OXTEmscriptenJSWrapHandler(OXTHandlerRef p_handler, OXTJSObjectRef &r_wrapper)
{
	bool t_success = true;
	OXTJSObjectRef t_wrapper;
	t_wrapper = OXTEmscriptenSystemWrapHandler(p_handler);
	if (t_wrapper == nil)
		return OXTErrorThrowGeneric(OXTSTR("Failed to wrap handler"));
	
	r_wrapper = t_wrapper;
	return true;
}

////////////////////////////////////////////////////////////////////////////////

// Callable from JavaScript
extern "C" OXT_DLLEXPORT_DEF
OXTJSObjectRef OXTEmscriptenJSObjectFromID(OXTJSObjectID p_id)
{
	OXTJSObjectRef t_obj;
	if (!OXTJSObjectCreate(p_id, OXTEmscriptenUtilReleaseObject, t_obj))
		return nil;
	
	return t_obj;
}

extern "C" OXT_DLLEXPORT_DEF
OXTJSObjectID OXTEmscriptenJSObjectGetID(OXTJSObjectRef p_obj)
{
	return OXTJSObjectGetID(p_obj);
}

extern "C" OXT_DLLEXPORT_DEF
bool OXTEmscriptenIsJSObject(OXTValueRef p_value)
{
	return OXTValueGetTypeInfo(p_value) == kOXTJSObjectTypeInfo;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTEmscriptenJSInitialize(void)
{
    return true;
}

void OXTEmscriptenJSFinalize(void)
{
}

////////////////////////////////////////////////////////////////////////////////
