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

#include "system-private.h"

#include <foundation-auto.h>

#if defined(__WINDOWS__)
#	include <windows.h>
#	include <shellapi.h>
#endif

/* ---------------------------------------------------------------- */

/* The current command-line arguments. */
OXTProperListRef s_arguments = NULL;

/* The current command name. */
OXTStringRef s_name = NULL;

/* The current command filename. */
OXTStringRef s_filename = NULL;

/* ================================================================
 * File-local declarations
 * ================================================================ */

#if defined(__WINDOWS__)

/* Windows-specific functions for getting the command line arguments
 * encoded as UTF-16 rather than using the system codepage. */
static bool __OXTSWindowsCommandLineGet (uindex_t &, unichar_t **&);
static void __OXTSWindowsCommandLineFree (uindex_t &, unichar_t **& );

#endif /* __WINDOWS__ */

/* ================================================================
 * Setters and getters
 * ================================================================ */

OXT_DLLEXPORT_DEF bool
OXTSCommandLineGetArguments (OXTProperListRef & r_arg_list)
{
	if (NULL != s_arguments)
		return OXTProperListCopy (s_arguments, r_arg_list);

	r_arg_list = OXTValueRetain (kOXTEmptyProperList);
	return true;
}

OXT_DLLEXPORT_DEF bool
OXTSCommandLineSetArguments (OXTProperListRef p_arg_list)
{
	OXTAssert (NULL != p_arg_list);
	OXTValueRelease (s_arguments);
	s_arguments = OXTValueRetain (p_arg_list);
	return true;
}

OXT_DLLEXPORT_DEF bool
OXTSCommandLineGetName (OXTStringRef & r_name)
{
	if (NULL != s_name)
		return OXTStringCopy (s_name, r_name);

	r_name = OXTValueRetain (kOXTEmptyString);
	return true;
}

OXT_DLLEXPORT_DEF bool
OXTSCommandLineSetName (OXTStringRef p_name)
{
	OXTAssert (NULL != p_name);
	OXTValueRelease (s_name);
	s_name = OXTValueRetain (p_name);
	return true;
}

OXT_DLLEXPORT_DEF bool
OXTSCommandLineGetFilename (OXTStringRef & r_filename)
{
	if (NULL != s_filename)
		return OXTStringCopy (s_filename, r_filename);

	r_filename = OXTValueRetain (kOXTEmptyString);
	return true;
}

OXT_DLLEXPORT_DEF bool
OXTSCommandLineSetFilename (OXTStringRef p_filename)
{
	OXTAssert (NULL != p_filename);
	OXTValueRelease (s_filename);
	s_filename = OXTValueRetain (p_filename);
	return true;
}

/* ================================================================
 * Set up initial values by capturing command line
 * ================================================================ */

/* These __OXTSCommandLineStringCreate() functions are used to decode
 * the command line arguments into LiveCode native strings correctly
 * for the platform.  The assumptions are:
 *
 * - Windows: UTF-16
 * - Linux: locale-dependent
 * - All other platforms: UTF-8
 */
static inline bool
__OXTSCommandLineStringCreate(const char *in, OXTStringRef &out)
{
#if defined(__LINUX__)
	return OXTStringCreateWithSysString (in, out);
#else
	return OXTStringCreateWithBytes ((const byte_t *)in, (uindex_t)strlen(in), kOXTStringEncodingUTF8,
	                                false, out);
#endif
}

#if defined(__WINDOWS__)
static inline bool
__OXTSCommandLineStringCreate(const unichar_t *in, OXTStringRef &out)
{
	return OXTStringCreateWithWString (in, out);
}
#endif

/* The bulk of the command-line capture code is identical for all
 * platforms: iterate over an array of nul-terminated strings and
 * convert them into a proper list, differing only in the array type.
 * This template is used to allow maximum commonality between
 * platforms. */
