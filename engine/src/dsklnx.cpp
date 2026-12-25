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

#include "lnxprefix.h"

#include "osspec.h"
#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"
#include "system.h"
#include "dsklnxfiles.h"
#include "foundation.h"

#include "object.h"
#include "stack.h"
#include "card.h"
#include "mcerror.h"

//#include "param.h"
#include "handler.h"
#include "util.h"
#include "globals.h"
//#include "ports.cpp"
#include "socket.h"
//#include "mcssl.h"
//#include "securemode.h"
#include "mode.h"
#include "player.h"
#include "lnxgstplayer.h"
#include "text.h"
#include "variable.h"

#include <sys/utsname.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/dir.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/statvfs.h>
#include <dlfcn.h>
#include <termios.h>
//#include <langinfo.h>
#include <locale.h>
#include <pwd.h>
#include <fcntl.h>

// SN-2014-12-17: [[ Bug 14220 ]] Server should not wait put rather poll
#include <poll.h>

#include <libgnome/gnome-url.h>
#include <libgnome/gnome-program.h>
#include <libgnome/gnome-init.h>

#include <libgnomevfs/gnome-vfs.h>
#include <libgnomevfs/gnome-vfs-utils.h>
#include <libgnomevfs/gnome-vfs-mime.h>
#include <libgnomevfs/gnome-vfs-mime-handlers.h>

#include <gtk/gtk.h>

#include <syslog.h>

////////////////////////////////////////////////////////////////////////////////

// This is in here so we do not need GLIBC2.4
extern "C" void __attribute__ ((noreturn)) __stack_chk_fail (void)
{
	abort();
}

////////////////////////////////////////////////////////////////////////////////

// MW-2005-02-22: Make global for now so opensslsocket.cpp can access it
real8 curtime;

static Boolean alarmpending;

// MW-2013-10-08: [[ Bug 11259 ]] We use our own tables on linux since
//   we use a fixed locale which isn't available on all systems.
#if !defined(_LINUX_SERVER) && !defined(_LINUX_DESKTOP)
uint1 *MClowercasingtable = NULL;
uint1 *MCuppercasingtable = NULL;
#endif

//

////////////////////////////////////////////////////////////////////////////////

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

static Boolean MCS_lnx_nodelay(int4 fd)
{
	return fcntl(fd, F_SETFL, (fcntl(fd, F_GETFL, 0) & O_APPEND) | O_NONBLOCK)
           >= 0;
}

////////////////////////////////////////////////////////////////////////////////

// REFACTORED FROM lnxmisc.cpp

#include <iconv.h>

struct ConverterRecord
{
    ConverterRecord *next;
    const char *encoding;
    iconv_t converter;
};

static iconv_t fetch_converter(const char *p_encoding)
{
    static ConverterRecord *s_records = NULL;

    ConverterRecord *t_previous, *t_current;
    for(t_previous = NULL, t_current = s_records; t_current != NULL; t_previous = t_current, t_current = t_current -> next)
        if (t_current -> encoding == p_encoding)
            break;

    if (t_current == NULL)
    {
        // SN-2015-11-19: [[ Bug 16450 ]] Ask for UTF-16LE to avoid iconv to put
        // a BOM char at the start of the stream
        iconv_t t_converter;
        t_converter = iconv_open("UTF-16LE", p_encoding);

        ConverterRecord *t_record;
        t_record = new (nothrow) ConverterRecord;
        t_record -> next = s_records;
        t_record -> encoding = p_encoding;
        t_record -> converter = t_converter;
        s_records = t_record;

        return t_record -> converter;
    }

    if (t_previous != NULL)
    {
        t_previous -> next = t_current -> next;
        t_current -> next = s_records;
        s_records = t_current;
    }

    return s_records -> converter;
}

////////////////////////////////////////////////////////////////////////////////

#define DNS_SCRIPT "repeat for each line l in url \"binfile:/etc/resolv.conf\";\
if word 1 of l is \"nameserver\" then put word 2 of l & cr after it; end repeat;\
delete last char of it; return it"


////////////////////////////////////////////////////////////////////////////////

#ifdef NOATON
int inet_aton(const char *cp, struct in_addr *inp)
{
    unsigned long rv = inet_addr(cp);
    //fprintf(stderr, "%d\n", rv);
    if (rv == -1)
        return False;
    memcpy(inp, &rv, sizeof(unsigned long));
    return True;
}
#endif

// TS-2008-03-03 : Make this global so that MCS_checkprocesses () can look at it
// and figure out if one of its children have already been waited on in the
// SIGCHLD handler.
pid_t waitedpid;

// Set by the SIGCHLD handler for MCS_handlechildexits
static volatile sig_atomic_t s_child_exited = 0;

