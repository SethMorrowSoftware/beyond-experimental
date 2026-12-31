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

#include "system.h"
#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "globals.h"
#include "startup.h"

#include "mblandroid.h"
#include "mblandroidutil.h"

// OXT-Beyond: gettimeofday, from where POSIX puts it
#include <sys/time.h>

////////////////////////////////////////////////////////////////////////////////

uint32_t OXTAndroidSystem::GetProcessId(void)
{
	return 0;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTAndroidSystem::GetVersion(OXTStringRef& r_string)
{
	OXTAndroidEngineCall("getSystemVersion", "x", &r_string);
	return true;
}

bool OXTAndroidSystem::GetMachine(OXTStringRef& r_string)
{
	OXTAndroidEngineCall("getMachine", "x", &r_string);
	return true;
}

bool OXTAndroidSystem::GetAddress(OXTStringRef& r_address)
{
    OXTAutoStringRef t_address;
    bool t_success;
    t_success = OXTStringFormat(&t_address, "android:%@", OXTStartupGetEnginePath());
    if (t_success)
        r_address = OXTValueRetain(*t_address);
    
	return t_success;
}

////////////////////////////////////////////////////////////////////////////////

void OXTAndroidSystem::SetEnv(OXTStringRef p_name, OXTStringRef p_value)
{
}

bool OXTAndroidSystem::GetEnv(OXTStringRef p_name, OXTStringRef& r_value)
{
    r_value = OXTValueRetain(kOXTEmptyString);
	return true;
}

////////////////////////////////////////////////////////////////////////////////

real64_t OXTAndroidSystem::GetCurrentTime(void)
{
	struct timeval tv;
	gettimeofday(&tv, NULL);
    return tv . tv_sec + tv . tv_usec / 1000000.0;
}

void OXTAndroidSystem::Alarm(real64_t p_when)
{
}

void OXTAndroidSystem::Sleep(real64_t p_when)
{
}

////////////////////////////////////////////////////////////////////////////////

bool OXTAndroidSystem::Shell(OXTStringRef filename, OXTDataRef& r_data, int& r_retcode)
{
	return false;
}

////////////////////////////////////////////////////////////////////////////////

int OXTAndroidSystem::GetErrno(void)
{
    return errno;
}

void OXTAndroidSystem::SetErrno(int p_errno)
{
    errno = p_errno;
}

uint32_t OXTAndroidSystem::GetSystemError(void)
{
    return errno;
}

////////////////////////////////////////////////////////////////////////////////
