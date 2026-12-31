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

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "oxtio.h"

#include "globals.h"
#include "currentstacks.h"
#include "scriptresult.h"
#include "lockmessages.h"
#include "socket.h"
#include "socket_list.h"
#include "securemode.h"
#include "object.h"
#include "osspec.h"
#include "util.h"
#include "scriptenvironment.h"
#include "uidc.h"

#include "param.h"

#include "exec.h"
#include "engine-host.h"
#include "network-settings.h"
#include "urlresult.h"
#include "regex.h"

////////////////////////////////////////////////////////////////////////////////

static OXTScriptEnvironment *s_pac_engine = nil;

// OXT-Beyond: the ftpProxy, which the engine only keeps. It is made as the
// engine starts and freed as it ends, and the thread that runs scripts is the
// only one that uses it.
struct OXTNetworkFtpProxy
{
	OXTStringRef host = nil;
	uint2 port = 0;
};

static OXTNetworkFtpProxy s_ftp_proxy;

// And the httpProxy, which libURL asks for. It begins as the system's.
static OXTStringRef s_http_proxy = nil;

// What the last URL gave (urlresult.h)
static OXTVariable *s_url_result = nil;

void OXTUrlResultInitialize(void)
{
	/* UNCHECKED */ OXTVariable::createwithname(OXTNAME("MCurlresult"), s_url_result);
}

void OXTUrlResultFinalize(void)
{
	delete s_url_result;
	s_url_result = nil;
}

void OXTUrlResultClear(void)
{
	s_url_result -> clear();
}

bool OXTUrlResultSet(OXTValueRef p_value)
{
	return s_url_result -> setvalueref(p_value);
}

void OXTUrlResultAppend(OXTStringRef p_text)
{
	OXTExecContext ctxt;
	s_url_result -> set(ctxt, p_text, kOXTVariableSetAfter);
}

OXTValueRef OXTUrlResultGet(void)
{
	return s_url_result -> getvalueref();
}

