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

#include "currentstacks.h"
#include "files-settings.h"
#include "oxtstring.h"
#include "osspec.h"
#include "scriptresult.h"
#include "stack.h"

#include "system.h"

// Of the system's functions (osspec.h), those that go by more than what they are given: they leave
// something in the result of the script's command, follow what a script has set, or ask which
// stack it is about. What the others need is sysspec.cpp's to know.

////////////////////////////////////////////////////////////////////////////////

// SN-2015-01-16: [[ Bug 14295 ]] Will return an error on Server
void OXTS_getresourcesfolder(bool p_standalone, OXTStringRef &r_resources_folder)
{
#ifdef _SERVER
    r_resources_folder = OXTValueRetain(kOXTEmptyString);
#else
    // Add a check, in case OXTS_getspecialfolder failed.
    if (p_standalone)
    {
        if (!OXTS_getspecialfolder(OXTN_resources, r_resources_folder))
            r_resources_folder = OXTValueRetain(kOXTEmptyString);
    }
    else
    {
        // If we are not in a standalone, we return the folder in which sits 'this stack'
        uindex_t t_slash_index;
        OXTStringRef t_stack_filename;
        t_stack_filename = OXTDefaultStackGet() -> getfilename();
		
		// PM-2015-12-10: [[ Bug 16577 ]] If we are on a substack, use the parent stack filename
		if (OXTStringIsEmpty(t_stack_filename))
		{
			OXTStack *t_parent_stack;
			t_parent_stack = static_cast<OXTStack *>(OXTDefaultStackGet() -> getparent());
			if (t_parent_stack != NULL)
				t_stack_filename = t_parent_stack -> getfilename();
		}

        if (!OXTStringLastIndexOfChar(t_stack_filename, '/', UINDEX_MAX, kOXTStringOptionCompareExact, t_slash_index))
            t_slash_index = OXTStringGetLength(t_stack_filename);

        // If we can't copy the name, then we assign an empty string.
        if (!OXTStringCopySubstring(t_stack_filename, OXTRangeMake(0, t_slash_index), r_resources_folder))
            r_resources_folder = OXTValueRetain(kOXTEmptyString);
    }
#endif
}

////////////////////////////////////////////////////////////////////////////////

// What the reading or writing of a whole file leaves in the result. It stays as it was when all
// went well, and when there is no such path.
static void OXTS_setresultofwholefile(OXTSWholeFileOutcome p_outcome)
{
	switch (p_outcome)
	{
		case kOXTSWholeFileNotOpened:
			OXTScriptResultSet("can't open file");
			break;
		case kOXTSWholeFilePartRead:
		case kOXTSWholeFileNotRead:
			OXTScriptResultSet("error reading file");
			break;
		case kOXTSWholeFileNotWritten:
			OXTScriptResultSet("error writing file");
			break;
		case kOXTSWholeFileDone:
		case kOXTSWholeFileNoPath:
			break;
	}
}

// (A file that was read empties the result)
static bool OXTS_endloadingfile(OXTSWholeFileOutcome p_outcome)
{
	if (p_outcome == kOXTSWholeFileDone)
		OXTScriptResultClear();
	OXTS_setresultofwholefile(p_outcome);
	return p_outcome == kOXTSWholeFileDone || p_outcome == kOXTSWholeFilePartRead;
}

bool OXTS_loadtextfile(OXTStringRef p_filename, OXTStringRef& r_text)
{
	return OXTS_endloadingfile(OXTS_readtextfile(p_filename, r_text));
}

bool OXTS_loadbinaryfile(OXTStringRef p_filename, OXTDataRef& r_data)
{
	return OXTS_endloadingfile(OXTS_readbinaryfile(p_filename, r_data));
}

bool OXTS_savetextfile(OXTStringRef p_filename, OXTStringRef p_string)
{
	OXTSWholeFileOutcome t_outcome;
	t_outcome = OXTS_writetextfile(p_filename, p_string, OXTFilesTextLineEndingStyle());
	OXTS_setresultofwholefile(t_outcome);
	
	// (What was in the result before it counts too)
	return t_outcome == kOXTSWholeFileDone && OXTScriptResultIsClear();
}

bool OXTS_savebinaryfile(OXTStringRef p_filename, OXTDataRef p_data)
{
	OXTSWholeFileOutcome t_outcome;
	t_outcome = OXTS_writebinaryfile(p_filename, p_data);
	OXTS_setresultofwholefile(t_outcome);
	return t_outcome == kOXTSWholeFileDone;
}

