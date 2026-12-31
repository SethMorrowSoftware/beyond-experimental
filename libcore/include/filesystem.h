/* Copyright (C) 2009-2015 LiveCode Ltd.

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

#ifndef __OXT_FILESYSTEM__
#define __OXT_FILESYSTEM__

#ifndef __OXT_CORE__
#include "core.h"
#endif

////////////////////////////////////////////////////////////////////////////////

enum OXTFileSystemEntryType
{
	kOXTFileSystemEntryFile,
	kOXTFileSystemEntryFolder,
	kOXTFileSystemEntryLink,
	kOXTFileSystemEntryPackage
};

struct OXTFileSystemEntry
{
	OXTFileSystemEntryType type;
	const char *filename;
};

typedef bool (*OXTFileSystemListCallback)(void *context, const OXTFileSystemEntry& entry);

bool OXTFileSystemListEntries(const char *folder, uint32_t options, OXTFileSystemListCallback callback, void *p_context);

////////////////////////////////////////////////////////////////////////////////

bool OXTFileSystemPathExists(const char *path, bool folder, bool& exists);

////////////////////////////////////////////////////////////////////////////////

bool OXTFileSystemPathToNative(const char *path, void*& r_native_path);
bool OXTFileSystemPathFromNative(const void *native_path, char*& r_path);

bool OXTFileSystemPathResolve(const char *path, char*& r_resolved_path);

////////////////////////////////////////////////////////////////////////////////

#endif