// OXT-Beyond: how the engine ends after a crash: a SIGSEGV, SIGBUS or
// SIGILL, or a SIGABRT with no UI (abort(), which glibc calls when it finds
// the heap damaged, and which assert() and C++ call). The handler used to
// call exit(), which runs the C++ destructors and the atexit handlers.
// They free memory, and after a crash in malloc or free (heap corruption,
// most often) the heap's lock is still held: the free waited for it
// forever, so a crashed engine with no UI hung instead of ending, and
// whatever ran it (a test runner, a build, a CGI host) waited with it.
// Every heap-corruption crash that fuzzing HyperCard import found did so
// (2026-12-05). _exit() runs none of them, which a crash cannot trust
// anyway. What exit() did that a person or a script could see is kept:
// the output the engine had buffered (stdout, files open for writing) is
// written first, and the exit status is the same.
static void exit_after_crash(int p_status)
{
    fflush(NULL);
    _exit(p_status);
}

// OXT-Beyond: writes "<engine> exiting on signal <n>", as the handler always
// has, without taking memory when it can: converting the engine's path to
// the system's text allocates, and would wait for the heap's lock as
// exit() did (see exit_after_crash). A path in ASCII is the same in every
// encoding a Linux system uses, so it is copied as it is (reading a
// string's chars allocates nothing); any other is converted as before.
static void print_crash_message(int p_signal)
{
    char t_ascii[1024];
    uindex_t t_length = 0;
    bool t_is_ascii = false;
    // A crash after the engine has ended (X_close has released MCcmd and
    // cleared it): there is no path left to name, and the line says so
    // rather than converting a string that is not there.
    if (MCcmd == nullptr)
    {
        fprintf(stderr, "(engine closed) exiting on signal %d\n", p_signal);
        return;
    }
    {
        t_length = MCStringGetLength(MCcmd);
        t_is_ascii = t_length < sizeof(t_ascii);
    }
    for (uindex_t i = 0; t_is_ascii && i < t_length; i++)
    {
        unichar_t t_char = MCStringGetCharAtIndex(MCcmd, i);
        if (t_char == 0 || t_char >= 0x80)
            t_is_ascii = false;
        else
            t_ascii[i] = char(t_char);
    }

    if (t_is_ascii)
    {
        t_ascii[t_length] = '\0';
        fprintf(stderr, "%s exiting on signal %d\n", t_ascii, p_signal);
        return;
    }

    MCAutoStringRefAsSysString t_cmd;
    /* UNCHECKED */ t_cmd.Lock(MCcmd);
    fprintf(stderr, "%s exiting on signal %d\n", *t_cmd, p_signal);
}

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
static void kill_processes_after_crash(void)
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

static void handle_signal(int sig)
{
    MCHandler handler(HT_MESSAGE);
    switch (sig)
    {
    case SIGUSR1:
        MCsiguser1++;
        break;
    case SIGUSR2:
        MCsiguser2++;
        break;
    case SIGTERM:
        // OXT-Beyond: a TERM that comes while the engine is already ending
        // (X_close has started) changes nothing: the engine goes on ending.
        // The handler used to send shutDownRequest to the default stack
        // here whatever state the engine was in, and once the stacks were
        // gone that was a crash inside the handler. The browser check found
        // it: it ends its standalone with a TERM when it is done, and the
        // standalone was sometimes still deleting the browser's files as
        // it quit. A desktop logging out sends a TERM to a program that is
        // quitting in the same way.
        if (MCengineclosing)
            return;
        // Before there is a default stack (the engine is starting) there
        // is nothing to ask: the TERM ends the engine, below
        if (MCdefaultstackptr)
        {
            switch (MCdefaultstackptr->getcard()->message(MCM_shut_down_request))
            {
            case ES_NORMAL:
                return;
            case ES_NOT_HANDLED:
                if (handler.getpass())
                {
                    MCdefaultstackptr->getcard()->message(MCM_shut_down);
                    MCquit = True; //set MC quit flag, to invoke quitting
                    return;
                }
            default:
                break;
            }
        }
        {
            // A TERM that shutDownRequest does not take ends the engine as
            // it always has: the heap is whole, so exit() may run
            MCAutoStringRefAsSysString t_cmd;
            /* UNCHECKED */ t_cmd.Lock(MCcmd);
            fprintf(stderr, "%s exiting on signal %d\n", *t_cmd, sig);
            MCS_killall();
            exit(-1);
        }
    case SIGILL:
    case SIGBUS:
    case SIGSEGV:
        print_crash_message(sig);
        kill_processes_after_crash();
        exit_after_crash(-1);
        break;
    case SIGHUP:
    case SIGINT:
    case SIGQUIT:
    case SIGIOT:
            fprintf(stderr,"\n\nGot SIGIOT\n");
        if (MCnoui)
        {
            // An abort is a crash (exit_after_crash); a HUP, INT or QUIT
            // is a request to end, and ends as it always has
            if (sig == SIGIOT)
                exit_after_crash(1);
            exit(1);
        }
        MCabortscript = True;
        break;
    case SIGFPE:
        errno = EDOM;
        break;
    case SIGCHLD:
        {
            // OXT-Beyond, from HyperXTalk (Stam Kapetanakis, 2026-11-06):
            // MCS_checkprocesses calls waitpid(), which can change errno,
            // and a signal handler must leave errno as it found it. Code
            // the signal interrupted between a system call and its errno
            // check (shell()'s read loop, whose "try again" must not turn
            // into a failure that ends the output early) would otherwise
            // see the handler's value instead of its own.
            int t_saved_errno = errno;
#if defined(_LINUX_DESKTOP)
            // OXT-Beyond: a player whose mplayer has ended is told so in the
            // event loop (MCS_handlechildexits), not here: telling it posts a
            // message and destroys its window, which allocate memory and call
            // X, and a signal handler must do neither (the engine hung now and
            // then at the end of a movie, when the signal came during an
            // allocation or an X call of its own). The handler no longer
            // reaps a child of its own either, so a shell command's or an
            // open process's exit status is no longer lost to it. (The server
            // engine does nothing here, as before: its shell waits for its
            // own child, which a check from here could reap first.)
            s_child_exited = 1;
            if (!MCplayers.IsValid() && MClastvideowindow == DNULL)
                MCS_checkprocesses();
#endif /* LINUX_DESKTOP */
            errno = t_saved_errno;
        }
        break;
    case SIGALRM:
        MCalarm = True;
#ifdef NOITIMERS

        alarm(1);
#endif

        break;
    case SIGPIPE:
    default:
        break;
    }
    return;
}

