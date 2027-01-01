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

#include <foundation.h>
#include <foundation-auto.h>

#include "foundation-private.h"

////////////////////////////////////////////////////////////////////////////////

#if defined(DEBUG_LOG)

#if defined(_WINDOWS) || defined(_WINDOWS_SERVER)

#include <windows.h>
#include <crtdbg.h>

void __OXTAssert(const char *p_file, uint32_t p_line, const char *p_message)
{
	_CrtDbgReport(_CRT_ASSERT, p_file, p_line, NULL, "%s", p_message);
}

static void OXTLogV(const char *p_file,
                     uint32_t p_line,
                     const char *p_format,
                     va_list p_format_args)
{
    OXTAutoStringRef t_file;
    OXTAutoStringRefAsWString t_file_w;
    /* UNCHECKED */ OXTStringCreateWithCString(p_file, &t_file);
    /* UNCHECKED */ t_file_w.Lock(*t_file);
    OXTAutoStringRef t_message, t_string;
    OXTAutoStringRefAsWString t_wstring;
    /* UNCHECKED */ OXTStringFormatV(&t_message, p_format, p_format_args);
    /* UNCHECKED */ OXTStringFormat(&t_string, "[%u] %@\n",
                                   GetCurrentProcessId(), *t_message);
    /* UNCHECKED */ t_wstring.Lock(*t_string);
    _CrtDbgReportW(_CRT_WARN, *t_file_w, p_line, NULL, *t_wstring);
}

void __OXTLog(const char *p_file, uint32_t p_line, const char *p_format, ...)
{
    va_list t_args;
	va_start(t_args, p_format);
    OXTLogV(p_file, p_line, p_format, t_args);
	va_end(t_args);
}

void __OXTUnreachable(void)
{
	// fprintf(stderr, "**** UNREACHABLE CODE EXECUTED ****\n");
	abort();
}

#elif defined(_MACOSX) || defined(_LINUX)

#include <unistd.h>

void __OXTUnreachable(void)
{
	fprintf(stderr, "**** UNREACHABLE CODE EXECUTED ****\n");
	abort();
}

void __OXTAssert(const char *p_file, uint32_t p_line, const char *p_message)
{
    fprintf(stderr, "OXTAssert failed: %s:%u \"%s\"\n", p_file, p_line, p_message);
    abort();
}

#if defined(_MACOSX)
extern "C"
{
#include    <CoreFoundation/CoreFoundation.h>
    void NSLog(CFStringRef format, ...);
    void NSLogv(CFStringRef format, va_list args);
}
#endif

static void OXTLogV(const char *p_file, uint32_t p_line,
                   const char *p_format, va_list p_args)
{
	OXTAutoStringRef t_string;
    /* UNCHECKED */ OXTStringFormatV(&t_string, p_format, p_args);

#if defined(_MACOSX)
    CFStringRef t_cf_string;
    if (OXTStringConvertToCFStringRef(*t_string, t_cf_string))
    {
        NSLog(CFSTR("%@"), t_cf_string);
        CFRelease(t_cf_string);
    }
#else
    OXTAutoStringRefAsSysString t_string_sys;
    /* UNCHECKED */ t_string_sys.Lock(*t_string);
    fprintf(stderr, "[%d] %s\n", getpid(), *t_string_sys);
#endif
}

void __OXTLog(const char *p_file, uint32_t p_line, const char *p_format, ...)
{
    va_list t_args;
    va_start(t_args, p_format);
    OXTLogV(p_file, p_line, p_format, t_args);
    va_end(t_args);
}

#elif defined(TARGET_SUBPLATFORM_ANDROID)
#include <android/log.h>

void __OXTAssert(const char *p_file, uint32_t p_line, const char *p_message)
{
}

void __OXTLog(const char *p_file, uint32_t p_line, const char *p_format, ...)
{
    OXTAutoStringRef t_string;

    va_list t_args;
    va_start(t_args, p_format);
    /* UNCHECKED */ OXTStringFormatV(&t_string, p_format, t_args);
    va_end(t_args);

    OXTAutoStringRefAsSysString t_string_sys;
    /* UNCHECKED */ t_string_sys.Lock(*t_string);
    __android_log_print(ANDROID_LOG_INFO, "revandroid", "%s", *t_string_sys);
}

void __OXTUnreachable(void)
{
    __android_log_print(ANDROID_LOG_ERROR, "revandroid",
                        "**** UNREACHABLE CODE EXECUTED ****");
	abort();
}

#elif defined(__EMSCRIPTEN__)

void __OXTUnreachable(void)
{
	fprintf(stderr, "**** UNREACHABLE CODE EXECUTED ****\n");
	abort();
}

void __OXTAssert(const char *p_file, uint32_t p_line, const char *p_message)
{
    fprintf(stderr, "OXTAssert failed: %s:%u \"%s\"\n", p_file, p_line, p_message);
    abort();
}

static void OXTLogV(const char *p_file, uint32_t p_line,
                   const char *p_format, va_list p_args)
{
	OXTAutoStringRef t_string;
    /* UNCHECKED */ OXTStringFormatV(&t_string, p_format, p_args);

    OXTAutoStringRefAsSysString t_string_sys;
    /* UNCHECKED */ t_string_sys.Lock(*t_string);
    fprintf(stderr, "%s\n", *t_string_sys);
}

void __OXTLog(const char *p_file, uint32_t p_line, const char *p_format, ...)
{
    va_list t_args;
    va_start(t_args, p_format);
    OXTLogV(p_file, p_line, p_format, t_args);
    va_end(t_args);
}

#endif

#endif

////////////////////////////////////////////////////////////////////////////////
