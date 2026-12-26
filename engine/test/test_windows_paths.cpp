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

// The paths of Windows (dskw32path.h): what each function gives, with no file
// or folder needed

#include "gtest/gtest.h"

#include <string>

#if defined(_WINDOWS) || defined(_WINDOWS_SERVER)

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"

#include "dskw32path.h"

typedef bool (*PathFunction)(MCStringRef, MCStringRef&);

static std::string Text(MCStringRef p_string)
{
	MCAutoStringRefAsUTF8String t_text;
	/* UNCHECKED */ t_text.Lock(p_string);
	return *t_text;
}

static MCStringRef Path(const std::string& p_path)
{
	MCStringRef t_path = nil;
	/* UNCHECKED */ MCStringCreateWithBytes((const byte_t *)p_path.data(), p_path.size(),
			kMCStringEncodingUTF8, false, t_path);
	return t_path;
}

static std::string Call(PathFunction p_function, const std::string& p_path)
{
	MCAutoStringRef t_path, t_result;
	t_path.Give(Path(p_path));
	if (!p_function(*t_path, &t_result))
		return "(false)";
	return Text(*t_result);
}

class windows_paths: public ::testing::Test
{
protected:
	static void SetUpTestCase(void) { MCInitialize(); }
	static void TearDownTestCase(void) { MCFinalize(); }
};

TEST_F(windows_paths, to_native)
// Each / is a \ and the other way round
{
	EXPECT_EQ("", Call(MCWindowsPathToNative, ""));
	EXPECT_EQ("C:\\a\\b.txt", Call(MCWindowsPathToNative, "C:/a/b.txt"));
	EXPECT_EQ("a/b", Call(MCWindowsPathToNative, "a\\b"));
	EXPECT_EQ("\\\\server\\share\\a", Call(MCWindowsPathToNative, "//server/share/a"));
	EXPECT_EQ("C:\\caf\xC3\xA9\\\xE6\x97\xA5", Call(MCWindowsPathToNative, "C:/caf\xC3\xA9/\xE6\x97\xA5"));
}

TEST_F(windows_paths, to_native_of_a_long_path)
// From MAX_PATH - 1 characters it has the long form
{
	std::string t_258 = "C:/" + std::string(255, 'a');
	std::string t_259 = "C:/" + std::string(256, 'a');
	EXPECT_EQ("C:\\" + std::string(255, 'a'), Call(MCWindowsPathToNative, t_258));
	EXPECT_EQ("\\\\?\\C:\\" + std::string(256, 'a'), Call(MCWindowsPathToNative, t_259));
	EXPECT_EQ("\\\\?\\UNC\\server\\share\\" + std::string(256, 'a'),
			Call(MCWindowsPathToNative, "//server/share/" + std::string(256, 'a')));
	// One that has it already, and one of a device, stay as they are
	EXPECT_EQ("\\\\?\\C:\\" + std::string(256, 'a'),
			Call(MCWindowsPathToNative, "//?/C:/" + std::string(256, 'a')));
	EXPECT_EQ("\\\\.\\" + std::string(256, 'a'),
			Call(MCWindowsPathToNative, "//./" + std::string(256, 'a')));
}

TEST_F(windows_paths, from_native)
{
	EXPECT_EQ("", Call(MCWindowsPathFromNative, ""));
	EXPECT_EQ("C:/a/b.txt", Call(MCWindowsPathFromNative, "C:\\a\\b.txt"));
	EXPECT_EQ("a\\b", Call(MCWindowsPathFromNative, "a/b"));
	EXPECT_EQ("//server/share/a", Call(MCWindowsPathFromNative, "\\\\server\\share\\a"));
	// The long form goes, whatever the length
	EXPECT_EQ("C:/a", Call(MCWindowsPathFromNative, "\\\\?\\C:\\a"));
	EXPECT_EQ("//server/share/a", Call(MCWindowsPathFromNative, "\\\\?\\UNC\\server\\share\\a"));
	EXPECT_EQ("//server/share/a", Call(MCWindowsPathFromNative, "\\\\?\\unc\\server\\share\\a"));
	EXPECT_EQ("//./COM1", Call(MCWindowsPathFromNative, "\\\\.\\COM1"));
}

