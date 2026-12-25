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
   Seth Morrow (2026), Tom Perry (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

// The programs that the macOS engine starts. (These were in dskmac.cpp.)

#include "osxprefix.h"
#include "osxprefix-legacy.h"

#include "parsedef.h"
#include "filedefs.h"
#include "globdefs.h"
#include "objdefs.h"

#include "exec.h"
#include "globals.h"
#include "system.h"
#include "osspec.h"
#include "mcerror.h"
#include "util.h"
#include "mcio.h"
#include "variable.h"
#include "uidc.h"

#include "dskmacprocess.h"

#include <sys/ioctl.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <unistd.h>

#include "foundation.h"

#include <Security/Authorization.h>
#include <Security/AuthorizationTags.h>

#include <signal.h>

///////////////////////////////////////////////////////////////////////////////

#define MINIMUM_FAKE_PID (1 << 29)

static int4 curpid = MINIMUM_FAKE_PID;

// (in dskmac.cpp)
extern OSStatus MCS_mac_pathtoref(MCStringRef p_path, FSRef& r_ref);

///////////////////////////////////////////////////////////////////////////////

// The external list of environment vars (terminated by NULL).
extern char **environ;

// Check to see if two environment var definitions are for the same variable.
static bool same_var(const char *p_left, const char *p_right)
{
    const char *t_left_sep, *t_right_sep;
    t_left_sep = strchr(p_left, '=');
    if (t_left_sep == NULL)
        t_left_sep = p_left + strlen(p_left);
    t_right_sep = strchr(p_right, '=');
    if (t_right_sep == NULL)
        t_right_sep = p_right + strlen(p_right);
    
    if (t_left_sep - p_left != t_right_sep - p_right)
        return false;
    
    if (strncmp(p_left, p_right, t_left_sep - p_left) != 0)
        return false;
    
    return true;
}

// [[ Bug 13622 ]] On Yosemite, there can be duplicate environment variable
//    entries in the environ global list of vars. This is what is passed through
//    to child processes and it seems default behavior is for the second value
//    in the list to be taken - however, the most recently set value by this process
//    will be first in the list (it seems). Therefore we just remove any duplicates
//    before passing on to execle.
static char **fix_environ(void)
{
    char **t_new_environ;
    if (MCmajorosversion > MCOSVersionMake(10,9,0))
    {
        // Build a new environ, making sure that each var only takes the
        // first definition in the list. We don't have to care about memory
        // in particular, as this process is being wholesale replaced by an
        // exec.
        int t_new_length;
        t_new_environ = NULL;
        t_new_length = 0;
        for(int i = 0; environ[i] != NULL; i++)
        {
            bool t_found;
            t_found = false;
            for(int j = 0; j < t_new_length; j++)
            {
                if (same_var(t_new_environ[j], environ[i]))
                {
                    t_found = true;
                    break;
                }
            }
            
            if (!t_found)
            {
                t_new_environ = (char **)realloc(t_new_environ, (t_new_length + 2) * sizeof(char *));
                if (t_new_environ == NULL)
                    _exit(-1);
                t_new_environ[t_new_length++] = environ[i];
            }
        }
        
        // Terminate the new environment list.
        t_new_environ[t_new_length] = NULL;
        
        return t_new_environ;
    }
    
    return environ;
}

///////////////////////////////////////////////////////////////////////////////

// MW-2005-08-15: We have two types of process starting in MacOS X it seems:
//   MCS_startprocess is called by MCLaunch with a docname
//   MCS_startprocess is called by MCOpen without a docname
// Thus, we will fork two methods - and dispatch from MCS_startprocess
static void MCS_startprocess_unix(MCNameRef name, MCStringRef doc, Open_mode mode, Boolean elevated);
static void MCS_startprocess_launch(MCNameRef name, MCStringRef docname, Open_mode mode);

///////////////////////////////////////////////////////////////////////////////

Boolean MCS_mac_nodelay(int4 p_fd)
{
	return fcntl(p_fd, F_SETFL, (fcntl(p_fd, F_GETFL, 0) & O_APPEND) | O_NONBLOCK)
    >= 0;
}

static IO_stat MCS_mac_shellread(int fd, char *&buffer, uint4 &buffersize, uint4 &size)
{
	MCshellfd = fd;
	size = 0;
	while (True)
	{
		int readsize = 0;
		ioctl(fd, FIONREAD, (char *)&readsize);
		readsize += READ_PIPE_SIZE;
		if (size + readsize > buffersize)
		{
			MCU_realloc((char **)&buffer, buffersize,
                        buffersize + readsize + 1, sizeof(char));
			buffersize += readsize;
		}
		errno = 0;
		int4 amount = read(fd, &buffer[size], readsize);
		if (amount <= 0)
		{
			if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
				break;
			if (!MCS_poll(SHELL_INTERVAL, 0))
				if (!MCnoui && MCscreen->wait(SHELL_INTERVAL, False, True))
				{
					MCshellfd = -1;
					return IO_ERROR;
				}
		}
		else
			size += amount;
	}
	MCshellfd = -1;
	return IO_NORMAL;
}

///////////////////////////////////////////////////////////////////////////////

void MCMacProcesses::CheckProcesses(void)
{
    uint2 i;
    int wstat;
    for (i = 0 ; i < MCnprocesses ; i++)
        if (MCprocesses[i].pid != 0 && MCprocesses[i].pid != -1
	        && waitpid(MCprocesses[i].pid, &wstat, WNOHANG) > 0)
        {
            if (MCprocesses[i].ihandle != NULL)
            {
                clearerr(static_cast<FILE *>(MCprocesses[i].ihandle->GetFilePointer()));
            }
            MCprocesses[i].pid = 0;
            MCprocesses[i].retcode = WEXITSTATUS(wstat);
        }
}

bool MCMacProcesses::Shell(MCStringRef p_command, MCDataRef& r_data, int& r_retcode)
{
    IO_cleanprocesses();
    int tochild[2];
    int toparent[2];
    int4 index = MCnprocesses;

    if (pipe(tochild) == 0)
    {
        if (pipe(toparent) == 0)
        {
            MCU_realloc((char **)&MCprocesses, MCnprocesses,
                        MCnprocesses + 1, sizeof(Streamnode));
            MCprocesses[MCnprocesses].name = (MCNameRef)MCValueRetain(MCM_shell);
            MCprocesses[MCnprocesses].read_to_end = false;
            MCprocesses[MCnprocesses].mode = OM_NEITHER;
            MCprocesses[MCnprocesses].ohandle = NULL;
            MCprocesses[MCnprocesses].ihandle = NULL;
            if ((MCprocesses[MCnprocesses++].pid = fork()) == 0)
            {
                // [[ Bug 13622 ]] Make sure environ is appropriate (on Yosemite it can
                //    be borked).
                environ = fix_environ();
                
                close(tochild[1]);
                close(0);
                dup(tochild[0]);
                close(tochild[0]);
                close(toparent[0]);
                close(1);
                dup(toparent[1]);
                close(2);
                dup(toparent[1]);
                close(toparent[1]);
                MCAutoStringRefAsUTF8String t_shellcmd;
                /* UNCHECKED */ t_shellcmd . Lock(MCshellcmd);
                
                // Use execl and pass our new environ through to it.
                execl(*t_shellcmd, *t_shellcmd, "-s", NULL);
                _exit(-1);
            }
            CheckProcesses();
            close(tochild[0]);
            
            MCAutoStringRefAsUTF8String t_utf_path;
            /* UNCHECKED */ t_utf_path . Lock(p_command);
            write(tochild[1], *t_utf_path, t_utf_path . Size());

            write(tochild[1], "\n", 1);
            close(tochild[1]);
            close(toparent[1]);
            MCS_mac_nodelay(toparent[0]);
            if (MCprocesses[index].pid == -1)
            {
                if (MCprocesses[index].pid > 0)
                    Kill(MCprocesses[index].pid, SIGKILL);
                MCprocesses[index].pid = 0;
                MCeerror->add(EE_SHELL_BADCOMMAND, 0, 0, p_command);
                return false;

            }
        }
        else
        {
            close(tochild[0]);
            close(tochild[1]);
            MCeerror->add(EE_SHELL_BADCOMMAND, 0, 0, p_command);
            return false;
        }
    }
    else
    {
        MCeerror->add(EE_SHELL_BADCOMMAND, 0, 0, p_command);
        return false;
    }
    char *buffer;
    uint4 buffersize;
    buffer = (char *)malloc(4096);
    buffersize = 4096;
    uint4 size = 0;
    if (MCS_mac_shellread(toparent[0], buffer, buffersize, size) != IO_NORMAL)
    {
        MCeerror->add(EE_SHELL_ABORT, 0, 0);
        close(toparent[0]);
        if (MCprocesses[index].pid != 0)
            Kill(MCprocesses[index].pid, SIGKILL);
        
        // SN-2015-07-15: [[ Bug 15592 ]] Do not copy the buffer as we want
        //  to take ownership of it - and ensure to free it in any case.
        if (!MCDataCreateWithBytesAndRelease((char_t*)buffer, size, r_data))
            free(buffer);

        return false;
    }
    // SN-2015-07-15: [[ Bug 15592 ]] Do not copy the buffer as we want
    //  to take ownership of it - and ensure to free it in any case.
    if (!MCDataCreateWithBytesAndRelease((char_t*)buffer, size, r_data))
        free(buffer);

    close(toparent[0]);
    CheckProcesses();
    if (MCprocesses[index].pid != 0)
    {
        uint2 count = SHELL_COUNT;
        while (count--)
        {
            if (MCscreen->wait(SHELL_INTERVAL, False, False))
            {
                if (MCprocesses[index].pid != 0)
                    Kill(MCprocesses[index].pid, SIGKILL);
                // SN-2015-01-29: [[ Bug 14462 ]] Should return a boolean
                return false;
            }
            if (MCprocesses[index].pid == 0)
                break;
        }
        if (MCprocesses[index].pid != 0)
        {
            MCprocesses[index].retcode = -1;
            Kill(MCprocesses[index].pid, SIGKILL);
        }
    }
    
    r_retcode = MCprocesses[index].retcode;        
    
    return true;
}

bool MCMacProcesses::StartProcess(MCNameRef p_name, MCStringRef p_doc, intenum_t p_mode, Boolean p_elevated)
{
    // SN-2014-04-22 [[ Bug 11979 ]] IDE fails to launch when installed on a Unicode path
    // p_doc might be empty when startprocess_launch is targetted
    if (MCStringEndsWithCString(MCNameGetString(p_name), (const char_t *)".app", kMCStringOptionCompareCaseless) || (p_doc != nil))
        MCS_startprocess_launch(p_name, p_doc, (Open_mode)p_mode);
    else
        MCS_startprocess_unix(p_name, kMCEmptyString, (Open_mode)p_mode, p_elevated);
    
    return true;
}

void MCMacProcesses::CloseProcess(uint2 p_index)
{
    if (MCprocesses[p_index].ihandle != NULL)
    {
        MCprocesses[p_index].ihandle -> Close();
        MCprocesses[p_index].ihandle = NULL;
    }
    if (MCprocesses[p_index].ohandle != NULL)
    {
        MCprocesses[p_index].ohandle -> Close();
        MCprocesses[p_index].ohandle = NULL;
    }
    MCprocesses[p_index].mode = OM_NEITHER;
}

void MCMacProcesses::Kill(int4 p_pid, int4 p_sig)
{
    if (p_pid == 0)
        return;
    
    uint2 i;
    for (i = 0 ; i < MCnprocesses ; i++)
        if (p_pid == MCprocesses[i].pid && (MCprocesses[i].sn.highLongOfPSN != 0 || MCprocesses[i].sn.lowLongOfPSN != 0))
        {
            AppleEvent ae, answer;
            AEDesc pdesc;
            AECreateDesc(typeProcessSerialNumber, &MCprocesses[i].sn,
                         sizeof(ProcessSerialNumber), &pdesc);
            AECreateAppleEvent('aevt', 'quit', &pdesc, kAutoGenerateReturnID,
                               kAnyTransactionID, &ae);
            AESend(&ae, &answer, kAEQueueReply, kAENormalPriority,
                   kAEDefaultTimeout, NULL, NULL);
            AEDisposeDesc(&ae);
            AEDisposeDesc(&answer);
            return;
        }
    
    kill(p_pid, p_sig);
}

void MCMacProcesses::KillAll(void)
{
    struct sigaction action;
    memset((char *)&action, 0, sizeof(action));
    action.sa_handler = (void (*)(int))SIG_IGN;
    sigaction(SIGCHLD, &action, NULL);
    // OXT-Beyond: the count ends at 0, not at 65535 as "while
    // (MCnprocesses--)" left it: the crash handler calls this too, and
    // after the engine has quit a second call walked 65535 entries
    // that are not there (see KillAll in dsklnx.cpp). A process id
    // that is not above 0 is not killed: -1 would be every process the
    // user may signal.
    while (MCnprocesses > 0)
    {
        MCnprocesses--;
        MCValueRelease(MCprocesses[MCnprocesses] . name);
        MCprocesses[MCnprocesses] . name = nil;
        if (MCprocesses[MCnprocesses].pid > 0
	        && (MCprocesses[MCnprocesses].ihandle != NULL
	            || MCprocesses[MCnprocesses].ohandle != NULL))
        {
            kill(MCprocesses[MCnprocesses].pid, SIGKILL);
            waitpid(MCprocesses[MCnprocesses].pid, NULL, 0);
        }
    }
}

///////////////////////////////////////////////////////////////////////////////

static bool startprocess_create_argv(char *name, char *doc, uint32_t & r_argc, char**& r_argv)
{
	uint32_t argc;
	char **argv;
	argc = 0;
	argv = nil;
	if (doc == NULL || *doc == '\0')
	{
		char *sptr = name;
		while (*sptr)
		{
			while (isspace(*sptr))
				sptr++;
			MCU_realloc((char **)&argv, argc, argc + 2, sizeof(char *));
			if (*sptr == '"')
			{
				argv[argc++] = ++sptr;
				while (*sptr && *sptr != '"')
					sptr++;
			}
			else
			{
				argv[argc++] = sptr;
				while (*sptr && !isspace(*sptr))
					sptr++;
			}
			if (*sptr)
				*sptr++ = '\0';
		}
	}
	else
	{
		argv = new (nothrow) char *[3];
		argv[0] = name;
		argv[1] = doc;
		argc = 2;
	}
	
	argv[argc] = NULL;
	
	r_argc = argc;
	r_argv = argv;
	
	return true;
}

static bool startprocess_write_uint32_to_fd(int fd, uint32_t value)
{
	value = MCSwapInt32HostToNetwork(value);
	if (write(fd, &value, sizeof(uint32_t)) != sizeof(uint32_t))
		return false;
	return true;
}

static bool startprocess_write_cstring_to_fd(int fd, char *string)
{
	if (!startprocess_write_uint32_to_fd(fd, strlen(string) + 1))
		return false;
	if (write(fd, string, strlen(string) + 1) != strlen(string) + 1)
		return false;
	return true;
}

static bool startprocess_read_uint32_t_from_fd(int fd, uint32_t& r_value)
{
	uint32_t value;
	if (read(fd, &value, sizeof(uint32_t)) != sizeof(uint32_t))
		return false;
	r_value = MCSwapInt32NetworkToHost(value);
	return true;
}

static bool startprocess_read_cstring_from_fd(int fd, char*& r_cstring)
{
	uint32_t t_length;
	if (!startprocess_read_uint32_t_from_fd(fd, t_length))
		return false;
	
	char *t_string;
	t_string = (char *)malloc(t_length);
	if (read(fd, t_string, t_length) != t_length)
	{
		free(t_string);
		return false;
	}
	
	r_cstring = t_string;
	
	return true;
}

bool MCS_mac_elevation_bootstrap_main(int argc, char *argv[])
{
	// Read the argument count
	uint32_t t_arg_count;
	startprocess_read_uint32_t_from_fd(fileno(stdin), t_arg_count);
	
	// Read the arguments
	char **t_args;
	t_args = (char **)malloc(sizeof(char *) * (t_arg_count + 1));
	for(uint32_t i = 0; i < t_arg_count; i++)
		startprocess_read_cstring_from_fd(fileno(stdin), t_args[i]);
    
	t_args[t_arg_count] = nil;
	
	// Now send back our PID to the parent.
	startprocess_write_uint32_to_fd(fileno(stdout), getpid());
	
	// Make sure stderr is also sent to stdout
	close(2);
	dup(1);
	
	// And finally exec to the new process (this does not return if successful).
	execvp(t_args[0], t_args);
	
	// If we get this far then an error has occurred :o(
	return false;
}

static void MCS_startprocess_launch(MCNameRef name, MCStringRef docname, Open_mode mode)
{
	LaunchParamBlockRec launchParms;
	launchParms.launchBlockID = extendedBlock;
	launchParms.launchEPBLength = extendedBlockLen;
	launchParms.launchFileFlags = 0;
	launchParms.launchControlFlags = launchContinue + launchNoFileFlags;
	launchParms.launchAppParameters = NULL;
	AEDesc pd, target;
	AEDescList files_list, file_desc;
	AliasHandle the_alias;
	AppleEvent ae;
	
	FSRef t_app_fsref;
	errno = MCS_mac_pathtoref(MCNameGetString(name), t_app_fsref);
	
	uint2 i;
    
	if (mode == OM_NEITHER)
	{
		if (errno != noErr)
		{
			MCresult->sets("no such program");
			return;
		}
        
		FSRef t_doc_fsref;
		
		LSLaunchFSRefSpec inLaunchSpec;
		FSRef launchedapp;
		inLaunchSpec.numDocs = 0;
		inLaunchSpec.itemRefs = NULL;
		if (!MCStringIsEmpty(docname))
		{
			if (MCS_mac_pathtoref(docname, t_doc_fsref) != noErr)
			{
				MCresult->sets("no such document");
				return;
			}
			inLaunchSpec.numDocs = 1;
			inLaunchSpec.itemRefs = &t_doc_fsref;
		}
		inLaunchSpec.appRef = &t_app_fsref;
		inLaunchSpec.passThruParams = NULL;
		inLaunchSpec.launchFlags = kLSLaunchDefaults;
		inLaunchSpec.asyncRefCon = NULL;
		errno = LSOpenFromRefSpec(&inLaunchSpec, &launchedapp);
		return;
	}
    
	errno = connectionInvalid;
	if (!MCStringIsEmpty(docname))
	{
		for (i = 0 ; i < MCnprocesses ; i++)
			if (MCNameIsEqualTo(name, MCprocesses[i].name, kMCStringOptionCompareExact))
				break;
		if (i == MCnprocesses)
		{
            // To get the creator code, we need to get the catalog info for the
            // app that was launched. The code itself lives in the Finder info.
            FSCatalogInfo t_catalog_info;
            if ((errno = FSGetCatalogInfo(&t_app_fsref, kFSCatInfoFinderInfo, &t_catalog_info, NULL, NULL, NULL)) != noErr)
            {
                MCresult->sets("no such program");
                return;
            }
            
            // Add a creator descriptor to the event
            FileInfo& t_info = (FileInfo&)t_catalog_info.finderInfo;
            OSType creator = t_info.fileCreator;
			AECreateDesc(typeApplSignature, (Ptr)&creator, sizeof(OSType), &target);
		}
		else
			AECreateDesc(typeProcessSerialNumber, &MCprocesses[i].sn,
			             sizeof(ProcessSerialNumber), &target);
		AECreateAppleEvent('aevt', 'odoc', &target, kAutoGenerateReturnID,
		                   kAnyTransactionID, &ae);
		FSRef t_tmp_fsref;
		if (MCS_mac_pathtoref(docname, t_tmp_fsref) == noErr)
		{
			AECreateList(NULL, 0, false, &files_list);
			FSNewAlias(NULL, &t_tmp_fsref, &the_alias);
			HLock((Handle)the_alias);
			AECreateDesc(typeAlias, (Ptr)(*the_alias),
			             GetHandleSize((Handle)the_alias), &file_desc);
			HUnlock((Handle)the_alias);
			AEPutDesc(&files_list, 0, &file_desc);
			AEPutParamDesc(&ae, keyDirectObject, &files_list);
		}
		AppleEvent the_reply;
		AECreateDesc(typeNull, NULL, 0, &the_reply);
		errno = AESend(&ae, &the_reply, kAENoReply,
		               kAENormalPriority, kNoTimeOut, NULL, NULL);
		AEDisposeDesc(&the_reply);
		AECoerceDesc(&ae, typeAppParameters, &pd);
		launchParms.launchAppParameters = (AppParametersPtr)*(Handle)pd.dataHandle;
		HLock((Handle)pd.dataHandle);
        
	}
	
	if (errno != noErr)
	{
#ifdef __64_BIT__
        launchParms.launchAppRef = &t_app_fsref;
#else
        // For 32-bit apps, the launch parameters take an old-style FSSpec
        // instead of an FSRef. Convert it.
        FSSpec t_app_fsspec;
        FSGetCatalogInfo(&t_app_fsref, 0, NULL, NULL, &t_app_fsspec, NULL);
        launchParms.launchAppSpec = &t_app_fsspec;
#endif
		errno = LaunchApplication(&launchParms);
		if (errno != noErr)
		{
			char buffer[7 + I2L];
			sprintf(buffer, "error %d", errno);
			MCresult->copysvalue(buffer);
		}
		else
		{
			MCresult->clear(False);
			for (i = 0 ; i < MCnprocesses ; i++)
			{
				Boolean result;
				SameProcess((ProcessSerialNumber *)&MCprocesses[i].sn, &launchParms.launchProcessSN, &result);
				if (result)
					break;
			}
			if (i == MCnprocesses)
			{
				MCU_realloc((char **)&MCprocesses, MCnprocesses, MCnprocesses + 1,
				            sizeof(Streamnode));
				MCprocesses[MCnprocesses].name = MCValueRetain(name);
				MCprocesses[MCnprocesses].read_to_end = false;
				MCprocesses[MCnprocesses].mode = OM_NEITHER;
				MCprocesses[MCnprocesses].ihandle = NULL;
				MCprocesses[MCnprocesses].ohandle = NULL;
				MCprocesses[MCnprocesses].pid = ++curpid;
				memcpy(&MCprocesses[MCnprocesses++].sn, &launchParms.launchProcessSN, sizeof(MCMacProcessSerialNumber));
			}
		}
	}
	if (launchParms.launchAppParameters != NULL)
	{
		HUnlock((Handle)pd.dataHandle);
		AEDisposeDesc(&target);
		AEDisposeDesc(&pd);
		DisposeHandle((Handle)the_alias);
		AEDisposeDesc(&file_desc);
		AEDisposeDesc(&files_list);
		AEDisposeDesc(&file_desc);
		AEDisposeDesc(&ae);
	}
}

static void MCS_startprocess_unix(MCNameRef name, MCStringRef doc, Open_mode mode, Boolean elevated)
{
	Boolean noerror = True;
	Boolean reading = mode == OM_READ || mode == OM_UPDATE;
	Boolean writing = mode == OM_APPEND || mode == OM_WRITE || mode == OM_UPDATE;
	MCU_realloc((char **)&MCprocesses, MCnprocesses, MCnprocesses + 1, sizeof(Streamnode));
    
	// Store process information.
	uint2 index = MCnprocesses;
	MCprocesses[MCnprocesses].name = (MCNameRef)MCValueRetain(name);
	MCprocesses[MCnprocesses].read_to_end = false;
	MCprocesses[MCnprocesses].mode = mode;
	MCprocesses[MCnprocesses].ihandle = NULL;
	MCprocesses[MCnprocesses].ohandle = NULL;
	MCprocesses[MCnprocesses].sn.highLongOfPSN = 0;
	MCprocesses[MCnprocesses].sn.lowLongOfPSN = 0;
	
    char *t_doc;
    /* UNCHECKED */ MCStringConvertToCString(doc, t_doc);
	if (!elevated)
	{
		int tochild[2]; // pipe to child
		int toparent[2]; // pipe to parent
		
		// If we are reading, create the pipe to parent.
		// Parent reads, child writes.
		if (reading)
			if (pipe(toparent) != 0)
				noerror = False;
		
		// If we are writing, create the pipe to child.
		// Parent writes, child reads.
		if (noerror && writing)
			if (pipe(tochild) != 0)
			{
				noerror = False;
				if (reading)
				{
					// error, get rid of these fds
					close(toparent[0]);
					close(toparent[1]);
				}
			}
        
		if (noerror)
		{
			// Fork
			if ((MCprocesses[MCnprocesses++].pid = fork()) == 0)
			{
                // [[ Bug 13622 ]] Make sure environ is appropriate (on Yosemite it can
                //    be borked).
                environ = fix_environ();

                char *t_utf8_string = nil;
                /* UNCHECKED */ MCStringConvertToUTF8String(MCNameGetString(name),
                                                            t_utf8_string);

				// The pid is 0, so here we are in the child process.
				// Construct the argument string to pass to the process..
				char **argv = NULL;
				uint32_t argc = 0;
				startprocess_create_argv(t_utf8_string, t_doc, argc, argv);
				
				// The parent is reading, so we (we are child) are writing.
				if (reading)
				{
					// Don't need to read
					close(toparent[0]);
					
					// Close the current stdout, and duplicate the out descriptor of toparent to stdout.
					close(1);
					dup(toparent[1]);
					
					// Redirect stderr of this child to toparent-out.
					close(2);
					dup(toparent[1]);
					
					// We no longer need this pipe, so close the output descriptor.
					close(toparent[1]);
				}
				else
				{
					// Not reading, so close stdout and stderr.
					close(1);
					close(2);
				}
				if (writing)
				{
					// Parent is writing, so child needs to read. Close tochild[1], we dont need it.
					close(tochild[1]);
					
					// Attach stdin to tochild[0].
					close(0);
					dup(tochild[0]);
					
					// Close, as we no longer need it.
					close(tochild[0]);
				}
				else // not writing, so close stdin
					close(0);
                
				// Execute a new process in a new process image.
				execvp(argv[0], argv);
				
				// If we get here, an error occurred
				_exit(-1);
			}
			
			// If we get here, we are in the parent process, as the child has exited.
			
			MCS_checkprocesses();
			
			if (reading)
			{
				close(toparent[1]);
				MCS_mac_nodelay(toparent[0]);
				// Store the in handle for the "process".
				MCprocesses[index].ihandle = MCsystem -> OpenFd(toparent[0], kMCOpenFileModeRead);
			}
			if (writing)
			{
				close(tochild[0]);
				// Store the out handle for the "process".
				MCprocesses[index].ohandle = MCsystem -> OpenFd(tochild[1], kMCOpenFileModeWrite);
			}
		}
	}
	else
	{
		OSStatus t_status;
		t_status = noErr;
		
		AuthorizationRef t_auth;
		t_auth = nil;
		if (t_status == noErr)
			t_status = AuthorizationCreate(nil, kAuthorizationEmptyEnvironment, kAuthorizationFlagDefaults, &t_auth);
		
		if (t_status == noErr)
		{
			AuthorizationItem t_items =
			{
				kAuthorizationRightExecute, 0,
				NULL, 0
			};
			AuthorizationRights t_rights =
			{
				1, &t_items
			};
			AuthorizationFlags t_flags =
            kAuthorizationFlagDefaults |
            kAuthorizationFlagInteractionAllowed |
            kAuthorizationFlagPreAuthorize |
            kAuthorizationFlagExtendRights;
			t_status = AuthorizationCopyRights(t_auth, &t_rights, nil, t_flags, nil);
		}
		
		FILE *t_stream;
		t_stream = nil;
		if (t_status == noErr)
		{
			char *t_arguments[] =
			{
				"-elevated-slave",
				nil
			};
            
            MCAutoMallocPointer<char> t_cmd;
            uindex_t t_ignored;
            
            /* UNCHECKED */ MCStringConvertToUTF8(MCcmd, &t_cmd, t_ignored);
            
			t_status = AuthorizationExecuteWithPrivileges(t_auth, *t_cmd, kAuthorizationFlagDefaults, t_arguments, &t_stream);
		}
		
		uint32_t t_pid;
		t_pid = 0;
		if (t_status == noErr)
		{
			// Split the arguments
			uint32_t t_argc;
			char **t_argv;
			MCAutoStringRefAsUTF8String t_document;
            MCAutoStringRefAsUTF8String t_name_dup;
            
            if(t_document.Lock(doc) && t_name_dup.Lock(MCNameGetString(name)))
            {
                startprocess_create_argv((char*)*t_name_dup,(char*)*t_document, t_argc, t_argv);
                startprocess_write_uint32_to_fd(fileno(t_stream), t_argc);
                for(uint32_t i = 0; i < t_argc; i++)
                    startprocess_write_cstring_to_fd(fileno(t_stream), t_argv[i]);
                if (!startprocess_read_uint32_t_from_fd(fileno(t_stream), t_pid))
                    t_status = errAuthorizationToolExecuteFailure;
                
                delete[] t_argv;
            }
            else
                t_status = errAuthorizationToolExecuteFailure;
		}
		
		if (t_status == noErr)
		{
			MCprocesses[MCnprocesses++].pid = t_pid;
			MCS_checkprocesses();
			
			if (reading)
			{
				int t_fd;
				t_fd = dup(fileno(t_stream));
				MCS_mac_nodelay(t_fd);
				MCprocesses[index].ihandle = MCsystem -> OpenFd(t_fd, kMCOpenFileModeRead);
			}
			if (writing)
				MCprocesses[index].ohandle = MCsystem -> OpenFd(dup(fileno(t_stream)), kMCOpenFileModeWrite);
			
			noerror = True;
		}
		else
			noerror = False;
		
		if (t_stream != nil)
			fclose(t_stream);
		
		if (t_auth != nil)
			AuthorizationFree(t_auth, kAuthorizationFlagDefaults);
	}
	
	if (!noerror || MCprocesses[index].pid == -1 || MCprocesses[index].pid == 0)
	{
		if (noerror)
			MCprocesses[index].pid = 0;
		MCresult->sets("not opened");
	}
	else
		MCresult->clear(False);

    
    delete t_doc;

}
