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

///////////////////////////////////////////////////////////////////////////////
// Windows support function implementations

#include "w32support.h"

HINSTANCE hInstance = NULL;

void OXTU_path2std(char *p_path)
{
  if (p_path == NULL || !*p_path)
    return;

  do 
  {
	 if (*p_path == '/')
	 {
      *p_path = '\\';
	 }
    else
	{
      if (*p_path == '\\')
		  *p_path = '/';
	 }
  } while (*++p_path);
}

void OXTU_path2native(char *p_path)
{
	if (p_path == NULL || !*p_path)
		return;
	do 
	{
		if (*p_path == '/')
		{
			*p_path = '\\';
		}
		else
		{
			if (*p_path == '\\')
				*p_path = '/';
		}
  } while (*++p_path);
}

void OXTU_fix_path(char *cstr)
{
  char *fptr = cstr;
  while (*fptr) 
  {
    if (*fptr == '/' && *(fptr + 1) == '.' && *(fptr + 2) == '.' && *(fptr + 3) == '/') 
	{
		if (fptr == cstr)
		  strcpy(fptr, fptr + 3);
		else
		{
			char *bptr = fptr - 1;
			while (True)
			{
				if (*bptr == '/')
				{
					strcpy(bptr, fptr + 3);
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
		  strcpy(fptr, fptr + 2);
      else
		  if (fptr != cstr && *fptr == '/' && *(fptr + 1) == '/')
			  strcpy(fptr, fptr + 1);
	else
	  fptr++;
  }
}

char *OXTS_getcurdir(void)
{
  char *t_path = new (nothrow) char[PATH_MAX + 2];
  GetCurrentDirectory(PATH_MAX +1, (LPTSTR)t_path);
  OXTU_path2std(t_path);
  return t_path;
}

#define strclone istrdup

char *OXTS_resolvepath(const char *p_path)
{				
  if (p_path == NULL)
  {
    char *t_path = OXTS_getcurdir();
    OXTU_path2native(t_path);
    return t_path;
  }

  char *cstr = strclone(p_path);
  OXTU_path2native(cstr);
  return cstr;
}