// OXT-Beyond: called by the event loop (MCScreenDC::wait). When a child
// process has ended since the last call, each player whose mplayer has
// ended stops (it gets playStopped, a disposable one is deleted), and the
// processes of open process and shell are checked.
//
// A player whose movie GStreamer has played to its end (lnxgstplayer.cpp:
// GLib's main loop, which the engine runs, hears of it) stops in the same
// way, so a script sees the same messages whichever of the two played it.
void MCS_handlechildexits(void)
{
    bool t_child_exited = s_child_exited != 0;
#if defined(_LINUX_DESKTOP)
    bool t_movie_ended = MCGstPlayer::TakeAnyEnded();
#else
    bool t_movie_ended = false;
#endif
    if (!t_child_exited && !t_movie_ended)
        return;
    s_child_exited = 0;

#if defined(_LINUX_DESKTOP)
    MCPlayerHandle t_player = MCplayers;
    while (t_player.IsValid())
    {
        MCPlayerHandle t_next = t_player -> getnextplayer();
        pid_t t_pid = t_player -> getpid();
        if ((t_child_exited && t_pid > 0 && waitpid(t_pid, NULL, WNOHANG) == t_pid) ||
            (t_movie_ended && t_player -> takeended()))
        {
            // (playstop deletes a disposable player)
            t_player -> shutdown();
            if (t_player -> isdisposable())
                t_player -> playstop();
            else
                MCscreen -> delaymessage(t_player, MCM_play_stopped, NULL, NULL);
        }
        t_player = t_next;
    }
#endif /* LINUX_DESKTOP */

    if (t_child_exited)
        MCS_checkprocesses();
}

////////////////////////////////////////////////////////////////////////////////

#ifndef _LINUX_SERVER
// Opens a document, a folder or a URL with the program the desktop opens
// it with: xdg-open, or else gnome-open under GNOME, or kde-open or
// "kfmclient exec" under KDE, the first of them that is installed. False
// when none is.
//
// Up to 0.2.9 this was a script that ran `launch <document> with
// "xdg-open"`, and so had the problems of `launch ... with`:
//   - xdg-open often stays running while the program it started does (it
//     waits for pcmanfm, the file manager of Raspberry Pi OS and LXDE, and
//     others), and `launch ... with` refuses a program that is still open,
//     so a second `launch document` (or `launch url`) did nothing at all
//     until that window was closed, with "process is already open" in the
//     result: the window of the first one stayed in front, as though the
//     second had opened it;
//   - the document went into the script's text in quotes, so a path that
//     held a quote broke the script and opened nothing.
// Now the program runs on its own (MCLinuxRunProgram), the engine keeps no
// record of it, and the document is its one argument. `the openProcesses`
// no longer lists xdg-open after a launch.
static bool MCLinuxOpenWithDesktop(const char *p_document)
{
    const char *t_xdg[] = { "xdg-open", p_document, NULL };
    if (MCLinuxRunProgram(t_xdg, false))
        return true;

    const char *t_gnome_session = getenv("GNOME_DESKTOP_SESSION_ID");
    if (t_gnome_session != NULL && *t_gnome_session != 0)
    {
        const char *t_gnome[] = { "gnome-open", p_document, NULL };
        if (MCLinuxRunProgram(t_gnome, false))
            return true;
    }

    const char *t_kde_session = getenv("KDE_FULL_SESSION");
    if (t_kde_session != NULL && *t_kde_session != 0)
    {
        const char *t_kde[] = { "kde-open", p_document, NULL };
        if (MCLinuxRunProgram(t_kde, false))
            return true;
        const char *t_kfm[] = { "kfmclient", "exec", p_document, NULL };
        if (MCLinuxRunProgram(t_kfm, false))
            return true;
    }

    return false;
}
#endif

