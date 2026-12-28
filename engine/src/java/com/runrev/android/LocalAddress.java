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

package com.runrev.android;

import java.net.InetAddress;
import java.net.UnknownHostException;

// Whether a host is on the local network, which an app for Android 17 reaches only
// with the user's permission (LocalNetwork). The addresses are those that Android
// itself takes for local ones wherever the device is; an address that is local
// only on the network the device is on now (a public IPv6 address of the same
// router) is not known here
public class LocalAddress
{
    public static boolean isLocal(InetAddress p_address)
    {
        // the device itself, for which no app needs a permission
        if (p_address.isLoopbackAddress() || p_address.isAnyLocalAddress())
            return false;
        // 10.x, 172.16.x to 172.31.x and 192.168.x; 169.254.x and fe80:; and every
        // address of a group of devices
        if (p_address.isSiteLocalAddress() || p_address.isLinkLocalAddress() || p_address.isMulticastAddress())
            return true;
        byte[] t_bytes = p_address.getAddress();
        // 100.64.x to 100.127.x, and all the devices at once (255.255.255.255)
        if (t_bytes.length == 4)
            return (t_bytes[0] == 100 && (t_bytes[1] & 0xc0) == 0x40) ||
                (t_bytes[0] & t_bytes[1] & t_bytes[2] & t_bytes[3]) == -1;
        // fc00: and fd00:, an IPv6 network's own addresses
        return (t_bytes[0] & 0xfe) == 0xfc;
    }
    
    // Whether a host, by its name or its address, is on the local network. It can ask
    // a name server, so it is not for the thread that draws the app
    public static boolean isLocalHost(String p_host)
    {
        if (p_host == null || p_host.isEmpty())
            return false;
        // the devices of the network answer to these names themselves, and Android
        // does not ask them without the permission
        if (p_host.toLowerCase(java.util.Locale.ROOT).matches(".*\\.local\\.?"))
            return true;
        try
        {
            for (InetAddress t_address : InetAddress.getAllByName(p_host))
                if (isLocal(t_address))
                    return true;
        }
        catch (UnknownHostException e)
        {
        }
        return false;
    }
}
