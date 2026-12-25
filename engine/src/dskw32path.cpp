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
   Seth Morrow (2026), Tom Perry (2026) and Emily-Elizabeth Howard (2026);
   its Git history and CHANGELOG.md say what changed. */

// The paths of Windows. (These were in dskw32.cpp.)

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "osspec.h"

#include "dskw32path.h"

////////////////////////////////////////////////////////////////////////////////

// This function is used to modify paths so that lengths > MAX_PATH characters
// are supported. It does, however, disable parsing of . and .. as well as
// converting / to \ so these must be done before calling this
// OXT-Beyond: p_limit is the length from which Windows needs the other form
void MCWindowsPathToLongForm(MCStringRef p_legacy, MCStringRef &r_nt, uindex_t p_limit)
{
    // Don't do anything if it isn't necessary
    if (MCStringGetLength(p_legacy) < p_limit)
    {
        r_nt = MCValueRetain(p_legacy);
        return;
    }

	// UNC and local paths are treated differently
	if (MCStringGetCharAtIndex(p_legacy, 0) == '\\' && MCStringGetCharAtIndex(p_legacy, 1) == '\\')
	{
		// Check that an explicit NT path isn't already being specified
		if (MCStringGetCharAtIndex(p_legacy, 2) == '?'		// Legacy paths namespace
			|| MCStringGetCharAtIndex(p_legacy, 2) == '.')	// Device paths namespace
		{
			r_nt = MCValueRetain(p_legacy);
			return;
		}
		
		// UNC path
		MCStringRef t_temp;
		/* UNCHECKED */ MCStringCreateMutable(0, t_temp);
		/* UNCHECKED */ MCStringAppend(t_temp, MCSTR("\\\\?\\UNC\\"));
		/* UNCHECKED */ MCStringAppendSubstring(t_temp, p_legacy, MCRangeMakeMinMax(2, MCStringGetLength(p_legacy)));
		/* UNCHECKED */ MCStringCopyAndRelease(t_temp, r_nt);
	}
	else
	{
		// Local path
		/* UNCHECKED */ MCStringFormat(r_nt, "\\\\?\\%@", p_legacy);
	}
}

// This function strips the leading \\?\ or \\?\UNC\ from an NT-style path
void MCWindowsPathFromLongForm(MCStringRef p_nt, MCStringRef &r_legacy)
{
	// Check for the leading NT path characters
	if (MCStringBeginsWithCString(p_nt, (const char_t*)"\\\\?\\UNC\\", kMCStringOptionCompareCaseless))
	{
		MCStringRef t_temp;
		/* UNCHECKED */ MCStringMutableCopySubstring(p_nt, MCRangeMakeMinMax(8, MCStringGetLength(p_nt)), t_temp);
		/* UNCHECKED */ MCStringPrepend(t_temp, MCSTR("\\\\"));
		/* UNCHECKED */ MCStringCopyAndRelease(t_temp, r_legacy);
	}
	else if (MCStringBeginsWithCString(p_nt, (const char_t*)"\\\\?\\", kMCStringOptionCompareCaseless))
	{
		/* UNCHECKED */ MCStringCopySubstring(p_nt, MCRangeMakeMinMax(4, MCStringGetLength(p_nt)), r_legacy);
	}
	else
	{
		// Not an NT-style path, no changes required.
		r_legacy = MCValueRetain(p_nt);
	}
}

bool MCWindowsPathToDevice(MCStringRef p_path, MCStringRef &r_device_path)
{
	// Device paths are opened as "COM<n>:" where <n> is an integer
	if (MCStringBeginsWithCString(p_path, (const char_t*)"COM", kMCStringOptionCompareCaseless)
		&& MCStringGetCharAtIndex(p_path, MCStringGetLength(p_path) - 1) == ':')
	{
		// Serial ports live in the NT device namespace (but don't have a ':' suffix)
		MCStringRef t_temp;
		return MCStringCreateMutable(0, t_temp)
                && MCStringAppend(t_temp, MCSTR("\\\\.\\"))
                && MCStringAppendSubstring(t_temp, p_path, MCRangeMake(0, MCStringGetLength(p_path) - 1))
                && MCStringCopyAndRelease(t_temp, r_device_path);
	}
    else
        return MCStringCopy(p_path, r_device_path);
}

////////////////////////////////////////////////////////////////////////////////

bool MCS_getcurdir_native(MCStringRef& r_path)
{
	// NOTE:
	// Get/SetCurrentDirectory are not supported by Windows in multithreaded environments
	MCAutoArray<unichar_t> t_buffer;

	// Retrieve the length of the current directory
	DWORD t_path_len = GetCurrentDirectoryW(0, NULL);
	/* UNCHECKED */ t_buffer.New(t_path_len);

	DWORD t_result = GetCurrentDirectoryW(t_path_len, t_buffer.Ptr());
	if (t_result == 0 || t_result >= t_path_len)
	{
		// Something went wrong
		return false;
	}

	return MCStringCreateWithChars(t_buffer.Ptr(), t_result, r_path);
}