class MCLinuxDesktop: public MCLinuxFiles
{
public:
    virtual MCServiceInterface *QueryService(MCServiceType type)
    {
        // No Linux-specific services
        return nil;
    }

    virtual bool Initialize(void)
    {
        IO_stdin = MCsystem -> OpenFd(0, kMCOpenFileModeRead);
        IO_stdout = MCsystem -> OpenFd(1, kMCOpenFileModeWrite);
        IO_stderr = MCsystem -> OpenFd(2, kMCOpenFileModeWrite);

        // Internally, LiveCode assumes sorting orders etc are those of en_US.
        // Additionally, the "native" string encoding for Linux is ISO-8859-1
        // (even if the Linux system is using something different).
        const char *t_internal_locale = "en_US.ISO-8859-1";
        setlocale(LC_CTYPE, t_internal_locale);
        setlocale(LC_COLLATE, t_internal_locale);
        // Numbers are always written and read with a ".", but the locale
        // the engine started with (the user's) can use a ",": strtod()
        // would then read "1.5" as 1. GTK resets this when it starts, but
        // with no UI it never does.
        setlocale(LC_NUMERIC, "C");

        MCinfinity = HUGE_VAL;

        struct sigaction action;
        memset((char *)&action, 0, sizeof(action));
        action.sa_handler = handle_signal;
        action.sa_flags = SA_RESTART;
        action.sa_flags |= SA_NOCLDSTOP;

        sigaction(SIGCHLD, &action, NULL);
        sigaction(SIGALRM, &action, NULL);

    #ifndef _DEBUG
        sigaction(SIGHUP, &action, NULL);
        sigaction(SIGINT, &action, NULL);
        sigaction(SIGQUIT, &action, NULL);
        sigaction(SIGILL, &action, NULL);
        sigaction(SIGIOT, &action, NULL);
        sigaction(SIGFPE, &action, NULL);
        sigaction(SIGBUS, &action, NULL);
        sigaction(SIGSEGV, &action, NULL);
        sigaction(SIGPIPE, &action, NULL);
        sigaction(SIGTERM, &action, NULL);
        sigaction(SIGUSR1, &action, NULL);
        sigaction(SIGUSR2, &action, NULL);
    #ifndef _LINUX
        sigaction(SIGSYS, &action, NULL);
    #endif
    #endif

#ifndef _SERVER
		// ST-2015-04-20: [[ Bug 15257 ]] Stdin shouldn't be set to
		// non-blocking in server.
        if (!IsInteractiveConsole(0))
            MCS_lnx_nodelay(0);
#endif

        // MW-2013-10-01: [[ Bug 11160 ]] At the moment NBSP is not considered a space.
        MCctypetable[160] &= ~(1 << 4);

        MCValueAssign(MCshellcmd, MCSTR("/bin/sh"));
        return true;
    }

    virtual void Finalize(void)
    {
    }

    virtual void Debug(MCStringRef p_string)
    {
		MCAutoStringRefAsSysString t_string;
		if (t_string.Lock(p_string))
			syslog(LOG_DEBUG, "%s", *t_string);
    }

    virtual real64_t GetCurrentTime(void)
    {
        // OXT-Beyond: in 64 bits on 32-bit Linux too (sysunxdate.cpp), so
        // that the seconds and timers go on past 19 January 2038; the same
        // gettimeofday as before on 64-bit Linux
        curtime = MCS_unixnow();
        return curtime;
    }

    virtual bool GetVersion(MCStringRef& r_string)
    {
        struct utsname u;
        uname(&u);
        MCAutoStringRef t_sysname, t_release;
        /* UNCHECKED */ MCStringCreateWithSysString(u.sysname, &t_sysname);
        /* UNCHECKED */ MCStringCreateWithSysString(u.release, &t_release);
        return MCStringFormat(r_string, "%@ %@", *t_sysname, *t_release);
    }

