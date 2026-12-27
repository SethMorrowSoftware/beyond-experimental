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
#include "mcstring.h"
#include "osspec.h"
#include "scriptresult.h"
#include "stack.h"

#include "system.h"

// Of the system's functions (osspec.h), those that go by more than what they are given: they leave
// something in the result of the script's command, follow what a script has set, or ask which
// stack it is about. What the others need is sysspec.cpp's to know.

////////////////////////////////////////////////////////////////////////////////

// SN-2015-01-16: [[ Bug 14295 ]] Will return an error on Server
void MCS_getresourcesfolder(bool p_standalone, MCStringRef &r_resources_folder)
{
#ifdef _SERVER
    r_resources_folder = MCValueRetain(kMCEmptyString);
#else
    // Add a check, in case MCS_getspecialfolder failed.
    if (p_standalone)
    {
        if (!MCS_getspecialfolder(MCN_resources, r_resources_folder))
            r_resources_folder = MCValueRetain(kMCEmptyString);
    }
    else
    {
        // If we are not in a standalone, we return the folder in which sits 'this stack'
        uindex_t t_slash_index;
        MCStringRef t_stack_filename;
        t_stack_filename = MCDefaultStackGet() -> getfilename();
		
		// PM-2015-12-10: [[ Bug 16577 ]] If we are on a substack, use the parent stack filename
		if (MCStringIsEmpty(t_stack_filename))
		{
			MCStack *t_parent_stack;
			t_parent_stack = static_cast<MCStack *>(MCDefaultStackGet() -> getparent());
			if (t_parent_stack != NULL)
				t_stack_filename = t_parent_stack -> getfilename();
		}

        if (!MCStringLastIndexOfChar(t_stack_filename, '/', UINDEX_MAX, kMCStringOptionCompareExact, t_slash_index))
            t_slash_index = MCStringGetLength(t_stack_filename);

        // If we can't copy the name, then we assign an empty string.
        if (!MCStringCopySubstring(t_stack_filename, MCRangeMake(0, t_slash_index), r_resources_folder))
            r_resources_folder = MCValueRetain(kMCEmptyString);
    }
#endif
}

////////////////////////////////////////////////////////////////////////////////

// What the reading or writing of a whole file leaves in the result. It stays as it was when all
// went well, and when there is no such path.
static void MCS_setresultofwholefile(MCSWholeFileOutcome p_outcome)
{
	switch (p_outcome)
	{
		case kMCSWholeFileNotOpened:
			MCScriptResultSet("can't open file");
			break;
		case kMCSWholeFilePartRead:
		case kMCSWholeFileNotRead:
			MCScriptResultSet("error reading file");
			break;
		case kMCSWholeFileNotWritten:
			MCScriptResultSet("error writing file");
			break;
		case kMCSWholeFileDone:
		case kMCSWholeFileNoPath:
			break;
	}
}

// (A file that was read empties the result)
static bool MCS_endloadingfile(MCSWholeFileOutcome p_outcome)
{
	if (p_outcome == kMCSWholeFileDone)
		MCScriptResultClear();
	MCS_setresultofwholefile(p_outcome);
	return p_outcome == kMCSWholeFileDone || p_outcome == kMCSWholeFilePartRead;
}

bool MCS_loadtextfile(MCStringRef p_filename, MCStringRef& r_text)
{
	return MCS_endloadingfile(MCS_readtextfile(p_filename, r_text));
}

bool MCS_loadbinaryfile(MCStringRef p_filename, MCDataRef& r_data)
{
	return MCS_endloadingfile(MCS_readbinaryfile(p_filename, r_data));
}

bool MCS_savetextfile(MCStringRef p_filename, MCStringRef p_string)
{
	MCSWholeFileOutcome t_outcome;
	t_outcome = MCS_writetextfile(p_filename, p_string, MCFilesTextLineEndingStyle());
	MCS_setresultofwholefile(t_outcome);
	
	// (What was in the result before it counts too)
	return t_outcome == kMCSWholeFileDone && MCScriptResultIsClear();
}

bool MCS_savebinaryfile(MCStringRef p_filename, MCDataRef p_data)
{
	MCSWholeFileOutcome t_outcome;
	t_outcome = MCS_writebinaryfile(p_filename, p_data);
	MCS_setresultofwholefile(t_outcome);
	return t_outcome == kMCSWholeFileDone;
}

