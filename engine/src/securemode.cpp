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

#include "mcerror.h"

#include "dispatch.h"
#include "stack.h"
#include "globals.h"
#include "securemode.h"

static struct
{
	uint32_t removed;
	bool is_helper;
} s_secure_mode;

void MCSecureModeInitialize(void)
{
	s_secure_mode . removed = 0;
	s_secure_mode . is_helper = false;
}

void MCSecureModeRemove(uint32_t p_what)
{
	s_secure_mode . removed |= p_what & MC_SECUREMODE_ALL;
}

void MCSecureModeRemoveAll(void)
{
	MCSecureModeRemove(MC_SECUREMODE_ALL);
	s_secure_mode . is_helper = true;
}

uint32_t MCSecureModeGetRemoved(void)
{
	return s_secure_mode . removed;
}

bool MCSecureModeIsHelper(void)
{
	return s_secure_mode . is_helper;
}

////////////////////////////////////////////////////////////////////////////////

bool MCSecureModeCanAccessDisk(void)
{
	return ((s_secure_mode . removed & MC_SECUREMODE_DISK) == 0);
}

bool MCSecureModeCheckDisk(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & MC_SECUREMODE_DISK) == 0)
		return true;

	MCeerror -> add(EE_DISK_NOPERM, line, pos);

	return false;
}

bool MCSecureModeCanAccessPrinter(void)
{
	return ((s_secure_mode . removed & MC_SECUREMODE_PRINT) == 0);
}

// MW-2013-08-07: [[ Bug 10865 ]] New check method for whether AppleScript is
//   enabled.
bool MCSecureModeCanAccessAppleScript(void)
{
	return ((s_secure_mode . removed & MC_SECUREMODE_APPLESCRIPT) == 0);
}

bool MCSecureModeCheckPrinter(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & MC_SECUREMODE_PRINT) == 0)
		return true;

	MCeerror -> add(EE_PRINT_NOPERM, line, pos);

	return false;
}

bool MCSecureModeCanAccessNetwork(void)
{
	return ((s_secure_mode . removed & MC_SECUREMODE_NETWORK) == 0);
}

bool MCSecureModeCheckNetwork(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & MC_SECUREMODE_NETWORK) == 0)
		return true;

	MCeerror -> add(EE_NETWORK_NOPERM, line, pos);

	return false;
}

bool MCSecureModeCheckProcess(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & MC_SECUREMODE_PROCESS) == 0)
		return true;

	MCeerror -> add(EE_PROCESS_NOPERM, line, pos);

	return false;
}

bool MCSecureModeCheckAppleScript(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & MC_SECUREMODE_APPLESCRIPT) == 0)
		return true;
		
	MCeerror -> add(EE_SECUREMODE_APPLESCRIPT_NOPERM, line, pos);
	
	return false;
}

bool MCSecureModeCanAccessDoAlternate(void)
{
	return ((s_secure_mode . removed & MC_SECUREMODE_DOALTERNATE) == 0);
}

bool MCSecureModeCheckDoAlternate(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & MC_SECUREMODE_DOALTERNATE) == 0)
		return true;
		
	MCeerror -> add(EE_SECUREMODE_DOALTERNATE_NOPERM, line, pos);
	
	return false;
}

bool MCSecureModeCanStartProcesses(void)
{
	return ((s_secure_mode . removed & MC_SECUREMODE_PROCESS) == 0);
}

bool MCSecureModeCanReadRegistry(void)
{
	return ((s_secure_mode . removed & MC_SECUREMODE_REGISTRY_READ) == 0);
}

bool MCSecureModeCanWriteRegistry(void)
{
	return ((s_secure_mode . removed & MC_SECUREMODE_REGISTRY_WRITE) == 0);
}

bool MCSecureModeCanAccessExternal(void)
{
	return ((s_secure_mode . removed & MC_SECUREMODE_EXTERNAL) == 0);
}

bool MCSecureModeCanAccessExtension(void)
{
    return ((s_secure_mode . removed & MC_SECUREMODE_EXTENSION) == 0);
}

bool MCSecureModeCheckPrivacy(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & MC_SECUREMODE_PRIVACY) == 0)
		return true;

	MCeerror -> add(EE_PRIVACY_NOPERM, line, pos);

	return false;
}
