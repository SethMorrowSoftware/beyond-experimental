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

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"


#include "exec.h"
#include "stack.h"
#include "object.h"
#include "variable.h"
#include "param.h"
#include "osspec.h"

void OXTS_deleteurl(OXTObject *p_target, OXTStringRef p_url)
// SJT-2014-09-10: [[ URLMessages ]] Send "deleteURL" messages on all platforms.
{
  // Should have been processed via the "deleteURL" message.
}

void OXTS_loadurl(OXTObject *p_target, OXTStringRef p_url, OXTNameRef p_message)
// SJT-2014-09-11: [[ URLMessages ]] Send "loadURL" messages on all platforms.
{
  // Should have been processed via the "loadURL" message.
}

void OXTS_unloadurl(OXTObject *p_target, OXTStringRef p_url)
// SJT-2014-09-11: [[ URLMessages ]] Send "unloadURL" messages on all platforms.
{
  // Should have been processed via the "unloadURL" message.
}

void OXTS_posttourl(OXTObject *p_target, OXTDataRef p_data, OXTStringRef p_url)
// SJT-2014-09-11: [[ URLMessages ]] Send "postURL" messages on all platforms.
{
  // Should have been processed via the "postURL" message.
}

void OXTS_putintourl(OXTObject *p_target, OXTDataRef p_data, OXTStringRef p_url)
// SJT-2014-09-10: [[ URLMessages ]] Send "putURL" messages on all platforms.
{
  // Should have been processed via the "putURL" message.
}

void OXTS_geturl(OXTObject *p_target, OXTStringRef p_url)
// SJT-2014-09-10: [[ URLMessages ]] Send "getURL" messages on all platforms.
{
  // Should have been processed via the "getURL" message.
}

void OXTS_set_errormode(OXTSErrorMode mode)
{
}

OXTSErrorMode OXTS_get_errormode(void)
{
	return kOXTSErrorModeNone;
}

bool OXTS_put(OXTExecContext &ctxt, OXTSPutKind p_kind, OXTStringRef p_string)
{
    bool t_success;
    switch (p_kind)
	{
	case kOXTSPutBeforeMessage:
        t_success = OXTGlobalVariablesGetMessageBox() -> set(ctxt, p_string, kOXTVariableSetBefore);
        break;
	case kOXTSPutOutput:
	case kOXTSPutIntoMessage:
		t_success = OXTGlobalVariablesGetMessageBox() -> set(ctxt, p_string);
        break;
    case kOXTSPutAfterMessage:
        // SN-2014-04-11 [[ FasterVariable ]] parameter updated to use the new 'set' operation on variables
        t_success = OXTGlobalVariablesGetMessageBox() -> set(ctxt, p_string, kOXTVariableSetAfter);
        break;
	default:
        t_success = false;
		break;
	}
    
	// MW-2012-02-23: [[ PutUnicode ]] If we don't understand the kind
	//   then return false (caller can then throw an error).
	return t_success;
}

// Missing implementation. What to write here? Panos.
bool OXTS_put_binary(OXTExecContext& ctxt, OXTSPutKind p_kind, OXTDataRef p_data)
{
    return false;
}

void OXTS_set_outputtextencoding(OXTSOutputTextEncoding encoding)
{
}

OXTSOutputTextEncoding OXTS_get_outputtextencoding(void)
{
	return kOXTSOutputTextEncodingNative;
}

void OXTS_set_outputlineendings(OXTSOutputLineEndings ending)
{
}

OXTSOutputLineEndings OXTS_get_outputlineendings(void)
{
	return kOXTSOutputLineEndingsNative;
}

bool OXTS_set_session_save_path(OXTStringRef p_path)
{
	return true;
}

bool OXTS_get_session_save_path(OXTStringRef& r_path)
{
	r_path = OXTValueRetain(kOXTEmptyString);
	return true;
}

bool OXTS_set_session_lifetime(uint32_t p_lifetime)
{
	return true;
}

uint32_t OXTS_get_session_lifetime(void)
{
	return 0;
}

bool OXTS_set_session_name(OXTStringRef p_name)
{
	return true;
}

bool OXTS_get_session_name(OXTStringRef &r_name)
{
	r_name = OXTValueRetain(kOXTEmptyString);
	return true;
}


bool OXTS_set_session_id(OXTStringRef p_id)
{
	return true;
}

bool OXTS_get_session_id(OXTStringRef &r_id)
{
	r_id = OXTValueRetain(kOXTEmptyString);
	return true;
}
