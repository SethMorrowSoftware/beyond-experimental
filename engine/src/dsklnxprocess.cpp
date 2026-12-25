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

#include <sys/ioctl.h>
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

static IO_stat MCS_lnx_shellread(int fd, char *&buffer, uint4 &buffersize, uint4 &size)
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
	        if (!MCMemoryResizeArray(buffersize + readsize + 1,
	                                 buffer, buffersize))
		        return IO_ERROR;
        }
        errno = 0;
        int4 amount = read(fd, &buffer[size], readsize);
        if (amount <= 0)
        {
            if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
                break;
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
        else
            size += amount;
    }
    MCshellfd = -1;
    return IO_NORMAL;
}

////////////////////////////////////////////////////////////////////////////////

bool MCLinuxProcesses::Shell(MCStringRef p_filename, MCDataRef& r_data, int& r_retcode)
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
            MCprocesses[MCnprocesses].pid = 0;
            MCprocesses[MCnprocesses].name = (MCNameRef)MCValueRetain(MCM_shell);
            MCprocesses[MCnprocesses].read_to_end = false;
            MCprocesses[MCnprocesses].mode = OM_NEITHER;
            MCprocesses[MCnprocesses].ohandle = NULL;
            MCprocesses[MCnprocesses].ihandle = NULL;
            MCprocesses[MCnprocesses].retcode = 0;
            if ((MCprocesses[MCnprocesses++].pid = fork()) == 0)
            {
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

                MCAutoStringRefAsSysString t_shellcmd_sys;
                /* UNCHECKED */ t_shellcmd_sys.Lock(MCshellcmd);

                execl(*t_shellcmd_sys, *t_shellcmd_sys, "-s", NULL);
                _exit(-1);
            }
            if (MCprocesses[index].pid == -1)
            {
				MCeerror->add(EE_SYSTEM_FUNCTION, 0, 0, "fork");
				MCeerror->add(EE_SYSTEM_CODE, 0, 0, errno);
				MCeerror->add(EE_SYSTEM_MESSAGE, 0, 0, strerror(errno));
				close(tochild[0]);
				close(tochild[1]);
				close(toparent[0]);
				close(toparent[1]);

                MCprocesses[index].pid = 0;
                // SN-2015-01-29: [[ Bug 14462 ]] Should return false, not true
                return false;
            }
            CheckProcesses();
            close(tochild[0]);

            MCAutoStringRefAsSysString t_filename_sys;
            /* UNCHECKED */ t_filename_sys.Lock(p_filename);

            write(tochild[1], *t_filename_sys, strlen(*t_filename_sys));
            write(tochild[1], "\n", 1);
            close(tochild[1]);
            close(toparent[1]);
            MCS_lnx_nodelay(toparent[0]);
        }
        else
        {
            MCeerror->add(EE_SYSTEM_FUNCTION, 0, 0, "pipe");
            MCeerror->add(EE_SYSTEM_CODE, 0, 0, errno);
            MCeerror->add(EE_SYSTEM_MESSAGE, 0, 0, strerror(errno));
            close(tochild[0]);
            close(tochild[1]);
            // SN-2015-01-29: [[ Bug 14462 ]] Should return false, not true
            return false;
        }
    }
    else
    {
        MCeerror->add(EE_SYSTEM_FUNCTION, 0, 0, "pipe");
        MCeerror->add(EE_SYSTEM_CODE, 0, 0, errno);
        MCeerror->add(EE_SYSTEM_MESSAGE, 0, 0, strerror(errno));
        // SN-2015-01-29: [[ Bug 14462 ]] Should return false, not true
        return false;
    }
    char *buffer;
    uint4 buffersize;
    buffer = (char *)malloc(4096);
    buffersize = 4096;
    uint4 size = 0;
    if (MCS_lnx_shellread(toparent[0], buffer, buffersize, size) != IO_NORMAL)
    {
        MCeerror->add
        (EE_SHELL_ABORT, 0, 0);
        close(toparent[0]);
        if (MCprocesses[index].pid != 0)
            Kill(MCprocesses[index].pid, SIGKILL);

        return MCDataCreateWithBytesAndRelease((byte_t*)buffer, size, r_data);
    }

    if (!MCDataCreateWithBytesAndRelease((byte_t*)buffer, size, r_data))
        return false;

    close(toparent[0]);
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
        int tochild[2];
        int toparent[2];
        if (reading)
            if (pipe(toparent) != 0)
                noerror = False;
        if (noerror && writing)
            if (pipe(tochild) != 0)
            {
                noerror = False;
                if (reading)
                {
                    close(toparent[0]);
                    close(toparent[1]);
                }
            }
        if (noerror)
        {
            if ((MCprocesses[MCnprocesses++].pid = fork()) == 0)
            {
                MCAutoStringRefAsSysString t_name_sys;
                // SN-2014-08-22: [[ Bug 12903 ]] t_doc_sys was only defined in the
                //  bock it locks the document string.
                MCAutoStringRefAsSysString t_doc_sys;
                /* UNCHECKED */ t_name_sys.Lock(MCNameGetString(p_name));

                char **argv = NULL;
                char *t_name_copy = strclone(*t_name_sys);
                uint2 argc = 0;
                if (p_doc == NULL || MCStringGetNativeCharAtIndex(p_doc, 0) == '\0')
                {
                    char *sptr = t_name_copy;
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
                    /* UNCHECKED */ t_doc_sys.Lock(p_doc);

                    argv = new (nothrow) char *[3];
                    argv[0] = t_name_copy;
                    argv[1] = (char *)*t_doc_sys;
                    argc = 2;
                }
                argv[argc] = NULL;
                if (reading)
                {
                    close(toparent[0]);
                    close(1);
                    dup(toparent[1]);
                    close(2);
                    dup(toparent[1]);
                    close(toparent[1]);
                }
                else
                {
                    close(1);
                    close(2);
                }
                if (writing)
                {
                    close(tochild[1]);
                    close(0);
                    dup(tochild[0]);
                    close(tochild[0]);
                }
                else
                    close(0);
                execvp(argv[0], argv);
                delete[] t_name_copy;
                _exit(-1);
            }
            CheckProcesses();
            if (reading)
            {
                close(toparent[1]);
                MCS_lnx_nodelay(toparent[0]);
                MCprocesses[index].ihandle = OpenFd(toparent[0], kMCOpenFileModeRead);
            }
            if (writing)
            {
                close(tochild[0]);
                MCprocesses[index].ohandle = OpenFd(tochild[1], kMCOpenFileModeWrite);
            }
        }
    }
    else
    {
        extern bool MCSystemOpenElevatedProcess(MCStringRef p_command, int32_t& r_pid, int32_t& r_input_fd, int32_t& r_output_fd);
        int32_t t_pid, t_input_fd, t_output_fd;
        if (MCSystemOpenElevatedProcess(MCNameGetString(p_name), t_pid, t_input_fd, t_output_fd))
        {
            MCprocesses[MCnprocesses++] . pid = t_pid;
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