bool MCS_native_path_exists(MCStringRef p_path, bool p_is_file)
{
	MCAutoStringRefAsWString t_path_wstr;
	/* UNCHECKED */ t_path_wstr.Lock(p_path);
	
	// MW-2010-10-22: [[ Bug 8259 ]] Use a proper Win32 API function - otherwise network shares don't work.
	DWORD t_attrs;
	t_attrs = GetFileAttributesW(*t_path_wstr);

	if (t_attrs == INVALID_FILE_ATTRIBUTES)
		return false;

	return p_is_file == ((t_attrs & FILE_ATTRIBUTE_DIRECTORY) == 0);
}

bool MCS_path_exists(MCStringRef p_path, bool p_is_file)
{
    // MW-2004-04-20: [[ Purify ]] If *newpath == 0 then we should return False
    if (MCStringGetLength(p_path) == 0)
        return False;
    
    // MW-2008-01-15: [[ Bug 4981 ]] - It seems that stat will fail for checking
    //   a folder 'C:' and requires that it be 'C:\'
	// TODO: still necessary with GetFileAttributes instead of stat?
    /*if (MCStringGetLength(p_path) == 2 && MCStringGetCharAtIndex(p_path, 1) == ':')
    {
        MCAutoStringRef t_drive_string;
        return MCStringMutableCopy(p_path, &t_drive_string) &&
        MCStringAppendChar(*t_drive_string, '\\') &&
        MCS_native_path_exists(*t_drive_string, p_is_file);
    }*/
    
    // OK-2007-12-05 : Bug 5555, modified to allow paths with trailing backslashes on Windows.
	// TODO: still necessary with GetFileAttributes instead of stat?
    uindex_t t_path_len = MCStringGetLength(p_path);
    unichar_t t_last_char = MCStringGetCharAtIndex(p_path, t_path_len - 1);
    if ((t_last_char == '\\' || t_last_char == '/') &&
        !(t_path_len == 3 && MCStringGetCharAtIndex(p_path, 1) == ':'))
    {
        MCAutoStringRef t_trimmed_string;
        return MCStringCopySubstring(p_path, MCRangeMake(0, t_path_len - 1), &t_trimmed_string) &&
        MCS_native_path_exists(*t_trimmed_string, p_is_file);
    }
    
    return MCS_native_path_exists(p_path, p_is_file);
}

bool MCS_path_append(MCStringRef p_base, unichar_t p_separator, MCStringRef p_component, MCStringRef& r_path)
{
	MCAutoStringRef t_path;
	if (!MCStringMutableCopy(p_base, &t_path))
		return false;
    
	if (MCStringGetCharAtIndex(p_base, MCStringGetLength(p_base) - 1) != p_separator &&
		!MCStringAppendChars(*t_path, &p_separator, 1))
		return false;
    
	if (!MCStringAppend(*t_path, p_component))
		return false;
	
	r_path = MCValueRetain(*t_path);
	return true;
}

////////////////////////////////////////////////////////////////////////////////

bool MCWindowsPathToNative(MCStringRef p_path, MCStringRef& r_native)
{
	if (MCStringIsEmpty(p_path))
	{
		r_native = MCValueRetain(kMCEmptyString);
		return true;
	}

	// The / and \ characters in the path need to be swapped
	MCAutoArray<unichar_t> t_swapped;
	t_swapped.New(MCStringGetLength(p_path));

	for (uindex_t i = 0; i < MCStringGetLength(p_path); i++)
	{
		unichar_t t_char;
		t_char = MCStringGetCharAtIndex(p_path, i);
		if (t_char == '/')
			t_swapped[i] = '\\';
		else if (t_char == '\\')
			t_swapped[i] = '/';
		else
			t_swapped[i] = t_char;
	}

	// Add the NT-style path prefix, if required
	MCAutoStringRef t_swapped_str;
	/* UNCHECKED */ MCStringCreateWithChars(t_swapped.Ptr(), t_swapped.Size(), &t_swapped_str);
	MCWindowsPathToLongForm(*t_swapped_str, r_native);
	return true;
}

bool MCWindowsPathFromNative(MCStringRef p_native, MCStringRef& r_livecode_path)
{
	if (MCStringIsEmpty(p_native))
	{
		r_livecode_path = MCValueRetain(kMCEmptyString);
		return true;
	}

	// Remove any NT-style path prefix
	MCAutoStringRef t_legacy_path;
	MCWindowsPathFromLongForm(p_native, &t_legacy_path);

	// The / and \ characters in the path need to be swapped
	MCAutoArray<unichar_t> t_swapped;
	t_swapped.New(MCStringGetLength(*t_legacy_path));

	for (uindex_t i = 0; i < MCStringGetLength(*t_legacy_path); i++)
	{
		unichar_t t_char;
		t_char = MCStringGetCharAtIndex(*t_legacy_path, i);
		if (t_char == '/')
			t_swapped[i] = '\\';
		else if (t_char == '\\')
			t_swapped[i] = '/';
		else
			t_swapped[i] = t_char;
	}

	return MCStringCreateWithChars(t_swapped.Ptr(), t_swapped.Size(), r_livecode_path);
}

