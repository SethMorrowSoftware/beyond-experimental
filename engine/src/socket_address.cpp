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

// Names and addresses: of this computer, of others, and of the two ends of a
// connection. (These were in opensslsocket.cpp. What asks for the address of a
// name, in a thread of its own, is in socket_resolve.cpp.)

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"

#include "object.h"
#include "stack.h"
#include "card.h"
#include "mcerror.h"
#include "exec.h"

#include "util.h"
#include "variable.h"
#include "globals.h"
#include "osspec.h"

#include "socket.h"
#include "socket_system.h"

#if defined(_WINDOWS_DESKTOP) || defined(_WINDOWS_SERVER)
#include <iphlpapi.h>
#elif defined(_MAC_DESKTOP)
#include "osxprefix.h"
#include "platform.h"
#include <SystemConfiguration/SCDynamicStore.h>
#include <SystemConfiguration/SCDynamicStoreKey.h>
#include <SystemConfiguration/SCSchemaDefinitions.h>
// SN-2014-12-22: [[ Bug 14278 ]] Parameter added to choose a UTF-8 string.
extern char *osx_cfstring_to_cstring(CFStringRef p_string, bool p_release, bool p_utf8_string);
#endif

extern bool MCNetworkGetHostFromSocketId(MCStringRef p_socket, MCStringRef& r_host);

#if defined(_WINDOWS_DESKTOP) || defined(_WINDOWS_SERVER)
extern Boolean wsainit(void);
#endif

////////////////////////////////////////////////////////////////////////////////

#if defined(_WINDOWS_DESKTOP) || defined(_WINDOWS_SERVER)
int inet_aton(const char *cp, struct in_addr *inp)
{
	unsigned long rv = inet_addr(cp);
	if (rv == -1)
		return False;
	memcpy(inp, &rv, sizeof(unsigned long));
	return True;
}
#endif

bool MCS_compare_host_domain(MCStringRef p_host_a, MCStringRef p_host_b)
{
	struct sockaddr_in t_host_a, t_host_b;

	if (MCS_name_to_sockaddr(p_host_a, t_host_a) && MCS_name_to_sockaddr(p_host_b, t_host_b))
	{
		return t_host_a.sin_addr.s_addr == t_host_b.sin_addr.s_addr;
	}
	else
		return false;
}

////////////////////////////////////////////////////////////////////////////////
//
// IP / hostname lookup functions
//

bool MCS_ha(MCSocket *s, MCStringRef& r_string)
{
	mc_sockaddr_in_t addr;

	socklen_t addrsize = sizeof(addr);
	getsockname(s->fd, (sockaddr *)&addr, &addrsize);

	return MCS_sockaddr_to_string((sockaddr *)&addr, addrsize, false, r_string);
}

bool MCS_hn(MCStringRef& r_string)
{
	if (!MCS_init_sockets())
	{
		r_string = MCValueRetain(kMCEmptyString);
		return true;
	}

	MCAutoNativeCharArray t_buffer;
	if (!t_buffer.Resize(MAXHOSTNAMELEN + 1))
		return false;

	gethostname((char*)t_buffer.Chars(), MAXHOSTNAMELEN);
	t_buffer.Shrink(MCCStringLength((char*)t_buffer.Chars()));

	return t_buffer.CreateStringAndRelease(r_string);
}

bool MCS_aton(MCStringRef p_address, MCStringRef& r_name)
{
	if (!MCS_init_sockets())
	{
		r_name = MCValueRetain(kMCEmptyString);
		return true;
	}

	MCAutoStringRef t_host;
	if (!MCNetworkGetHostFromSocketId(p_address, &t_host))
		return false;

	bool t_success = true;

	struct sockaddr_in t_addr;
	t_success = MCS_name_to_sockaddr(*t_host, t_addr);
	if (t_success)
	{
		t_success = MCS_sockaddr_to_string((sockaddr*)&t_addr, sizeof(t_addr), true, r_name);
	}
	if (t_success)
	{
		MCresult->sets("");
	}
	else
	{
		MCresult->sets("invalid host address");
		r_name = MCValueRetain(kMCEmptyString);
		t_success = true;
	}

	return t_success;
}


bool MCS_dnsresolve(MCStringRef p_hostname, MCStringRef& r_dns)
{
	if (!MCS_init_sockets())
		return false;

	bool t_success = true;

	struct sockaddr_in t_addr;
	t_success = MCS_name_to_sockaddr(p_hostname, t_addr);
	if (t_success)
	{

		t_success = MCS_sockaddr_to_string((sockaddr*)&t_addr, sizeof(t_addr), false, r_dns);
	}

	if (t_success)
		return true;
	else
		return false;
}

