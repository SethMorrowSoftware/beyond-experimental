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

#include <jsobject.h>
#include <em-javascript.h>
#include <foundation.h>

////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF
OXTTypeInfoRef OXTJSObjectTypeInfo()
{
	return kOXTJSObjectTypeInfo;
}

////////////////////////////////////////////////////////////////////////////////

#if defined(__EMSCRIPTEN__)

extern "C" OXT_DLLEXPORT_DEF
bool OXTEmscriptenEvaluateJavaScriptWithArguments(OXTStringRef p_script, OXTProperListRef p_args, OXTValueRef &r_result)
{
	return OXTEmscriptenJSEvaluateScriptWithArguments(p_script, p_args, r_result);
}

extern "C" OXT_DLLEXPORT_DEF
bool OXTEmscriptenWrapJSEventHandler(OXTHandlerRef p_handler, OXTJSObjectRef &r_wrapper)
{
	return OXTEmscriptenJSWrapHandler(p_handler, r_wrapper);
}

#else // !defined(__EMSCRIPTEN__)

extern "C" OXT_DLLEXPORT_DEF
bool OXTEmscriptenEvaluateJavaScriptWithArguments(OXTStringRef p_script, OXTProperListRef p_args, OXTStringRef &r_result)
{
	return false;
}

extern "C" OXT_DLLEXPORT_DEF
bool OXTEmscriptenWrapJSEventHandler(OXTHandlerRef p_handler, OXTJSObjectRef &r_wrapper)
{
	return false;
}

#endif

////////////////////////////////////////////////////////////////////////////////////////////////////

extern "C" OXT_DLLEXPORT_DEF
void OXTEmscriptenPointerFromJSObject(OXTJSObjectRef p_object, void *&r_ptr)
{
	r_ptr = reinterpret_cast<void*>(p_object);
}

extern "C" OXT_DLLEXPORT_DEF
void OXTEmscriptenPointerToJSObject(void *p_ptr, OXTJSObjectRef &r_obj)
{
	// Out-params of type OXTValueRef should be retained
	r_obj = OXTValueRetain(reinterpret_cast<OXTJSObjectRef>(p_ptr));
}

////////////////////////////////////////////////////////////////////////////////////////////////////


extern "C"
bool com_livecode_emscripten_Initialize (void)
{
	if (!OXTJSCreateJSObjectTypeInfo())
		return false;
		
	return true;
}

extern "C"
void com_livecode_emscripten_Finalize (void)
{
}

////////////////////////////////////////////////////////////////

