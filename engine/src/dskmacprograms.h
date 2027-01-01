/* Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

#ifndef __DSKMACPROGRAMS_H__
#define __DSKMACPROGRAMS_H__

#include <stddef.h>
#include <stdint.h>
#include <sys/param.h>
#include <sys/types.h>

#include <Carbon/Carbon.h>

////////////////////////////////////////////////////////////////////////////////

// The calls for other programs, for the languages that other programs bring
// and for the files of Apple events that dskmac.cpp and dskmacprocess.cpp make
// in place of those of Carbon, which Apple has said for years not to use.
//
// Each gives what Carbon's gave, its error numbers too: scripts see those.
// Nothing of the engine is used here, so that its C++ tests can compare the two
// on a Mac (test/test_mac_programs.cpp). Paths are in UTF-8.

////////////////////////////////////////////////////////////////////////////////

// Files

// The whole path of the file or folder that p_path leads to, with no link in
// it and each name as it is on the disk. False when there is none, or none that
// may be looked at. (Carbon's FSRef of a file had this path. That of realpath()
// is another one where macOS has one folder in two places: for
// "/System/Volumes/Data/Users", "/Users" is given here.)
bool OXTMacGetFullPath(const char *p_path, char r_path[PATH_MAX]);

////////////////////////////////////////////////////////////////////////////////

// Programs

// Opens an app and waits until it has started. One that runs already comes to
// the front. r_pid is -1 when the app had ended before it could be asked.
OSStatus OXTMacOpenApp(const char *p_app, pid_t& r_pid);

// Opens an app, with a document if p_document is not nullptr, and does not wait
OSStatus OXTMacOpenWithApp(const char *p_app, const char *p_document);

// Opens a document with the app that the user has for it
OSStatus OXTMacOpenDocument(const char *p_document);

// When the process started, in microseconds since 1970: the system gives the
// number of a process that has ended to another one in time. 0 when there is no
// such process, or none that may be asked about.
uint64_t OXTMacGetProcessStart(pid_t p_pid);

// Whether this process is one that the user does not see: it has no place in
// the Dock and no windows.
bool OXTMacIsBackgroundProcess(void);

////////////////////////////////////////////////////////////////////////////////

// Languages (AppleScript, and others for the same calls)

typedef void (*OXTMacScriptLanguageCallback)(void *context, CFStringRef name, OSType type);

// Calls p_callback for each language whose scripts can be compiled, in the order
// Carbon has them, but not for the one that only passes scripts on to others
void OXTMacListScriptLanguages(OXTMacScriptLanguageCallback p_callback, void *p_context);

// What the calls that compile and run a script want of its language: nullptr
// when there is no such language. It is the same one each time, and stays until
// the process ends.
ComponentInstance OXTMacGetScriptLanguage(OSType p_type);

////////////////////////////////////////////////////////////////////////////////

// Files in Apple events

// The path of a file that an event names, in whatever way. An error when there
// is no such file, but an empty path when it was an FSRef that named it.
OSErr OXTMacGetEventFile(const AEDesc *p_file, char r_path[PATH_MAX]);

// Makes what an event names the file with: an alias, as Carbon made it. It is for
// AEDisposeDesc.
OSErr OXTMacCreateEventFile(const char *p_path, AEDesc& r_file);

////////////////////////////////////////////////////////////////////////////////

#endif
