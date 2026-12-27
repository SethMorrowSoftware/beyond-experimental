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

#include "prefix.h"

#include "globdefs.h"

#include "foundation.h"
#include "foundation-auto.h"

#include "filepath.h"

bool MCPathIsRemoteURL(MCStringRef p_path)
{
	return MCStringBeginsWithCString(p_path, (char_t*)"http://", kMCStringOptionCompareCaseless) ||
	MCStringBeginsWithCString(p_path, (char_t*)"https://", kMCStringOptionCompareCaseless) ||
	MCStringBeginsWithCString(p_path, (char_t*)"ftp://", kMCStringOptionCompareCaseless);
}

bool MCPathBeginsWithSeparator(MCStringRef p_path)
{
	return MCStringGetLength(p_path) > 0 && MCStringGetNativeCharAtIndex(p_path, 0) == '/';
}

bool MCPathBeginsWithWindowsDriveLetter(MCStringRef p_path)
{
	return MCStringGetLength(p_path) > 1 && MCStringGetNativeCharAtIndex(p_path, 1) == ':';
}

bool MCPathIsAbsolute(MCStringRef p_path)
{
	return MCPathBeginsWithSeparator(p_path) || MCPathBeginsWithWindowsDriveLetter(p_path);
}

bool MCPathEndsWithSeparator(MCStringRef p_path)
{
	uindex_t t_length;
	t_length = MCStringGetLength(p_path);
	
	if (MCStringGetNativeCharAtIndex(p_path, t_length - 1) == '/')
		return true;
	
	if (t_length == 2 && MCPathBeginsWithWindowsDriveLetter(p_path))
		return true;
	
	return false;
}

bool MCPathAppend(MCStringRef p_base, MCStringRef p_path, MCStringRef &r_new)
{
	if (MCStringIsEmpty(p_path))
		return MCStringCopy(p_base, r_new);
	
	if (MCStringIsEmpty(p_base))
		return MCStringCopy(p_path, r_new);
	
	MCAutoStringRef t_new;
	if (!MCStringMutableCopy(p_base, &t_new))
		return false;
	
	uindex_t t_offset;
	t_offset = 0;
	
	// skip over any extraneous path separators in the suffix
	while (t_offset < MCStringGetLength(p_path) && MCStringGetNativeCharAtIndex(p_path, t_offset) == '/')
		t_offset++;
	
	if (!MCPathEndsWithSeparator(*t_new))
	{
		if (t_offset > 0)
			// suffix begins with at least one path separator so copy that
			t_offset--;
		else
			// need to add separator between prefix & suffix.
			if (!MCStringAppendNativeChar(*t_new, '/'))
				return false;
	}
	
	if (!MCStringAppendSubstring(*t_new, p_path, MCRangeMakeMinMax(t_offset, MCStringGetLength(p_path))))
		return false;
	
	return MCStringCopy(*t_new, r_new);
}

////////////////////////////////////////////////////////////////////////////////

// MW-2004-11-26: Copy null-terminated string at p_src to p_dest, the strings
//   are allowed to overlap.
// Returns the characters suppressed in case the string is the same
inline index_t strmove(unichar_t *p_dest, const unichar_t *p_src, bool p_same_string)
{
	while(*p_src != 0)
		*p_dest++ = *p_src++;
	*p_dest = 0;
    
    if (p_same_string)
        return p_src - p_dest;
    else
        return 0;
}

// MW-2004-11-26: Replace strcpy with strmov - overalapping regions (VG)
void MCU_fix_path(MCStringRef in, MCStringRef& r_out)
{
    unichar_t *t_unicode_str;
    uindex_t t_length;
    t_length = MCStringGetLength(in);
    
    t_unicode_str = new (nothrow) unichar_t[t_length + 1];
    t_length = MCStringGetChars(in, MCRangeMake(0, t_length), t_unicode_str);
    t_unicode_str[t_length] = 0;

    unichar_t *fptr = t_unicode_str; //pointer to search forward in curdir
    while (*fptr)
	{
		if (*fptr == '/' && *(fptr + 1) == '.'
		        && *(fptr + 2) == '.' && *(fptr + 3) == '/')
		{//look for "/../" pattern
            if (fptr == t_unicode_str)
				/* Delete "/.." component */
				t_length -= strmove(fptr, fptr + 3, true);
			else
			{
				unichar_t *bptr = fptr - 1;
				while (True)
				{ //search backword for '/'
					if (*bptr == '/')
					{
                        // Leave "/../.." unchanged
                        if (fptr-bptr == 3 && bptr[1] == '.' && bptr[2] == '.')
                        {
                            // Ignore this "/../" sequence and move to next component
                            fptr += 3;
                            break;
                        }
                        
                        /* Delete "/xxx/.." component */
                        t_length -= strmove(bptr, fptr + 3, true);
                        fptr = bptr;
						break;
					}
					else if (bptr == t_unicode_str)
					{
                        // Leave "../../" unchanged
                        if (fptr-bptr == 2 && bptr[0] == '.' && bptr[1] == '.')
                        {
                            // Ignore this "/../" sequence and move to next component
                            fptr += 3;
                            break;
                        }
                        
                        /* Delete "xxx/../" component */
						t_length -= strmove (bptr, fptr + 4, true);
						fptr = bptr;
						break;
					}
					else
						bptr--;
				}
			}
		}
		else
			if (*fptr == '/' && *(fptr + 1) == '.' && *(fptr + 2) == '/')
				t_length -= strmove(fptr, fptr + 2, true); //erase the '/./'
			else
#ifdef _MACOSX
				if (*fptr == '/' && *(fptr + 1) == '/')
#else
                if (fptr != t_unicode_str && *fptr == '/' && *(fptr + 1) == '/')
#endif

					t_length -= strmove(fptr, fptr + 1, true); //erase the extra '/'
				else
					fptr++;
	}
    
    /* UNCHECKED */ MCStringCreateWithChars(t_unicode_str, t_length, r_out);
    delete[] t_unicode_str;
}
