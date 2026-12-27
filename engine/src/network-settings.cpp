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

#include "prefix.h"

#include "globdefs.h"

#include "foundation.h"

#include "network-settings.h"

////////////////////////////////////////////////////////////////////////////////

static MCConnectionSettings s_connections;

void MCNetworkInitializeSettings(void)
{
	s_connections = MCConnectionSettings();
	s_connections . http_headers = MCValueRetain(kMCEmptyString);
}

void MCNetworkFinalizeSettings(void)
{
	MCValueRelease(s_connections . http_headers);
	MCMemoryDeallocate(s_connections . default_interface);
	s_connections = MCConnectionSettings();
}

const MCConnectionSettings& MCNetworkConnectionSettings(void)
{
	return s_connections;
}

void MCNetworkChangeSocketTimeout(real8 p_seconds)
{
	s_connections . socket_timeout = p_seconds;
}

void MCNetworkChangeAllowDatagramBroadcasts(bool p_value)
{
	s_connections . allow_datagram_broadcasts = p_value;
}

void MCNetworkChangeHttpHeaders(MCStringRef p_value)
{
	MCValueAssign(s_connections . http_headers, p_value);
}

void MCNetworkTakeDefaultInterface(char *p_address)
{
	MCMemoryDeallocate(s_connections . default_interface);
	s_connections . default_interface = p_address;
}

////////////////////////////////////////////////////////////////////////////////

static char *s_ssl_certificates = nil;

const char *MCSecuritySslCertificates(void)
{
	return s_ssl_certificates;
}

void MCSecurityTakeSslCertificates(char *p_files)
{
	MCMemoryDeallocate(s_ssl_certificates);
	s_ssl_certificates = p_files;
}

////////////////////////////////////////////////////////////////////////////////