    virtual bool GetMachine(MCStringRef& r_string)
    {
        struct utsname u;
        uname(&u);
        return MCStringCreateWithNativeChars((const char_t *)u.machine, MCCStringLength(u.machine), r_string);
    }

    virtual bool GetAddress(MCStringRef& r_address)
    {
        struct utsname u;
        uname(&u);
        MCAutoStringRef t_nodename;
        /* UNCHECKED */ MCStringCreateWithSysString(u.nodename, &t_nodename);
        return MCStringFormat(r_address, "%@:%@", *t_nodename, MCcmd);
    }

    virtual uint32_t GetProcessId(void)
    {
        return getpid();
    }

    virtual void Alarm(real64_t p_when)
    {
        if (!MCnoui)
        {
#ifdef NOITIMERS
            if (p_when != 0.)
                alarm(p_when + 1.0);
            else
             alarm(0);
#else

            static real8 oldsecs;
            if (p_when != oldsecs)
            {
                itimerval val;
                val.it_interval.tv_sec = (long)p_when;
                val.it_interval.tv_usec
                    = (long)((p_when - (double)(long)p_when) * 1000000.0);
                val.it_value = val.it_interval;
                setitimer(ITIMER_REAL, &val, NULL);
                oldsecs = p_when;
            }
#endif
            if (p_when == 0.0)
                    alarmpending = False;
            else
                alarmpending = True;
        }
    }

    virtual void Sleep(real64_t p_when)
    {
        Boolean wasalarm = alarmpending;
        if (alarmpending)
            MCS_alarm(0.0);

        struct timeval timeoutval;
        timeoutval.tv_sec = (long)p_when;
        timeoutval.tv_usec = (long)((p_when - floor(p_when)) * 1000000.0);
        select(0, NULL, NULL, NULL, &timeoutval);

        if (wasalarm)
            MCS_alarm(CHECK_INTERVAL);
    }

    virtual void SetEnv(MCStringRef p_name, MCStringRef p_value)
    {
#ifdef NOSETENV
        char *dptr = new (nothrow) char[strlen(p_name) + strlen(p_value) + 2];
        sprintf(dptr, "%s=%s", p_name, p_value);
        putenv(dptr);
#else
        MCAutoStringRefAsSysString t_name, t_value;
        /* UNCHECKED */ t_name.Lock(p_name);
        if (p_value == nil)
            unsetenv(*t_name);
        else
        {
            /* UNCHECKED */ t_value.Lock(p_value);
            setenv(*t_name, *t_value, True);
        }
#endif
    }

    virtual bool GetEnv(MCStringRef p_name, MCStringRef& r_value)
    {
        MCAutoStringRefAsSysString t_name;
        /* UNCHECKED */ t_name.Lock(p_name);

        char *t_env_value = getenv(*t_name);
        // We need to know whethere we actually got an environment variable
        // or if it defaulted to an empty stringref because the env variable
        // was unset
        return t_env_value != nil && MCStringCreateWithSysString(t_env_value, r_value);
    }

    virtual bool Shell(MCStringRef p_filename, MCDataRef& r_data, int& r_retcode)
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

    virtual uint32_t TextConvert(const void *p_string, uint32_t p_string_length, void *r_buffer, uint32_t p_buffer_length, uint32_t p_from_charset, uint32_t p_to_charset)
    {
        uint32_t t_used = 0;
        if (p_to_charset == LCH_UNICODE)
        {
            if (p_buffer_length == 0)
                t_used = p_string_length * 2;
            else
            {
                uint32_t t_count;
                unsigned char *t_input_ptr;
                uint2 *t_output_ptr;
                t_input_ptr = (unsigned char*)p_string;
                t_output_ptr = (uint2*)r_buffer;

                t_count = MCU_min(p_string_length, p_buffer_length / 2);
                for(uint32_t i = 0; i < t_count; ++i)
                    t_output_ptr[i] = t_input_ptr[i];
                t_used = t_count * 2;
            }
        }
        else if (p_from_charset == LCH_UNICODE)
        {
            if (p_buffer_length == 0)
                t_used = p_string_length / 2;
            else
            {
                uint4 t_count;
                unsigned char *t_output_ptr;
                uint2 *t_input_ptr;
                t_input_ptr = (uint2*)p_string;
                t_output_ptr = (unsigned char*)r_buffer;

                t_count = MCU_min(p_string_length / 2, p_buffer_length);
                for(uint4 i = 0; i < t_count; ++i)
                    t_output_ptr[i] = (unsigned char)t_input_ptr[i];
                t_used = t_count;
            }
        }
        return t_used;
    }

