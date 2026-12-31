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


#ifndef __DSKW32_H__
#define __DSKW32_H__

// What the program was started with, after its name (dskw32main.cpp)
OXTStringRef OXTWindowsGetCommandLine(void);

// Sets what OXTOSVersionGetCurrent() gives (w32osversion.cpp). The system calls it when it starts
void OXTWindowsFindOSVersion(void);

#endif