bool ntoa_callback(void *p_context, bool p_resolved, bool p_final, struct sockaddr *p_addr, int p_addrlen)
{
	if (p_resolved)
	{
		MCListRef t_list = (MCListRef) p_context;
		MCAutoStringRef t_name;
		if (MCS_sockaddr_to_string(p_addr, p_addrlen, false, &t_name))
			return MCListAppend(t_list, *t_name);
	}
	return true;
}

typedef struct _mc_ntoa_message_callback_info
{
	MCObjectHandle target;
	MCStringRef name;
	MCNameRef message;
	MCListRef list;
} MCNToAMessageCallbackInfo;

static void free_ntoa_message_callback_info(MCNToAMessageCallbackInfo *t_info)
{
	if (t_info != NULL)
	{
		MCValueRelease(t_info->message);
		MCValueRelease(t_info->name);
		MCValueRelease(t_info->list);
		delete t_info;
	}
}

bool ntoa_message_callback(void *p_context, bool p_resolved, bool p_final, struct sockaddr *p_addr, int p_addrlen)
{
	MCNToAMessageCallbackInfo *t_info = (MCNToAMessageCallbackInfo*)p_context;
	ntoa_callback(t_info->list, p_resolved, p_final, p_addr, p_addrlen);

	if (p_final)
	{
        if (t_info -> target . IsValid())
        {
            MCAutoStringRef t_string;
            /* UNCHECKED */ MCListCopyAsString(t_info->list, &t_string);
            MCscreen->delaymessage(t_info->target, t_info->message, t_info->name, *t_string);
        }
		free_ntoa_message_callback_info(t_info);
	}
	return true;
}

bool MCS_ntoa(MCStringRef p_hostname, MCObject *p_target, MCNameRef p_message, MCListRef& r_addr)
{
	if (!MCS_init_sockets())
	{
		r_addr = MCValueRetain(kMCEmptyList);
		return true;
	}

	MCAutoStringRef t_host;
	if (!MCNetworkGetHostFromSocketId(p_hostname, &t_host))
		return false;

	MCAutoListRef t_list;
	if (!MCListCreateMutable('\n', &t_list))
		return false;

	bool t_success = true;
    MCAutoMallocPointer<char> t_host_cstring;
    /* UNCHECKED */ MCStringConvertToCString(*t_host, &t_host_cstring);

	if (MCNameIsEqualToCaseless(p_message, kMCEmptyName))
	{
		t_success = MCSocketHostNameResolve(*t_host_cstring, NULL, SOCK_STREAM, true, ntoa_callback, *t_list);
	}
	else
	{
		MCNToAMessageCallbackInfo *t_info = new (nothrow) MCNToAMessageCallbackInfo();
		t_success = t_info != NULL;
		if (t_success)
		{
			t_info->message = MCValueRetain(p_message);
			t_success = MCStringCopy(p_hostname, t_info->name);
		}
		if (t_success)
			t_success = MCListCreateMutable('\n', t_info->list);

		if (t_success)
		{
			t_info->target = p_target->GetHandle();
			t_success = MCSocketHostNameResolve(*t_host_cstring, NULL, SOCK_STREAM, false, ntoa_message_callback, t_info);
		}
		
		if (!t_success)
			free_ntoa_message_callback_info(t_info);
	}

	if (!t_success)
	{
		/* RESULT - !t_success doesn't necessarily mean an invalid address here */
		MCresult->sets("invalid host address");
	}
	else
	{
		MCresult->sets("");
	}

	if (t_success)
		t_success = MCListCopy(*t_list, r_addr);

	return t_success;
}

bool MCS_pa(MCSocket *s, MCStringRef& r_string)
{
	struct sockaddr_in addr;
	socklen_t addrsize = sizeof(addr);
    
	if (getpeername(s->fd, (sockaddr *)&addr, &addrsize) == 0)
        return MCS_sockaddr_to_string((sockaddr *)&addr, addrsize, false, r_string);
    else
    {
        // Backwards compatibility
        r_string = MCValueRetain(kMCEmptyString);
        return false;
    }
}

// Return the IP address of the host interface that is used to connect to the
// internet.
//
// Note that this needs further research.
//
// On Windows, we currently use the first non-loopback, running interface that
// has family AF_INET. Ideally, we would search for the one which has the 
// 'internet gateway' defined - but it isn't clear how one might do that.
//

