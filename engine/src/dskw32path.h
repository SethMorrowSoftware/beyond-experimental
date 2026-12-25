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

#ifndef __DSKW32PATH_H__
#define __DSKW32PATH_H__

////////////////////////////////////////////////////////////////////////////////

// The paths of Windows. A script has a path with /, the engine's system
// functions take one with \, which is here called a native path.

// A native path as a script has it, and the other way round. A native path as
// long as Windows takes, or longer, gets the long form (\\?\).
bool MCWindowsPathToNative(MCStringRef p_path, MCStringRef& r_native);
bool MCWindowsPathFromNative(MCStringRef p_native, MCStringRef& r_path);

// The whole path of a native path: one that is relative is in the current
// folder, and one that starts with a single \ is on its drive. (. and .. stay.)
bool MCWindowsPathResolve(MCStringRef p_path, MCStringRef& r_resolved_path);

// The long form, for a path of at least p_limit characters, and the path of
// a long form
void MCWindowsPathToLongForm(MCStringRef p_path, MCStringRef& r_long_form, uindex_t p_limit = MAX_PATH - 1);
void MCWindowsPathFromLongForm(MCStringRef p_long_form, MCStringRef& r_path);

// The path to open for "COM1:". Any other path is as it was.
bool MCWindowsPathToDevice(MCStringRef p_path, MCStringRef& r_device_path);

// Whether the path is of a port or a device of DOS, such as "COM1:" or "NUL:"
bool MCWindowsPathIsSerialPort(MCStringRef p_path);

////////////////////////////////////////////////////////////////////////////////

// The current folder, as a native path
bool MCS_getcurdir_native(MCStringRef& r_path);

// Whether there is a file, or a folder, with the native path
bool MCS_native_path_exists(MCStringRef p_path, bool p_is_file);
bool MCS_path_exists(MCStringRef p_path, bool p_is_file);

bool MCS_path_append(MCStringRef p_base, unichar_t p_separator, MCStringRef p_component, MCStringRef& r_path);

////////////////////////////////////////////////////////////////////////////////

#endif