    virtual bool TextConvertToUnicode(uint32_t p_input_encoding, const void *p_input, uint4 p_input_length, void *p_output, uint4& p_output_length, uint4& r_used)
    {
        if (p_input_length == 0)
        {
            r_used = 0;
            return true;
        }

        if (p_output_length == 0)
        {
            r_used = p_input_length * 4;
            return false;
        }

        const char *t_encoding;
        t_encoding = NULL;

        if (p_input_encoding >= kMCTextEncodingWindowsNative)
        {
            struct { uint4 codepage; const char *encoding; } s_codepage_map[] =
            {
                {437, "CP437" },
                {850, "CP850" },
                {932, "CP932" },
                {949, "CP949" },
                {1361, "CP1361" },
                {936, "CP936" },
                {950, "CP950" },
                {1253, "WINDOWS-1253" },
                {1254, "WINDOWS-1254" },
                {1258, "WINDOWS-1258" },
                {1255, "WINDOWS-1255" },
                {1256, "WINDOWS-1256" },
                {1257, "WINDOWS-1257" },
                {1251, "WINDOWS-1251" },
                {874, "CP874" },
                {1250, "WINDOWS-1250" },
                {1252, "WINDOWS-1252" },
                {10000, "MACINTOSH" }
            };

            for(uint4 i = 0; i < sizeof(s_codepage_map) / sizeof(s_codepage_map[0]); ++i)
                if (s_codepage_map[i] . codepage == p_input_encoding - kMCTextEncodingWindowsNative)
                {
                    t_encoding = s_codepage_map[i] . encoding;
                    break;
                }

        }
        else if (p_input_encoding >= kMCTextEncodingMacNative)
            t_encoding = "MACINTOSH";

        iconv_t t_converter;
        t_converter = fetch_converter(t_encoding);

        if (t_converter == NULL)
        {
            r_used = 0;
            return true;
        }

        char *t_in_bytes;
        char *t_out_bytes;
        size_t t_in_bytes_left;
        size_t t_out_bytes_left;

        t_in_bytes = (char *)p_input;
        t_in_bytes_left = p_input_length;
        t_out_bytes = (char *)p_output;
        t_out_bytes_left = p_output_length;

        iconv(t_converter, NULL, NULL, &t_out_bytes, &t_out_bytes_left);

        if (iconv(t_converter, &t_in_bytes, &t_in_bytes_left, &t_out_bytes, &t_out_bytes_left) == (size_t)-1)
        {
            r_used = 4 * p_input_length;
            return false;
        }

        r_used = p_output_length - t_out_bytes_left;

        return true;
    }

    virtual void CheckProcesses(void)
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

    virtual uint32_t GetSystemError(void)
    {
        return errno;
    }

    virtual bool StartProcess(MCNameRef p_name, MCStringRef p_doc, intenum_t p_mode, Boolean p_elevated)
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

    virtual void CloseProcess(uint2 p_index)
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

    virtual void Kill(int4 p_pid, int4 p_sig)
    {
        kill(p_pid, p_sig);
    }

    virtual void KillAll(void)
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

