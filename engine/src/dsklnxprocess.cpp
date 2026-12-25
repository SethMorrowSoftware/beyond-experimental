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
   Seth Morrow (2026), Mark Wieder (2026), Emily-Elizabeth Howard (2026) and
   Stam Kapetanakis (2026); its Git history and CHANGELOG.md say what
   changed. */

// The programs that the Linux engine starts. (These were in dsklnx.cpp.)

#include "lnxprefix.h"

#include "osspec.h"
#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"
#include "system.h"
#include "foundation.h"

#include "mcerror.h"
#include "util.h"
#include "globals.h"

#include "dsklnxprocess.h"
#include "dskunxprocess.h"

#include <sys/wait.h>
#include <fcntl.h>

// SN-2014-12-17: [[ Bug 14220 ]] Server should not wait put rather poll
#include <poll.h>

////////////////////////////////////////////////////////////////////////////////

// TS-2008-03-03 : Make this global so that MCS_checkprocesses () can look at it
// and figure out if one of its children have already been waited on in the
// SIGCHLD handler.
pid_t waitedpid;

////////////////////////////////////////////////////////////////////////////////

Boolean MCS_lnx_nodelay(int4 fd)
{
	return fcntl(fd, F_SETFL, (fcntl(fd, F_GETFL, 0) & O_APPEND) | O_NONBLOCK)
           >= 0;
}

// Reads what a shell command still has to write
static IO_stat MCS_lnx_shellread(int fd, MCUnixOutput& x_output)
{
    MCshellfd = fd;
    while (True)
    {
        MCUnixOutput::Result t_read = x_output.Read(fd);
        if (t_read == MCUnixOutput::kEnd)
            break;
        if (t_read == MCUnixOutput::kTooMuch)
        {
            MCshellfd = -1;
            return IO_ERROR;
        }
        if (t_read == MCUnixOutput::kNothingYet)
        {
            MCU_play();

            // SN-2014-12-17: [[ Bug 14220 ]] The server wasn't waiting pre-7.0
#ifdef _SERVER
            pollfd t_poll_fd;
            t_poll_fd . fd = fd;
            t_poll_fd . events = POLLIN;
            t_poll_fd . revents = 0;

            // SN-2015-02-12: [[ Bug 14441 ]] poll might as well get signal interrupted
            //  and we don't want to miss the reading for that only reason.
            // OXT-Beyond, from HyperXTalk (Stam Kapetanakis, 2026-11-06):
            //  the old test went on looping after a poll that SUCCEEDED
            //  whenever errno held something other than EAGAIN, EINTR or
            //  EWOULDBLOCK, and errno there is only whatever came before
            //  (the read() above, MCU_play, a signal handler). poll then
            //  answered 1 (POLLIN or POLLHUP) at once, every time, and the
            //  engine spun at 100% CPU. Now only a poll that was itself
            //  interrupted is tried again; one that failed outright ends
            //  the read as an error rather than looping on it. A poll that
            //  succeeds goes back to read() exactly as before.
            int t_result;
            do
            {
                t_result = poll(&t_poll_fd, 1, -1);
            }
            while (t_result == -1 && (errno == EINTR || errno == EAGAIN));

            if (t_result == -1)
            {
                MCshellfd = -1;
                return IO_ERROR;
            }
#else
            if (MCscreen->wait(READ_INTERVAL, False, True))
            {
                MCshellfd = -1;
                return IO_ERROR;
            }
#endif
        }
    }
    MCshellfd = -1;
    return IO_NORMAL;
}

////////////////////////////////////////////////////////////////////////////////

static void add_system_error(const char *p_function)
{
    int t_error = errno;
    MCeerror->add(EE_SYSTEM_FUNCTION, 0, 0, p_function);
    MCeerror->add(EE_SYSTEM_CODE, 0, 0, t_error);
    MCeerror->add(EE_SYSTEM_MESSAGE, 0, 0, strerror(t_error));
}

