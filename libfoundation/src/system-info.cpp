/*                                                                     -*-c++-*-
Copyright (C) 2018 LiveCode Ltd.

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

OXT_DLLEXPORT_DEF bool
OXTSInfoGetArchitecture(OXTStringRef & r_string)
{
    const char t_arch[] =
#if defined(__X86__) || defined(__i386__)
    "x86"
#elif defined(__X86_64__)
    "x86_64"
#elif defined(__ARM64__)
    "arm64"
#elif defined(__ARM__)
    "arm"
#elif defined(__EMSCRIPTEN__)
    "js"
#else
#  error "Unrecognized architecture"
#endif
    ;
    
    return OXTStringCreateWithCString (t_arch, r_string);
}
