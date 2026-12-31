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

// Files and folders as LiveCode Builder's com.livecode.file has them, and streams
// of files. All of it happens in a folder that each test makes and deletes.

#include "gtest/gtest.h"

#include "foundation.h"
#include "foundation-auto.h"
#include "foundation-system.h"

#include <stdio.h>

#include <set>
#include <string>

#if !defined(__WINDOWS__)
#include <sys/stat.h>
#include <unistd.h>
#endif

typedef std::string Bytes;

static OXTStringRef Text(const Bytes& p_utf8)
{
	OXTStringRef t_text = nullptr;
	EXPECT_TRUE(OXTStringCreateWithBytes(reinterpret_cast<const byte_t *>(p_utf8.data()), uindex_t(p_utf8.size()), kOXTStringEncodingUTF8, false, t_text));
	return t_text;
}

static Bytes Utf8(OXTStringRef p_text)
{
	OXTAutoStringRefAsUTF8String t_utf8;
	EXPECT_TRUE(t_utf8.Lock(p_text));
	return Bytes(*t_utf8, t_utf8.Size());
}

// What went wrong, as the name of the error, and "none"
static Bytes Error()
{
	OXTAutoErrorRef t_error;
	if (!OXTErrorCatch(&t_error))
		return "none";
	EXPECT_FALSE(OXTStringIsEmpty(OXTErrorGetMessage(*t_error)));
	return Utf8(OXTNameGetString(OXTNamedTypeInfoGetName(OXTValueGetTypeInfo(*t_error))));
}

static const char kIOError[] = "livecode.lang.FileIOError";
static const char kPathError[] = "livecode.lang.InvalidFilenameError";

class Folder
{
public:
	Folder()
	{
		OXTAutoStringRef t_current;
		EXPECT_TRUE(OXTSFileGetCurrentDirectory(&t_current));
		do
			m_path = Utf8(*t_current) + "/_test-files-" + std::to_string(++s_number);
		while (Make("") != "none");
	}

	~Folder()
	{
		for (const Bytes& t_name : Entries())
			if (DeleteFile(t_name) != "none")
			{
				EXPECT_EQ(DeleteFolder(t_name), "none") << t_name;
			}
		EXPECT_EQ(DeleteFolder(""), "none");
	}

	Bytes Path(const Bytes& p_name) const
	{
		return p_name.empty() ? m_path : m_path + "/" + p_name;
	}

	Bytes Make(const Bytes& p_name) { return With(OXTSFileCreateDirectory, p_name); }
	Bytes DeleteFile(const Bytes& p_name) { return With(OXTSFileDelete, p_name); }
	Bytes DeleteFolder(const Bytes& p_name) { return With(OXTSFileDeleteDirectory, p_name); }

	Bytes Write(const Bytes& p_name, const Bytes& p_bytes)
	{
		OXTAutoStringRef t_path;
		OXTAutoDataRef t_data;
		t_path.Give(Text(Path(p_name)));
		EXPECT_TRUE(OXTDataCreateWithBytes(reinterpret_cast<const byte_t *>(p_bytes.data()), uindex_t(p_bytes.size()), &t_data));
		return OXTSFileSetContents(*t_path, *t_data) ? "none" : Error();
	}

	// What is in it, or the error
	Bytes Read(const Bytes& p_name)
	{
		OXTAutoStringRef t_path;
		OXTAutoDataRef t_data;
		t_path.Give(Text(Path(p_name)));
		if (!OXTSFileGetContents(*t_path, &t_data))
			return Error();
		return Bytes(reinterpret_cast<const char *>(OXTDataGetBytePtr(*t_data)), OXTDataGetLength(*t_data));
	}

	std::set<Bytes> Entries()
	{
		OXTAutoStringRef t_path;
		OXTAutoProperListRef t_list;
		std::set<Bytes> t_names;
		t_path.Give(Text(m_path));
		EXPECT_TRUE(OXTSFileGetDirectoryEntries(*t_path, &t_list));
		for (uindex_t i = 0; i < OXTProperListGetLength(*t_list); i++)
			EXPECT_TRUE(t_names.insert(Utf8(static_cast<OXTStringRef>(OXTProperListFetchElementAtIndex(*t_list, i)))).second);
		return t_names;
	}

