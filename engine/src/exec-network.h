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

#ifndef __OXT_EXEC_NETWORK__
#define __OXT_EXEC_NETWORK__

// URLs, sockets, and names on the network.

#include "exec-context.h"

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkInitialize(void);
void OXTNetworkFinalize(void);

void OXTNetworkEvalDNSServers(OXTExecContext& ctxt, OXTStringRef& r_servers);
void OXTNetworkEvalCachedUrls(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTNetworkEvalUrlStatus(OXTExecContext& ctxt, OXTStringRef p_url, OXTStringRef& r_status);
void OXTNetworkEvalHostAddress(OXTExecContext& ctxt, OXTNameRef p_socket, OXTStringRef& r_address);
void OXTNetworkEvalPeerAddress(OXTExecContext& ctxt, OXTNameRef p_socket, OXTStringRef& r_address);
void OXTNetworkEvalHostAddressToName(OXTExecContext& ctxt, OXTStringRef p_address, OXTStringRef &r_name);
void OXTNetworkEvalHostNameToAddress(OXTExecContext& ctxt, OXTStringRef p_hostname, OXTNameRef p_message, OXTStringRef& r_string);
void OXTNetworkEvalHostName(OXTExecContext& ctxt, OXTStringRef& r_string);
void OXTNetworkEvalOpenSockets(OXTExecContext& ctxt, OXTStringRef& r_string);

void OXTNetworkEvalHTTPProxyForURL(OXTExecContext& ctxt, OXTStringRef p_url, OXTStringRef p_host, OXTStringRef& r_proxy);
void OXTNetworkEvalHTTPProxyForURLWithPAC(OXTExecContext& ctxt, OXTStringRef p_url, OXTStringRef p_host, OXTStringRef p_pac, OXTStringRef& r_proxy);

void OXTNetworkExecCloseSocket(OXTExecContext& ctxt, OXTNameRef p_socket);

void OXTNetworkExecDeleteUrl(OXTExecContext& ctxt, OXTStringRef p_target);

void OXTNetworkExecLoadUrl(OXTExecContext& ctxt, OXTStringRef p_url, OXTNameRef p_message);
void OXTNetworkExecUnloadUrl(OXTExecContext& ctxt, OXTStringRef p_url);

void OXTNetworkExecOpenSocket(OXTExecContext& ctxt, OXTNameRef p_name, OXTNameRef p_from_address, OXTNameRef p_message, OXTNameRef p_end_hostname);
void OXTNetworkExecOpenSecureSocket(OXTExecContext& ctxt, OXTNameRef p_name, OXTNameRef p_from_address, OXTNameRef p_message, OXTNameRef p_end_hostname, bool p_with_verification);
void OXTNetworkExecOpenDatagramSocket(OXTExecContext& ctxt, OXTNameRef p_name, OXTNameRef p_from_address, OXTNameRef p_message, OXTNameRef p_end_hostname);

void OXTNetworkExecPostToUrl(OXTExecContext& ctxt, OXTValueRef p_data, OXTStringRef p_url);

void OXTNetworkExecAcceptConnectionsOnPort(OXTExecContext& ctxt, uint2 p_port, OXTNameRef p_message);
void OXTNetworkExecAcceptDatagramConnectionsOnPort(OXTExecContext& ctxt, uint2 p_port, OXTNameRef p_message);
void OXTNetworkExecAcceptSecureConnectionsOnPort(OXTExecContext& ctxt, uint2 p_port, OXTNameRef p_message, bool p_with_verification);

void OXTNetworkExecReadFromSocketFor(OXTExecContext& ctxt, OXTNameRef p_socket, uint4 p_count, int p_unit_type, OXTNameRef p_message);
void OXTNetworkExecReadFromSocketUntil(OXTExecContext& ctxt, OXTNameRef p_socket, OXTStringRef p_sentinel, OXTNameRef p_message);

void OXTNetworkExecWriteToSocket(OXTExecContext& ctxt, OXTNameRef p_socket, OXTStringRef p_data, OXTNameRef p_message);

void OXTNetworkExecPutIntoUrl(OXTExecContext& ctxt, OXTValueRef value, int prep, OXTUrlChunkPtr url);

void OXTNetworkExecReturnValueAndUrlResult(OXTExecContext& ctxt, OXTValueRef value, OXTValueRef url_result);

void OXTNetworkGetUrlResponse(OXTExecContext& ctxt, OXTStringRef& r_value);

void OXTNetworkGetFtpProxy(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTNetworkSetFtpProxy(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTNetworkGetHttpProxy(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTNetworkSetHttpProxy(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTNetworkGetHttpHeaders(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTNetworkSetHttpHeaders(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTNetworkGetSocketTimeout(OXTExecContext& ctxt, double& r_value);
void OXTNetworkSetSocketTimeout(OXTExecContext& ctxt, double p_value);

void OXTNetworkGetDefaultNetworkInterface(OXTExecContext& ctxt, OXTStringRef& r_value);
void OXTNetworkSetDefaultNetworkInterface(OXTExecContext& ctxt, OXTStringRef p_value);
void OXTNetworkGetNetworkInterfaces(OXTExecContext& ctxt, OXTStringRef& r_value);

void OXTNetworkGetAllowDatagramBroadcasts(OXTExecContext& ctxt, bool& r_value);
void OXTNetworkSetAllowDatagramBroadcasts(OXTExecContext& ctxt, bool p_value);

void OXTNetworkExecSetUrl(OXTExecContext& ctxt, OXTValueRef p_value, OXTStringRef p_url);
void OXTNetworkExecPutIntoUrl(OXTExecContext& ctxt, OXTStringRef p_value, int p_where, OXTStringRef p_url);

void OXTNetworkMarkUrl(OXTExecContext& ctxt, OXTStringRef p_url, OXTMarkedText& r_mark);

////////////////////////////////////////////////////////////////////////////////

#endif // __OXT_EXEC_NETWORK__
