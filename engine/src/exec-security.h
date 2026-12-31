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
   Seth Morrow (2026), Tom Perry (2026), Mark Wieder (2026),
   Emily-Elizabeth Howard (2026) and Stam Kapetanakis (2026); its Git
   history and CHANGELOG.md say what changed. */

#ifndef __OXT_EXEC_SECURITY__
#define __OXT_EXEC_SECURITY__

// Encrypting, keys and certificates.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTSecurityEvalEncrypt(OXTExecContext& ctxt, OXTStringRef p_source, OXTStringRef& r_dest);
void OXTSecurityEvalCipherNames(OXTExecContext& ctxt, OXTStringRef& r_names);
void OXTSecurityEvalRandomBytes(OXTExecContext& ctxt, uinteger_t p_byte_count, OXTDataRef& r_bytes);

void OXTSecurityExecRsaEncrypt(OXTExecContext& ctxt, OXTStringRef p_data, bool p_is_public, OXTStringRef p_key, OXTStringRef p_passphrase);
void OXTSecurityExecRsaDecrypt(OXTExecContext& ctxt, OXTStringRef p_data, bool p_is_public, OXTStringRef p_key, OXTStringRef p_passphrase);
void OXTSecurityExecBlockEncryptWithPassword(OXTExecContext& ctxt, OXTStringRef p_data, OXTNameRef p_cipher, OXTStringRef p_password, OXTStringRef p_salt, OXTStringRef p_iv, uint2 p_bit_rate);
void OXTSecurityExecBlockEncryptWithKey(OXTExecContext& ctxt, OXTStringRef p_data, OXTNameRef p_cipher, OXTStringRef p_key, OXTStringRef p_iv, uint2 p_bit_rate);
void OXTSecurityExecBlockDecryptWithPassword(OXTExecContext& ctxt, OXTStringRef p_data, OXTNameRef p_cipher, OXTStringRef p_password, OXTStringRef p_salt, OXTStringRef p_iv, uint2 p_bit_rate);
void OXTSecurityExecBlockDecryptWithKey(OXTExecContext& ctxt, OXTStringRef p_data, OXTNameRef p_cipher, OXTStringRef p_key, OXTStringRef p_iv, uint2 p_bit_rate);

void OXTSecurityInitialize(void);
void OXTSecurityFinalize(void);

void OXTSecurityGetSslCertificates(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTSecuritySetSslCertificates(OXTExecContext& ctxt, OXTStringRef p_value);

void OXTSecurityExecSecureSocket(OXTExecContext& ctxt, OXTNameRef p_socket, bool p_secure_verify, OXTNameRef p_end_hostname);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_SECURITY__
