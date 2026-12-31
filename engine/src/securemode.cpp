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

#include "oxterror.h"

#include "dispatch.h"
#include "stack.h"
#include "globals.h"
#include "securemode.h"

static struct
{
	uint32_t removed;
	bool is_helper;
} s_secure_mode;

void OXTSecureModeInitialize(void)
{
	s_secure_mode . removed = 0;
	s_secure_mode . is_helper = false;
}

void OXTSecureModeRemove(uint32_t p_what)
{
	s_secure_mode . removed |= p_what & OXT_SECUREMODE_ALL;
}

void OXTSecureModeRemoveAll(void)
{
	OXTSecureModeRemove(OXT_SECUREMODE_ALL);
	s_secure_mode . is_helper = true;
}

uint32_t OXTSecureModeGetRemoved(void)
{
	return s_secure_mode . removed;
}

bool OXTSecureModeIsHelper(void)
{
	return s_secure_mode . is_helper;
}

////////////////////////////////////////////////////////////////////////////////

bool OXTSecureModeCanAccessDisk(void)
{
	return ((s_secure_mode . removed & OXT_SECUREMODE_DISK) == 0);
}

bool OXTSecureModeCheckDisk(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & OXT_SECUREMODE_DISK) == 0)
		return true;

	OXTeerror -> add(EE_DISK_NOPERM, line, pos);

	return false;
}

bool OXTSecureModeCanAccessPrinter(void)
{
	return ((s_secure_mode . removed & OXT_SECUREMODE_PRINT) == 0);
}

// MW-2013-08-07: [[ Bug 10865 ]] New check method for whether AppleScript is
//   enabled.
bool OXTSecureModeCanAccessAppleScript(void)
{
	return ((s_secure_mode . removed & OXT_SECUREMODE_APPLESCRIPT) == 0);
}

bool OXTSecureModeCheckPrinter(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & OXT_SECUREMODE_PRINT) == 0)
		return true;

	OXTeerror -> add(EE_PRINT_NOPERM, line, pos);

	return false;
}

bool OXTSecureModeCanAccessNetwork(void)
{
	return ((s_secure_mode . removed & OXT_SECUREMODE_NETWORK) == 0);
}

bool OXTSecureModeCheckNetwork(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & OXT_SECUREMODE_NETWORK) == 0)
		return true;

	OXTeerror -> add(EE_NETWORK_NOPERM, line, pos);

	return false;
}

bool OXTSecureModeCheckProcess(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & OXT_SECUREMODE_PROCESS) == 0)
		return true;

	OXTeerror -> add(EE_PROCESS_NOPERM, line, pos);

	return false;
}

bool OXTSecureModeCheckAppleScript(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & OXT_SECUREMODE_APPLESCRIPT) == 0)
		return true;
		
	OXTeerror -> add(EE_SECUREMODE_APPLESCRIPT_NOPERM, line, pos);
	
	return false;
}

bool OXTSecureModeCanAccessDoAlternate(void)
{
	return ((s_secure_mode . removed & OXT_SECUREMODE_DOALTERNATE) == 0);
}

bool OXTSecureModeCheckDoAlternate(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & OXT_SECUREMODE_DOALTERNATE) == 0)
		return true;
		
	OXTeerror -> add(EE_SECUREMODE_DOALTERNATE_NOPERM, line, pos);
	
	return false;
}

bool OXTSecureModeCanStartProcesses(void)
{
	return ((s_secure_mode . removed & OXT_SECUREMODE_PROCESS) == 0);
}

bool OXTSecureModeCanReadRegistry(void)
{
	return ((s_secure_mode . removed & OXT_SECUREMODE_REGISTRY_READ) == 0);
}

bool OXTSecureModeCanWriteRegistry(void)
{
	return ((s_secure_mode . removed & OXT_SECUREMODE_REGISTRY_WRITE) == 0);
}

bool OXTSecureModeCanAccessExternal(void)
{
	return ((s_secure_mode . removed & OXT_SECUREMODE_EXTERNAL) == 0);
}

bool OXTSecureModeCanAccessExtension(void)
{
    return ((s_secure_mode . removed & OXT_SECUREMODE_EXTENSION) == 0);
}

bool OXTSecureModeCheckPrivacy(uint2 line, uint2 pos)
{
	if ((s_secure_mode . removed & OXT_SECUREMODE_PRIVACY) == 0)
		return true;

	OXTeerror -> add(EE_PRIVACY_NOPERM, line, pos);

	return false;
}
