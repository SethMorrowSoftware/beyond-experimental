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

#include "param.h"
#include "globals.h"
#include "hooks.h"
#include "osspec.h"
#include "scriptflow.h"
#include "stacksecurity.h"
#include "usersignals.h"
#include "engine-stop.h"

#include "system.h"

#include "foundation.h"
#include "foundation-system.h"

#if defined(_ANDROID_MOBILE)
#include "mblcontrol.h"
#endif

#include <signal.h>

// The start and the end of the system's functions (osspec.h) in an engine: which system it is,
// and what the engine wants of it before anything else

////////////////////////////////////////////////////////////////////////////////

extern OXTSystemInterface *OXTDesktopCreateMacSystem(void);
extern OXTSystemInterface *OXTDesktopCreateWindowsSystem(void);
extern OXTSystemInterface *OXTDesktopCreateLinuxSystem(void);
extern OXTSystemInterface *OXTMobileCreateIPhoneSystem(void);
extern OXTSystemInterface *OXTMobileCreateAndroidSystem(void);
extern OXTSystemInterface *OXTDesktopCreateEmscriptenSystem(void);

////////////////////////////////////////////////////////////////////////////////

#ifdef _SERVER
extern "C" char *__cxa_demangle(const char *, char *, size_t *, int*);

char *strndup(const char *s, size_t n)
{
	char *r;
	r = (char *)malloc(n + 1);
	strncpy(r, s, n);
	r[n] = '\0';
	return r;
}

#ifdef _LINUX_SERVER
#include <execinfo.h>
#include <dlfcn.h>

#define dl_info Dl_info

static void handle_backtrace()
{
	void *t_callstack[16];
	int t_frame_count;
	t_frame_count = backtrace(t_callstack, 16);
	
	for(int i = 1; i < t_frame_count; i++)
	{
		dl_info t_info;
		if (dladdr(t_callstack[i], &t_info) != 0 && t_info . dli_sname != NULL)
		{
			bool t_handled;
			t_handled = false;
			
			if (t_info . dli_sname[0] == '_' && t_info . dli_sname[1] == 'Z')
			{
				int t_status;
				char *t_symbol;
				t_symbol = __cxa_demangle(t_info . dli_sname, NULL, NULL, &t_status);
				if (t_status == 0)
				{
					fprintf(stderr, "  in %s @ %td\n", t_symbol, (char *)t_callstack[i] - (char *)t_info . dli_saddr);
					t_handled = true;
				}
			}
			
			if (!t_handled)
				fprintf(stderr, "  in %s @ %td\n", t_info . dli_sname, (char *)t_callstack[i] - (char *)t_info . dli_saddr);
		}
		else
			fprintf(stderr, "  in <unknown> @ %p\n", t_callstack[i]);
	}
}
#else
void handle_backtrace(void)
{
}
#endif

#ifdef _WINDOWS_SERVER
static void handle_signal(int p_signal)
{
	switch(p_signal)
	{
		case SIGTERM:
			fprintf(stderr, "livecode-server exited by request\n");
			OXTEngineQuit();
			OXTExitToTop::SetAsked(true);
			break;
		case SIGILL:
		case SIGSEGV:
		case SIGABRT:
			fprintf(stderr, "livecode-server exited due to fatal signal %d\n", p_signal);
			handle_backtrace();
			exit(-1);
			break;
		case SIGINT:
			// We received an interrupt so let the debugger (if present) handle it.
			extern void OXTServerDebugInterrupt();
			OXTServerDebugInterrupt();
			break;
		case SIGFPE:
			errno = EDOM;
			break;
		default:
			break;
	}
}
#else
static void handle_signal(int p_signal)
{
	switch(p_signal)
	{
		case SIGUSR1:
			OXTUserSignalCame(1);
			break;
		case SIGUSR2:
			OXTUserSignalCame(2);
			break;
		case SIGTERM:
			fprintf(stderr, "livecode-server exited by request\n");
			OXTEngineQuit();
			OXTExitToTop::SetAsked(true);
			break;
		case SIGILL:
		case SIGSEGV:
		case SIGABRT:
			fprintf(stderr, "livecode-server exited due to fatal signal %d\n", p_signal);
			handle_backtrace();
			exit(-1);
			break;
		case SIGINT:
			// We received an interrupt so let the debugger (if present) handle it.
			extern void OXTServerDebugInterrupt();
			OXTServerDebugInterrupt();
			break;
		case SIGHUP:
		case SIGQUIT:
			fprintf(stderr, "livecode-server exited due to termination signal %d\n", p_signal);
			exit(1);
			break;
		case SIGFPE:
			OXTS_seterrno(EDOM);
			break;
		case SIGCHLD:
			break;
		case SIGALRM:
			break;
		case SIGPIPE:
			break;
		default:
			break;
	}
}
#endif
#endif

