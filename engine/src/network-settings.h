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

#ifndef __MC_NETWORK_SETTINGS__
#define __MC_NETWORK_SETTINGS__

// What scripts set for sockets and for URLs. The functions of these global
// properties, in exec-network.cpp and exec-security.cpp, change it: the rest of the
// engine only reads it. All of it is on the thread that scripts run on.
//
// A setting begins as it says here, and does so again when an engine starts in a
// process that had one before (MCNetworkInitialize).

void MCNetworkInitializeSettings(void);
void MCNetworkFinalizeSettings(void);

////////////////////////////////////////////////////////////////////////////////

struct MCConnectionSettings
{
	// The socketTimeoutInterval, in seconds
	real8 socket_timeout = 10.0;
	// An address of this computer's that sockets are opened from, or nil
	char *default_interface = nil;
	bool allow_datagram_broadcasts = false;
	// Empty, or the headers that the engine's own requests for a URL have
	MCStringRef http_headers = nil;
};

const MCConnectionSettings& MCNetworkConnectionSettings(void);

void MCNetworkChangeSocketTimeout(real8 p_seconds);
void MCNetworkChangeAllowDatagramBroadcasts(bool p_value);
void MCNetworkChangeHttpHeaders(MCStringRef p_value);
// The string, or nil, is the settings' from then on. It is one that
// MCStringConvertToCString made (malloc)
void MCNetworkTakeDefaultInterface(char *p_address);

////////////////////////////////////////////////////////////////////////////////

// The files of the certificates that a secure socket trusts, one on each line,
// or nil (the sslCertificates)
const char *MCSecuritySslCertificates(void);

// (as with MCNetworkTakeDefaultInterface)
void MCSecurityTakeSslCertificates(char *p_files);

////////////////////////////////////////////////////////////////////////////////

#endif