	OXTSFileType Type(const Bytes& p_name, bool p_follow = true)
	{
		OXTAutoStringRef t_path;
		OXTSFileType t_type = OXTSFileType(0);
		t_path.Give(Text(Path(p_name)));
		if (!OXTSFileGetType(*t_path, p_follow, t_type))
		{
			EXPECT_EQ(Error(), kIOError);
		}
		return t_type;
	}

	bool Open(const Bytes& p_name, intenum_t p_mode, OXTStreamRef& r_stream)
	{
		OXTAutoStringRef t_path;
		t_path.Give(Text(Path(p_name)));
		return OXTSFileCreateStream(*t_path, p_mode, r_stream);
	}

private:
	Bytes With(bool (*p_do)(OXTStringRef), const Bytes& p_name)
	{
		OXTAutoStringRef t_path;
		t_path.Give(Text(Path(p_name)));
		return p_do(*t_path) ? "none" : Error();
	}

	Bytes m_path;
	static int s_number;
};

int Folder::s_number;

////////////////////////////////////////////////////////////////////////////////

TEST(system_file, contents)
{
	Folder t_folder;
	Bytes t_bytes;
	for (int i = 0; i < 100003; i++)
		t_bytes.push_back(char(i * 7 + i / 256));
	for (size_t t_length : { 0, 1, 2, 4095, 4096, 4097, 100003, 3, 0 })
	{
		ASSERT_EQ(t_folder.Write("file", t_bytes.substr(0, t_length)), "none") << t_length;
		ASSERT_TRUE(t_folder.Read("file") == t_bytes.substr(0, t_length)) << t_length;
		// nothing else is left there
		ASSERT_EQ(t_folder.Entries(), std::set<Bytes>({ "file" })) << t_length;
	}
	EXPECT_EQ(t_folder.Type("file"), kOXTSFileTypeRegular);

	EXPECT_EQ(t_folder.Read("no such file"), kIOError);
	EXPECT_EQ(t_folder.Read(""), kIOError);
	EXPECT_EQ(t_folder.Write("no such folder/file", "abc"), kIOError);
	EXPECT_EQ(t_folder.Make("folder"), "none");
	EXPECT_EQ(t_folder.Write("folder", "abc"), kIOError);
	EXPECT_EQ(t_folder.Entries(), std::set<Bytes>({ "file", "folder" }));
	EXPECT_EQ(t_folder.Entries().size(), 2u);
}

TEST(system_file, folders)
{
	Folder t_folder;
	EXPECT_EQ(t_folder.Entries().size(), 0u);

	std::set<Bytes> t_names;
	for (int i = 0; i < 300; i++)
	{
		Bytes t_name = "a file with a name that is somewhat longer " + std::to_string(i);
		ASSERT_EQ(t_folder.Write(t_name, "x"), "none");
		t_names.insert(t_name);
	}
	EXPECT_EQ(t_folder.Entries(), t_names);
	EXPECT_EQ(t_folder.DeleteFolder(""), kIOError);

	EXPECT_EQ(t_folder.Make("in it"), "none");
	EXPECT_EQ(t_folder.Make("in it"), kIOError);
	EXPECT_EQ(t_folder.Make("not there/in it"), kIOError);
	EXPECT_EQ(t_folder.Type("in it"), kOXTSFileTypeDirectory);
	EXPECT_EQ(t_folder.DeleteFolder("in it"), "none");
	EXPECT_EQ(t_folder.DeleteFolder("in it"), kIOError);
	EXPECT_EQ(t_folder.DeleteFile("in it"), kIOError);
	EXPECT_EQ(int(t_folder.Type("in it")), 0);
	EXPECT_EQ(t_folder.Entries(), t_names);
}

