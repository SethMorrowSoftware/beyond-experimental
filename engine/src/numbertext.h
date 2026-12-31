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

#ifndef __OXT_NUMBER_TEXT__
#define __OXT_NUMBER_TEXT__

// Numbers written as text, as the numberFormat of a script says: at least "fw" characters, at
// most "trailing" places after the point, and at least "force" of them, zeros too.

////////////////////////////////////////////////////////////////////////////////

#include "typedefs.h"

// Takes zeros off the end of a number that has all its places
extern void OXTU_strip(char *sptr, uint2 trailing, uint2 force);

// Into a buffer of "s" bytes, which is made anew if it is too small. Says how long the text is,
// or 0 when there is no memory for it
extern uint4 OXTU_r8tos(char *&sptr, uint4 &s, real8 n,uint2 fw, uint2 trailing, uint2 force);

// The string keeps the number that it is of
extern bool OXTU_r8tos(real8 n, uint2 fw, uint2 trailing, uint2 force, OXTStringRef &r_string);

////////////////////////////////////////////////////////////////////////////////

#endif
