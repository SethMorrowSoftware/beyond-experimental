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

#ifndef _SECUREMODE_H
#define _SECUREMODE_H

// AL-2014-10-29: [[ Bug 13704 ]] Define security permissions bits
enum OXTSecureModeType
{
    kOXTSecureModeTypeDiskBit,
    kOXTSecureModeTypeNetworkBit,
    kOXTSecureModeTypeProcessBit,
    kOXTSecureModeTypeRegistryReadBit,
    kOXTSecureModeTypeRegistryWriteBit,
    kOXTSecureModeTypePrintBit,
    kOXTSecureModeTypePrivacyBit,
    kOXTSecureModeTypeApplescriptBit,
    kOXTSecureModeTypeDoalternateBit,
    kOXTSecureModeTypeExternalBit,
    kOXTSecureModeTypeExtensionBit,
};

#define OXT_SECUREMODE_DISK				(1 << kOXTSecureModeTypeDiskBit)
#define OXT_SECUREMODE_NETWORK			(1 << kOXTSecureModeTypeNetworkBit)
#define OXT_SECUREMODE_PROCESS			(1 << kOXTSecureModeTypeProcessBit)
#define OXT_SECUREMODE_REGISTRY_READ		(1 << kOXTSecureModeTypeRegistryReadBit)
#define OXT_SECUREMODE_REGISTRY_WRITE	(1 << kOXTSecureModeTypeRegistryWriteBit)
#define OXT_SECUREMODE_PRINT				(1 << kOXTSecureModeTypePrintBit)
#define OXT_SECUREMODE_PRIVACY			(1 << kOXTSecureModeTypePrivacyBit)
#define OXT_SECUREMODE_APPLESCRIPT		(1 << kOXTSecureModeTypeApplescriptBit)
#define OXT_SECUREMODE_DOALTERNATE		(1 << kOXTSecureModeTypeDoalternateBit)
#define OXT_SECUREMODE_EXTERNAL			(1 << kOXTSecureModeTypeExternalBit)
#define OXT_SECUREMODE_EXTENSION            (1 << kOXTSecureModeTypeExtensionBit)

#define OXT_SECUREMODE_ALL			(OXT_SECUREMODE_DISK | OXT_SECUREMODE_NETWORK | OXT_SECUREMODE_PROCESS \
										| OXT_SECUREMODE_REGISTRY_READ | OXT_SECUREMODE_REGISTRY_WRITE \
										| OXT_SECUREMODE_PRINT | OXT_SECUREMODE_PRIVACY | OXT_SECUREMODE_APPLESCRIPT \
										| OXT_SECUREMODE_DOALTERNATE | OXT_SECUREMODE_EXTERNAL | OXT_SECUREMODE_EXTENSION)

// What scripts may not do any more: the option -files, the MCNOFILES of the environment,
// the secureMode and the securityPermissions take it away. Nothing gives it back until the
// engine ends, not even when one starts again in the same process
// (OXTSecureModeInitialize).
void OXTSecureModeInitialize(void);
// (Of what is not one of the bits above, nothing)
void OXTSecureModeRemove(uint32_t p_what);
void OXTSecureModeRemoveAll(void);
uint32_t OXTSecureModeGetRemoved(void);

// Whether all of it went in one go. The environment of an app is "helper application" then
bool OXTSecureModeIsHelper(void);

// These methods check the current state of the secureMode property.
//
// The 'Check' methods ensure that the given access is possible, and return
// false if it is not. In this case an error is added to the error stack.
//
// The 'CanAccess' methods just return false if a given access is not available,
// in particular they do not add an error to the error stack.

bool OXTSecureModeCheckDisk(uint2 line = 0, uint2 pos = 0);
bool OXTSecureModeCheckNetwork(uint2 line = 0, uint2 pos = 0);
bool OXTSecureModeCheckProcess(uint2 line = 0, uint2 pos = 0);
bool OXTSecureModeCheckPrinter(uint2 line = 0, uint2 pos = 0);
bool OXTSecureModeCheckPrivacy(uint2 line = 0, uint2 pos = 0);
bool OXTSecureModeCheckAppleScript(uint2 line = 0, uint2 pos = 0);
bool OXTSecureModeCheckDoAlternate(uint2 line = 0, uint2 pos = 0);

bool OXTSecureModeCanAccessDisk(void);
bool OXTSecureModeCanAccessNetwork(void);
bool OXTSecureModeCanAccessPrinter(void);
bool OXTSecureModeCanStartProcesses(void);
bool OXTSecureModeCanReadRegistry(void);
bool OXTSecureModeCanWriteRegistry(void);
bool OXTSecureModeCanAccessDoAlternate(void);
bool OXTSecureModeCanAccessExternal(void);
bool OXTSecureModeCanAccessExtension(void);

// MW-2013-08-07: [[ Bug 10865 ]] New check method for whether AppleScript is
//   enabled.
bool OXTSecureModeCanAccessAppleScript(void);

#endif