bool OXTUrlResultCopy(OXTValueRef& r_value)
{
	return s_url_result -> copyasvalueref(r_value);
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkInitialize(void)
{
	s_ftp_proxy = OXTNetworkFtpProxy();
	s_ftp_proxy . host = OXTValueRetain(kOXTEmptyString);
	s_http_proxy = OXTValueRetain(kOXTEmptyString);
	OXTNetworkInitializeSettings();
	OXTsockets.SetScriptHost(OXTEngineGetHost());
}

void OXTNetworkFinalize(void)
{
	OXTValueRelease(s_ftp_proxy . host);
	s_ftp_proxy = OXTNetworkFtpProxy();
	OXTValueRelease(s_http_proxy);
	s_http_proxy = nil;
	OXTNetworkFinalizeSettings();
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkEvalCachedUrls(OXTExecContext& ctxt, OXTStringRef& r_string)
{
	/* UNCHECKED */ ctxt.GetObject()->message(OXTM_get_cached_urls, nil, False, True);
	if (ctxt.ForceToString(OXTScriptResultGet(), r_string))
		return;

	ctxt.Throw();
}

void OXTNetworkEvalUrlStatus(OXTExecContext& ctxt, OXTStringRef p_url, OXTStringRef& r_status)
{
	OXTParameter t_param;
	t_param.setvalueref_argument(p_url);
	/* UNCHECKED */ ctxt.GetObject()->message(OXTM_get_url_status, &t_param, False, True);
	if (ctxt.ForceToString(OXTScriptResultGet(), r_status))
		return;

	ctxt.Throw();
}

//////////

void OXTNetworkEvalDNSServers(OXTExecContext& ctxt, OXTStringRef& r_servers)
{
	OXTAutoListRef t_list;
	if (OXTSecureModeCheckNetwork() && OXTS_getDNSservers(&t_list) &&
		OXTListCopyAsString(*t_list, r_servers))
		return;

	ctxt.Throw();
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkEvalHostAddress(OXTExecContext& ctxt, OXTNameRef p_socket, OXTStringRef& r_address)
{
	uindex_t t_socket_index;
	if (IO_findsocket(p_socket, t_socket_index))
	{
		if (OXTS_ha(OXTsockets[t_socket_index], r_address))
			return;
	}
	else
	{
		/* RESULT */
		if (OXTStringCreateWithCString("not an open socket", r_address))
			return;
	}

	ctxt.Throw();
}

void OXTNetworkEvalPeerAddress(OXTExecContext& ctxt, OXTNameRef p_socket, OXTStringRef& r_address)
{
#ifndef _MOBILE
	uindex_t t_socket_index;
	if (IO_findsocket(p_socket, t_socket_index))
	{
		if (OXTS_pa(OXTsockets[t_socket_index], r_address))
			return;
	}
	else
	{
		/* RESULT */
		if (OXTStringCreateWithCString("not an open socket", r_address))
			return;
	}

	// Backwards compatibility: never throws an error
#else
	// OXT-Beyond: the peerAddress is a desktop and server function, and
	// on Android and iOS it answers empty. Before, nothing was put into
	// r_address here, and the caller read whatever its uninitialized
	// string held: with OXT-Beyond's Android engine that was a value the
	// handler had just used (the peerAddress of a socket gave "100", the
	// test's own timeout), and LiveCode 9.6.3's Android engine stopped the
	// app (a native crash, on an Android 13 emulator;
	// tests/lcs/core/network/network.livecodescript,
	// TestPeerAddressIsEmptyOnMobile)
	r_address = OXTValueRetain(kOXTEmptyString);
#endif
}

//////////

void OXTNetworkEvalHostAddressToName(OXTExecContext& ctxt, OXTStringRef p_address, OXTStringRef &r_name)
{
	if (!OXTS_aton(p_address, r_name))
	{
		ctxt.Throw();
		return;
	}
	/* TODO - I.M. this is a bit odd, checking if we have permission to resolve a hostname AFTER we've
	   resolved it.  Would probably make more sense to get the (cached) addresses of the accessible
	   domains and check against those first before calling OXTS_aton */

	// We only allow an address to name lookup if the resulting is the secure domain
	// unless we have network access.
	if (!OXTSecureModeCanAccessNetwork())
	{
		OXTValueRelease(r_name);
		r_name = nil;
		ctxt.LegacyThrow(EE_NETWORK_NOPERM);
	}
}

//////////

void OXTNetworkEvalHostNameToAddress(OXTExecContext& ctxt, OXTStringRef p_hostname, OXTNameRef p_message, OXTStringRef& r_string)
{
	// We only allow an name to address lookup to occur for the secure domain.
	if (!OXTSecureModeCanAccessNetwork())
	{
		ctxt.LegacyThrow(EE_NETWORK_NOPERM);
		return;
	}
    
    // SN-2014-12-16: [[ Bug 14181 ]] We don't accept callback messages on server
#ifdef _SERVER
    if (!OXTNameIsEmpty(p_message))
    {
        ctxt.LegacyThrow(EE_HOSTNAME_BADMESSAGE);
        return;
    }
#endif

	OXTAutoListRef t_list;
    if (OXTS_ntoa(p_hostname, ctxt.GetObject(), p_message, &t_list))
    {
        if (!OXTListCopyAsString(*t_list, r_string))
            ctxt . Throw();
    }
    else
        r_string = OXTValueRetain(kOXTEmptyString);
}

//////////

void OXTNetworkEvalHostName(OXTExecContext& ctxt, OXTStringRef& r_string)
{
	if (OXTS_hn(r_string))
		return;

	ctxt.Throw();
}

////////////////////////////////////////////////////////////////////////////////

static bool OXTNetworkOpenSocketsList(OXTListRef& r_list)
{
	OXTAutoListRef t_list;
	if (!OXTListCreateMutable('\n', &t_list))
		return false;

	IO_cleansockets(OXTS_time());
	for (uindex_t i = 0; i < OXTsockets.GetCount(); i++)
		if (!OXTsockets[i]->closing)
			if (!OXTListAppend(*t_list, OXTsockets[i]->name))
				return false;

	return OXTListCopy(*t_list, r_list);
}

void OXTNetworkEvalOpenSockets(OXTExecContext& ctxt, OXTStringRef& r_string)
{
	OXTAutoListRef t_list;
	if (OXTNetworkOpenSocketsList(&t_list) && OXTListCopyAsString(*t_list, r_string))
		return;

	ctxt.Throw();
}

////////////////////////////////////////////////////////////////////////////////

static char *PACdnsResolve(const char* const* p_arguments, unsigned int p_argument_count)
{
	if (p_argument_count != 1)
		return NULL;

	OXTAutoStringRef t_address_string;
	OXTAutoStringRef t_arguments_string;
	/* UNCHECKED */ OXTStringCreateWithCString(p_arguments[0], &t_arguments_string);
	OXTS_dnsresolve(*t_arguments_string, &t_address_string);

	char *t_address = nil;
	if (*t_address_string != nil)
		/* UNCHECKED */ OXTStringConvertToCString(*t_address_string, t_address);

	return t_address;
}

static char *PACmyIpAddress(const char* const* p_arguments, unsigned int p_argument_count)
{
	if (p_argument_count != 0)
		return NULL;

	OXTAutoStringRef t_address_string;
	OXTS_hostaddress(&t_address_string);
	char *t_address = nil;
	if (*t_address_string != nil)
		/* UNCHECKED */ OXTStringConvertToCString(*t_address_string, t_address);

	return t_address;
}
void OXTNetworkEvalHTTPProxyForURL(OXTExecContext& ctxt, OXTStringRef p_url, OXTStringRef p_host, OXTStringRef& r_proxy)
{
	if (s_pac_engine == nil)
    {
        r_proxy = OXTValueRetain(kOXTEmptyString);
        return;
    }

	const char *t_arguments[2];
	char *t_url, *t_host;
    /* UNCHECKED */ OXTStringConvertToCString(p_url, t_url);
    /* UNCHECKED */ OXTStringConvertToCString(p_host, t_host);
    
    t_arguments[0] = t_url;
    t_arguments[1] = t_host;

    /* UNCHECKED */ OXTAutoPointer<char[]> t_proxies =
        s_pac_engine -> Call("__FindProxyForURL", t_arguments, 2);

	if (*t_proxies != nil)
		/* UNCHECKED */ OXTStringCreateWithCString(*t_proxies, r_proxy);
	else
		r_proxy = (OXTStringRef)OXTValueRetain(kOXTEmptyString);
}

void OXTNetworkEvalHTTPProxyForURLWithPAC(OXTExecContext& ctxt, OXTStringRef p_url, OXTStringRef p_host, OXTStringRef p_pac, OXTStringRef& r_proxy)
{
	if (s_pac_engine != NULL)
	{
		s_pac_engine -> Release();
		s_pac_engine = NULL;
	}

	if (OXTStringGetLength(p_pac) > 0)
	{
		s_pac_engine = OXTscreen -> createscriptenvironment(OXTSTR("javascript"));
		if (s_pac_engine != NULL)
		{
			bool t_success;
			t_success = s_pac_engine -> Define("__dnsResolve", PACdnsResolve);

			if (t_success)
				t_success = s_pac_engine -> Define("__myIpAddress", PACmyIpAddress);

			if (t_success)
			{
				OXTAutoStringRef t_result;
				s_pac_engine -> Run(p_pac, &t_result);
				t_success = *t_result != NULL;
			}
			
			if (!t_success)
			{
				s_pac_engine -> Release();
				s_pac_engine = NULL;
			}
		}
	}

	OXTNetworkEvalHTTPProxyForURL(ctxt, p_url, p_host, r_proxy);
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkExecLoadUrl(OXTExecContext& ctxt, OXTStringRef p_url, OXTNameRef p_message)
// SJT-2014-09-11: [[ URLMessages ]] Send "loadURL" messages on all platforms.
{
  // Send "loadURL" message.
	OXTParameter p1;
	p1 . setvalueref_argument(p_url);
	OXTParameter p2;
	p2 . setvalueref_argument(p_message);
	p1.setnext(&p2);
	// MW-2006-03-03: I've changed this from False, True to True, True to ensure 'target' is returned correctly for libURL.
  Exec_stat t_stat = ctxt . GetObject() -> message(OXTM_load_url, &p1, True, True);
	
	switch (t_stat)
	{
  case ES_NOT_HANDLED:
  case ES_PASS:
    // Either there was no message handler, or the handler passed the message,
    // so process the URL in the engine.
    OXTS_loadurl(ctxt . GetObject(), p_url, p_message);
    break;

  case ES_ERROR:
    ctxt . Throw();
    break;
    
  default:
    break;
  }
}

void OXTNetworkExecUnloadUrl(OXTExecContext& ctxt, OXTStringRef p_url)
// SJT-2014-09-11: [[ URLMessages ]] Send "unloadURL" messages on all platforms.
{
  // Send "unloadURL" message.
	OXTParameter p1;
	p1 . setvalueref_argument(p_url);
  Exec_stat t_stat = ctxt . GetObject() -> message(OXTM_unload_url, &p1, False, True);
	
	switch (t_stat)
	{
  case ES_NOT_HANDLED:
  case ES_PASS:
    // Either there was no message handler, or the handler passed the message,
    // so process the URL in the engine.
    OXTS_unloadurl(ctxt . GetObject(), p_url);
    break;

  case ES_ERROR:
    ctxt . Throw();
    break;
    
  default:
    break;
  }
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkExecPostToUrl(OXTExecContext& ctxt, OXTValueRef p_data, OXTStringRef p_url)
// SJT-2014-09-11: [[ URLMessages ]] Send "postURL" messages on all platforms.
{
	if (OXTU_couldbeurl(p_url))
	{
		OXTAutoDataRef t_data;

		// Send "postURL" message.
		OXTParameter p1;
		p1 . setvalueref_argument(p_data);
		OXTParameter p2;
		p2 . setvalueref_argument(p_url);
		p1.setnext(&p2);
		Exec_stat t_stat = ctxt . GetObject() -> message(OXTM_post_url, &p1, False, True);

		switch (t_stat)
		{
		case ES_NOT_HANDLED:
		case ES_PASS:
			// Either there was no message handler, or the handler passed the message,
			// so process the URL in the engine.
			/* UNCHECKED */ ctxt.ConvertToData(p_data, &t_data);
			OXTS_posttourl(ctxt . GetObject(), *t_data, p_url);
			// don't break!

		default:
			ctxt . SetItToValue(OXTUrlResultGet());
			break;

		case ES_ERROR:
			ctxt . Throw();
			break;
		}
	}
	else
	{
		OXTAutoStringRef t_err;
		OXTStringFormat(&t_err, "invalid URL: %@", p_url);
		OXTScriptResultSetValue(*t_err);
	}
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkExecDeleteUrl(OXTExecContext& ctxt, OXTStringRef p_target)
// SJT-2014-09-11: [[ URLMessages ]] Send "deleteURL" messages on all platforms.
{
	OXTAutoStringRef t_filename;
	if ((OXTStringGetLength(p_target) > 5 &&
		OXTStringBeginsWithCString(p_target, (const char_t*)"file:", kOXTCompareCaseless)) ||
		(OXTStringGetLength(p_target) > 8 &&
		OXTStringBeginsWithCString(p_target, (const char_t*)"binfile:", kOXTCompareCaseless)))
	{
		// Check the disk access here since OXTS_unlink is used more
		// generally.
		if (!ctxt . EnsureDiskAccessIsAllowed())
			return;
		if (OXTStringBeginsWithCString(p_target, (const char_t*)"file:", kOXTCompareCaseless))
			OXTStringCopySubstring(p_target, OXTRangeMakeMinMax(5, OXTStringGetLength(p_target)), &t_filename);
		else
			OXTStringCopySubstring(p_target, OXTRangeMakeMinMax(8, OXTStringGetLength(p_target)), &t_filename);
		if (!OXTS_unlink(*t_filename))
			ctxt . SetTheResultToStaticCString("can't delete that file");
		else
			ctxt . SetTheResultToEmpty();
	}
	else if (OXTStringGetLength(p_target) > 8 &&
		OXTStringBeginsWithCString(p_target, (const char_t*)"resfile:", kOXTCompareCaseless))
	{
		OXTStringCopySubstring(p_target, OXTRangeMakeMinMax(8, OXTStringGetLength(p_target)), &t_filename);
		OXTS_saveresfile(*t_filename, kOXTEmptyData);
	}
	else if (OXTU_couldbeurl(p_target))
	{
		// Send "deleteURL" message
		OXTParameter p1;
		p1 . setvalueref_argument(p_target);
		Exec_stat t_stat;
		{
			OXTMessagesUnlocked t_unlocked;
			t_stat = ctxt . GetObject() -> message(OXTM_delete_url, &p1, False, True);
		}

		switch (t_stat)
		{
		case ES_NOT_HANDLED:
		case ES_PASS:
			// Either there was no message handler, or the handler passed the message,
			// so process the URL in the engine.
			OXTS_deleteurl(ctxt.GetObject(), p_target);
			break;

		case ES_ERROR:
			ctxt . Throw();
			break;

		default:
			break;
		}
	}
	else
	{
		OXTAutoStringRef t_err;
		OXTStringFormat(&t_err, "invalid URL: %@", p_target);
		OXTScriptResultSetValue(*t_err);
	}
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkExecPerformOpenSocket(OXTExecContext& ctxt, OXTNameRef p_name, OXTNameRef p_from_address, OXTNameRef p_message, bool p_datagram, bool p_secure, bool p_ssl, OXTNameRef p_end_hostname)
{
	if (!ctxt . EnsureNetworkAccessIsAllowed())
		return;

	uindex_t t_index;
	if (IO_findsocket(p_name, t_index))
	{
		ctxt . SetTheResultToStaticCString("socket is already open");
		return;
	}

	// MW-2012-10-26: [[ Bug 10062 ]] Make sure we clear the result.
	OXTScriptResultClear();
    
    // MM-2014-06-13: [[ Bug 12567 ]] Added support for specifying an end host name to verify against.
	OXTSocket *s = OXTS_open_socket(p_name, p_from_address, p_datagram, ctxt . GetObject(), p_message, p_secure, p_ssl, kOXTEmptyString, p_end_hostname);
	if (s != NULL)
        OXTSocketsAppendToSocketList(s);
}

void OXTNetworkExecOpenSocket(OXTExecContext& ctxt, OXTNameRef p_name, OXTNameRef p_from_address, OXTNameRef p_message, OXTNameRef p_end_hostname)
{
	OXTNetworkExecPerformOpenSocket(ctxt, p_name, p_from_address, p_message, false, false, false, p_end_hostname);
}

void OXTNetworkExecOpenSecureSocket(OXTExecContext& ctxt, OXTNameRef p_name, OXTNameRef p_from_address, OXTNameRef p_message, OXTNameRef p_end_hostname, bool p_with_verification)
{
	OXTNetworkExecPerformOpenSocket(ctxt, p_name, p_from_address, p_message, false, true, p_with_verification, p_end_hostname);
}

void OXTNetworkExecOpenDatagramSocket(OXTExecContext& ctxt, OXTNameRef p_name, OXTNameRef p_from_address, OXTNameRef p_message, OXTNameRef p_end_hostname)
{
	OXTNetworkExecPerformOpenSocket(ctxt, p_name, p_from_address, p_message, true, false, false, p_end_hostname);
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkExecCloseSocket(OXTExecContext& ctxt, OXTNameRef p_socket)
{
	uindex_t t_index;
	if (IO_findsocket(p_socket, t_index))	
	{		
		OXTS_close_socket(OXTsockets[t_index]);	
		ctxt . SetTheResultToEmpty();
	}
	else
		ctxt . SetTheResultToStaticCString("socket is not open");
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkExecPerformAcceptConnections(OXTExecContext& ctxt, uint2 p_port, OXTNameRef p_message, bool p_datagram, bool p_secure, bool p_with_verification)
{
	// MW-2005-01-28: Fix bug 2412 - accept doesn't clear the result.
	OXTScriptResultClear();
    ctxt . SetItToValue(kOXTEmptyData);
    
	if (!ctxt . EnsureNetworkAccessIsAllowed())
		return;

	OXTSocket *s = OXTS_accept(p_port, ctxt . GetObject(), p_message, p_datagram ? True : False, p_secure ? True : False, p_with_verification ? True : False, kOXTEmptyString);
	if (s != NULL)
    {
        OXTSocketsAppendToSocketList(s);
        ctxt . SetItToValue(s -> name);
    }
}

void OXTNetworkExecAcceptConnectionsOnPort(OXTExecContext& ctxt, uint2 p_port, OXTNameRef p_message)
{
	OXTNetworkExecPerformAcceptConnections(ctxt, p_port, p_message, false, false, false);
}

void OXTNetworkExecAcceptDatagramConnectionsOnPort(OXTExecContext& ctxt, uint2 p_port, OXTNameRef p_message)
{
	OXTNetworkExecPerformAcceptConnections(ctxt, p_port, p_message, true, false, false);
}

void OXTNetworkExecAcceptSecureConnectionsOnPort(OXTExecContext& ctxt, uint2 p_port, OXTNameRef p_message, bool p_with_verification)
{
	OXTNetworkExecPerformAcceptConnections(ctxt, p_port, p_message, false, true, p_with_verification);
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkExecReadFromSocket(OXTExecContext& ctxt, OXTNameRef p_socket, uint4 p_count, OXTStringRef p_sentinel, OXTNameRef p_message)
{
	uindex_t t_index;
	if (IO_findsocket(p_socket, t_index))
	{
		if (OXTsockets[t_index] -> datagram && (p_message == nil || p_message == kOXTEmptyName))
		{
			ctxt . LegacyThrow(EE_READ_NOTVALIDFORDATAGRAM);
			return;
		}
		
		// MW-2012-10-26: [[ Bug 10062 ]] Make sure we clear the result.
		ctxt . SetTheResultToEmpty();

        OXTDataRef t_data;
		if (p_sentinel != nil)
        {
            OXTAutoMallocPointer<char> t_sentinel;
            /* UNCHECKED */ OXTStringConvertToCString(p_sentinel, &t_sentinel);
            t_data = OXTS_read_socket(OXTsockets[t_index], ctxt, p_count, *t_sentinel, p_message);
        }
		else
			t_data = OXTS_read_socket(OXTsockets[t_index], ctxt, p_count, nil, p_message);

		if (p_message == NULL)
		{
            // PM-2015-01-20: [[ Bug 14409 ]] Prevent a crash if OXTS_read_socket fails
            if (t_data == nil)
                ctxt . SetItToValue(kOXTEmptyData);
            else
                ctxt . SetItToValue(t_data);
		}
        
        OXTValueRelease(t_data);
        
	}
	else
		ctxt . SetTheResultToStaticCString("socket is not open");
}

void OXTNetworkExecReadFromSocketFor(OXTExecContext& ctxt, OXTNameRef p_socket, uint4 p_count, int p_unit_type, OXTNameRef p_message)
{
	OXTAutoStringRef t_until;
	switch (p_unit_type)
	{
	case FU_ITEM:
		OXTStringCreateWithCString(",", &t_until);
		break;
	case FU_LINE:
		OXTStringCreateWithCString("\n", &t_until);
		break;
	case FU_WORD:
		OXTStringCreateWithCString(" ", &t_until);
		break;
	default:
		break;
	}
	OXTNetworkExecReadFromSocket(ctxt, p_socket, p_count, *t_until, p_message);
}

void OXTNetworkExecReadFromSocketUntil(OXTExecContext& ctxt, OXTNameRef p_socket, OXTStringRef p_sentinel, OXTNameRef p_message)
{
	OXTNetworkExecReadFromSocket(ctxt, p_socket, 0, p_sentinel, p_message);
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkExecWriteToSocket(OXTExecContext& ctxt, OXTNameRef p_socket, OXTStringRef p_data, OXTNameRef p_message)
{
	uindex_t t_index;
	if (IO_findsocket(p_socket, t_index))
	{
		ctxt . SetTheResultToEmpty();
		OXTS_write_socket(p_data, OXTsockets[t_index], ctxt . GetObject(), p_message);
	}
	else
		ctxt . SetTheResultToStaticCString("socket is not open");
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkExecPutIntoUrl(OXTExecContext& ctxt, OXTValueRef p_value, int p_where, OXTUrlChunkPtr p_chunk)
{
	OXTAutoValueRef t_new_value;
	if (p_chunk . chunk == CT_UNDEFINED)
	{
		if (p_where == PT_INTO)
			t_new_value = p_value;
		else
		{
			OXTAutoValueRef t_old_data;
			/* UNCHECKED */ OXTU_geturl(ctxt, p_chunk.url, &t_old_data);
            
            if (OXTValueGetTypeCode(p_value) == kOXTValueTypeCodeString
                && OXTValueGetTypeCode(*t_old_data) == kOXTValueTypeCodeString)
            {
                // Both old and new are strings
                if (p_where == PT_AFTER)
                    OXTStringCreateWithStrings((OXTStringRef&)&t_new_value, (OXTStringRef)*t_old_data, (OXTStringRef)p_value);
                else
                    OXTStringCreateWithStrings((OXTStringRef&)&t_new_value, (OXTStringRef)p_value, (OXTStringRef)*t_old_data);
            }
            else
            {
                // Not strings, treat as data
                OXTAutoDataRef t_old, t_value;
                
                /* UNCHECKED */ ctxt.ConvertToData(*t_old_data, &t_old);
                /* UNCHECKED */ ctxt.ConvertToData(p_value, &t_value);
                
                if (p_where == PT_AFTER)
                    OXTDataCreateWithData((OXTDataRef&)&t_new_value, *t_old, *t_value);
                else
                    OXTDataCreateWithData((OXTDataRef&)&t_new_value, *t_value, *t_old);
            }
		}
	}
	else
	{
        OXTAutoStringRef t_value;
        /* UNCHECKED */ ctxt . ConvertToString(p_value, &t_value);
        
        OXTStringRef t_string;
        OXTRange t_range;
        /* UNCHECKED */ OXTStringMutableCopy((OXTStringRef)p_chunk . mark . text, t_string);

        // SN-2015-05-19: [[ Bug 15368 ]] Insert the new string at the right
        //  position: might be after or before the chunk, not only into it.
        if (p_where == PT_INTO)
            t_range = OXTRangeMakeMinMax(p_chunk . mark . start, p_chunk . mark . finish);
        else if (p_where == PT_BEFORE)
            t_range = OXTRangeMake(p_chunk . mark . start, 0);
        else // p_where == PT_AFTER
            t_range = OXTRangeMake(p_chunk . mark . finish, 0);

        /* UNCHECKED */ OXTStringReplace(t_string, t_range, *t_value);
		/* UNCHECKED */ OXTStringCopyAndRelease(t_string, (OXTStringRef&)&t_new_value);
	}
	
	//ctxt.SetTheResultToValue(*t_new_value);
    ctxt.SetTheResultToEmpty();

	/* UNCHECKED */ OXTU_puturl(ctxt, p_chunk.url, *t_new_value);
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkExecReturnValueAndUrlResult(OXTExecContext& ctxt, OXTValueRef p_result, OXTValueRef p_url_result)
{
	ctxt . SetTheResultToValue(p_result);
	if (OXTUrlResultSet(p_url_result))
		return;
	
	ctxt . Throw();
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkGetUrlResponse(OXTExecContext& ctxt, OXTStringRef& r_value)
{
	// MW-2008-08-12: Add access to what the last URL gave
	//   this is set by libURL after doing DELETE, POST, PUT or GET type queries.
    ctxt.ConvertToString(OXTUrlResultGet(), r_value);
}

void OXTNetworkGetFtpProxy(OXTExecContext& ctxt, OXTStringRef& r_value)
{
	
	if (OXTStringIsEmpty(s_ftp_proxy . host))
	{
		r_value = (OXTStringRef)OXTValueRetain(kOXTEmptyString);
		return;
	}
	else
	{
		if (OXTStringFormat(r_value, "%@:%d", s_ftp_proxy . host, s_ftp_proxy . port))
			return;
	}

	ctxt . Throw();
}

void OXTNetworkSetFtpProxy(OXTExecContext& ctxt, OXTStringRef p_value)
{
	
	OXTAutoStringRef t_host, t_port;
	/* UNCHECKED */ OXTStringDivideAtChar(p_value, ':', kOXTCompareExact, &t_host, &t_port);
	if (*t_port != nil)
		/* UNCHECKED */ OXTStringToUInt16(*t_port, s_ftp_proxy . port);
	else
		s_ftp_proxy . port = 80;
	OXTValueAssign(s_ftp_proxy . host, *t_host);
		
}

void OXTNetworkGetHttpProxy(OXTExecContext& ctxt, OXTStringRef& r_value)
{
	r_value = OXTValueRetain(s_http_proxy);
}

void OXTNetworkSetHttpProxy(OXTExecContext& ctxt, OXTStringRef p_value)
{
	OXTValueAssign(s_http_proxy, p_value);
}

void OXTNetworkGetHttpHeaders(OXTExecContext& ctxt, OXTStringRef& r_value)
{
	r_value = OXTValueRetain(OXTNetworkConnectionSettings() . http_headers);
}

void OXTNetworkSetHttpHeaders(OXTExecContext& ctxt, OXTStringRef p_value)
{
	OXTNetworkChangeHttpHeaders(p_value);
}

void OXTNetworkGetSocketTimeout(OXTExecContext& ctxt, double& r_value)
{
	r_value = OXTNetworkConnectionSettings() . socket_timeout * 1000;
}

void OXTNetworkSetSocketTimeout(OXTExecContext& ctxt, double p_value)
{
	// (milliseconds here, and seconds there)
	OXTNetworkChangeSocketTimeout(p_value < 1.0 ? 0.001 : p_value / 1000.0);
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkGetDefaultNetworkInterface(OXTExecContext& ctxt, OXTStringRef& r_value)
{
	if (OXTStringCreateWithCString(OXTNetworkConnectionSettings() . default_interface, r_value))
		return;

	ctxt . Throw();
}

void OXTNetworkSetDefaultNetworkInterface(OXTExecContext& ctxt, OXTStringRef p_value)
{
	if (OXTStringGetLength(p_value) == 0)
		OXTNetworkTakeDefaultInterface(nil);
	else
	{
		regexp *t_net_int_regex;
		t_net_int_regex = OXTR_compile(OXTSTR("\\b(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\b"), true /* casesensitive */);
		int t_net_int_valid;
		t_net_int_valid = OXTR_exec(t_net_int_regex, p_value, OXTRangeMake(0, OXTStringGetLength(p_value)));
		delete t_net_int_regex;
		if (t_net_int_valid != 0)
		{
            char* t_value;
            /* UNCHECKED */ OXTStringConvertToCString(p_value, t_value);
			OXTNetworkTakeDefaultInterface(t_value);
		}
		else
			ctxt . LegacyThrow(EE_PROPERTY_BADNETWORKINTERFACE);
	}
}

void OXTNetworkGetNetworkInterfaces(OXTExecContext& ctxt, OXTStringRef& r_value)
{
	if (OXTS_getnetworkinterfaces(r_value))
		return;

	ctxt . Throw();
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkGetAllowDatagramBroadcasts(OXTExecContext& ctxt, bool& r_value)
{
	r_value = OXTNetworkConnectionSettings() . allow_datagram_broadcasts;
}

void OXTNetworkSetAllowDatagramBroadcasts(OXTExecContext& ctxt, bool p_value)
{
	OXTNetworkChangeAllowDatagramBroadcasts(p_value);
}

////////////////////////////////////////////////////////////////////////////////

void OXTNetworkExecSetUrl(OXTExecContext& ctxt, OXTValueRef p_value, OXTStringRef p_url)
{
    OXTU_puturl(ctxt, p_url, p_value);
}

void OXTNetworkExecPutIntoUrl(OXTExecContext& ctxt, OXTValueRef p_value, int p_where, OXTStringRef p_url)
{
    if (p_where == PT_INTO)
        OXTNetworkExecSetUrl(ctxt, p_value, p_url);
    else
    {
        OXTAutoValueRef t_old_data;
        /* UNCHECKED */ OXTU_geturl(ctxt, p_url, &t_old_data);
        
        if (OXTValueGetTypeCode(p_value) == kOXTValueTypeCodeString
            && OXTValueGetTypeCode(*t_old_data) == kOXTValueTypeCodeString)
        {
            OXTAutoStringRef t_new_value;
            
            // Both old and new are strings
            if (p_where == PT_AFTER)
                OXTStringCreateWithStrings(&t_new_value, (OXTStringRef)*t_old_data, (OXTStringRef)p_value);
            else
                OXTStringCreateWithStrings(&t_new_value, (OXTStringRef)p_value, (OXTStringRef)*t_old_data);
            
            OXTNetworkExecSetUrl(ctxt, *t_new_value, p_url);
        }
        else
        {
            // Not strings, treat as data
            OXTDataRef t_old, t_new;
            OXTAutoDataRef t_value, t_new_value;
            
            /* UNCHECKED */ ctxt.ConvertToData(*t_old_data, t_old);
            /* UNCHECKED */ ctxt.ConvertToData(p_value, &t_value);
            
            /* UNCHECKED */ OXTDataMutableCopyAndRelease(t_old, t_new);
            if (p_where == PT_AFTER)
            /* UNCHECKED */ OXTDataAppend(t_new, *t_value);
            else
            /* UNCHECKED */ OXTDataPrepend(t_new, *t_value);
            
            /* UNCHECKED */ OXTDataCopyAndRelease(t_new, &t_new_value);
            
            OXTNetworkExecSetUrl(ctxt, *t_new_value, p_url);
        }
    }
}

void OXTNetworkMarkUrl(OXTExecContext& ctxt, OXTStringRef p_url, OXTMarkedText& r_mark)
{
    OXTAutoValueRef t_data;

    OXTU_geturl(ctxt, p_url, &t_data);
    /* UNCHECKED */ ctxt . ConvertToString(*t_data, (OXTStringRef &)r_mark . text);
    
    r_mark . start = 0;
    r_mark . finish = MAXUINT4;
}

////////////////////////////////////////////////////////////////////////////////

// (util.h)
void OXTU_geturl(OXTExecContext& ctxt, OXTStringRef p_url, OXTValueRef &r_output)
// SJT-2014-09-10: [[ URLMessages ]] Send "getURL" messages on all platforms.
{
	OXTAutoStringRef t_filename;
	if (OXTStringGetLength(p_url) > 5 && OXTStringBeginsWithCString(p_url, (const char_t*)"file:", kOXTCompareCaseless))
	{
		OXTStringCopySubstring(p_url, OXTRangeMakeMinMax(5, OXTStringGetLength(p_url)), &t_filename);
		OXTS_loadtextfile(*t_filename, (OXTStringRef&)r_output);
	}
	else if (OXTStringGetLength(p_url) > 8 && OXTStringBeginsWithCString(p_url, (const char_t*)"binfile:", kOXTCompareCaseless))
	{
		OXTStringCopySubstring(p_url, OXTRangeMakeMinMax(8, OXTStringGetLength(p_url)), &t_filename);
		OXTS_loadbinaryfile(*t_filename, (OXTDataRef&)r_output);
	}
	else if (OXTStringGetLength(p_url) > 8 && OXTStringBeginsWithCString(p_url, (const char_t*)"resfile:", kOXTCompareCaseless))
	{
		OXTStringCopySubstring(p_url, OXTRangeMakeMinMax(8, OXTStringGetLength(p_url)), &t_filename);
		OXTS_loadresfile(*t_filename, (OXTStringRef&)r_output);
	}
	else if (OXTU_couldbeurl(p_url))
	{
		// Send a "getURL" message
		OXTParameter p1;
		p1 . setvalueref_argument(p_url);
		Exec_stat t_stat;
		{
			OXTMessagesUnlocked t_unlocked;
			t_stat = ctxt . GetObject() -> message(OXTM_get_url, &p1, True, True);
		}

		switch (t_stat) 
		{
		case ES_NOT_HANDLED:
		case ES_PASS:
			// Either there was no message handler, or the handler passed the message,
			// so process the URL in the engine.
			OXTS_geturl(ctxt . GetObject(), p_url);
			break;

		case ES_ERROR:
			ctxt . Throw();
			break;

		default:
			break;
		}

		OXTUrlResultCopy((OXTValueRef&)r_output);
	}
	else
	{
		// MM-2014-08-12: [[ Bug 2902 ]] Make sure we set the result accordingly if the URL is invalid.
		OXTAutoStringRef t_err;
		OXTStringFormat(&t_err, "invalid URL: %@", p_url);
		OXTScriptResultSetValue(*t_err);
	}

	if (r_output == nil)
		r_output = OXTValueRetain(kOXTEmptyString);
}

// (util.h)
bool OXTU_fetchurl(OXTStringRef p_url, OXTDataRef& r_data)
{
	OXTExecContext ctxt(OXTDefaultStackGet(), nil, nil);
	OXTAutoValueRef t_data;
	OXTU_geturl(ctxt, p_url, &t_data);
	if (ctxt.HasError() || OXTValueIsEmpty(*t_data))
		return false;
	return ctxt . ConvertToData(*t_data, r_data);
}

void OXTU_puturl(OXTExecContext &ctxt, OXTStringRef p_url, OXTValueRef p_data)
// SJT-2014-09-10: [[ URLMessages ]] Send "putURL" messages on all platforms.
{
	if (OXTStringBeginsWithCString(p_url, (const char_t*)"file:", kOXTCompareCaseless))
	{
		OXTAutoStringRef t_path, t_data;
		/* UNCHECKED */ ctxt . ConvertToString(p_data, &t_data);
		/* UNCHECKED */ OXTStringCopySubstring(p_url, OXTRangeMakeMinMax(5, OXTStringGetLength(p_url)), &t_path);
		OXTS_savetextfile(*t_path, *t_data);
	}
	else if (OXTStringBeginsWithCString(p_url, (const char_t*)"binfile:", kOXTCompareCaseless))
	{
		OXTAutoStringRef t_path;
		OXTAutoDataRef t_data;
		/* UNCHECKED */ OXTStringCopySubstring(p_url, OXTRangeMakeMinMax(8, OXTStringGetLength(p_url)), &t_path);
		/* UNCHECKED */ ctxt.ConvertToData(p_data, &t_data);
		OXTS_savebinaryfile(*t_path, *t_data);
	}
	else if (OXTStringBeginsWithCString(p_url, (const char_t*)"resfile:", kOXTCompareCaseless))
	{
		OXTAutoStringRef t_path;
		OXTAutoDataRef t_data;
		/* UNCHECKED */ OXTStringCopySubstring(p_url, OXTRangeMakeMinMax(8, OXTStringGetLength(p_url)), &t_path);
		/* UNCHECKED */ ctxt.ConvertToData(p_data, &t_data);
		OXTS_saveresfile(*t_path, *t_data);
	}
	else if (OXTU_couldbeurl(p_url))
	{
		OXTAutoDataRef t_data;

		// Send "putURL" message
		OXTParameter p1;
		p1 . setvalueref_argument(p_data);
		OXTParameter p2;
		p2 . setvalueref_argument(p_url);
		p1.setnext(&p2);
		Exec_stat t_stat;
		{
			OXTMessagesUnlocked t_unlocked;
			t_stat = ctxt . GetObject() -> message(OXTM_put_url, &p1, False, True);
		}

		switch (t_stat)
		{
		case ES_NOT_HANDLED:
		case ES_PASS:
			// Either there was no message handler, or the handler passed the message,
			// so process the URL in the engine.
			/* UNCHECKED */ ctxt.ConvertToData(p_data, &t_data);
			OXTS_putintourl(ctxt.GetObject(), *t_data, p_url);
			break;

		case ES_ERROR:
			ctxt . Throw();
			break;

		default:
			break;
		}
	}
	else
	{
		OXTAutoStringRef t_err;
		OXTStringFormat(&t_err, "invalid URL: %@", p_url);
		OXTScriptResultSetValue(*t_err);
	}
}
