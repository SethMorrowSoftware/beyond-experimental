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

// The programs that the Windows engine starts. (These were in dskw32.cpp.)

#include "prefix.h"
#include <AclAPI.h>

#include "globdefs.h"
#include "parsedef.h"
#include "filedefs.h"
#include "objdefs.h"
#include "mcio.h"
#include "system.h"

#include "exec.h"
#include "globals.h"
#include "osspec.h"
#include "mcerror.h"
#include "util.h"
#include "stack.h"
#include "text.h"
#include "notify.h"
#include "variable.h"

#include "w32dc.h"
#include "w32dsk-legacy.h"
#include "dskw32process.h"

////////////////////////////////////////////////////////////////////////////////

/* thread created to read data from child process's pipe */
static bool s_finished_reading = false;

static void readThreadDone(void *param)
{
	s_finished_reading = true;
}

static DWORD readThread(Streamnode *process)
{
	DWORD nread;
	uint32_t t_bufsize = READ_PIPE_SIZE;
	char* t_buffer = new (nothrow) char[t_bufsize];

	while (process -> ihandle != NULL)
	{
		if (!PeekNamedPipe(process -> ihandle -> GetFilePointer(), NULL, 0, NULL, &nread, NULL))
			break;
		if (nread == 0)
		{
			if (WaitForSingleObject(process -> phandle, 0) != WAIT_TIMEOUT)
				break;
			Sleep(100);
			continue;
		}
		if (!ReadFile(process -> ihandle -> GetFilePointer(), (LPVOID)t_buffer,
				t_bufsize, &nread, NULL)
		        || nread == 0)
					break;
		
		/* UNCHECKED */ process -> ohandle -> Write(t_buffer, nread);
	}

	delete[] t_buffer;
	MCNotifyPush(readThreadDone, nil, false, false);

	return 0;
}

////////////////////////////////////////////////////////////////////////////////

static bool read_blob_from_pipe(HANDLE p_pipe, void*& r_data, uint32_t& r_data_length)
{
	uint32_t t_amount;
	DWORD t_read;
	if (!ReadFile(p_pipe, &t_amount, sizeof(uint32_t), &t_read, NULL) ||
		t_read != sizeof(uint32_t))
		return false;

	void *t_buffer;
	t_buffer = malloc(t_amount);
	if (t_buffer == nil)
		return false;

	if (!ReadFile(p_pipe, t_buffer, t_amount, &t_read, NULL) ||
		t_read != t_amount)
		return false;

	r_data = t_buffer;
	r_data_length = t_amount;

	return true;
}

static bool write_blob_to_pipe(HANDLE p_pipe, uint32_t p_count, const void *p_data)
{
	DWORD t_written;
	if (!WriteFile(p_pipe, &p_count, sizeof(p_count), &t_written, NULL) ||
		t_written != 4)
		return false;
	if (!WriteFile(p_pipe, p_data, p_count, &t_written, NULL) ||
		t_written != p_count)
		return false;
	return true;
}

// MW-2010-05-11: This call is only present on Vista and above, which is the place we
//   need it - so weakly bind.
typedef DWORD (APIENTRY *GetProcessIdOfThreadPtr)(HANDLE thread);
static DWORD DoGetProcessIdOfThread(HANDLE p_thread)
{
	// We can safely assume that the kernel dll is loaded!
	HMODULE t_module;
	t_module = GetModuleHandleA("Kernel32.dll");
	if (t_module == NULL)
		return -1;

	// Resolve the symbol
	void *t_ptr;
	t_ptr = GetProcAddress(t_module, "GetProcessIdOfThread");
	if (t_ptr == NULL)
		return -1;

	// Call it
	return ((GetProcessIdOfThreadPtr)t_ptr)(p_thread);
}

////////////////////////////////////////////////////////////////////////////////