#if defined(_ANDROID_MOBILE)
extern bool OXTIsPlatformMessage(OXTNameRef name);
extern bool OXTHandlePlatformMessage(OXTNameRef name, OXTParameter *parameters, Exec_stat& r_result);
static OXTHookGlobalHandlersDescriptor s_global_handlers_desc =
{
    OXTIsPlatformMessage,
    OXTHandlePlatformMessage,
};

extern bool OXTNativeControlCreate(OXTNativeControlType type, OXTNativeControl*& r_control);

// The hooks have an integer for each of the control's enumerations
template<typename Enum, bool (*Lookup)(OXTStringRef, Enum&)>
static bool LookupNativeControl(OXTStringRef p_name, intenum_t& r_value)
{
    Enum t_value;
    if (!Lookup(p_name, t_value))
        return false;
    r_value = t_value;
    return true;
}

static bool CreateNativeControl(intenum_t p_type, void*& r_control)
{
    OXTNativeControl *t_control;
    if (!OXTNativeControlCreate((OXTNativeControlType)p_type, t_control))
        return false;
    r_control = t_control;
    return true;
}

static OXTHookNativeControlsDescriptor s_native_control_desc =
{
    LookupNativeControl<OXTNativeControlType, OXTNativeControl::LookupType>,
    LookupNativeControl<Properties, OXTNativeControl::LookupProperty>,
    LookupNativeControl<OXTNativeControlAction, OXTNativeControl::LookupAction>,
    CreateNativeControl,
    nil,
};
#endif

void OXTS_common_init(void)
{
	OXTsystem -> Initialize();    
    OXTsystem -> SetErrno(errno);
    
#if defined(_ANDROID_MOBILE)
    OXTHookRegister(kOXTHookGlobalHandlers, &s_global_handlers_desc);
    OXTHookRegister(kOXTHookNativeControls, &s_native_control_desc);
#endif
    
	OXTStackSecurityInit();
}

void OXTS_preinit()
{
#if defined(_WINDOWS_SERVER)
	OXTsystem = OXTDesktopCreateWindowsSystem();
#elif defined(_MAC_SERVER)
	OXTsystem = OXTDesktopCreateMacSystem();
#elif defined(_LINUX_SERVER) /*|| defined(_DARWIN_SERVER)*/
	OXTsystem = OXTDesktopCreateLinuxSystem();
#elif defined(_MAC_DESKTOP)
    OXTsystem = OXTDesktopCreateMacSystem();
#elif defined(_WINDOWS_DESKTOP)
    OXTsystem = OXTDesktopCreateWindowsSystem();
#elif defined(_LINUX_DESKTOP)
    OXTsystem = OXTDesktopCreateLinuxSystem();
#elif defined (_ANDROID_MOBILE)
    OXTsystem = OXTMobileCreateAndroidSystem();
#elif defined (__EMSCRIPTEN__)
    OXTsystem = OXTDesktopCreateEmscriptenSystem();
#else
#error Unknown server platform.
#endif
}

void OXTS_init()
{
    // Do the pre-init if not already complete
    if (OXTsystem == nil)
        OXTS_preinit();
    
#ifdef _SERVER
#ifndef _WINDOWS_SERVER
	signal(SIGUSR1, handle_signal);
	signal(SIGUSR2, handle_signal);
	signal(SIGBUS, handle_signal);
	signal(SIGHUP, handle_signal);
	signal(SIGQUIT, handle_signal);
	signal(SIGCHLD, handle_signal);
	signal(SIGALRM, handle_signal);
	signal(SIGPIPE, handle_signal);
#endif
	
	signal(SIGTERM, handle_signal);
	signal(SIGILL, handle_signal);
	signal(SIGSEGV, handle_signal);
	signal(SIGINT, handle_signal);
	signal(SIGABRT, handle_signal);
	signal(SIGFPE, handle_signal);
    
#endif // _SERVER

	OXTS_common_init();
}

void OXTS_shutdown(void)
{
	OXTsystem -> Finalize();
}

////////////////////////////////////////////////////////////////////////////////