void OXTS_loadresfile(OXTStringRef p_filename, OXTStringRef& r_data)
{
    OXTMacSystemServiceInterface *t_service;
    t_service = (OXTMacSystemServiceInterface *)OXTsystem -> QueryService(kOXTServiceTypeMacSystem);
    if (t_service != nil)
    {
        OXTAutoStringRef t_resolved_path;
        OXTAutoStringRef t_native_path;
        
        if (!OXTS_resolvepath(p_filename, &t_resolved_path) || !OXTS_pathtonative(*t_resolved_path, &t_native_path))
            return;
        
        t_service -> LoadResFile(*t_native_path, r_data);
		
		return;
    }
    
    OXTScriptResultSet("not supported");
}

void OXTS_saveresfile(OXTStringRef p_path, OXTDataRef p_data)
{
    OXTMacSystemServiceInterface *t_service;
    t_service = (OXTMacSystemServiceInterface *)OXTsystem -> QueryService(kOXTServiceTypeMacSystem);
    if (t_service != nil)
    {
        OXTAutoStringRef t_resolved_path;
        OXTAutoStringRef t_native_path;
        
        if (!OXTS_resolvepath(p_path, &t_resolved_path) || !OXTS_pathtonative(*t_resolved_path, &t_native_path))
            return;
        
        t_service -> SaveResFile(*t_native_path, p_data);
		
		return;
    }
    
    OXTScriptResultSet("not supported");
}

////////////////////////////////////////////////////////////////////////////////

IO_stat OXTS_runcmd(OXTStringRef p_command, OXTStringRef& r_output)
{
	int t_exit_code;
	if (!OXTS_shell(p_command, r_output, t_exit_code))
		return IO_ERROR;
	
	if (t_exit_code != 0)
		OXTScriptResultSetNumber(t_exit_code);
	else
		OXTScriptResultClear();
	
	return IO_NORMAL;
}

////////////////////////////////////////////////////////////////////////////////

void OXTS_send(OXTStringRef p_message, OXTStringRef p_program, OXTStringRef p_eventtype, Boolean reply)
{
    OXTMacSystemServiceInterface *t_service;
    t_service = (OXTMacSystemServiceInterface *)OXTsystem -> QueryService(kOXTServiceTypeMacSystem);
    
    if (t_service != nil)
    {
	    t_service -> Send(p_message, p_program, p_eventtype, reply);
		return;
	}
    
	OXTScriptResultSet("not supported");
}

void OXTS_reply(OXTStringRef p_message, OXTStringRef p_keyword, Boolean p_error)
{
    OXTMacSystemServiceInterface *t_service;
    t_service = (OXTMacSystemServiceInterface *)OXTsystem -> QueryService(kOXTServiceTypeMacSystem);
    
    if (t_service != nil)
	{
        t_service -> Reply(p_message, p_keyword, p_error);
		return;
	}
    
	OXTScriptResultSet("not supported");
}

void OXTS_request_ae(OXTStringRef p_message, uint2 p_ae, OXTStringRef& r_value)
{
    OXTMacSystemServiceInterface *t_service;
    t_service = (OXTMacSystemServiceInterface *)OXTsystem -> QueryService(kOXTServiceTypeMacSystem);
    
    if (t_service != nil)
    {
	    t_service -> RequestAE(p_message, p_ae, r_value);
		return;
	}
    
	// (It is put into "it")
	r_value = OXTValueRetain(kOXTEmptyString);
	OXTScriptResultSet("not supported");
}

bool OXTS_request_program(OXTStringRef p_message, OXTStringRef p_program, OXTStringRef& r_result)
{
    OXTMacSystemServiceInterface *t_service;
    t_service = (OXTMacSystemServiceInterface *)OXTsystem -> QueryService(kOXTServiceTypeMacSystem);
    
    if (t_service != nil)
        return t_service -> RequestProgram(p_message, p_program, r_result);
    
	// (It is put into "it")
	r_result = OXTValueRetain(kOXTEmptyString);
	OXTScriptResultSet("not supported");
	return true;
}

bool OXTS_changeprocesstype(bool p_to_foreground)
{
    OXTMacSystemServiceInterface *t_service;
    t_service = (OXTMacSystemServiceInterface*) OXTsystem -> QueryService(kOXTServiceTypeMacSystem);
    
    if (t_service != nil)
        return t_service -> ChangeProcessType(p_to_foreground);
    
    OXTScriptResultSet("not supported");
    return true;
}

bool OXTS_processtypeisforeground(void)
{
    OXTMacSystemServiceInterface *t_service;
    t_service = (OXTMacSystemServiceInterface*) OXTsystem -> QueryService(kOXTServiceTypeMacSystem);
    
    if (t_service != nil)
        return t_service -> ProcessTypeIsForeground();
    
    OXTScriptResultSet("not supported");
    return true;
}

////////////////////////////////////////////////////////////////////////////////
