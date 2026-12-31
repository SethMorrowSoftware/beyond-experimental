/*                                                                     -*-c++-*-
Copyright (C) 2015 LiveCode Ltd.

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

#if !defined(__OXTS_SYSTEM_H_INSIDE__)
#	error "Only <foundation-system.h> can be included directly"
#endif

/* ================================================================
 * Errors
 * ================================================================ */

OXT_DLLEXPORT extern OXTTypeInfoRef kOXTSFileIOErrorTypeInfo;
OXT_DLLEXPORT extern OXTTypeInfoRef kOXTSFileEndOfFileErrorTypeInfo;
OXT_DLLEXPORT extern OXTTypeInfoRef kOXTSFileInvalidPathErrorTypeInfo;

#ifdef __OXTS_INTERNAL_API__

bool __OXTSFileThrowIOErrorWithErrno (OXTStringRef p_native_path, OXTStringRef p_message, int p_errno);
bool __OXTSFileThrowReadErrorWithErrno (OXTStringRef p_native_path, int p_errno);
bool __OXTSFileThrowWriteErrorWithErrno (OXTStringRef p_native_path, int p_errno);
bool __OXTSFileThrowOpenErrorWithErrno (OXTStringRef p_native_path, int p_errno);
bool __OXTSFileThrowInvalidPathError (OXTStringRef p_path);

#endif

/* ================================================================
 * Path manipulation
 * ================================================================ */

/* Get the current working directory */
OXT_DLLEXPORT bool OXTSFileGetCurrentDirectory (OXTStringRef & r_path);

/* Test whether a path is absolute. */
OXT_DLLEXPORT bool OXTSFilePathIsAbsolute (OXTStringRef p_path);

#ifdef __OXTS_INTERNAL_API__

bool __OXTSFileGetCurrentDirectory (OXTStringRef & r_native_path);
bool __OXTSFilePathIsAbsolute (OXTStringRef p_path);

bool __OXTSFilePathToNative (OXTStringRef p_path, OXTStringRef & r_native_path);
bool __OXTSFilePathFromNative (OXTStringRef p_native_path, OXTStringRef & r_path);

#endif

/* ================================================================
 * Whole-file IO
 * ================================================================ */

/* Read an entire file into allocated memory, with good error checking. */
OXT_DLLEXPORT bool OXTSFileGetContents(OXTStringRef p_filename, OXTDataRef & r_data);

/* Write all of p_data to a file called p_filename, with good error
 * checking.  If a file called p_filename already exists it will be
 * overwritten.
 *
 * The data is first written to a temporary file which is then renamed
 * to the final name.  On some systems, the write will therefore be
 * atomic in some sense.  Note that:
 *
 * 1) On POSIX systems, if p_filename already exists hard links to
 *    p_filename will break.  Also, existing permissions, access
 *    control lists, metadata etc. may be lost.  If p_filename is a
 *    symbolic link, the link itself will be replaced, not the linked
 *    file.
 *
 * 2) On Windows it isn't possible to rename over an existing file.
 *    There will therefore be a race condition between the existing
 *    file being removed and the temporary file being moved into
 *    place.
 *
 * 3) On Windows, this function will fail if p_filename already exists
 *    and is open.
 */
OXT_DLLEXPORT bool OXTSFileSetContents(OXTStringRef p_filename, OXTDataRef p_data);

#ifdef __OXTS_INTERNAL_API__

bool __OXTSFileGetContents (OXTStringRef p_native_path, OXTDataRef & r_data);
bool __OXTSFileSetContents (OXTStringRef p_native_path, OXTDataRef p_data);

#endif

/* ================================================================
 * File streams
 * ================================================================ */

enum OXTSFileOpenMode
{
	kOXTSFileOpenModeRead = (1 << 0),
	kOXTSFileOpenModeWrite = (1 << 1),
	kOXTSFileOpenModeAppend = (1 << 2),
	kOXTSFileOpenModeCreate = (1 << 3),  /* Force creation of file */

	kOXTSFileOpenModeUpdate = (kOXTSFileOpenModeRead | kOXTSFileOpenModeWrite),
};

OXT_DLLEXPORT bool OXTSFileCreateStream(OXTStringRef p_filename, intenum_t p_mode, OXTStreamRef& r_stream);

#ifdef __OXTS_INTERNAL_API__

bool __OXTSFileCreateStream (OXTStringRef p_native_path, intenum_t p_mode, OXTStreamRef & r_stream);

#endif

/* ================================================================
 * Filesystem operations
 * ================================================================ */

enum OXTSFileType
{
	kOXTSFileTypeRegular = (1 << 0),
	kOXTSFileTypeDirectory = (1 << 1),
	kOXTSFileTypeSymbolicLink = (1 << 5),

	/* File type known, but cannot be expressed with OXTSFileType */
	kOXTSFileTypeUnsupported = (1 << 31),
};

/* Delete the file at path. */
OXT_DLLEXPORT bool OXTSFileDelete (OXTStringRef p_path);

/* Create a directory at p_path.  Does not recursively create
 * directories. */
OXT_DLLEXPORT bool OXTSFileCreateDirectory (OXTStringRef p_path);

/* Delete a directory at p_path.  The directory must be empty. */
OXT_DLLEXPORT bool OXTSFileDeleteDirectory (OXTStringRef p_path);

/* Return a list of the entries in the directory at p_path.  The
 * returned list never includes "." and "..". */
OXT_DLLEXPORT bool OXTSFileGetDirectoryEntries (OXTStringRef p_path, OXTProperListRef & r_entries);

/* Get the type of the file located at p_path.  If p_follow_links is
 * true, dereferences symbolic links in p_path. */
OXT_DLLEXPORT bool OXTSFileGetType (OXTStringRef p_path, bool p_follow_links, OXTSFileType & r_type);

#ifdef __OXTS_INTERNAL_API__

bool __OXTSFileDelete (OXTStringRef p_native_path);
bool __OXTSFileCreateDirectory (OXTStringRef p_native_path);
bool __OXTSFileDeleteDirectory (OXTStringRef p_native_path);
bool __OXTSFileGetDirectoryEntries (OXTStringRef p_native_path, OXTProperListRef & r_entries);
bool __OXTSFileGetType (OXTStringRef p_native_path, bool p_follow_links, OXTSFileType & r_type);

#endif

/* ================================================================
 * File API initialization
 * ================================================================ */

#ifdef __OXTS_INTERNAL_API__

bool __OXTSFileInitialize (void);
void __OXTSFileFinalize (void);

#endif
