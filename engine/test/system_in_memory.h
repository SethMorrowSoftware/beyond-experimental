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

#ifndef __SYSTEM_IN_MEMORY__
#define __SYSTEM_IN_MEMORY__

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "osspec.h"
#include "system.h"

#include <map>
#include <string>
#include <vector>

////////////////////////////////////////////////////////////////////////////////

// An operating system of a test's own (system.h). Its files are in memory, and the test
// says what goes wrong. It is the engine's from when it is made until it is deleted.
//
// Its paths are not written as the engine's are, as on Windows: C:\folder\a.txt is
// C:/folder/a.txt there. So it shows on every system when a path of the one kind goes
// where the other belongs.
//
// What no test has needed so far fails the test that asks for it.

class SystemInMemory : public OXTSystemInterface
{
public:
	SystemInMemory(void)
		: m_before(OXTsystem)
	{
		OXTsystem = this;
	}

	virtual ~SystemInMemory(void)
	{
		OXTsystem = m_before;
	}

	// What is in the files, by their native paths. All of them are in folders that are there
	std::map<std::string, std::string> files;
	// Native paths that nobody may open
	std::vector<std::string> refused;
	// The files that were opened, in that order: "read C:\a.txt"
	std::vector<std::string> opened;
	// How many of them are open
	int open_count = 0;

	// How many bytes a file is said to have beyond those that are there
	uint64_t missing_bytes = 0;
	// How many bytes the disk still has room for, and whether that is found out only at the end
	// of the writing, as when the system has held them back
	size_t room = SIZE_MAX;
	bool room_shows_late = false;
	// Whether no path can be made whole
	bool no_paths = false;

	// What is in every folder
	std::vector<OXTSystemFolderEntry> entries;

	// What a command gives, and the number it ends with. (The command is in "opened" too)
	std::string output;
	int exit_code = 0;
	bool no_commands = false;

	// What only a Mac has
	OXTMacSystemServiceInterface *mac = nullptr;

	double now = 1000;

	static std::string Text(OXTStringRef p_string)
	{
		OXTAutoStringRefAsUTF8String t_text;
		if (p_string == nil || !t_text.Lock(p_string))
			return "(none)";
		return *t_text;
	}

	static bool Give(const std::string& p_text, OXTStringRef& r_string)
	{
		return OXTStringCreateWithBytes((const byte_t *)p_text.data(), (uindex_t)p_text.size(), kOXTStringEncodingUTF8, false, r_string);
	}

	////////////////////////////////////////////////////////////////////////////

	class File : public OXTSystemFileHandle
	{
	public:
		File(SystemInMemory& p_system, const std::string& p_path)
			: m_system(p_system), m_path(p_path)
		{
			m_system.open_count++;
		}

		void Close(void) override
		{
			(void)Flush();
			m_system.open_count--;
			delete this;
		}

		bool IsExhausted(void) override { return m_exhausted; }

		bool Read(void *p_buffer, uint32_t p_length, uint32_t& r_read) override
		{
			const std::string& t_contents = Contents();
			size_t t_left = m_place < t_contents.size() ? t_contents.size() - m_place : 0;
			r_read = (uint32_t)OXTMin(size_t(p_length), t_left);
			memcpy(p_buffer, t_contents.data() + m_place, r_read);
			m_place += r_read;
			m_exhausted = r_read < p_length;
			return !m_exhausted;
		}

		bool Write(const void *p_buffer, uint32_t p_length) override
		{
			if (!m_system.room_shows_late && p_length > m_system.room)
				return false;
			m_held.append((const char *)p_buffer, p_length);
			return m_system.room_shows_late || Flush();
		}

		bool Flush(void) override
		{
			size_t t_fits = OXTMin(m_held.size(), m_system.room);
			Contents().replace(m_place, t_fits, m_held, 0, t_fits);
			m_place += t_fits;
			m_system.room -= t_fits;
			bool t_done = t_fits == m_held.size();
			m_held.clear();
			return t_done;
		}

		bool Seek(int64_t p_offset, int p_from) override
		{
			int64_t t_base = 0;
			if (p_from == kOXTSystemFileSeekCurrent)
				t_base = m_place;
			else if (p_from == kOXTSystemFileSeekEnd)
				t_base = Contents().size();
			if (t_base + p_offset < 0)
				return false;
			m_place = size_t(t_base + p_offset);
			m_exhausted = false;
			return true;
		}