void MCS_loadresfile(MCStringRef p_filename, MCStringRef& r_data)
{
    MCMacSystemServiceInterface *t_service;
    t_service = (MCMacSystemServiceInterface *)MCsystem -> QueryService(kMCServiceTypeMacSystem);
    if (t_service != nil)
    {
        MCAutoStringRef t_resolved_path;
        MCAutoStringRef t_native_path;
        
        if (!MCS_resolvepath(p_filename, &t_resolved_path) || !MCS_pathtonative(*t_resolved_path, &t_native_path))
            return;
        
        t_service -> LoadResFile(*t_native_path, r_data);
		
		return;
    }
    
    MCScriptResultSet("not supported");
}

void MCS_saveresfile(MCStringRef p_path, MCDataRef p_data)
{
    MCMacSystemServiceInterface *t_service;
    t_service = (MCMacSystemServiceInterface *)MCsystem -> QueryService(kMCServiceTypeMacSystem);
    if (t_service != nil)
    {
        MCAutoStringRef t_resolved_path;
        MCAutoStringRef t_native_path;
        
        if (!MCS_resolvepath(p_path, &t_resolved_path) || !MCS_pathtonative(*t_resolved_path, &t_native_path))
            return;
        
        t_service -> SaveResFile(*t_native_path, p_data);
		
		return;
    }
    
    MCScriptResultSet("not supported");
}

////////////////////////////////////////////////////////////////////////////////

IO_stat MCS_runcmd(MCStringRef p_command, MCStringRef& r_output)
{
	int t_exit_code;
	if (!MCS_shell(p_command, r_output, t_exit_code))
		return IO_ERROR;
	
	if (t_exit_code != 0)
		MCScriptResultSetNumber(t_exit_code);
	else
		MCScriptResultClear();
	
	return IO_NORMAL;
}

////////////////////////////////////////////////////////////////////////////////

void MCS_send(MCStringRef p_message, MCStringRef p_program, MCStringRef p_eventtype, Boolean reply)
{
    MCMacSystemServiceInterface *t_service;
    t_service = (MCMacSystemServiceInterface *)MCsystem -> QueryService(kMCServiceTypeMacSystem);
    
    if (t_service != nil)
    {
	    t_service -> Send(p_message, p_program, p_eventtype, reply);
		return;
	}
    
	MCScriptResultSet("not supported");
}

void MCS_reply(MCStringRef p_message, MCStringRef p_keyword, Boolean p_error)
{
    MCMacSystemServiceInterface *t_service;
    t_service = (MCMacSystemServiceInterface *)MCsystem -> QueryService(kMCServiceTypeMacSystem);
    
    if (t_service != nil)
	{
        t_service -> Reply(p_message, p_keyword, p_error);
		return;
	}
    
	MCScriptResultSet("not supported");
}

void MCS_request_ae(MCStringRef p_message, uint2 p_ae, MCStringRef& r_value)
{
    MCMacSystemServiceInterface *t_service;
    t_service = (MCMacSystemServiceInterface *)MCsystem -> QueryService(kMCServiceTypeMacSystem);
    
    if (t_service != nil)
    {
	    t_service -> RequestAE(p_message, p_ae, r_value);
		return;
	}
    
	// (It is put into "it")
	r_value = MCValueRetain(kMCEmptyString);
	MCScriptResultSet("not supported");
}

bool MCS_request_program(MCStringRef p_message, MCStringRef p_program, MCStringRef& r_result)
{
    MCMacSystemServiceInterface *t_service;
    t_service = (MCMacSystemServiceInterface *)MCsystem -> QueryService(kMCServiceTypeMacSystem);
    
    if (t_service != nil)
        return t_service -> RequestProgram(p_message, p_program, r_result);
    
	// (It is put into "it")
	r_result = MCValueRetain(kMCEmptyString);
	MCScriptResultSet("not supported");
	return true;
}

bool MCS_changeprocesstype(bool p_to_foreground)
{
    MCMacSystemServiceInterface *t_service;
    t_service = (MCMacSystemServiceInterface*) MCsystem -> QueryService(kMCServiceTypeMacSystem);
    
    if (t_service != nil)
        return t_service -> ChangeProcessType(p_to_foreground);
    
    MCScriptResultSet("not supported");
    return true;
}

bool MCS_processtypeisforeground(void)
{
    MCMacSystemServiceInterface *t_service;
    t_service = (MCMacSystemServiceInterface*) MCsystem -> QueryService(kMCServiceTypeMacSystem);
    
    if (t_service != nil)
        return t_service -> ProcessTypeIsForeground();
    
    MCScriptResultSet("not supported");
    return true;
}

////////////////////////////////////////////////////////////////////////////////