TEST(system_file, names_that_are_none)
{
	OXTAutoDataRef t_data;
	OXTAutoProperListRef t_list;
	const unichar_t t_chars[] = { 'a', 0, 'b' };
	OXTAutoStringRef t_with_null;
	ASSERT_TRUE(OXTStringCreateWithChars(t_chars, 3, &t_with_null));
	OXTSFileType t_type;
	for (OXTStringRef t_path : { OXTStringRef(kOXTEmptyString), *t_with_null })
	{
		EXPECT_FALSE(OXTSFileGetContents(t_path, &t_data));
		EXPECT_EQ(Error(), kPathError);
		EXPECT_FALSE(OXTSFileSetContents(t_path, kOXTEmptyData));
		EXPECT_EQ(Error(), kPathError);
		EXPECT_FALSE(OXTSFileDelete(t_path));
		EXPECT_EQ(Error(), kPathError);
		EXPECT_FALSE(OXTSFileCreateDirectory(t_path));
		EXPECT_EQ(Error(), kPathError);
		EXPECT_FALSE(OXTSFileDeleteDirectory(t_path));
		EXPECT_EQ(Error(), kPathError);
		EXPECT_FALSE(OXTSFileGetDirectoryEntries(t_path, &t_list));
		EXPECT_EQ(Error(), kPathError);
		EXPECT_FALSE(OXTSFileGetType(t_path, true, t_type));
		EXPECT_EQ(Error(), kPathError);
	}

	OXTAutoStringRef t_current;
	ASSERT_TRUE(OXTSFileGetCurrentDirectory(&t_current));
	EXPECT_TRUE(OXTSFilePathIsAbsolute(*t_current));
	EXPECT_FALSE(OXTSFilePathIsAbsolute(OXTSTR("a/b")));
	EXPECT_EQ(Error(), "none");
}

////////////////////////////////////////////////////////////////////////////////

// Reading went to the end of the file first, so there was never anything there.
TEST(system_file, streams)
{
	Folder t_folder;
	ASSERT_EQ(t_folder.Write("file", "0123456789"), "none");
	char t_bytes[8] = {};
	filepos_t t_position;
	{
		OXTAutoValueRefBase<OXTStreamRef> t_stream;
		ASSERT_TRUE(t_folder.Open("file", kOXTSFileOpenModeRead, &t_stream));
		ASSERT_TRUE(OXTStreamRead(*t_stream, t_bytes, 3));
		EXPECT_EQ(Bytes(t_bytes, 3), "012");
		ASSERT_TRUE(OXTStreamRead(*t_stream, t_bytes, 1));
		EXPECT_EQ(t_bytes[0], '3');
		ASSERT_TRUE(OXTStreamTell(*t_stream, t_position));
		EXPECT_EQ(t_position, 4);
		ASSERT_TRUE(OXTStreamSeek(*t_stream, 8));
		ASSERT_TRUE(OXTStreamRead(*t_stream, t_bytes, 2));
		EXPECT_EQ(Bytes(t_bytes, 2), "89");
		// at the end there is an error, and the buffer stays as it was
		EXPECT_FALSE(OXTStreamRead(*t_stream, t_bytes, 1));
		EXPECT_EQ(Error(), "com.livecode.stream.EndOfFileError");
		ASSERT_TRUE(OXTStreamSeek(*t_stream, 9));
		EXPECT_FALSE(OXTStreamRead(*t_stream, t_bytes, 2));
		EXPECT_EQ(Error(), "com.livecode.stream.EndOfFileError");
		EXPECT_EQ(Bytes(t_bytes, 2), "89");
		EXPECT_FALSE(OXTStreamSeek(*t_stream, -1));
		EXPECT_EQ(Error(), "com.livecode.stream.IOError");
	}
	{
		// what is written goes to the end, wherever it is
		OXTAutoValueRefBase<OXTStreamRef> t_stream;
		ASSERT_TRUE(t_folder.Open("file", kOXTSFileOpenModeUpdate, &t_stream));
		ASSERT_TRUE(OXTStreamRead(*t_stream, t_bytes, 2));
		ASSERT_TRUE(OXTStreamWrite(*t_stream, "abc", 3));
		ASSERT_TRUE(OXTStreamSeek(*t_stream, 11));
		ASSERT_TRUE(OXTStreamRead(*t_stream, t_bytes, 1));
		EXPECT_EQ(t_bytes[0], 'b');
		ASSERT_TRUE(OXTStreamWrite(*t_stream, "d", 1));
	}
	EXPECT_EQ(t_folder.Read("file"), "0123456789abcd");
	{
		OXTAutoValueRefBase<OXTStreamRef> t_stream;
		ASSERT_TRUE(t_folder.Open("file", kOXTSFileOpenModeWrite | kOXTSFileOpenModeAppend, &t_stream));
		ASSERT_TRUE(OXTStreamWrite(*t_stream, "e", 1));
	}
	EXPECT_EQ(t_folder.Read("file"), "0123456789abcde");
	{
		OXTAutoValueRefBase<OXTStreamRef> t_stream;
		ASSERT_TRUE(t_folder.Open("file", kOXTSFileOpenModeWrite, &t_stream));
		ASSERT_TRUE(OXTStreamWrite(*t_stream, "new", 3));
	}
	EXPECT_EQ(t_folder.Read("file"), "new");

	OXTAutoValueRefBase<OXTStreamRef> t_none, t_new;
	EXPECT_FALSE(t_folder.Open("file", kOXTSFileOpenModeWrite | kOXTSFileOpenModeCreate, &t_none));
	EXPECT_EQ(Error(), kIOError);
	EXPECT_FALSE(t_folder.Open("other", kOXTSFileOpenModeRead, &t_none));
	EXPECT_EQ(Error(), kIOError);
	EXPECT_FALSE(t_folder.Open("file", 0, &t_none));
	EXPECT_EQ(Error(), kIOError);
	EXPECT_TRUE(t_folder.Open("other", kOXTSFileOpenModeWrite | kOXTSFileOpenModeCreate, &t_new));
}