		bool PutBack(char) override
		{
			if (m_place == 0)
				return false;
			m_place--;
			return true;
		}

		int64_t Tell(void) override { return m_place; }
		uint64_t GetFileSize(void) override { return Contents().size() + m_system.missing_bytes; }

		bool Truncate(void) override { Contents().resize(m_place); return true; }
		bool Sync(void) override { return true; }
		void *GetFilePointer(void) override { return nullptr; }
		bool TakeBuffer(void*&, size_t&) override { return false; }

	private:
		std::string& Contents(void) { return m_system.files[m_path]; }

		SystemInMemory& m_system;
		std::string m_path;
		size_t m_place = 0;
		std::string m_held;
		bool m_exhausted = false;
	};

	IO_handle OpenFile(OXTStringRef p_path, intenum_t p_mode, Boolean) override
	{
		static const char *s_modes[] = { "read ", "write ", "update ", "append ", "create " };
		std::string t_path = Text(p_path);
		opened.push_back(s_modes[p_mode] + t_path);
		for (const std::string& t_refused : refused)
			if (t_refused == t_path)
				return nullptr;
		if (p_mode == kOXTOpenFileModeRead && files.count(t_path) == 0)
			return nullptr;
		if (p_mode == kOXTOpenFileModeWrite)
			files[t_path] = "";
		return new File(*this, t_path);
	}

	////////////////////////////////////////////////////////////////////////////

	bool PathToNative(OXTStringRef p_path, OXTStringRef& r_native) override
	{
		return Exchange('/', '\\', p_path, r_native);
	}

	bool PathFromNative(OXTStringRef p_native, OXTStringRef& r_path) override
	{
		return Exchange('\\', '/', p_native, r_path);
	}

	// (the current folder is C:\here)
	bool ResolvePath(OXTStringRef p_path, OXTStringRef& r_resolved) override
	{
		if (no_paths)
			return false;
		std::string t_path = Text(p_path);
		EXPECT_EQ(std::string::npos, t_path.find('/')) << "not a native path: " << t_path;
		if (t_path.size() < 2 || t_path[1] != ':')
			t_path = t_path.empty() ? "C:\\here" : "C:\\here\\" + t_path;
		return Give(t_path, r_resolved);
	}

	bool ListFolderEntries(OXTStringRef, OXTSystemListFolderEntriesCallback p_callback, void *p_context) override
	{
		for (const OXTSystemFolderEntry& t_entry : entries)
			if (!p_callback(p_context, &t_entry))
				return false;
		return true;
	}

	bool Shell(OXTStringRef p_command, OXTDataRef& r_output, int& r_exit_code) override
	{
		opened.push_back("shell " + Text(p_command));
		if (no_commands)
			return false;
		r_exit_code = exit_code;
		return OXTDataCreateWithBytes((const byte_t *)output.data(), (uindex_t)output.size(), r_output);
	}

	OXTServiceInterface *QueryService(OXTServiceType p_type) override
	{
		return p_type == kOXTServiceTypeMacSystem ? mac : nullptr;
	}

	real64_t GetCurrentTime(void) override { return now; }

	int GetErrno(void) override { return m_errno; }
	void SetErrno(int p_errno) override { m_errno = p_errno; }

	////////////////////////////////////////////////////////////////////////////

