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

#ifndef __OXT_NETWORK_SETTINGS__
#define __OXT_NETWORK_SETTINGS__

// What scripts set for sockets and for URLs. The functions of these global
// properties, in exec-network.cpp and exec-security.cpp, change it: the rest of the
// engine only reads it. All of it is on the thread that scripts run on.
//
// A setting begins as it says here, and does so again when an engine starts in a
// process that had one before (OXTNetworkInitialize).

void OXTNetworkInitializeSettings(void);
void OXTNetworkFinalizeSettings(void);

////////////////////////////////////////////////////////////////////////////////

struct OXTConnectionSettings
{
	// The socketTimeoutInterval, in seconds
	real8 socket_timeout = 10.0;
	// An address of this computer's that sockets are opened from, or nil
	char *default_interface = nil;
	bool allow_datagram_broadcasts = false;
	// Empty, or the headers that the engine's own requests for a URL have
	OXTStringRef http_headers = nil;
};

const OXTConnectionSettings& OXTNetworkConnectionSettings(void);

void OXTNetworkChangeSocketTimeout(real8 p_seconds);
void OXTNetworkChangeAllowDatagramBroadcasts(bool p_value);
void OXTNetworkChangeHttpHeaders(OXTStringRef p_value);
// The string, or nil, is the settings' from then on. It is one that
// OXTStringConvertToCString made (malloc)
void OXTNetworkTakeDefaultInterface(char *p_address);

////////////////////////////////////////////////////////////////////////////////

// The files of the certificates that a secure socket trusts, one on each line,
// or nil (the sslCertificates)
const char *OXTSecuritySslCertificates(void);

// (as with OXTNetworkTakeDefaultInterface)
void OXTSecurityTakeSslCertificates(char *p_files);

////////////////////////////////////////////////////////////////////////////////

#endif