TEST_F(windows_paths, long_form_from_a_length)
{
	MCAutoStringRef t_path, t_same, t_long, t_back;
	t_path.Give(Path("C:\\12345"));
	MCWindowsPathToLongForm(*t_path, &t_same, 9);
	EXPECT_EQ("C:\\12345", Text(*t_same));
	MCWindowsPathToLongForm(*t_path, &t_long, 8);
	EXPECT_EQ("\\\\?\\C:\\12345", Text(*t_long));
	MCWindowsPathFromLongForm(*t_long, &t_back);
	EXPECT_EQ("C:\\12345", Text(*t_back));
}

TEST_F(windows_paths, to_device)
{
	EXPECT_EQ("\\\\.\\COM1", Call(MCWindowsPathToDevice, "COM1:"));
	EXPECT_EQ("\\\\.\\com12", Call(MCWindowsPathToDevice, "com12:"));
	EXPECT_EQ("COM1", Call(MCWindowsPathToDevice, "COM1"));
	EXPECT_EQ("LPT1:", Call(MCWindowsPathToDevice, "LPT1:"));
	EXPECT_EQ("C:\\COM1:", Call(MCWindowsPathToDevice, "C:\\COM1:"));
}

TEST_F(windows_paths, is_serial_port)
{
	struct { const char *path; bool is_port; } t_paths[] =
	{
		{"COM1:", true}, {"com12:", true}, {"LPT2:", true},
		{"CON:", true}, {"nul:", true}, {"PRN:", true}, {"AUX:", true},
		{"COM:", false}, {"COM1", false}, {"COMx:", false}, {"COM1x:", false},
		{"NUL1:", false}, {"NUL", false}, {"C:", false}, {"abcd:", false}, {"", false},
	};
	for (size_t i = 0; i < sizeof(t_paths) / sizeof(t_paths[0]); i++)
	{
		MCAutoStringRef t_path;
		t_path.Give(Path(t_paths[i].path));
		EXPECT_EQ(t_paths[i].is_port, MCWindowsPathIsSerialPort(*t_path)) << t_paths[i].path;
	}
}

TEST_F(windows_paths, resolve)
{
	MCAutoStringRef t_folder_string;
	ASSERT_TRUE(MCS_getcurdir_native(&t_folder_string));
	std::string t_folder = Text(*t_folder_string);

	// A whole path, and a port, stay as they are
	EXPECT_EQ("C:\\a\\b", Call(MCWindowsPathResolve, "C:\\a\\b"));
	EXPECT_EQ("C:/a/b", Call(MCWindowsPathResolve, "C:/a/b"));
	EXPECT_EQ("C:a", Call(MCWindowsPathResolve, "C:a"));
	EXPECT_EQ("\\\\server\\share", Call(MCWindowsPathResolve, "\\\\server\\share"));
	EXPECT_EQ("//server/share", Call(MCWindowsPathResolve, "//server/share"));
	EXPECT_EQ("COM1:", Call(MCWindowsPathResolve, "COM1:"));

	// Any other is in the current folder, or on its drive
	EXPECT_EQ(t_folder, Call(MCWindowsPathResolve, ""));
	EXPECT_EQ(t_folder + "\\a\\b", Call(MCWindowsPathResolve, "a\\b"));
	EXPECT_EQ(t_folder + "\\..\\a", Call(MCWindowsPathResolve, "..\\a"));
	EXPECT_EQ(t_folder.substr(0, 1) + ":\\a", Call(MCWindowsPathResolve, "\\a"));
	EXPECT_EQ(t_folder.substr(0, 1) + ":/a", Call(MCWindowsPathResolve, "/a"));
}

#endif
