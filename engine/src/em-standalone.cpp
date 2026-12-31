/*                                                                     -*-c++-*-

Copyright (C) 2003-2015 LiveCode Ltd.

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

#include "prefix.h"

#include <foundation.h>

#include "em-standalone.h"

#include "globdefs.h"
#include "parsedef.h"
#include "scriptpt.h"
#include "globals.h"
#include "variable.h"
#include "oxtio.h"
#include "osspec.h"
#include "minizip.h"

#include <emscripten.h>

/* ----------------------------------------------------------------
 * Functions implemented in em-standalone.js
 * ---------------------------------------------------------------- */

extern "C" int OXTEmscriptenStandaloneGetDataJS(void **r_buffer, int *r_length);
extern "C" void OXTEmscriptenStandaloneUnpackedJS(void);

/* ---------------------------------------------------------------- */

struct __OXTEmscriptenStandaloneUnpackFile
{
	IO_handle handle;
	bool written;
};

static bool
__OXTEmscriptenStandaloneUnpackWrite(void *context,
                                    const void *p_data,
                                    uint32_t p_data_length,
                                    uint32_t p_data_offset,
                                    uint32_t p_data_total)
{
	__OXTEmscriptenStandaloneUnpackFile *t_file =
		static_cast<__OXTEmscriptenStandaloneUnpackFile *>(context);
	const char *t_buffer = static_cast<const char *>(p_data);

	/* Write the extracted data. OXT-Beyond: p_data is already the
	 * p_data_length bytes that start at p_data_offset in the file
	 * (OXTMiniZipExtractItem), so they are written as they are: adding the
	 * offset read past the end of the inflate buffer for every chunk after
	 * the first, which wrote a deflated file over 64 KB wrongly. A stored
	 * file comes in one chunk at offset 0, so it is written as before. */
	t_file->written = (IO_NORMAL == OXTS_write(t_buffer, p_data_length, 1,
	                                          t_file->handle));
	return t_file->written;
}

static bool
__OXTEmscriptenStandaloneUnpackMkdirs(OXTStringRef p_name)
{
	/* If p_name doesn't contain a "/", do nothing. If p_name doesn't end
	 * with "/", truncate to the last "/", and recurse. */
	uindex_t t_sep_index;
	if (!OXTStringLastIndexOfChar(p_name, '/', UINDEX_MAX,
	                             kOXTStringOptionCompareExact, t_sep_index))
	{
		return true; /* No directory part */
	}
	if (t_sep_index != OXTStringGetLength(p_name) - 1)
	{
		/* Doesn't end with "/" */
		OXTAutoStringRef t_dirname;
		if (!OXTStringCopySubstring (p_name, OXTRangeMake(0, t_sep_index + 1),
		                            &t_dirname))
		{
			return false;
		}

		return __OXTEmscriptenStandaloneUnpackMkdirs(*t_dirname);
	}

	/* If the directory already exists, we're done! */
	if (OXTS_exists(p_name, false))
	{
		return true;
	}

	/* Make sure the parent directories have been created.  If
	 * possible, truncate the path by one element and recurse. */
	if (OXTStringLastIndexOfChar(p_name, '/', t_sep_index,
	                            kOXTStringOptionCompareExact, t_sep_index))
	{
		OXTAutoStringRef t_dirname;
		if (!OXTStringCopySubstring (p_name, OXTRangeMake(0, t_sep_index + 1),
		                            &t_dirname))
		{
			return false;
		}

		if (!__OXTEmscriptenStandaloneUnpackMkdirs(*t_dirname))
		{
			return false;
		}
	}

	/* Create the directory */
	OXTLog("zip: %@", p_name);
	if (!OXTS_mkdir(p_name) && !OXTS_exists(p_name, false))
	{
		return false;
	}

	return true;
}

static bool
__OXTEmscriptenStandaloneUnpackExtract(void *context,
                                      OXTStringRef p_name)
{
	bool t_success = true;

	OXTMiniZipRef t_zip = static_cast<OXTMiniZipRef>(context);

	/* Create the directory for the entry */
	if (!__OXTEmscriptenStandaloneUnpackMkdirs(p_name))
	{
		return false;
	}

	/* If the zip file item is a directory, we're done */
	if (OXTStringEndsWithCString(p_name, (const char_t *) "/",
	                            kOXTStringOptionCompareExact))
	{
		return true;
	}
	else
	{
		OXTLog("zip: %@", p_name);

		/* Otherwise, extract it to file */
		IO_handle t_handle = NULL;
		if (t_success)
		{
			t_handle = OXTS_open(p_name, kOXTOpenFileModeWrite, false, false, 0);
			if (t_handle == NULL)
			{
				t_success = 0;
			}
		}

		if (t_success)
		{
			__OXTEmscriptenStandaloneUnpackFile t_file = { t_handle, true };
			if (!OXTMiniZipExtractItem(t_zip, p_name,
			                          __OXTEmscriptenStandaloneUnpackWrite,
			                          &t_file))
			{
				t_success = t_file.written;
				if (t_success)
				{
					/* OXT-Beyond: a file that is damaged in the archive has
					 * what could be read of it, and the application starts
					 * without the rest, as it always did: one damaged
					 * picture is no reason for an empty page. */
					OXTAutoStringRefAsUTF8String t_name;
					if (t_name.Lock(p_name))
						emscripten_log(EM_LOG_CONSOLE | EM_LOG_WARN,
						               "A file in standalone.zip is damaged: %s",
						               *t_name);
				}
			}
		}

		if (t_handle != NULL)
		{
			OXTS_close(t_handle);
		}
	}

	return t_success;
}

bool
OXTEmscriptenStandaloneUnpack()
{
	/* Note that because this function is called before X_open(), it's
	 * not possible to store diagnostic information in the result on
	 * failure. */
	bool t_success = true;

	OXTLog("Unpacking standalone...");

	/* Fetch downloaded standalone data */
	void *t_buffer = NULL;
	int t_buffer_len = -1;

	if (t_success)
	{
		if (!OXTEmscriptenStandaloneGetDataJS(&t_buffer, &t_buffer_len))
		{
			OXTLog("failed to download standalone data");
			t_success = false;
		}
	}

	/* Unpack the VFS image to the filesystem root */
	OXTMiniZipRef t_zip = NULL;

	if (t_success)
	{
		t_success = OXTS_setcurdir(OXTSTR("/"));
	}

	if (t_success)
	{
		OXTAssert(0 < t_buffer_len);
		OXTAssert(NULL != t_buffer);
		if (!OXTMiniZipOpen(t_buffer, t_buffer_len, t_zip))
		{
			emscripten_log(EM_LOG_CONSOLE | EM_LOG_ERROR,
			               "standalone.zip is damaged, or is no zip archive");
			t_success = false;
		}
	}

	if (t_success)
	{
		if (!OXTMiniZipListItems(t_zip,
		                        __OXTEmscriptenStandaloneUnpackExtract,
		                        t_zip))
		{
			OXTLog("failed to extract standalone files");
			t_success = false;
		}
	}

	/* ---------- 4. Cleanup */
	if (NULL != t_zip)
	{
		OXTMiniZipClose(t_zip);
	}
	if (NULL != t_buffer)
	{
		free(t_buffer);
	}

	/* OXT-Beyond: the unpacked files give back the room they grew into
	 * (em-standalone.js) */
	OXTEmscriptenStandaloneUnpackedJS();

	return t_success;
}