static inline bool is_legal_drive(char p_char)
{
	return (p_char >= 'a' && p_char <= 'z') || (p_char >= 'A' && p_char <= 'Z');
}

bool MCWindowsPathIsSerialPort(MCStringRef p_path)
{
    // All serial port paths end with ":", and are at least 4 chars long
    uindex_t t_len = MCStringGetLength(p_path);

    if (t_len < 4 || MCStringGetCharAtIndex(p_path, t_len-1) != ':')
        return false;

    typedef struct
    {
        const char *m_prefix;
        bool m_numbered;
    } SerialPortInfo;

    SerialPortInfo serialPortNames[]=
    {
        {"COM", true},
        {"LPT", true},
        {"CON", false},
        {"PRN", false},
        {"AUX", false},
        {"NUL", false},
    };

    size_t t_size = sizeof(serialPortNames) / sizeof(serialPortNames[0]);
    for (int i=0; i<t_size; i++)
    {
        /* Must always begin with the correct prefix */
        if (!MCStringBeginsWithCString(p_path, (const char_t*)serialPortNames[i].m_prefix, kMCStringOptionCompareCaseless))
        {
            continue;
        }

        // If not numbered, then there should only be prefix + ":"
        // (and we already checked for the ":" earlier)
        if (!serialPortNames[i].m_numbered)
        {
            return t_len == 4;
        }

        /* Check for a numbered part, which must be non-empty */
        if (t_len <= 4)
        {
            return false;
        }

        for (int t_offset = 3; t_offset < t_len - 1; ++t_offset)
        {
            if (!isdigit(MCStringGetCharAtIndex(p_path, t_offset)))
            {
                return false;
            }
        }
        return true;
    }
    return false;
}

bool MCWindowsPathResolve(MCStringRef p_path, MCStringRef& r_resolved_path)
{
	if (MCStringGetLength(p_path) == 0)
		return MCS_getcurdir_native(r_resolved_path);

	MCAutoStringRef t_canonised_path;
	bool t_success;
	t_success = true;

	// Taken from LiveCode 6.7's w32spec.cpp MCS_get_canonical_path
	// The following rules are used to process paths on Windows:
	// - an absolute UNIX path is mapped to an absolute windows path using the drive of the CWD:
	// /foo/bar -> CWD-DRIVE:/foo/bar
	// - an absolute windows path is left as is:
	// //foo/bar -> //foo/bar
	// C:/foo/bar -> C:/foo/bar
	// - a relative path is prefixed by the CWD:
	// foo/bar -> CWD/foo/bar
	// Note: / and \ are treated the same, but not changed. 
	// Note: When adding a path separator \ is used in LiveCode 7.0
	// since we are suppose to have a native path as input for MCSystem functions

	// We store the first chars in this static to make the if
	// statements more readable
	char_t t_first_chars[2];
    t_first_chars[0] = MCStringGetNativeCharAtIndex(p_path, 0);
	t_first_chars[1] = MCStringGetNativeCharAtIndex(p_path, 1);

	if ((t_first_chars[0] == '/' && t_first_chars[1] != '/')
			|| (t_first_chars[0] == '\\' && t_first_chars[1] != '\\'))
	{
		// path in root of current drive
		MCAutoStringRef t_curdir;
		if (t_success)
			t_success = MCS_getcurdir_native(&t_curdir);

		if (t_success)
		t_success = MCStringFormat(&t_canonised_path, 
						"%c:%@", 
						MCStringGetNativeCharAtIndex(*t_curdir, 0),
						p_path);
	}
	else if ((is_legal_drive(t_first_chars[0]) && t_first_chars[1] == ':')
			|| (t_first_chars[0] == '/' && t_first_chars[1] == '/')
			|| (t_first_chars[0] == '\\' && t_first_chars[1] == '\\'))
	{
		// absolute path
		t_canonised_path = p_path;
	}

	// PM-2016-03-15: [[ Bug 16300 ]] Detect correctly the case of a serial port path
	else if (MCWindowsPathIsSerialPort(p_path))
	{
		t_canonised_path = p_path;
	}

	else
	{
		// relative to current folder
		MCAutoStringRef t_curdir;
		t_success = MCS_getcurdir_native(&t_curdir);

		if (t_success)
			t_success = MCStringFormat(&t_canonised_path,
					   "%@\\%@",
					   *t_curdir,
					   p_path);
	}

	if (t_success)
		r_resolved_path = MCValueRetain(*t_canonised_path);

	return t_success;
}

////////////////////////////////////////////////////////////////////////////////
