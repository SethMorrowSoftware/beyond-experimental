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
#include "oxtio.h"

#include "uidc.h"
#include "param.h"
#include "oxterror.h"

#include "exec.h"
#include "util.h"
#include "object.h"
#include "socket.h"
#include "globals.h"
#include "variable.h"
#include "text.h"
#include "system.h"
#include "eventqueue.h"
#include "osspec.h"

////////////////////////////////////////////////////////////////////////////////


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
			t_success = OXTGlobalVariablesGetMessageBox() -> set(ctxt, p_string, kOXTVariableSetAfter);
			break;
		default:
			t_success = false;
			break;
	}
	
	return t_success;
}

// Missing implementation. What to write here? Panos.
bool OXTS_put_binary(OXTExecContext& ctxt, OXTSPutKind p_kind, OXTDataRef p_data)
{
	return false;
}

////////////////////////////////////////////////////////////////////////////////

void OXTS_set_errormode(OXTSErrorMode mode)
{
}

OXTSErrorMode OXTS_get_errormode(void)
{
	return kOXTSErrorModeNone;
}

////////////////////////////////////////////////////////////////////////////////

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

////////////////////////////////////////////////////////////////////////////////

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

////////////////////////////////////////////////////////////////////////////////

int OXTA_file(OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef p_filter, OXTStringRef p_initial, unsigned int p_options, OXTStringRef &r_value, OXTStringRef &r_result)
{
	return 0;
}

int OXTA_ask_file(OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef p_filter, OXTStringRef p_initial, unsigned int p_options, OXTStringRef &r_value, OXTStringRef &r_result)
{
	return 0;
}

int OXTA_file_with_types(OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef *p_types, uint4 p_type_count, OXTStringRef p_initial, unsigned int p_options, OXTStringRef &r_value, OXTStringRef &r_result)
{
	return 0;
}

int OXTA_ask_file_with_types(OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef *p_types, uint4 p_type_count, OXTStringRef p_initial, unsigned int p_options, OXTStringRef &r_value, OXTStringRef &r_result)
{
	return 0;
}

int OXTA_folder(OXTStringRef p_title, OXTStringRef p_prompt, OXTStringRef p_initial, unsigned int p_options, OXTStringRef &r_value, OXTStringRef &r_result)
{
	return 0;
}

bool OXTA_color(OXTStringRef title, OXTColor initial_color, bool as_sheet, bool& r_chosen, OXTColor& r_chosen_color)
{
	return true;
}

// MERG-2013-08-18: Stubs for colorDialogColors.
void OXTA_setcolordialogcolors(OXTColor* p_colors, uindex_t p_count)
{
    
}

void OXTA_getcolordialogcolors(OXTColor*& r_colors, uindex_t& r_count)
{
	r_count = 0;
}


////////////////////////////////////////////////////////////////////////////////