bool MCLinuxProcesses::Shell(MCStringRef p_filename, MCDataRef& r_data, int& r_retcode)
{
    IO_cleanprocesses();

    MCUnixPipe t_to_shell, t_from_shell;
    if (!t_to_shell.Open() || !t_from_shell.Open())
    {
        add_system_error("pipe");
        // SN-2015-01-29: [[ Bug 14462 ]] Should return false, not true
        return false;
    }

    int4 index = MCnprocesses;
    MCU_realloc((char **)&MCprocesses, MCnprocesses,
                MCnprocesses + 1, sizeof(Streamnode));
    MCprocesses[MCnprocesses].pid = 0;
    MCprocesses[MCnprocesses].name = (MCNameRef)MCValueRetain(MCM_shell);
    MCprocesses[MCnprocesses].read_to_end = false;
    MCprocesses[MCnprocesses].mode = OM_NEITHER;
    MCprocesses[MCnprocesses].ohandle = NULL;
    MCprocesses[MCnprocesses].ihandle = NULL;
    MCprocesses[MCnprocesses].retcode = 0;
    MCnprocesses++;

    MCAutoStringRefAsSysString t_shellcmd_sys;
    /* UNCHECKED */ t_shellcmd_sys.Lock(MCshellcmd);

    const char *t_arguments[] = { *t_shellcmd_sys, "-s", NULL };
    MCUnixProgram t_shell;
    t_shell.path = *t_shellcmd_sys;
    t_shell.arguments = (char *const *)t_arguments;
    t_shell.input = t_to_shell.GetReadEnd();
    t_shell.output = t_from_shell.GetWriteEnd();

    pid_t t_shell_pid = MCUnixStartProgram(t_shell);
    if (t_shell_pid == -1)
    {
        add_system_error("fork");
        // SN-2015-01-29: [[ Bug 14462 ]] Should return false, not true
        return false;
    }
    MCprocesses[index].pid = t_shell_pid;

    CheckProcesses();
    t_to_shell.CloseReadEnd();
    t_from_shell.CloseWriteEnd();

    MCAutoStringRefAsSysString t_filename_sys;
    /* UNCHECKED */ t_filename_sys.Lock(p_filename);

    // The shell reads the command as it comes to each line of it, and what
    // it runs may write meanwhile
    MCUnixOutput t_output;
    bool t_success = MCUnixWriteAll(t_to_shell.GetWriteEnd(), *t_filename_sys, strlen(*t_filename_sys), t_from_shell.GetReadEnd(), t_output) &&
                     MCUnixWriteAll(t_to_shell.GetWriteEnd(), "\n", 1, t_from_shell.GetReadEnd(), t_output);
    t_to_shell.CloseWriteEnd();

    if (t_success)
        t_success = MCS_lnx_shellread(t_from_shell.GetReadEnd(), t_output) == IO_NORMAL;
    t_from_shell.CloseReadEnd();

    if (!t_success)
    {
        MCeerror->add
        (EE_SHELL_ABORT, 0, 0);
        if (MCprocesses[index].pid != 0)
            Kill(MCprocesses[index].pid, SIGKILL);
    }

    size_t t_length = 0;
    byte_t *t_bytes = (byte_t *)t_output.Take(t_length);
    if (t_bytes == NULL)
        return false;
    if (!MCDataCreateWithBytesAndRelease(t_bytes, t_length, r_data))
        return false;
    if (!t_success)
        return true;

    CheckProcesses();

    // SN-2015-02-09: [[ Bug 14441 ]] We want to avoid the waiting time
    //  that MCScreen->wait can bring, and which was avoided in
    //  MCPosixSystem::Shell
#ifdef _SERVER
    // From HyperXTalk (Stam Kapetanakis, pull request #650): the exit
    // code of the child is kept. CheckProcesses, just above, has usually
    // reaped the child already: it stored the exit code and set the slot's
    // pid to 0. The old code then called waitpid with that 0, which
    // waits for any child in the process group. With no other child it
    // failed and the status it had zeroed was stored, so the result
    // after shell() was always empty on the Linux server. With another
    // child still running (an open process) it answered 0, and the kill
    // that followed was kill(0, SIGKILL), which killed the whole process
    // group, the server itself included. With a pid of 0 there is
    // nothing left to wait for, and neither call is made.
    pid_t t_pid = MCprocesses[index].pid;
    if (t_pid != 0)
    {
        int t_wait_stat = 0;
        pid_t t_wait_result;
        t_wait_result = waitpid(t_pid, &t_wait_stat, WNOHANG);

        // OXT-Beyond: a child closes its output as it exits, a moment
        // before it can be reaped, so one that has just ended may not be
        // reapable yet. Give it up to 20 ms (polled each millisecond)
        // before it is taken for one that runs on, so that its own exit
        // code is reported, not the one of the kill below.
        for (int t_try = 0; t_wait_result == 0 && t_try < 20; t_try++)
        {
            usleep(1000);
            t_wait_result = waitpid(t_pid, &t_wait_stat, WNOHANG);
        }

        if (t_wait_result == 0)
        {
            // It has closed its output but has not gone yet. Do not wait
            // for it to finish in its own time (bug 14441).
            Kill(t_pid, SIGKILL);
            do
            {
                t_wait_result = waitpid(t_pid, &t_wait_stat, 0);
            }
            while (t_wait_result == -1 && errno == EINTR);
        }

        // Only a status this waitpid collected is stored; any other
        // answer leaves the exit code as CheckProcesses stored it.
        if (t_wait_result == t_pid)
            MCprocesses[index].retcode = WEXITSTATUS(t_wait_stat);

        // The child is gone, so its pid is forgotten: left in the table,
        // every later CheckProcesses would waitpid for a process that is
        // no longer a child.
        MCprocesses[index].pid = 0;
    }
#else

    if (MCprocesses[index].pid != 0)
    {
        uint2 count = SHELL_COUNT;
        while (count--)
        {
            if (MCscreen->wait(SHELL_INTERVAL, False, False))
            {
                if (MCprocesses[index].pid != 0)
                    Kill(MCprocesses[index].pid, SIGKILL);
                // SN-2015-01-29: [[ Bug 14462 ]] Should return false, not true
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
#endif

    r_retcode = MCprocesses[index].retcode;
    return true;
}

void MCLinuxProcesses::CheckProcesses(void)
{
    for (int i = 0; i < MCnprocesses; ++i)
    {
        pid_t t_pid = MCprocesses[i].pid;
        if (t_pid <= 0)
            continue; /* No PID in this table slot */

        if (t_pid == waitedpid)
            continue; /* This PID was already dealt with in signal handler */

        int t_wait_status = 0;
        pid_t t_wait_pid = waitpid(t_pid, &t_wait_status, WNOHANG);
        if (t_wait_pid != t_pid)
            continue; /* Process hasn't exited or is not a child */

        if (MCprocesses[i].ihandle != nullptr)
            clearerr(static_cast<FILE*>(MCprocesses[i].ihandle->GetFilePointer()));
        MCprocesses[i].pid = 0;
        MCprocesses[i].retcode = WEXITSTATUS(t_wait_status);
    }
}

bool MCLinuxProcesses::StartProcess(MCNameRef p_name, MCStringRef p_doc, intenum_t p_mode, Boolean p_elevated)
{
    Boolean noerror = True;
    Boolean reading = p_mode == OM_READ || p_mode == OM_UPDATE;
    Boolean writing = p_mode == OM_APPEND || p_mode == OM_WRITE || p_mode == OM_UPDATE;
    uint2 index = MCnprocesses;
    MCU_realloc((char **)&MCprocesses, MCnprocesses, MCnprocesses + 1,
                sizeof(Streamnode));
    MCprocesses[MCnprocesses].name = (MCNameRef)MCValueRetain(p_name);
    MCprocesses[MCnprocesses].read_to_end = false;
    MCprocesses[MCnprocesses].mode = (Open_mode)p_mode;
    MCprocesses[MCnprocesses].ihandle = NULL;
    MCprocesses[MCnprocesses].ohandle = NULL;

    if (!p_elevated)
    {
        MCAutoStringRefAsSysString t_name_sys;
        // SN-2014-08-22: [[ Bug 12903 ]] t_doc_sys was only defined in the
        //  bock it locks the document string.
        MCAutoStringRefAsSysString t_doc_sys;
        /* UNCHECKED */ t_name_sys.Lock(MCNameGetString(p_name));

        MCAutoPointer<char[]> t_name = strclone(*t_name_sys);
        char *t_name_and_doc[] = { *t_name, NULL, NULL };
        char **t_split = NULL;
        char **t_arguments = t_name_and_doc;
        if (p_doc == NULL || MCStringGetNativeCharAtIndex(p_doc, 0) == '\0')
        {
            uint32_t t_count;
            noerror = MCUnixSplitCommandLine(*t_name, t_split, t_count);
            t_arguments = t_split;
        }
        else
        {
            /* UNCHECKED */ t_doc_sys.Lock(p_doc);
            t_name_and_doc[1] = (char *)*t_doc_sys;
        }

        MCUnixPipe t_to_program, t_from_program;
        if ((reading && !t_from_program.Open()) || (writing && !t_to_program.Open()))
            noerror = False;
        if (noerror)
        {
            MCUnixProgram t_program;
            t_program.path = t_arguments[0];
            t_program.search_path = true;
            t_program.arguments = t_arguments;
            t_program.input = t_to_program.GetReadEnd();
            t_program.output = t_from_program.GetWriteEnd();
            MCprocesses[index].pid = MCUnixStartProgram(t_program);
            MCnprocesses++;

            CheckProcesses();
            if (reading)
            {
                MCS_lnx_nodelay(t_from_program.GetReadEnd());
                MCprocesses[index].ihandle = OpenFd(t_from_program.TakeReadEnd(), kMCOpenFileModeRead);
            }
            if (writing)
                MCprocesses[index].ohandle = OpenFd(t_to_program.TakeWriteEnd(), kMCOpenFileModeWrite);
        }
        delete[] t_split;
    }
    else
    {
        extern bool MCSystemOpenElevatedProcess(MCStringRef p_command, int32_t& r_pid, int32_t& r_input_fd, int32_t& r_output_fd);
        int32_t t_pid, t_input_fd, t_output_fd;
        if (MCSystemOpenElevatedProcess(MCNameGetString(p_name), t_pid, t_input_fd, t_output_fd))
        {
            MCprocesses[MCnprocesses++] . pid = t_pid;
            MCUnixSetCloseOnExec(t_input_fd);
            MCUnixSetCloseOnExec(t_output_fd);
            CheckProcesses();
            if (reading)
            {
                MCS_lnx_nodelay(t_input_fd);
                MCprocesses[index] . ihandle = OpenFd(t_input_fd, kMCOpenFileModeRead);
            }
            else
                close(t_input_fd);

            if (writing)
                MCprocesses[index] . ohandle = OpenFd(t_output_fd, kMCOpenFileModeWrite);
            else
                close(t_output_fd);

            noerror = True;
        }
        else
            noerror = False;
    }
    if (!noerror || MCprocesses[index].pid == -1)
    {
        if (noerror)
            MCprocesses[index].pid = 0;

        return false;
    }
    else
        return true;
}

void MCLinuxProcesses::CloseProcess(uint2 p_index)
{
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

void MCLinuxProcesses::Kill(int4 p_pid, int4 p_sig)
{
    // A process that has ended has the ID 0 here. To kill() that is every
    // process of the engine's group, the engine itself among them; a number
    // below it is a group, or every process there is.
    if (p_pid <= 0)
        return;

    kill(p_pid, p_sig);
}

void MCLinuxProcesses::KillAll(void)
{
    struct sigaction action;
    memset((char *)&action, 0, sizeof(action));
    action.sa_handler = (void (*)(int))SIG_IGN;

    sigaction(SIGCHLD, &action, NULL);
    // OXT-Beyond: the count ends at 0. It was counted down with
    // "while (MCnprocesses--)", which leaves an unsigned count at 65535
    // once the last process is done, and the engine goes on after this
    // (it is called as the engine quits, and by a signal's handler): a
    // second call, or anything that walks the table afterwards, then
    // read 65535 entries that are not there. 0.2.8-rc.1's crash handler
    // did, and killed what it read there (kill_processes_after_crash).
    // A process id that is not above 0 is not killed either: -1 would
    // be every process the user may signal.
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

////////////////////////////////////////////////////////////////////////////////

// OXT-Beyond: KillAll (MCS_killall) for a crash. The processes the engine
// opened are killed and waited for, last first, as KillAll does it, but
// their names are not released: that frees memory, and would wait for the
// heap's lock as exit() did (see exit_after_crash). The engine is about to
// end, so nothing needs them freed.
//
// Only a process id the engine got from fork() is killed: one above 0. To
// kill(), 0 is the engine's whole process group, -1 is every process the
// user may signal and any other negative number a process group, none of
// which was ever the engine's to end. (0.2.8-rc.1 walked 65535 entries
// past the table here when the crash came after the engine had quit, as
// KillAll then left that for the count, and sent SIGKILL to each number it
// read there as a process id: see KillAll.)
void MCLinuxKillProcessesAfterCrash(void)
{
    struct sigaction action;
    memset((char *)&action, 0, sizeof(action));
    action.sa_handler = (void (*)(int))SIG_IGN;
    sigaction(SIGCHLD, &action, NULL);

    if (MCprocesses == NULL)
        return;

    for (uindex_t i = MCnprocesses; i > 0; i--)
    {
        Streamnode &t_process = MCprocesses[i - 1];
        if (t_process.pid > 0
                && (t_process.ihandle != NULL || t_process.ohandle != NULL))
        {
            kill(t_process.pid, SIGKILL);
            waitpid(t_process.pid, NULL, 0);
        }
    }
}