    virtual Boolean Poll(real8 p_delay, int p_fd)
    {
        Boolean readinput = False;
        int4 n;
        uint2 i;
        Boolean wasalarm = alarmpending;
        Boolean handled = False;
        if (alarmpending)
            MCS_alarm(0.0);

        extern int g_notify_pipe[2];

        fd_set rmaskfd, wmaskfd, emaskfd;
        FD_ZERO(&rmaskfd);
        FD_ZERO(&wmaskfd);
        FD_ZERO(&emaskfd);
        int4 maxfd = 0;
        if (!MCnoui)
        {
            FD_SET(p_fd, &rmaskfd);
            maxfd = p_fd;
        }
        if (MCshellfd != -1)
        {
            FD_SET(MCshellfd, &rmaskfd);
            if (MCshellfd > maxfd)
                maxfd = MCshellfd;
        }
        if (MCinputfd != -1)
        {
            FD_SET(MCinputfd, &rmaskfd);
            if (MCinputfd > maxfd)
                maxfd = MCinputfd;
        }

        if (g_notify_pipe[0] != -1)
        {
            FD_SET(g_notify_pipe[0], &rmaskfd);
            if (g_notify_pipe[0] > maxfd)
                maxfd = g_notify_pipe[0];
        }

        // Prepare GLib for the poll we are about to do
        gint t_glib_ready_priority;
        if (g_main_context_prepare(NULL, &t_glib_ready_priority))
            handled = true;
        
        // If things are already ready, ensure the timeout is zero
        if (handled)
            p_delay = 0.0;
            
        // Get the list of file descriptors that the GLib main loop needs to
        // add to the poll operation.
        GMainContext* t_glib_main_context = g_main_context_default();
        MCAutoArray<GPollFD> t_glib_fds;
        gint t_glib_timeout;
        t_glib_fds.Extend(g_main_context_query(t_glib_main_context, G_MAXINT, &t_glib_timeout, NULL, 0));
        g_main_context_query(t_glib_main_context, G_MAXINT, &t_glib_timeout, t_glib_fds.Ptr(), t_glib_fds.Size());
        
        // Add the GLib descriptors to the list
        for (uindex_t i = 0; i < t_glib_fds.Size(); i++)
        {
            // Are we polling this FD for reading?
            if (t_glib_fds[i].events & (G_IO_IN|G_IO_PRI))
                FD_SET(t_glib_fds[i].fd, &rmaskfd);
            if (t_glib_fds[i].events & (G_IO_OUT))
                FD_SET(t_glib_fds[i].fd, &wmaskfd);
            if (t_glib_fds[i].events & (G_IO_ERR|G_IO_HUP))
                FD_SET(t_glib_fds[i].fd, &emaskfd);
            
            if (t_glib_fds[i].events != 0 && t_glib_fds[i].fd > maxfd)
                maxfd = t_glib_fds[i].fd;
        }
        
        MCModePreSelectHook(maxfd, rmaskfd, wmaskfd, emaskfd);

        // OXT-Beyond: wake no later than GLib's own deadline, from
        // g_main_context_query above (-1 when it has none). Without this a
        // GLib timer source (the GTK frame clock, a queued redraw, a menu's
        // or popover's animation, WebKit's timers, every g_timeout_add) fired
        // only when an unrelated X event happened to end the wait, as
        // p_delay can be the whole of a wait with no engine message due.
        // From HyperXTalk (Emily-Elizabeth Howard).
        if (t_glib_timeout >= 0 && t_glib_timeout / 1000.0 < p_delay)
            p_delay = t_glib_timeout / 1000.0;

        struct timeval timeoutval;
        timeoutval.tv_sec = (long)p_delay;
        timeoutval.tv_usec = (long)((p_delay - floor(p_delay)) * 1000000.0);

        n = select(maxfd + 1, &rmaskfd, &wmaskfd, &emaskfd, &timeoutval);
        
        if (n <= 0)
            return handled;
        if (MCshellfd != -1 && FD_ISSET(MCshellfd, &rmaskfd))
            return True;
        if (MCinputfd != -1 && FD_ISSET(MCinputfd, &rmaskfd))
            readinput = True;

        // Check whether any of the GLib file descriptors were signalled
        for (uindex_t i = 0; i < t_glib_fds.Size(); i++)
        {
            if (FD_ISSET(t_glib_fds[i].fd, &rmaskfd))
                t_glib_fds[i].revents |= G_IO_IN;
            if (FD_ISSET(t_glib_fds[i].fd, &wmaskfd))
                t_glib_fds[i].revents |= G_IO_OUT;
            if (FD_ISSET(t_glib_fds[i].fd, &emaskfd))
                t_glib_fds[i].revents |= G_IO_ERR;
        }
        
        // Let GLib know which file descriptors were signalled. We don't
        // dispatch these now as that will happen later.
        g_main_context_check(t_glib_main_context, G_MAXINT, t_glib_fds.Ptr(), t_glib_fds.Size());
        
        if (g_notify_pipe[0] != -1 && FD_ISSET(g_notify_pipe[0], &rmaskfd))
        {
            char t_notify_char;
            read(g_notify_pipe[0], &t_notify_char, 1);
        }

        MCModePostSelectHook(rmaskfd, wmaskfd, emaskfd);

        if (readinput)
        {
            int commandsize;
            ioctl(MCinputfd, FIONREAD, (char *)&commandsize);
            MCAutoArray<char> t_commands;
            MCAutoStringRef t_cmd_string;

            t_commands.New(commandsize + 1);
            read(MCinputfd, t_commands.Ptr(), commandsize);
            t_commands.Ptr()[commandsize] = '\0';
            /* UNCHECKED */ MCStringCreateWithSysString(t_commands.Ptr(), &t_cmd_string);
            MCdefaultstackptr->getcurcard()->domess(*t_cmd_string);
        }
        if (wasalarm)
            Alarm(CHECK_INTERVAL);
        return True;
    }

    virtual Boolean IsInteractiveConsole(int p_fd)
    {
        return isatty(p_fd) != 0;
    }

    virtual int GetErrno(void)
    {
        return errno;
    }

    virtual void SetErrno(int p_errno)
    {
        errno = p_errno;
    }

