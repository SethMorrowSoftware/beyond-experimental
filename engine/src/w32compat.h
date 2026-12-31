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

/*

LiveCode is currently built agains Windows SDK 6.1.

To support features introduced in subsequent SDK versions, this header defines
structures and weak-linked functions required to use those newer features.

*/

////////////////////////////////////////////////////////////////////////////////

#include "foundation.h"

typedef enum __OXTWin32ProcessDpiAwareness
{
	kOXTWin32ProcessDpiUnaware,
	kOXTWin32ProcessSystemDpiAware,
	kOXTWin32ProcessPerMonitorDpiAware,
} OXTWin32ProcessDpiAwareness;

typedef enum __OXTWin32MonitorDpiType
{
	kOXTWin32MDTEffectiveDpi,
	kOXTWin32MDTAngularDpi,
	kOXTWin32MDTRawDpi,
	kOXTWin32MDTDefault = kOXTWin32MDTEffectiveDpi,
} OXTWin32MonitorDpiType;

////////////////////////////////////////////////////////////////////////////////

// Windows Vista, kernel32.dll
bool OXTWin32QueryActCtxSettingsW(BOOL &r_result, DWORD p_flags, HANDLE p_act_ctx,
								 PCWSTR p_settings_namespace,
								 PCWSTR p_setting_name,
								 PWSTR p_buffer, SIZE_T p_buffer_size,
								 SIZE_T *r_out_size);

// Windows Vista, user32.dll
bool OXTWin32SetProcessDPIAware(BOOL &r_result);

// Windows Vista, user32.dll
bool OXTWin32IsProcessDPIAware(BOOL &r_result);

// Windows 8.1, shcore.dll
bool OXTWin32GetProcessDpiAwareness(HRESULT &r_result, HANDLE p_hprocess,
								   OXTWin32ProcessDpiAwareness *r_awareness);

// Windows 8.1, shcore.dll
bool OXTWin32GetDpiForMonitor(HRESULT &r_result, HMONITOR p_monitor,
							 OXTWin32MonitorDpiType p_dpi_type,
							 UINT *r_dpi_x, UINT *r_dpi_y);

////////////////////////////////////////////////////////////////////////////////

// Convienience functions

bool OXTWin32QueryActCtxSettings(const unichar_t *p_settings_name, unichar_t *&r_value);
