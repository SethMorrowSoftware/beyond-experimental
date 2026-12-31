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

#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#include "objectstream.h"
#include "oxtio.h"
#include "license.h"

#include "stacksecurity.h"

////////////////////////////////////////////////////////////////////////////////

void OXTStackSecurityInit(void)
{
	// MW-2013-11-07: [[ CmdLineStack ]] Mark the license type as community.
	OXTlicenseparameters . license_class = kOXTLicenseClassCommunity;  
}

///////////

bool OXTStackSecurityEncryptString(OXTStringRef p_string, OXTStringRef &r_enc)
{
	return false;
}

///////////

bool OXTStackSecurityCreateObjectInputStream(IO_handle p_stream, uint32_t p_length, bool p_new_format, OXTObjectInputStream *&r_object_stream)
{
	r_object_stream = new (nothrow) OXTObjectInputStream(p_stream, p_length, p_new_format);
	return r_object_stream != nil;
}

bool OXTStackSecurityCreateObjectOutputStream(IO_handle p_stream, OXTObjectOutputStream *&r_object_stream)
{
	r_object_stream = new (nothrow) OXTObjectOutputStream(p_stream);
	return r_object_stream != nil;
}

//////////

bool OXTStackSecurityIsIOEncrypted(void)
{
	return false;
}

bool OXTStackSecurityIsIOEncryptionEnabled(void)
{
	return false;
}

void OXTStackSecuritySetIOEncryptionEnabled(bool p_encrypted)
{
}

//////////

IO_stat OXTStackSecurityWrite(const char *p_string, uint32_t p_length, IO_handle p_stream)
{
	IO_stat t_stat;
	t_stat = OXTS_write(p_string, sizeof(char), p_length, p_stream);
	
	return t_stat;
}

IO_stat OXTStackSecurityRead(char *r_string, uint32_t p_length, IO_handle p_stream)
{
	IO_stat t_stat;
	t_stat = OXTS_readfixed(r_string, p_length, p_stream);
	
	return t_stat;
}

IO_stat OXTStackSecurityReadUTF8StringRef(OXTStringRef& r_string, uint32_t p_length, IO_handle p_stream)
{
    OXTAutoArray<byte_t> t_utf8_string;
    if (!t_utf8_string.New(p_length))
        return IO_ERROR;
    
    if (OXTStackSecurityRead(reinterpret_cast<char *>(t_utf8_string.Ptr()),
                            p_length,
                            p_stream) != IO_NORMAL)
        return IO_ERROR;
    
    if (!OXTStringCreateWithBytes(t_utf8_string.Ptr(),
                                 p_length,
                                 kOXTStringEncodingUTF8,
                                 false,
                                 r_string))
        return IO_ERROR;
    
    return IO_NORMAL;
}

///////////

void OXTStackSecurityProcessCapsule(void *p_start, void *p_finish)
{
}

///////////

bool OXTStackSecurityPreDeploy(uint32_t p_platform, OXTDeployParameters& p_params)
{
	return true;
}

void OXTStackSecurityExecutionTimeout(void)
{
}

////////////////////////////////////////////////////////////////////////////////