    virtual void LaunchDocument(MCStringRef p_document)
    {
#ifdef _LINUX_SERVER
        MCresult -> sets("not supported");
#else
        const char * p_mime_type;
        GList * p_args = NULL;
        GnomeVFSMimeApplication * p_gvfs ;

        if (MCuselibgnome)
        {
            if (gnome_vfs_initialized())
            {
                MCAutoStringRefAsSysString t_document_sys;
                /* UNCHECKED */ t_document_sys.Lock(p_document);

                p_mime_type = gnome_vfs_get_mime_type_for_name(*t_document_sys);
                p_gvfs = gnome_vfs_mime_get_default_application_for_uri(*t_document_sys, p_mime_type);
                if (p_gvfs != NULL)
                {
                    p_args = g_list_append(p_args, (gpointer)*t_document_sys);
                    gnome_vfs_mime_application_launch(p_gvfs, p_args);
                    g_list_free(p_args);
                }
            }
            else
                MCresult -> sets("not supported");
        }
        else
        {
            LaunchUrl(p_document);
        }
#endif
    }

    virtual void LaunchUrl(MCStringRef p_document)
    {
#ifdef _LINUX_SERVER
        MCresult->setvalueref(MCSTR("no association"));
        return;
#else
        GError *err = NULL;
        if (MCuselibgnome)
        {
            MCAutoStringRefAsSysString t_document_sys;
            /* UNCHECKED */ t_document_sys.Lock(p_document);
            if (!gnome_url_show(*t_document_sys, &err))
                MCresult -> sets(err->message);
        }
        else
        {
            MCAutoStringRefAsSysString t_document_sys;
            if (!t_document_sys.Lock(p_document))
            {
                MCresult->sets("not supported");
                return;
            }
            // (a bare path that is there comes without %XX, see
            // MCFilesExecLaunchUrl)
            if (MCLinuxOpenWithDesktop(*t_document_sys))
                MCresult->clear();
            else
                MCresult->sets("not supported");
        }
#endif
    }

    virtual void DoAlternateLanguage(MCStringRef p_script, MCStringRef p_language)
    {
        MCresult->sets("alternate language not found");
    }

    virtual bool AlternateLanguages(MCListRef& r_list)
    {
        r_list = MCValueRetain(kMCEmptyList);
        return true;
    }

    virtual bool GetDNSservers(MCListRef& r_list)
    {
        MCAutoListRef t_list;

        MCresult->clear();
        MCdefaultstackptr->domess(MCSTR(DNS_SCRIPT));

        return MCListCreateMutable('\n', &t_list) &&
            MCListAppend(*t_list, MCresult->getvalueref()) &&
            MCListCopy(*t_list, r_list);
    }
    
    virtual void ShowMessageDialog(MCStringRef p_title,
                                   MCStringRef p_message)
    {
        MCAutoStringRefAsUTF8String t_title_utf8;
        if (!t_title_utf8 . Lock(p_title))
            return;
        
        MCAutoStringRefAsUTF8String t_message_utf8;
        if (!t_message_utf8 . Lock(p_message))
            return;
        
        typedef GtkMessageDialog *(*gtk_message_dialog_newPTR)(GtkWindow *parent,
                                                               GtkDialogFlags flags,
                                                               GtkMessageType type,
                                                               GtkButtonsType buttons,
                                                               const gchar *message_format,
                                                               ...);
        extern gtk_message_dialog_newPTR gtk_message_dialog_new_ptr;
        
        GtkMessageDialog *t_dialog;
        t_dialog = gtk_message_dialog_new_ptr(NULL,
                                              GTK_DIALOG_MODAL,
                                              GTK_MESSAGE_INFO,
                                              GTK_BUTTONS_CLOSE,
                                              "%s",
                                              *t_title_utf8);
        
        typedef void (*gtk_message_dialog_format_secondary_textPTR)(GtkMessageDialog *message_dialog,
                                                                    const gchar *message_format,
                                                                    ...);
        extern gtk_message_dialog_format_secondary_textPTR gtk_message_dialog_format_secondary_text_ptr;
        gtk_message_dialog_format_secondary_text_ptr(t_dialog,
                                                     "%s",
                                                     *t_message_utf8);
        gtk_dialog_run(GTK_DIALOG(t_dialog));
        gtk_widget_destroy(GTK_WIDGET(t_dialog));
    }
};

MCSystemInterface *MCDesktopCreateLinuxSystem()
{
    return new MCLinuxDesktop;
}

////////////////////////////////////////////////////////////////////////////////

bool MCS_get_browsers(MCStringRef &r_browsers)
{
    r_browsers = nullptr;
    return true;
}

////////////////////////////////////////////////////////////////////////////////
