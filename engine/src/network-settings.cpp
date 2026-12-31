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

static OXTConnectionSettings s_connections;

void OXTNetworkInitializeSettings(void)
{
	s_connections = OXTConnectionSettings();
	s_connections . http_headers = OXTValueRetain(kOXTEmptyString);
}

void OXTNetworkFinalizeSettings(void)
{
	OXTValueRelease(s_connections . http_headers);
	OXTMemoryDeallocate(s_connections . default_interface);
	s_connections = OXTConnectionSettings();
}

const OXTConnectionSettings& OXTNetworkConnectionSettings(void)
{
	return s_connections;
}

void OXTNetworkChangeSocketTimeout(real8 p_seconds)
{
	s_connections . socket_timeout = p_seconds;
}

void OXTNetworkChangeAllowDatagramBroadcasts(bool p_value)
{
	s_connections . allow_datagram_broadcasts = p_value;
}

void OXTNetworkChangeHttpHeaders(OXTStringRef p_value)
{
	OXTValueAssign(s_connections . http_headers, p_value);
}

void OXTNetworkTakeDefaultInterface(char *p_address)
{
	OXTMemoryDeallocate(s_connections . default_interface);
	s_connections . default_interface = p_address;
}

////////////////////////////////////////////////////////////////////////////////

static char *s_ssl_certificates = nil;

const char *OXTSecuritySslCertificates(void)
{
	return s_ssl_certificates;
}

void OXTSecurityTakeSslCertificates(char *p_files)
{
	OXTMemoryDeallocate(s_ssl_certificates);
	s_ssl_certificates = p_files;
}

////////////////////////////////////////////////////////////////////////////////