bool MCWindowsProcesses::Shell(MCStringRef p_command, MCDataRef& r_data, int& r_retcode)
{
    IO_cleanprocesses();
    SECURITY_ATTRIBUTES saAttr;
    /* Set the bInheritHandle flag so pipe handles are inherited. */
    saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
    saAttr.bInheritHandle = TRUE;
    saAttr.lpSecurityDescriptor = NULL;
    
    Boolean created = True;
    HANDLE hChildStdinRd = NULL;
    HANDLE hChildStdinWr = NULL;
    HANDLE hChildStdoutRd = NULL;
    HANDLE hChildStdoutWr = NULL;
    HANDLE hChildStderrWr = NULL;
    if (!CreatePipe(&hChildStdoutRd, &hChildStdoutWr, &saAttr, 0)
        || !CreatePipe(&hChildStdinRd, &hChildStdinWr, &saAttr, 0))
        created = False;
    
    // MW-2012-08-06: [[ Bug 10161 ]] Make sure our ends of the pipes are not inherited
    //   into the child.
    if (!SetHandleInformation(hChildStdoutRd, HANDLE_FLAG_INHERIT, 0) ||
        !SetHandleInformation(hChildStdinWr, HANDLE_FLAG_INHERIT, 0))
        created = False;
    
    PROCESS_INFORMATION piProcInfo;
    STARTUPINFOW siStartInfo;
    memset(&siStartInfo, 0, sizeof(STARTUPINFOA));
    siStartInfo.cb = sizeof(STARTUPINFOA);
    siStartInfo.dwFlags = STARTF_USESTDHANDLES;
    siStartInfo.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    if (MChidewindows)
        siStartInfo.wShowWindow = SW_HIDE;
    else
        siStartInfo.wShowWindow = SW_SHOW;
    siStartInfo.hStdInput = hChildStdinRd;
    siStartInfo.hStdOutput = hChildStdoutWr;
    
	MCStringRef t_cmd;
    // SN-2014-06-16 [[ Bug 12648 ]] Shell command does not accept spaces despite being quoted (Windows)
    // Fix for 7
	/* UNCHECKED */ MCStringFormat(t_cmd, "%@ /C \"%@\"", MCshellcmd, p_command);
	MCAutoStringRefAsLPWSTR t_wcmd;
	t_wcmd . Lock(t_cmd);
    MCU_realloc((char **)&MCprocesses, MCnprocesses,
                MCnprocesses + 1, sizeof(Streamnode));
    uint4 index = MCnprocesses;
    MCprocesses[index].name = (MCNameRef)MCValueRetain(MCM_shell);
    MCprocesses[index].read_to_end = false;
    MCprocesses[index].mode = OM_NEITHER;
    MCprocesses[index].ohandle = new (nothrow) MCMemoryFileHandle;
	MCprocesses[index].ihandle = MCWindowsPipeFileHandleCreate((MCWinSysHandle)hChildStdoutRd);
    if (created)
    {
        HANDLE phandle = GetCurrentProcess();
        DuplicateHandle(phandle, hChildStdoutWr, phandle, &hChildStderrWr,
                        0, TRUE, DUPLICATE_SAME_ACCESS);
        siStartInfo.hStdError = hChildStderrWr;
        DWORD threadID = 0;
        if (CreateProcessW(NULL, *t_wcmd, NULL, NULL, TRUE, CREATE_NEW_CONSOLE,
                           NULL, NULL, &siStartInfo, &piProcInfo))
        {
            MCprocesses[MCnprocesses].pid = piProcInfo.dwProcessId;
            MCprocesses[MCnprocesses++].phandle = (MCWinSysHandle)piProcInfo.hProcess;
            MCprocesses[index].thandle = (MCWinSysHandle)CreateThread(NULL, 0,	(LPTHREAD_START_ROUTINE)readThread, &MCprocesses[index], 0, &threadID);
            if (MCprocesses[index].thandle == NULL)
                created = False;
            else
                SetThreadPriority(MCprocesses[index].thandle, THREAD_PRIORITY_HIGHEST);
        }
        else
        {
            MCS_seterrno(GetLastError());
            created = False;
        }
    }
    BOOL isclosed = CloseHandle(hChildStdinRd);
    isclosed = CloseHandle(hChildStdinWr);
    isclosed = CloseHandle(hChildStdoutWr);
    isclosed = CloseHandle(hChildStderrWr);
    if (!created)
    {
        CloseHandle(hChildStdoutRd);
        Sleep(0);
        MCeerror->add(EE_SHELL_BADCOMMAND, 0, 0, t_cmd);
		MCValueRelease(t_cmd);
        return false;
    }
    
    s_finished_reading = false;
    
    do
    {
        if (MCscreen->wait(READ_INTERVAL, False, False))
        {
            MCeerror->add(EE_SHELL_ABORT, 0, 0, t_cmd);
            if (MCprocesses[index].pid != 0)
            {
                TerminateProcess(MCprocesses[index].phandle, 0);
                MCprocesses[index].pid = 0;
                TerminateThread(MCprocesses[index].thandle, 0);
                CloseHandle(piProcInfo.hProcess);
                CloseHandle(piProcInfo.hThread);
            }
            MCS_close(MCprocesses[index].ihandle);
            MCprocesses[index].ihandle = nil;
            IO_cleanprocesses();                
			MCValueRelease(t_cmd);
            return false;
        }
    }
    while(!s_finished_reading);
    CheckProcesses();
    if (MCprocesses[index].pid == 0)
    {
        Sleep(0);
        TerminateThread(MCprocesses[index].thandle, 0);
        CloseHandle(piProcInfo.hProcess);
        CloseHandle(piProcInfo.hThread);
    }

    r_retcode = MCprocesses[index].retcode;

	void *t_buffer;
	uint32_t t_buf_size;
	bool t_success;

	t_success = MCS_closetakingbuffer_uint32(MCprocesses[index].ohandle, t_buffer, t_buf_size) == IO_NORMAL;
    MCprocesses[index].ohandle = nil;
    
    IO_cleanprocesses();
    MCValueRelease(t_cmd);

	if (t_success)
		t_success = MCDataCreateWithBytes((byte_t*) t_buffer, t_buf_size, r_data);

	delete[] t_buffer;
	return t_success;
}

