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

#ifndef __OXT_MODE_INSTALLER__
#define __OXT_MODE_INSTALLER__

// What the installer's engine asks of the system (mode_installer_lnx.cpp, mode_installer_osx.mm
// and mode_installer_w32.cpp)

// The section of this name in the program that runs, or nil when it has none
void *OXTExecutableFindSection(const char *p_name);

// The bytes of a file with a payload, which are there until OXTInstallerUnmapPayload. False
// when they cannot be had, as on Linux, where the payload is always in the program.
bool OXTInstallerMapPayload(const char *p_file_name, const void *&r_payload_data, uint32_t &r_payload_size);

void OXTInstallerUnmapPayload(void);

#endif