template<typename T>
static bool
__OXTSCommandLineCaptureNameAndArguments (uindex_t p_arg_count,
                                         const T p_args[])
{
	/* ---------- Command name */
	OXTAutoStringRef t_name;
	if (0 < p_arg_count)
	{
		if (!__OXTSCommandLineStringCreate (p_args[0], &t_name))
			return false;
	}
	else
	{
		t_name = kOXTEmptyString;
	}

	if (!OXTSCommandLineSetName (*t_name))
		return false;

	/* ---------- Command arguments */
	OXTAutoProperListRef t_arg_list;
	if (1 < p_arg_count)
	{
		const T *t_args_nonname = p_args + 1;
		uindex_t t_arg_count_nonname = p_arg_count - 1;

		OXTAutoStringRefArray t_arg_strings;
		if (!t_arg_strings.New (t_arg_count_nonname))
			return false;

		for (uindex_t i = 0; i < t_arg_count_nonname; ++i)
		{
			if (!__OXTSCommandLineStringCreate (t_args_nonname[i],
			                                   t_arg_strings[i]))
				return false;
		}

		if (!t_arg_strings.TakeAsProperList (&t_arg_list))
			return false;
	}
	else
	{
		t_arg_list = kOXTEmptyProperList;
	}

	if (!OXTSCommandLineSetArguments (*t_arg_list))
		return false;

	return true;
}

/* ----------------------------------------------------------------
 * Capture command information using C argument array
 * ---------------------------------------------------------------- */

OXT_DLLEXPORT_DEF bool
OXTSCommandLineCapture (uindex_t p_arg_count, const char *p_arg_array[])
{
	return
		__OXTSCommandLineCaptureNameAndArguments<>(p_arg_count, p_arg_array);
}

/* ================================================================
 * Initialization
 * ================================================================ */

bool
__OXTSCommandLineInitialize (void)
{
	s_arguments = NULL;
	s_name = NULL;
	s_filename = NULL;
	return true;
}

void
__OXTSCommandLineFinalize (void)
{
	if (NULL != s_arguments)
	{
		OXTValueRelease (s_arguments);
		s_arguments = NULL;
	}
	if (NULL != s_name)
	{
		OXTValueRelease (s_name);
		s_name = NULL;
	}
	if (NULL != s_filename)
	{
		OXTValueRelease (s_filename);
		s_filename = NULL;
	}
}

#if defined(__WINDOWS__)
/* ================================================================
 * Windows-specific functions
 * ================================================================ */

/* This is needed for CommandLineToArgvW */
#pragma comment(lib, "shell32.lib")

OXT_DLLEXPORT_DEF bool
OXTSCommandLineCaptureWindows (void)
{
	bool t_success = true;
	unichar_t **t_arg_array_w32 = NULL;
	uindex_t t_arg_count_w32;

	/* ---------- Get command name and arguments */
	if (t_success)
		t_success = __OXTSWindowsCommandLineGet (t_arg_count_w32,
		                                        t_arg_array_w32);

	if (t_success)
		t_success = __OXTSCommandLineCaptureNameAndArguments<>(t_arg_count_w32,
		                                                      t_arg_array_w32);

	__OXTSWindowsCommandLineFree (t_arg_count_w32, t_arg_array_w32);

	return t_success;
}

/* ----------------------------------------------------------------
 * Get Unicode argument array on Windows
 * ---------------------------------------------------------------- */

static bool
__OXTSWindowsCommandLineGet (uindex_t & r_argc,
                            unichar_t **& r_argv)
{
	LPCWSTR t_args_w32;
	int t_arg_count_w32;
	LPWSTR *t_arg_array_w32;

	t_args_w32 = GetCommandLineW ();
	t_arg_array_w32 = CommandLineToArgvW (t_args_w32, &t_arg_count_w32);
	if (NULL == t_arg_array_w32)
		return false; /* FIXME proper error */

	r_argc = t_arg_count_w32;
	r_argv = t_arg_array_w32;
	return true;
}

static void
__OXTSWindowsCommandLineFree (uindex_t& p_argc,
                             unichar_t **&p_argv)
{
	if (p_argv != NULL)
		LocalFree (p_argv);
}

#endif /* __WINDOWS__ */