////////////////////////////////////////////////////////////////////////////////

#if !defined(__WINDOWS__)

TEST(system_file, links_and_permissions)
{
	Folder t_folder;
	ASSERT_EQ(t_folder.Write("file", "abc"), "none");
	ASSERT_EQ(0, symlink("file", t_folder.Path("link").c_str()));
	ASSERT_EQ(0, symlink("nothing", t_folder.Path("broken").c_str()));
	EXPECT_EQ(t_folder.Type("link"), kOXTSFileTypeRegular);
	EXPECT_EQ(t_folder.Type("link", false), kOXTSFileTypeSymbolicLink);
	EXPECT_EQ(int(t_folder.Type("broken")), 0);
	EXPECT_EQ(t_folder.Type("broken", false), kOXTSFileTypeSymbolicLink);
	EXPECT_EQ(t_folder.Read("link"), "abc");

	// a new file is one that the others can read, as any program's are
	mode_t t_umask = umask(022);
	EXPECT_EQ(t_folder.Write("file", "def"), "none");
	EXPECT_EQ(umask(t_umask), mode_t(022));
	struct stat t_stat;
	ASSERT_EQ(0, stat(t_folder.Path("file").c_str(), &t_stat));
	EXPECT_EQ(t_stat.st_mode & 0777, mode_t(0644));
}

TEST(system_file, what_has_no_size)
{
	OXTAutoDataRef t_data;
	ASSERT_TRUE(OXTSFileGetContents(OXTSTR("/dev/null"), &t_data));
	EXPECT_EQ(OXTDataGetLength(*t_data), 0u);

	// more than one buffer full comes through a pipe
	int t_pipe[2];
	ASSERT_EQ(0, pipe(t_pipe));
	Bytes t_bytes(9001, 'x');
	ASSERT_EQ(ssize_t(t_bytes.size()), write(t_pipe[1], t_bytes.data(), t_bytes.size()));
	close(t_pipe[1]);
	OXTAutoStringRef t_path;
	OXTAutoDataRef t_from_pipe;
	t_path.Give(Text("/dev/fd/" + std::to_string(t_pipe[0])));
	ASSERT_TRUE(OXTSFileGetContents(*t_path, &t_from_pipe)) << Error();
	EXPECT_EQ(Bytes(reinterpret_cast<const char *>(OXTDataGetBytePtr(*t_from_pipe)), OXTDataGetLength(*t_from_pipe)), t_bytes);
	close(t_pipe[0]);
}