void MCWindowsProcesses::CheckProcesses(void)
{
    uint2 i;
    for (i = 0 ; i < MCnprocesses ; i++)
        if (MCprocesses[i].phandle != NULL)
        {
            DWORD err = WaitForSingleObject(MCprocesses[i].phandle, 0);
            if (err == WAIT_OBJECT_0 || err == WAIT_FAILED)
            {
                // MW-2010-05-17: Make sure we keep the process around long enough to
                //   read in all its data.
                uint32_t t_available;
                if (MCprocesses[i].ihandle == NULL || !PeekNamedPipe(MCprocesses[i].ihandle->GetFilePointer(), NULL, 0, NULL, (DWORD *)&t_available, NULL))
                    t_available = 0;
                // Check the other processes, though: one finished process with
                // unread output shouldn't stop the others being marked finished.
                if (t_available != 0)
                    continue;
                
                // MW-2010-10-25: [[ Bug 9134 ]] The stream of a process that has
                //   ended used to be marked 'ATEOF' here. Its handle needs no
                //   mark now: the engine closes its copy of the process's end
                //   of the pipe once the process has started, so the pipe
                //   breaks when the process exits and MCStdioFileHandle::Read
                //   takes ERROR_BROKEN_PIPE as the end of file (checked by
                //   TestReadFromProcessUntilEOF in tests/lcs/core/files).

                DWORD retcode;
                GetExitCodeProcess(MCprocesses[i].phandle, &retcode);
                MCprocesses[i].retcode = retcode;
                MCprocesses[i].pid = 0;
                MCprocesses[i].phandle = NULL;
                Sleep(0);
                if (MCprocesses[i].thandle != NULL)
                {
                    TerminateThread(MCprocesses[i].thandle, 0);
                    MCprocesses[i].thandle = NULL;
                }
            }
        }
}

