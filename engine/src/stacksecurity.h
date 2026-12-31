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

#ifndef STACKSECURITY_H
#define STACKSECURITY_H

#include "stack.h"

////////////////////////////////////////////////////////////////////////////////

void OXTStackSecurityInit(void);

//////////

bool OXTStackSecurityEncryptString(OXTStringRef p_string, OXTStringRef &r_enc);

//////////

bool OXTStackSecurityCreateStack(OXTStack *&r_stack);
bool OXTStackSecurityCopyStack(const OXTStack *p_stack, OXTStack *&r_copy);

bool OXTStackSecurityCreateObjectInputStream(IO_handle p_stream, uint32_t p_length, bool p_new_format, OXTObjectInputStream *&r_object_stream);
bool OXTStackSecurityCreateObjectOutputStream(IO_handle p_stream, OXTObjectOutputStream *&r_object_stream);

//////////

bool OXTStackSecurityIsIOEncrypted(void);
bool OXTStackSecurityIsIOEncryptionEnabled(void);
void OXTStackSecuritySetIOEncryptionEnabled(bool p_encrypted);

//////////

IO_stat OXTStackSecurityWrite(const char *p_string, uint32_t p_length, IO_handle p_stream);
IO_stat OXTStackSecurityRead(char *r_string, uint32_t p_length, IO_handle p_stream);
IO_stat OXTStackSecurityReadUTF8StringRef(OXTStringRef& r_string, uint32_t p_length, IO_handle p_stream);

//////////

void OXTStackSecurityProcessCapsule(void *p_start, void *p_finish);

//////////

struct OXTDeployParameters;
bool OXTStackSecurityPreDeploy(uint32_t p_platform, OXTDeployParameters& p_params);
void OXTStackSecurityExecutionTimeout(void);

////////////////////////////////////////////////////////////////////////////////

#endif