#endif

#if defined(__LINUX__)

// Data can't hold 4 gigabytes. It was what is left when they are taken off. (The
// file has a size, and nothing in it.)
TEST(system_file, too_large_a_file)
{
	Folder t_folder;
	ASSERT_EQ(t_folder.Write("file", "abc"), "none");
	if (truncate64(t_folder.Path("file").c_str(), (off64_t(1) << 32) + 5) != 0)
		return;
	EXPECT_EQ(t_folder.Read("file"), kIOError);
}

#endif

#if defined(__WINDOWS__)

// A device can have no size to ask for
TEST(system_file, what_has_no_size)
{
	for (const char *t_name : { "NUL", "CON", "\\\\.\\NUL" })
	{
		OXTAutoStringRef t_path;
		OXTAutoDataRef t_data;
		t_path.Give(Text(t_name));
		if (OXTSFileGetContents(*t_path, &t_data))
			EXPECT_EQ(OXTDataGetLength(*t_data), 0u) << t_name;
		else
			EXPECT_NE(Error(), "none") << t_name;
	}
}

#endif

////////////////////////////////////////////////////////////////////////////////

TEST(system_error, describes_the_code_it_is_given)
{
	OXTSErrorReset();
	EXPECT_EQ(OXTSErrorGetCode(), 0u);
	// (2 is a file that is not there, and 5 something else, on each of them)
	OXTAutoStringRef t_missing, t_other;
	ASSERT_TRUE(OXTSErrorGetDescription(2, &t_missing));
	ASSERT_TRUE(OXTSErrorGetDescription(5, &t_other));
	EXPECT_FALSE(OXTStringIsEmpty(*t_missing));
	EXPECT_FALSE(OXTStringIsEmpty(*t_other));
	EXPECT_FALSE(OXTStringIsEqualTo(*t_missing, *t_other, kOXTStringOptionCompareExact));
}

TEST(system_commandline, keeps_what_it_is_given)
{
	OXTAutoStringRef t_name, t_filename;
	OXTAutoProperListRef t_arguments;
	ASSERT_TRUE(OXTSCommandLineGetName(&t_name));
	ASSERT_TRUE(OXTSCommandLineGetFilename(&t_filename));
	ASSERT_TRUE(OXTSCommandLineGetArguments(&t_arguments));

	const char *t_words[] = { "program", "one", "", "two words", "caf\xc3\xa9" };
	for (uindex_t t_count : { 5, 1, 0, 3 })
	{
		OXTAutoStringRef t_new_name;
		OXTAutoProperListRef t_new_arguments;
		ASSERT_TRUE(OXTSCommandLineCapture(t_count, t_words));
		ASSERT_TRUE(OXTSCommandLineGetName(&t_new_name));
		EXPECT_EQ(Utf8(*t_new_name), t_count == 0 ? "" : "program");
		ASSERT_TRUE(OXTSCommandLineGetArguments(&t_new_arguments));
		ASSERT_EQ(OXTProperListGetLength(*t_new_arguments), t_count < 2 ? 0 : t_count - 1);
		// (Linux reads a letter with an accent as the locale has it)
		for (uindex_t i = 1; i < OXTMin(t_count, uindex_t(4)); i++)
			EXPECT_EQ(Utf8(static_cast<OXTStringRef>(OXTProperListFetchElementAtIndex(*t_new_arguments, i - 1))), t_words[i]);
	}

	ASSERT_TRUE(OXTSCommandLineSetFilename(OXTSTR("a/file")));
	OXTAutoStringRef t_new_filename;
	ASSERT_TRUE(OXTSCommandLineGetFilename(&t_new_filename));
	EXPECT_EQ(Utf8(*t_new_filename), "a/file");

	ASSERT_TRUE(OXTSCommandLineSetName(*t_name));
	ASSERT_TRUE(OXTSCommandLineSetFilename(*t_filename));
	ASSERT_TRUE(OXTSCommandLineSetArguments(*t_arguments));
}
