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

// Whether Android trusts the certificates of a secure connection

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"

#ifdef OXTSSL
#include <openssl/ssl.h>
#include <openssl/x509v3.h>
#endif

#include "oxtssl.h"
#include "mblandroidutil.h"

////////////////////////////////////////////////////////////////////////////////

// MM-2015-06-11: [[ MobileSockets ]] Return true if we should trust the
//   certificates in the given SSL connection, false otherwise.
//
// Similar to iOS, on Android we must use the OS routines to verify SSL certs.
// Extract the certs from the connection and check they can be trusted.
// Most of the work here is done on the Java side of things.
//
bool OXTSSLVerifyCertificate(SSL *ssl, OXTStringRef p_host_name, OXTStringRef &r_error)
{
#ifdef OXTSSL
    bool t_success;
    t_success = true;
    
    STACK_OF(X509) *t_cert_stack;
    t_cert_stack = NULL;
    if (t_success)
    {
        t_cert_stack = SSL_get_peer_cert_chain(ssl);
        t_success = t_cert_stack != NULL;
    }

    OXTAutoArrayRef t_cert_array;
    if (t_success)
        t_success = OXTArrayCreateMutable(&t_cert_array);
    
    if (t_success)
    {
        for (uint32_t i = 0; i < sk_X509_num(t_cert_stack) && t_success; i++)
        {
            X509 *t_cert;
            t_cert = NULL;
            if (t_success)
            {
                t_cert = sk_X509_value(t_cert_stack, i);
                t_success = t_cert != NULL;
            }
            
            uindex_t t_cert_size;
            byte_t *t_cert_data;
            t_cert_data = NULL;
            if (t_success)
            {
                t_cert_size = i2d_X509(t_cert, &t_cert_data);
                t_success = t_cert_size > 0;
            }
            
            OXTAutoDataRef t_cert_data_ref;
            if (t_success)
                t_success = OXTDataCreateWithBytesAndRelease(t_cert_data, t_cert_size, &t_cert_data_ref);
            
            if (t_success)
                t_success = OXTArrayStoreValueAtIndex(*t_cert_array, i + 1, *t_cert_data_ref);
        }
    }

    if (t_success)
    {
        OXTAndroidEngineCall("verifyCertificateChainIsTrusted", "b@@", &t_success, *t_cert_array, p_host_name);
        if (!t_success)
            OXTAndroidEngineCall("getLastCertificateVerificationError", "x", &r_error);
    }
    
    return t_success;
#else
    return false;
#endif /* OXTSSL */
}
