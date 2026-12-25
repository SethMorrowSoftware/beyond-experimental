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

#ifndef __DSKLNXFILES_H__
#define __DSKLNXFILES_H__

#include "system.h"

////////////////////////////////////////////////////////////////////////////////

// The part of the Linux system that has to do with files and folders
class MCLinuxFiles: public MCSystemInterface
{
public:
    virtual Boolean CreateFolder(MCStringRef p_path);
    virtual Boolean DeleteFolder(MCStringRef p_path);
    virtual Boolean DeleteFile(MCStringRef p_path);
    virtual bool MoveToTrash(MCStringRef p_native_path);
    virtual bool RevealInFileManager(MCStringRef p_native_path);
    virtual Boolean RenameFileOrFolder(MCStringRef p_old_name, MCStringRef p_new_name);
    virtual Boolean BackupFile(MCStringRef p_old_name, MCStringRef p_new_name);
    virtual Boolean UnbackupFile(MCStringRef p_old_name, MCStringRef p_new_name);
    virtual Boolean CreateAlias(MCStringRef p_target, MCStringRef p_alias);
    virtual Boolean ResolveAlias(MCStringRef p_target, MCStringRef& r_dest);
    virtual bool GetCurrentFolder(MCStringRef& r_path);
    virtual Boolean SetCurrentFolder(MCStringRef p_path);
    virtual Boolean GetStandardFolder(MCNameRef p_type, MCStringRef& r_folder);
    virtual real8 GetFreeDiskSpace();
    virtual Boolean GetDevices(MCStringRef& r_devices);
    virtual Boolean GetDrives(MCStringRef& r_drives);
    virtual Boolean FileExists(MCStringRef p_path);
    virtual Boolean FolderExists(MCStringRef p_path);
    virtual Boolean FileNotAccessible(MCStringRef p_path);
    virtual Boolean ChangePermissions(MCStringRef p_path, uint2 p_mask);
    virtual uint2 UMask(uint2 p_mask);
    virtual IO_handle DeployOpen(MCStringRef p_path, intenum_t p_mode);
    virtual IO_handle OpenFile(MCStringRef p_path, intenum_t p_mode, Boolean p_map);
    virtual IO_handle OpenFd(uint32_t p_fd, intenum_t p_mode);
    virtual IO_handle OpenDevice(MCStringRef p_path, intenum_t p_mode);
    virtual bool GetTemporaryFileName(MCStringRef& r_tmp_name);
    virtual bool ListFolderEntries(MCStringRef p_folder, MCSystemListFolderEntriesCallback p_callback, void *x_context);
    virtual bool PathToNative(MCStringRef p_path, MCStringRef& r_native);
    virtual bool PathFromNative(MCStringRef p_native, MCStringRef& r_path);
    virtual bool ResolvePath(MCStringRef p_path, MCStringRef& r_resolved_path);
    virtual bool LongFilePath(MCStringRef p_path, MCStringRef& r_long_path);
    virtual bool ShortFilePath(MCStringRef p_path, MCStringRef& r_short_path);
};

// Runs the program p_argv[0], and with p_wait waits until it ends
bool MCLinuxRunProgram(const char *const *p_argv, bool p_wait);

////////////////////////////////////////////////////////////////////////////////

#endif