// MW-2010-05-09: Updated to add 'elevated' parameter for executing binaries
//   at increased privilege level.
bool MCWindowsProcesses::StartProcess(MCNameRef p_name, MCStringRef p_doc, intenum_t p_mode, Boolean p_elevated)
{
    Boolean reading = p_mode == OM_READ || p_mode == OM_UPDATE;
    Boolean writing = p_mode == OM_APPEND || p_mode == OM_WRITE || p_mode == OM_UPDATE;
    MCU_realloc((char **)&MCprocesses, MCnprocesses, MCnprocesses + 1,
                sizeof(Streamnode));
    MCprocesses[MCnprocesses].name = (MCNameRef)MCValueRetain(p_name);
    MCprocesses[MCnprocesses].read_to_end = false;
    MCprocesses[MCnprocesses].mode = (Open_mode)p_mode;
    MCprocesses[MCnprocesses].ihandle = NULL;
    MCprocesses[MCnprocesses].ohandle = NULL;
    MCprocesses[MCnprocesses].phandle = NULL; //process handle
    MCprocesses[MCnprocesses].thandle = NULL; //child thread handle
    
    SECURITY_ATTRIBUTES saAttr;
    saAttr.nLength = sizeof(SECURITY_ATTRIBUTES);
    saAttr.bInheritHandle = TRUE;
    saAttr.lpSecurityDescriptor = NULL;
    
    Boolean created = True;
    HANDLE t_process_handle = NULL;
    DWORD t_process_id = 0;
    HANDLE hChildStdinWr = NULL;
    HANDLE hChildStdoutRd = NULL;
    const char *t_error;
    t_error = nil;
    if (created)
    {
        MCAutoStringRef t_cmdline;
        if (p_doc != nil && !MCStringIsEmpty(p_doc))
			/* UNCHECKED */ MCStringFormat(&t_cmdline, "%@ \"%@\"", p_name, p_doc);
        else
            t_cmdline = (MCStringRef) MCValueRetain(MCNameGetString(p_name));
        
        // There's no such thing as Elevation before Vista (majorversion 6)
        if (!p_elevated || MCmajorosversion < MCOSVersionMake(6,0,0))
        {
            HANDLE hChildStdinRd = NULL;
            HANDLE hChildStdoutWr = NULL;
            HANDLE hChildStderrWr = NULL;
            if (!CreatePipe(&hChildStdoutRd, &hChildStdoutWr, &saAttr, 0)
				|| !CreatePipe(&hChildStdinRd, &hChildStdinWr, &saAttr, 0))
                created = False;
            else
            {
                // Make sure we turn off inheritence for the read side of stdout and write side of stdin
                SetHandleInformation(hChildStdoutRd, HANDLE_FLAG_INHERIT, 0);
                SetHandleInformation(hChildStdinWr, HANDLE_FLAG_INHERIT, 0);
                
                // Clone the write handle to be stderr too
                HANDLE phandle = GetCurrentProcess();
                DuplicateHandle(phandle, hChildStdoutWr, phandle, &hChildStderrWr, 0, TRUE, DUPLICATE_SAME_ACCESS);
            }
            
            if (created)
            {
                PROCESS_INFORMATION piProcInfo;
                STARTUPINFOW siStartInfo;
                memset(&siStartInfo, 0, sizeof(STARTUPINFOW));
                siStartInfo.cb = sizeof(STARTUPINFOW);
                siStartInfo.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
                if (MChidewindows)
                    siStartInfo.wShowWindow = SW_HIDE;
                else
                    siStartInfo.wShowWindow = SW_SHOW;
                siStartInfo.hStdInput = hChildStdinRd;
                siStartInfo.hStdOutput = hChildStdoutWr;
                siStartInfo.hStdError = hChildStderrWr;

				MCAutoStringRefAsLPWSTR t_cmdline_wstr;
				/* UNCHECKED */ t_cmdline_wstr.Lock(*t_cmdline);

                if (CreateProcessW(NULL, *t_cmdline_wstr, NULL, NULL, TRUE, CREATE_NEW_CONSOLE, NULL, NULL, &siStartInfo, &piProcInfo))
                {
                    t_process_handle = piProcInfo . hProcess;
                    t_process_id = piProcInfo . dwProcessId;
                    CloseHandle(piProcInfo . hThread);
                }
                else
                    created = False;
            }
            
            CloseHandle(hChildStdinRd);
            CloseHandle(hChildStdoutWr);
            CloseHandle(hChildStderrWr);
        }
        else
        {
			bool t_access_denied = false;
			created = StartElevatedProcess(*t_cmdline, hChildStdinWr, hChildStdoutRd, t_process_handle, t_process_id, t_access_denied);
			if (!created &&
				t_access_denied)
				t_error = "access denied";
		}
    }
    if (created)
    {
        if (writing)
			MCprocesses[MCnprocesses].ohandle = MCWindowsPipeFileHandleCreate((MCWinSysHandle)hChildStdinWr);
        else
            CloseHandle(hChildStdinWr);

        if (reading)
			MCprocesses[MCnprocesses].ihandle = MCWindowsPipeFileHandleCreate((MCWinSysHandle)hChildStdoutRd);
        else
            CloseHandle(hChildStdoutRd);
    }
    if (!created)
    {
        MCresult->sets(t_error == nil ? "not opened" : t_error);
        MCS_seterrno(GetLastError());
        CloseHandle(hChildStdinWr);
        CloseHandle(hChildStdoutRd);
    }
    else
    {
        MCresult->clear(False);
        MCprocesses[MCnprocesses].pid = t_process_id;
        MCprocesses[MCnprocesses++].phandle = (MCWinSysHandle)t_process_handle;
    }

	if (!created)
		return False;

	return True;
}