bool MCS_hostaddress(MCStringRef &r_host_address)
{
#if defined(_MAC_DESKTOP)
    bool t_success;
    t_success = true;
    
    SCDynamicStoreRef t_store;
    t_store = NULL;
    if (t_success)
    {
        t_store = SCDynamicStoreCreate(kCFAllocatorDefault, CFSTR("JSEvaluator"), NULL, NULL);
        if (t_store == NULL)
            t_success = false;
    }
    
    CFStringRef t_network_key;
    t_network_key = NULL;
    if (t_success)
    {
        t_network_key = SCDynamicStoreKeyCreateNetworkGlobalEntity(kCFAllocatorDefault, kSCDynamicStoreDomainState, kSCEntNetIPv4);
        if (t_network_key == NULL)
            t_success = false;
    }
    
    CFDictionaryRef t_network_value;
    t_network_value = NULL;
    if (t_success)
    {
        t_network_value = (CFDictionaryRef)SCDynamicStoreCopyValue(t_store, t_network_key);
        if (t_network_value == NULL)
            t_success = false;
    }
    
    CFStringRef t_interface;
    t_interface = NULL;
    if (t_success)
    {
        t_interface = (CFStringRef)CFDictionaryGetValue(t_network_value, kSCDynamicStorePropNetPrimaryInterface);
        if (t_interface == NULL)
            t_success = false;
    }
    
    CFStringRef t_interface_key;
    t_interface_key = NULL;
    if (t_success)
    {
        t_interface_key = (CFStringRef)SCDynamicStoreKeyCreateNetworkInterfaceEntity(kCFAllocatorDefault, kSCDynamicStoreDomainState, t_interface, kSCEntNetIPv4);
        if (t_interface_key == NULL)
            t_success = false;
    }
    
    CFDictionaryRef t_interface_value;
    t_interface_value = NULL;
    if (t_success)
    {
        t_interface_value = (CFDictionaryRef)SCDynamicStoreCopyValue(t_store, t_interface_key);
        if (t_interface_value == NULL)
            t_success = false;
    }
    
    char *t_result;
    t_result = NULL;
    if (t_success)
    {
        CFArrayRef t_addresses;
        t_addresses = (CFArrayRef)CFDictionaryGetValue(t_interface_value, CFSTR("Addresses"));
        if (t_addresses != NULL)
        {
            CFStringRef t_string;
            t_string = (CFStringRef)CFArrayGetValueAtIndex(t_addresses, 0);
            if (t_string != NULL)
                t_result = osx_cfstring_to_cstring(t_string, false, false);
        }
    }
    
    if (t_interface_value != NULL)
        CFRelease(t_interface_value);
    
    if (t_interface_key != NULL)
        CFRelease(t_interface_key);
    
    if (t_network_value != NULL)
        CFRelease(t_network_value);
    
    if (t_network_key != NULL)
        CFRelease(t_network_key);
    
    if (t_store != NULL)
        CFRelease(t_store);
    
    bool t_created = MCStringCreateWithCString(t_result, r_host_address);
    free(t_result);
    return t_created;
 
#else
    
#if defined(_WINDOWS)
	if (!wsainit())
		return NULL;

	SOCKET t_socket;
	t_socket = socket(AF_INET, SOCK_DGRAM, 0);
	if (t_socket != INVALID_SOCKET)
	{
		INTERFACE_INFO t_interfaces[32];
		DWORD t_result_length;
		int t_result = WSAIoctl(t_socket, SIO_GET_INTERFACE_LIST, NULL, 0, (LPVOID)t_interfaces, sizeof(t_interfaces), &t_result_length, NULL, NULL);
		closesocket(t_socket);
		if (t_result != SOCKET_ERROR)
		{
			for(unsigned int i = 0; i < (t_result_length / sizeof(INTERFACE_INFO)); ++i)
			{
				if ((t_interfaces[i] . iiFlags & IFF_UP) != 0 &&
					(t_interfaces[i] . iiFlags & IFF_LOOPBACK) == 0 &&
					t_interfaces[i] . iiAddress . Address . sa_family == AF_INET)
					return MCStringCreateWithCString(inet_ntoa(t_interfaces[i] . iiAddress . AddressIn . sin_addr), r_host_address);
			}
		}
	}

#endif

	r_host_address = MCValueRetain(kMCEmptyString);
    return true;
    
#endif
}

////////////////////////////////////////////////////////////////////////////////