	bool Initialize(void) override { return Not("Initialize", false); }
	void Finalize(void) override { Not("Finalize", false); }
	void Debug(OXTStringRef) override { Not("Debug", false); }
	bool GetVersion(OXTStringRef&) override { return Not("GetVersion", false); }
	bool GetMachine(OXTStringRef&) override { return Not("GetMachine", false); }
	bool GetAddress(OXTStringRef&) override { return Not("GetAddress", false); }
	uint32_t GetProcessId(void) override { return Not("GetProcessId", 0); }
	void Alarm(real64_t) override { Not("Alarm", false); }
	void Sleep(real64_t) override { Not("Sleep", false); }
	void SetEnv(OXTStringRef, OXTStringRef) override { Not("SetEnv", false); }
	bool GetEnv(OXTStringRef, OXTStringRef&) override { return Not("GetEnv", false); }
	Boolean CreateFolder(OXTStringRef) override { return Not("CreateFolder", False); }
	Boolean DeleteFolder(OXTStringRef) override { return Not("DeleteFolder", False); }
	Boolean DeleteFile(OXTStringRef) override { return Not("DeleteFile", False); }
	Boolean RenameFileOrFolder(OXTStringRef, OXTStringRef) override { return Not("RenameFileOrFolder", False); }
	Boolean BackupFile(OXTStringRef, OXTStringRef) override { return Not("BackupFile", False); }
	Boolean UnbackupFile(OXTStringRef, OXTStringRef) override { return Not("UnbackupFile", False); }
	Boolean CreateAlias(OXTStringRef, OXTStringRef) override { return Not("CreateAlias", False); }
	Boolean ResolveAlias(OXTStringRef, OXTStringRef&) override { return Not("ResolveAlias", False); }
	bool GetCurrentFolder(OXTStringRef&) override { return Not("GetCurrentFolder", false); }
	Boolean SetCurrentFolder(OXTStringRef) override { return Not("SetCurrentFolder", False); }
	Boolean GetStandardFolder(OXTNameRef, OXTStringRef&) override { return Not("GetStandardFolder", False); }
	real8 GetFreeDiskSpace(void) override { return Not("GetFreeDiskSpace", 0); }
	Boolean GetDevices(OXTStringRef&) override { return Not("GetDevices", False); }
	Boolean GetDrives(OXTStringRef&) override { return Not("GetDrives", False); }
	Boolean FileExists(OXTStringRef) override { return Not("FileExists", False); }
	Boolean FolderExists(OXTStringRef) override { return Not("FolderExists", False); }
	Boolean FileNotAccessible(OXTStringRef) override { return Not("FileNotAccessible", False); }
	Boolean ChangePermissions(OXTStringRef, uint2) override { return Not("ChangePermissions", False); }
	uint2 UMask(uint2) override { return Not("UMask", 0); }
	IO_handle OpenFd(uint32_t, intenum_t) override { return Not("OpenFd", nullptr); }
	IO_handle OpenDevice(OXTStringRef, intenum_t) override { return Not("OpenDevice", nullptr); }
	bool GetTemporaryFileName(OXTStringRef&) override { return Not("GetTemporaryFileName", false); }
	bool LongFilePath(OXTStringRef, OXTStringRef&) override { return Not("LongFilePath", false); }
	bool ShortFilePath(OXTStringRef, OXTStringRef&) override { return Not("ShortFilePath", false); }
	uint32_t TextConvert(const void *, uint32_t, void *, uint32_t, uint32_t, uint32_t) override { return Not("TextConvert", 0); }
	bool TextConvertToUnicode(uint32_t, const void *, uint4, void *, uint4&, uint4&) override { return Not("TextConvertToUnicode", false); }
	void CheckProcesses(void) override { Not("CheckProcesses", false); }
	uint32_t GetSystemError(void) override { return Not("GetSystemError", 0); }
	bool StartProcess(OXTNameRef, OXTStringRef, intenum_t, Boolean) override { return Not("StartProcess", false); }
	void CloseProcess(uint2) override { Not("CloseProcess", false); }
	void Kill(int4, int4) override { Not("Kill", false); }
	void KillAll(void) override { Not("KillAll", false); }
	Boolean Poll(real8, int) override { return Not("Poll", False); }
	Boolean IsInteractiveConsole(int) override { return Not("IsInteractiveConsole", False); }
	void LaunchDocument(OXTStringRef) override { Not("LaunchDocument", false); }
	void LaunchUrl(OXTStringRef) override { Not("LaunchUrl", false); }
	void DoAlternateLanguage(OXTStringRef, OXTStringRef) override { Not("DoAlternateLanguage", false); }
	bool AlternateLanguages(OXTListRef&) override { return Not("AlternateLanguages", false); }
	bool GetDNSservers(OXTListRef&) override { return Not("GetDNSservers", false); }
	void ShowMessageDialog(OXTStringRef, OXTStringRef) override { Not("ShowMessageDialog", false); }

private:
	SystemInMemory(const SystemInMemory&);
	SystemInMemory& operator = (const SystemInMemory&);

	template <typename T> static T Not(const char *p_what, T p_answer)
	{
		ADD_FAILURE() << "a system in memory cannot do this yet: " << p_what;
		return p_answer;
	}

	static bool Exchange(char p_from, char p_to, OXTStringRef p_path, OXTStringRef& r_path)
	{
		std::string t_path = Text(p_path);
		for (char& t_char : t_path)
			if (t_char == p_from)
				t_char = p_to;
		return Give(t_path, r_path);
	}

	OXTSystemInterface *m_before;
	int m_errno = 0;
};

////////////////////////////////////////////////////////////////////////////////

#endif