BOOL MCWindowsProcesses::StartElevatedProcess(MCStringRef p_cmd_line, HANDLE& r_child_stdin_wr, HANDLE& r_child_stdout_rd, HANDLE& r_child_process, DWORD& r_child_id, bool& r_access_denied)
{
	// Unfortunately, one cannot use any 'CreateProcess' type calls to
    // elevate a process - one must use ShellExecuteEx. This unfortunately
    // means we have no way of *directly* passing things like env vars and
    // std handles to it. Instead, we do the following:
    //   1) Launch ourselves with the parameter '-elevated-slave'
    //   2) Wait until either the target process vanishes, or we get
    //      a thread message posted to us with a pair of pipe handles.
    //   3) Write the command line and env strings to the pipe
    //   4) Wait for a further message with process handle and id
    //   5) Carry on with the handles we were given to start with
    // If the launched process vanished before (4) it is treated as failure.

	// This is true if the slave died at some point during the transaction.
	// Generally meaning that an error occurred which means it can't launch
	// the process we want.
	BOOL t_slave_died = FALSE;
	BOOL t_slave_deaf = FALSE;

	// The slave (mediating) process we run has a specific command-line
	// which encodes the current thread id of this process.
    unichar_t t_parameters[64];
    wsprintfW(t_parameters, L"-elevated-slave%08x", GetCurrentThreadId());

	// We need the command line of the running engine as a wstring.
	MCAutoStringRefAsWString t_slave_wstr;
	// We need the command line of the requested process as a wstring.
	MCAutoStringRefAsWString t_cmd_line_wstr;
	if (!t_slave_wstr.Lock(MCcmd) ||
		!t_cmd_line_wstr.Lock(p_cmd_line))
	{
		t_slave_died = TRUE;
		goto cleanup;
	}

	// This records the Win32 error code if one of the API calls fails.
	DWORD t_error = ERROR_SUCCESS;
	// This is the handle of the slave process used to launch the requested process.
	HANDLE t_slave_process = NULL;
	// This is the thread id of the main thread in the slave process.
	DWORD t_slave_thread_id = 0;
	// This is the slave's security descriptor containing it's sid.
	PSECURITY_DESCRIPTOR t_slave_security_descriptor = NULL;
	PSID t_slave_sid = NULL;
	// This is our security descriptor containing our original DACL.
	PSECURITY_DESCRIPTOR t_master_security_descriptor = NULL;
	PACL t_master_dacl = NULL;
	// This is our augmented DACL.
	PACL t_augmented_master_dacl = NULL;
	// These are the pipes used to communicate first with the slave, and then
	// with the requested process.
	HANDLE t_output_pipe = NULL;
	HANDLE t_input_pipe = NULL;
	// These are our environment strings.
	LPWCH t_env_strings = NULL;
	size_t t_env_length = 0;
	// These are the requested process handle and id.
	HANDLE t_process_handle = NULL;
	DWORD t_process_id = 0;

	// First we run the engine itself as administrator, passing to it our
	// thread-id as part of the command-line arguments.
    SHELLEXECUTEINFOW t_info;
    memset(&t_info, 0, sizeof(SHELLEXECUTEINFOW));
    t_info . cbSize = sizeof(SHELLEXECUTEINFOW);
    t_info . fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI | SEE_MASK_NO_CONSOLE ;
    t_info . hwnd = (HWND)MCdefaultstackptr -> getrealwindow();
    t_info . lpVerb = L"runas";
    t_info . lpFile = *t_slave_wstr;
    t_info . lpParameters = t_parameters;
    t_info . nShow = SW_HIDE;
    if (!ShellExecuteExW(&t_info) ||
		(uintptr_t)t_info . hInstApp < 32)
    {
        if ((uintptr_t)t_info . hInstApp == SE_ERR_ACCESSDENIED)
			r_access_denied = true;

		t_error = GetLastError();
		t_slave_died = TRUE;
		goto cleanup;
	}

	t_slave_process = t_info.hProcess;

	// We now have a process handle, but we need a thread id so that
	// we can notify the slave when to continue. The slave sends us
	// the thread id immediately after launch as a thread message.
    MSG t_msg;
    t_msg . message = WM_QUIT;
    while(!PeekMessageW(&t_msg, (HWND)-1, WM_USER + 10, WM_USER + 10, PM_REMOVE))
        if (MsgWaitForMultipleObjects(1, &t_slave_process, FALSE, INFINITE, QS_POSTMESSAGE) == WAIT_OBJECT_0)
        {
			t_slave_died = TRUE;
            goto cleanup;
        }
		
	if (t_msg.message != WM_USER + 10)
	{
		t_slave_deaf = TRUE;
		goto cleanup;
	}

	t_slave_thread_id = t_msg.wParam;

	// Now we have a process handle, we must allow that process's user to
	// open our process handle with PROCESS_DUP_HANDLE right. This is a
	// multi-step process:
	//   1) First we get the SID of the slave process.
	//   2) Get the current DACL of this process.
	//   3) Add an explicit access right to PROCESS_DUP_HANDLE for the SID
	//      of the slave process to the fetched DACL
	//   4) Set the DACL of our process to the augmented one.

	// Step 1
	if (ERROR_SUCCESS != GetSecurityInfo(
							t_info.hProcess,
							SE_KERNEL_OBJECT,
							OWNER_SECURITY_INFORMATION,
							&t_slave_sid,
							NULL,
							NULL,
							NULL,
							&t_slave_security_descriptor))
	{
		t_error = GetLastError();
		goto cleanup;
	}
	
	// Step 2
	if (ERROR_SUCCESS != GetSecurityInfo(
							GetCurrentProcess(),
							SE_KERNEL_OBJECT,
							DACL_SECURITY_INFORMATION,
							NULL,
							NULL,
							&t_master_dacl,
							NULL,
							&t_master_security_descriptor))
	{
		t_error = GetLastError();
		goto cleanup;
	}

	// Step 3
	EXPLICIT_ACCESS t_explicit_access;
	ZeroMemory(&t_explicit_access, sizeof(EXPLICIT_ACCESS));
	t_explicit_access.grfAccessPermissions = PROCESS_DUP_HANDLE;
	t_explicit_access.grfAccessMode = GRANT_ACCESS;
	t_explicit_access.grfInheritance = NO_INHERITANCE;
	t_explicit_access.Trustee.TrusteeForm = TRUSTEE_IS_SID;
	t_explicit_access.Trustee.TrusteeType = TRUSTEE_IS_UNKNOWN;
	t_explicit_access.Trustee.ptstrName = (LPSTR)t_slave_sid;
	if (ERROR_SUCCESS != SetEntriesInAcl(
							1,
							&t_explicit_access,
							t_master_dacl, &t_augmented_master_dacl))
	{
		t_error = GetLastError();
		goto cleanup;
	}

	// Step 4
	if (ERROR_SUCCESS != SetSecurityInfo(
							GetCurrentProcess(),
							SE_KERNEL_OBJECT,
							DACL_SECURITY_INFORMATION,
							NULL,
							NULL,
							t_augmented_master_dacl,
							NULL))
	{
		t_error = GetLastError();
		goto cleanup;
	}

	// It should now be possible for the slave process to open our process
	// with DUP_HANDLE privilege so we notify it to continue to do so.
	if (!PostThreadMessageA(t_slave_thread_id, WM_NULL, 0, 0))
	{
		t_error = GetLastError();
		goto cleanup;
	}

	// Once the slave has opened us, it will send us some pipe handles which
	// we use (initially) to send the actual command line and environment
	// variables across so the slave can do the appropriate CreateProcess call.
    t_msg . message = WM_QUIT;
    while(!PeekMessageW(&t_msg, (HWND)-1, WM_USER + 10, WM_USER + 10, PM_REMOVE))
        if (MsgWaitForMultipleObjects(1, &t_info . hProcess, FALSE, INFINITE, QS_POSTMESSAGE) == WAIT_OBJECT_0)
        {
            t_slave_died = TRUE;
            goto cleanup;
        }

	if (t_msg.message != WM_USER + 10)
	{
		t_slave_deaf = TRUE;
		goto cleanup;
	}

    t_input_pipe = (HANDLE)t_msg . wParam;
    t_output_pipe = (HANDLE)t_msg . lParam;

	// At this point, the next thing to do is to fetch the environment var
	// strings and then pipe them to the slave.
	t_env_strings = GetEnvironmentStringsW();
    if (t_env_strings != nil)
	{
		// The environment block is terminated with a double-null                           
		t_env_length = 0;
        while(t_env_strings[t_env_length] != '\0' || t_env_strings[t_env_length + 1] != '\0')
            t_env_length += 1;
        t_env_length += 2;
    }

	// We write the requested command line and the current env vars
	// to the slave process next.
	if (!write_blob_to_pipe(t_output_pipe, sizeof(wchar_t) * (MCStringGetLength(p_cmd_line) + 1), *t_cmd_line_wstr) ||
        !write_blob_to_pipe(t_output_pipe, sizeof(wchar_t) * t_env_length, t_env_strings))
	{
		t_slave_deaf = TRUE;
		goto cleanup;
	}

	// Now we wait again for the slave to tell us whether it succeeded
	// in opening the requested process or not.
	t_msg . message = WM_QUIT;
	while(!PeekMessageA(&t_msg, (HWND)-1, WM_USER + 10, WM_USER + 10, PM_REMOVE))
		if (MsgWaitForMultipleObjects(1, &t_info . hProcess, FALSE, INFINITE, QS_POSTMESSAGE) == WAIT_OBJECT_0)
		{
			t_slave_died = TRUE;
			break;
		}

	if (t_msg.message != WM_USER + 10)
	{
		t_slave_deaf = TRUE;
		goto cleanup;
	}

	t_process_id = (DWORD)t_msg.wParam;
	t_process_handle = (HANDLE)t_msg.lParam;

cleanup:
	// If we have an augmented dacl, make sure we reset our dcl to the
	// original.
	if (t_augmented_master_dacl != NULL)
	{
		SetSecurityInfo(GetCurrentProcess(),
						SE_KERNEL_OBJECT,
						DACL_SECURITY_INFORMATION,
						NULL,
						NULL,
						t_master_dacl,
						NULL);
		LocalFree(t_augmented_master_dacl);
	}

	if (t_slave_security_descriptor != NULL)
	{
		LocalFree(t_slave_security_descriptor);
	}
	
	if (t_master_security_descriptor != NULL)
	{
		LocalFree(t_master_security_descriptor);
	}

	// If we have env vars, free them
	if (t_env_strings != NULL)
	{
		FreeEnvironmentStringsW(t_env_strings);
	}

	// If there was an error but the slave did not die we must
	// get it to terminate.
	if (!t_slave_died)
	{
		if (t_error != ERROR_SUCCESS || t_slave_deaf)
		{
			PostThreadMessage(t_slave_thread_id, WM_NULL, 1, 0);
		}
		CloseHandle(t_slave_process);
	}

	if (t_slave_died ||
		t_error != ERROR_SUCCESS ||
		t_slave_deaf)
	{
		return FALSE;
	}

	r_child_stdin_wr = t_output_pipe;
	r_child_stdout_rd = t_input_pipe;
	r_child_process = t_process_handle;
	r_child_id = t_process_id;

	return TRUE;
}

