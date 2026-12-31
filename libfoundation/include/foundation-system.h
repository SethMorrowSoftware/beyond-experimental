/*                                                                     -*-c++-*-
Copyright (C) 2015-2016 LiveCode Ltd.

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

#ifndef __OXTS_SYSTEM_H__
#define __OXTS_SYSTEM_H__
#define __OXTS_SYSTEM_H_INSIDE__

#include <foundation.h>

#ifdef __cplusplus
#   include <foundation-auto.h>
#endif

extern "C" {

#include <system-commandline.h>
#include <system-file.h>
#include <system-init.h>
#include <system-library.h>
#include <system-random.h>
#include <system-stream.h>
#include <system-error.h>
#include <system-info.h>

}

#undef __OXTS_SYSTEM_H_INSIDE__
#endif /* !__OXT_SYSTEM_H__ */
