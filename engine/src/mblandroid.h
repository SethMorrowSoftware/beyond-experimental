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

#ifndef __OXT_MOBILE_ANDROID__
#define __OXT_MOBILE_ANDROID__

#ifndef __OXT_SYSTEM__
#include "system.h"
#endif

////////////////////////////////////////////////////////////////////////////////

struct OXTAndroidSystem: public OXTSystemInterface
{
    virtual OXTServiceInterface *QueryService(OXTServiceType type);
    
	virtual bool Initialize(void);
	virtual void Finalize(void);
	
	virtual void Debug(OXTStringRef p_string);
    
	virtual real64_t GetCurrentTime(void);
    
	virtual bool GetVersion(OXTStringRef& r_string);
	virtual bool GetMachine(OXTStringRef& r_string);
	virtual bool GetAddress(OXTStringRef& r_address);
    
	virtual uint32_t GetProcessId(void);
	
	virtual void Alarm(real64_t p_when);
	virtual void Sleep(real64_t p_when);
	
	virtual void SetEnv(OXTStringRef p_name, OXTStringRef p_value);
	virtual bool GetEnv(OXTStringRef p_name, OXTStringRef& r_value);
	
	virtual Boolean CreateFolder(OXTStringRef p_path);
	virtual Boolean DeleteFolder(OXTStringRef p_path);
	
	virtual Boolean DeleteFile(OXTStringRef p_path);
	
	virtual Boolean RenameFileOrFolder(OXTStringRef p_old_name, OXTStringRef p_new_name);
	
	virtual Boolean BackupFile(OXTStringRef p_old_name, OXTStringRef p_new_name);
	virtual Boolean UnbackupFile(OXTStringRef p_old_name, OXTStringRef p_new_name);
	
	virtual Boolean CreateAlias(OXTStringRef p_target, OXTStringRef p_alias);
	// NOTE: 'ResolveAlias' returns a standard (not native) path.
	virtual Boolean ResolveAlias(OXTStringRef p_target, OXTStringRef& r_dest);
	
	virtual bool GetCurrentFolder(OXTStringRef& r_path);
	///* LEGACY */ char *GetCurrentFolder(void);
	virtual Boolean SetCurrentFolder(OXTStringRef p_path);
	
	// NOTE: 'GetStandardFolder' returns a standard (not native) path.
	virtual Boolean GetStandardFolder(OXTNameRef p_type, OXTStringRef& r_folder);
	
    virtual real8 GetFreeDiskSpace();
    virtual Boolean GetDevices(OXTStringRef& r_devices);
    virtual Boolean GetDrives(OXTStringRef& r_drives);
    
	virtual Boolean FileExists(OXTStringRef p_path);
	virtual Boolean FolderExists(OXTStringRef p_path);
	virtual Boolean FileNotAccessible(OXTStringRef p_path);
	
	virtual Boolean ChangePermissions(OXTStringRef p_path, uint2 p_mask);
	virtual uint2 UMask(uint2 p_mask);
	
	virtual IO_handle OpenFile(OXTStringRef p_path, intenum_t p_mode, Boolean p_map);
	virtual IO_handle OpenFd(uint32_t fd, intenum_t p_mode);
    virtual IO_handle OpenDevice(OXTStringRef p_path, intenum_t p_mode);
	
	// NOTE: 'GetTemporaryFileName' returns a standard (not native) path.
	virtual bool GetTemporaryFileName(OXTStringRef& r_tmp_name);
	
	virtual bool ListFolderEntries(OXTStringRef p_folder, OXTSystemListFolderEntriesCallback p_callback, void *x_context);
    
	virtual bool PathToNative(OXTStringRef p_path, OXTStringRef& r_native);
	virtual bool PathFromNative(OXTStringRef p_native, OXTStringRef& r_path);
	virtual bool ResolvePath(OXTStringRef p_path, OXTStringRef& r_resolved_path);
	
	virtual bool LongFilePath(OXTStringRef p_path, OXTStringRef& r_long_path);
	virtual bool ShortFilePath(OXTStringRef p_path, OXTStringRef& r_short_path);
    
	virtual bool Shell(OXTStringRef filename, OXTDataRef& r_data, int& r_retcode);
    
	virtual uint32_t TextConvert(const void *p_string, uint32_t p_string_length, void *r_buffer, uint32_t p_buffer_length, uint32_t p_from_charset, uint32_t p_to_charset);
	virtual bool TextConvertToUnicode(uint32_t p_input_encoding, const void *p_input, uint4 p_input_length, void *p_output, uint4& p_output_length, uint4& r_used);
    
    virtual void CheckProcesses(void);
    
    virtual uint32_t GetSystemError(void);
    
    virtual bool StartProcess(OXTNameRef p_name, OXTStringRef p_doc, intenum_t p_mode, Boolean p_elevated);
    virtual void CloseProcess(uint2 p_index);
    virtual void Kill(int4 p_pid, int4 p_sig);
    virtual void KillAll(void);
    virtual Boolean Poll(real8 p_delay, int p_fd);
    
    virtual Boolean IsInteractiveConsole(int p_fd);
    
    virtual int GetErrno(void);
    virtual void SetErrno(int p_errno);
    
    virtual void LaunchDocument(OXTStringRef p_document);
    virtual void LaunchUrl(OXTStringRef p_document);
    
    virtual void DoAlternateLanguage(OXTStringRef p_script, OXTStringRef p_language);
    virtual bool AlternateLanguages(OXTListRef& r_list);
    
    virtual bool GetDNSservers(OXTListRef& r_list);
    
    virtual void ShowMessageDialog(OXTStringRef title,
                                   OXTStringRef message);
};

////////////////////////////////////////////////////////////////////////////////

#endif