void MCWindowsProcesses::CloseProcess(uint2 p_index)
{
    if (MCprocesses[p_index].thandle  != NULL)
    {
        TerminateThread(MCprocesses[p_index].thandle, 0);
        MCprocesses[p_index].thandle = NULL;
    }
    if (MCprocesses[p_index].ihandle != NULL)
    {
        MCS_close(MCprocesses[p_index].ihandle);
        MCprocesses[p_index].ihandle = NULL;
    }
    if (MCprocesses[p_index].ohandle != NULL)
    {
        MCS_close(MCprocesses[p_index].ohandle);
        MCprocesses[p_index].ohandle = NULL;
    }
    MCprocesses[p_index].mode = OM_NEITHER;
}

void MCWindowsProcesses::Kill(int4 p_pid, int4 p_sig)
{
    uint2 i;
    for (i = 0 ; i < MCnprocesses ; i++)
    {
        if (p_pid == MCprocesses[i].pid)
        {
            if (MCprocesses[i].thandle  != NULL)
            {
                TerminateThread(MCprocesses[i].thandle, 0);
                MCprocesses[i].thandle = NULL;
            }
            TerminateProcess(MCprocesses[i].phandle, 0);
            MCprocesses[i].phandle = NULL;
            MCprocesses[i].pid = 0;
            break;
        }
    }
}

