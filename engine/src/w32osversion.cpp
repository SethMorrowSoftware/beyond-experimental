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

#include "prefix.h"

#include "dskw32.h"

// The version of Windows that the engine runs on. It has a file of its own because the script
// language asks for it as well: what a short time is like depends on it (w32date.cpp)

//////////////////////////////////////////////////////////////////////////////////

// --tperry 11th October 2025: RtlGetVersion function typedef for getting true Windows version
// This is more reliable than GetVersionEx which is affected by manifest settings
// Use OSVERSIONINFOEXW which is compatible with RtlGetVersion
typedef LONG (NTAPI* RtlGetVersionPtr)(OSVERSIONINFOEXW*);

// Set when the system starts
static uint32_t s_os_version;

uint32_t OXTOSVersionGetCurrent(void)
{
	return s_os_version;
}

void OXTWindowsFindOSVersion(void)
{
	HMODULE hNtdll = GetModuleHandleA("ntdll.dll");
	if (hNtdll)
	{
		RtlGetVersionPtr RtlGetVersion = (RtlGetVersionPtr)GetProcAddress(hNtdll, "RtlGetVersion");
		if (RtlGetVersion)
		{
			OSVERSIONINFOEXW osv;
			memset(&osv, 0, sizeof(OSVERSIONINFOEXW));
			osv.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEXW);
			if (RtlGetVersion(&osv) == 0)
			{
				// Windows 11 is identified by build number >= 22000 (still reports as 10.0.x)
				if (osv.dwMajorVersion == 10 && osv.dwBuildNumber >= 22000)
				{
					// Report as Windows 11 for user clarity
					s_os_version = OXTOSVersionMake(11, 0, 0);
				}
				else
				{
					s_os_version = OXTOSVersionMake(osv.dwMajorVersion, osv.dwMinorVersion, 0);
				}
			}
		}
	}
	else
	{
		// Fallback to GetVersionExA if RtlGetVersion is not available (unlikely)
		OSVERSIONINFOA osv;
		memset(&osv, 0, sizeof(OSVERSIONINFOA));
		osv.dwOSVersionInfoSize = sizeof(OSVERSIONINFOA);
		GetVersionExA(&osv);
		s_os_version = OXTOSVersionMake(osv.dwMajorVersion, osv.dwMinorVersion, 0);
	}
}