void MCWindowsProcesses::KillAll(void)
{
    uint2 i;
    for (i = 0 ; i < MCnprocesses ; i++)
    {
        //kill MCprocesses[i] here
        if (MCprocesses[i].ihandle != NULL || MCprocesses[i].ohandle != NULL)
            TerminateProcess(MCprocesses[i].phandle, 0);
        MCprocesses[i].phandle = NULL;
    }
}

////////////////////////////////////////////////////////////////////////////////

// MW-2010-05-09: This is bootstrap 'main' that effectively implemented a CreateProcess
//   via 'ShellExecute' 'runas'.
int MCS_windows_elevation_bootstrap_main(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	bool t_success;
	t_success = true;

	// Fetch the thread id (present immediately after '-elevated-slave' as hex).
	uint32_t t_parent_thread_id;
	if (t_success)
	{
		char *t_end;
		t_parent_thread_id = strtoul(lpCmdLine + 15, &t_end, 16);
		if (t_end != lpCmdLine + strlen(lpCmdLine))
			t_success = false;
	}

	// Post our thread id back to the master.
	if (t_success)
	{
		if (!PostThreadMessageA(t_parent_thread_id, WM_USER + 10, GetCurrentThreadId(), 0))
			t_success = false;
	}

	// Open the parent's thread
	HANDLE t_parent_thread;
	t_parent_thread = nil;
	if (t_success)
	{
		t_parent_thread = OpenThread(SYNCHRONIZE | THREAD_QUERY_INFORMATION, FALSE, t_parent_thread_id);
		if (t_parent_thread == nil)
			t_success = false;
	}
	
	// Now we have the thread handle, we wait for a message from the master
	// to tell us to continue after it has allowed this process to open the
	// master process.
    MSG t_msg;
    t_msg . message = WM_QUIT;
    while(!PeekMessageW(&t_msg, (HWND)-1, WM_NULL, WM_NULL, PM_REMOVE))
        if (MsgWaitForMultipleObjects(1, &t_parent_thread, FALSE, INFINITE, QS_POSTMESSAGE) == WAIT_OBJECT_0)
        {
			t_success = false;
			break;
        }

	// If we didn't get a WM_NULL message or get one with wParam == 1
	// then we failed.
	if (t_msg.message != WM_NULL ||
		t_msg.wParam == 1)
		t_success = false;

	// Open the parent's process - this should now be allowed with PROCESS_DUP_HANDLE
	// right due to the fettling in the master process which occurred previously.
	HANDLE t_parent_process;
	t_parent_process = nil;
	if (t_success)
	{
		t_parent_process = OpenProcess(SYNCHRONIZE | PROCESS_DUP_HANDLE, FALSE, DoGetProcessIdOfThread(t_parent_thread));
		if (t_parent_process == nil)
			t_success = false;
	}

	// Create a pipe the write end of which we will give to the parent
	HANDLE t_fromparent_read, t_fromparent_write;
	HANDLE t_toparent_read, t_toparent_write;
	HANDLE t_toparent_write_dup;
	t_fromparent_read = t_fromparent_write = nil;
	t_toparent_read = t_toparent_write = nil;
	t_toparent_write_dup = nil;
	if (t_success)
	{
		SECURITY_ATTRIBUTES t_attr;
		t_attr . nLength = sizeof(SECURITY_ATTRIBUTES);
		t_attr . bInheritHandle = TRUE;
		t_attr . lpSecurityDescriptor = NULL;
		if (!CreatePipe(&t_fromparent_read, &t_fromparent_write, &t_attr, 0) ||
			!CreatePipe(&t_toparent_read, &t_toparent_write, &t_attr, 0) ||
			!DuplicateHandle(GetCurrentProcess(), t_toparent_write, GetCurrentProcess(), &t_toparent_write_dup, 0, TRUE, DUPLICATE_SAME_ACCESS))
			t_success = false;
	}

	// Make sure the ends we are duplicating are not inheritable
	if (t_success)
	{
		SetHandleInformation(t_fromparent_write, HANDLE_FLAG_INHERIT, 0);
		SetHandleInformation(t_toparent_read, HANDLE_FLAG_INHERIT, 0);
	}

	// Duplicate the appropriate ends into the parent
	HANDLE t_parent_data_write, t_parent_data_read;
	t_parent_data_write = nil;
	t_parent_data_read = nil;
	if (t_success)
	{
		if (!DuplicateHandle(GetCurrentProcess(), t_fromparent_write, t_parent_process, &t_parent_data_write, 0, FALSE, DUPLICATE_SAME_ACCESS | DUPLICATE_CLOSE_SOURCE) ||
			!DuplicateHandle(GetCurrentProcess(), t_toparent_read, t_parent_process, &t_parent_data_read, 0, FALSE, DUPLICATE_SAME_ACCESS | DUPLICATE_CLOSE_SOURCE))
			t_success = false;
	}

	// Post the pipe handles to the parent
	if (t_success)
		PostThreadMessageA(t_parent_thread_id, WM_USER + 10, (WPARAM)t_parent_data_read, (LPARAM)t_parent_data_write);

	// Now we must read the command line and env strings
	uint32_t t_cmd_line_length;
	void *t_cmd_line;
	t_cmd_line_length = 0;
	t_cmd_line = nil;
	if (t_success)
		t_success = read_blob_from_pipe(t_fromparent_read, t_cmd_line, t_cmd_line_length);

	uint32_t t_env_strings_length;
	void *t_env_strings;
	t_env_strings_length = 0;
	t_env_strings = nil;
	if (t_success)
		t_success = read_blob_from_pipe(t_fromparent_read, t_env_strings, t_env_strings_length);

	// If we succeeded in reading those, we are all set to create the process
	HANDLE t_process_handle, t_thread_handle;
	DWORD t_process_id;
	t_thread_handle = NULL;
	t_process_handle = NULL;
	t_process_id = 0;
	if (t_success)
	{
		PROCESS_INFORMATION piProcInfo;
		STARTUPINFOW siStartInfo;
		memset(&siStartInfo, 0, sizeof(STARTUPINFOW));
		siStartInfo.cb = sizeof(STARTUPINFOW);
		siStartInfo.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
		siStartInfo.wShowWindow = SW_HIDE;
		siStartInfo.hStdInput = t_fromparent_read;
		siStartInfo.hStdOutput = t_toparent_write;
		siStartInfo.hStdError = t_toparent_write_dup;
		if (CreateProcessW(NULL, (LPWSTR)t_cmd_line, NULL, NULL, TRUE, CREATE_UNICODE_ENVIRONMENT | CREATE_NEW_CONSOLE | CREATE_SUSPENDED, t_env_strings, NULL, &siStartInfo, &piProcInfo))
		{
			t_process_handle = piProcInfo . hProcess;
			t_process_id = piProcInfo . dwProcessId;
			t_thread_handle = piProcInfo . hThread;
		}
		else
		{
			DWORD t_error;
			t_error = GetLastError();
			t_success = false;
		}
	}

	// If the process started, then try to duplicate its handle into the parent
	HANDLE t_parent_process_handle;
	t_parent_process_handle = NULL;
	if (t_success)
	{
		if (!DuplicateHandle(GetCurrentProcess(), t_process_handle, t_parent_process, &t_parent_process_handle, 0, FALSE, DUPLICATE_SAME_ACCESS))
			t_success = false;
	}

	// Now tell the parent process about the handle and id
	if (t_success)
		PostThreadMessage(t_parent_thread_id, WM_USER + 10, (WPARAM)t_process_id, (LPARAM)t_parent_process_handle);

	// If everything happened as we expected, resume the process. Otherwise we
	// terminate it.
	if (t_success)
		ResumeThread(t_thread_handle);
	else
		TerminateProcess(t_process_handle, 0);

	// Free up our resources
	free(t_env_strings);
	free(t_cmd_line);
	if (t_thread_handle != nil)
		CloseHandle(t_thread_handle);
	if (t_process_handle != nil)
		CloseHandle(t_process_handle);
	if (t_fromparent_read != nil)
		CloseHandle(t_fromparent_read);
	if (t_toparent_write != nil)
		CloseHandle(t_toparent_write);
	if (t_toparent_write_dup != nil)
		CloseHandle(t_toparent_write_dup);
	if (t_parent_thread != nil)
		CloseHandle(t_parent_thread);
	if (t_parent_process != nil)
		CloseHandle(t_parent_process);

	return 0;
}
