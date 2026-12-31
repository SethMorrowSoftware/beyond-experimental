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

// What the code of the sockets asks the operating system for, where Windows has
// a name of its own for it.

#ifndef SOCKET_SYSTEM_H
#define SOCKET_SYSTEM_H

// (and Windows' own header)
#include "socket.h"

#if !defined(_WINDOWS_DESKTOP) && !defined(_WINDOWS_SERVER)

#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/uio.h>

#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if.h>

#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <unistd.h>

#endif

#if !defined(X11) && !defined(_MACOSX) && !defined(_LINUX_SERVER) && !defined(_MAC_SERVER) && !defined(TARGET_SUBPLATFORM_ANDROID)
#define socklen_t int
#endif

#if defined(_WINDOWS_DESKTOP) || defined(_WINDOWS_SERVER)
typedef SOCKADDR_IN mc_sockaddr_in_t;

// (in socket_address.cpp)
int inet_aton(const char *cp, struct in_addr *inp);

static inline bool OXTS_valid_socket(OXTSocketHandle p_socket)
{
	return p_socket != INVALID_SOCKET;
}

static inline int OXTS_socket_ioctl(OXTSocketHandle p_socket, long p_command, unsigned long &x_args)
{
	return ioctlsocket(p_socket, p_command, &x_args);
}

static inline void OXTS_destroy_socket(OXTSocketHandle p_socket)
{
	closesocket(p_socket);
}

// Makes a socket the engine's alone: a program that it starts does not get it. It
// would hold it open, and the other end not hear that the engine has closed it.
static inline OXTSocketHandle OXTS_take_socket(OXTSocketHandle p_socket)
{
	if (OXTS_valid_socket(p_socket))
		SetHandleInformation((HANDLE)p_socket, HANDLE_FLAG_INHERIT, 0);
	return p_socket;
}

#else
typedef struct sockaddr_in mc_sockaddr_in_t;

static inline bool OXTS_valid_socket(OXTSocketHandle p_socket)
{
	return p_socket >= 0;
}

static inline int OXTS_socket_ioctl(OXTSocketHandle p_socket, long p_command, unsigned long &x_args)
{
	return ioctl(p_socket, p_command, &x_args);
}

static inline void OXTS_destroy_socket(OXTSocketHandle p_socket)
{
	::close(p_socket);
}

// Makes a socket the engine's alone, as on Windows (above). It gets another
// descriptor when its own is that of an input or an output, as the first can be in
// an engine that was started without them: OXTSocket takes 0 for none.
static inline OXTSocketHandle OXTS_take_socket(OXTSocketHandle p_socket)
{
	if (p_socket >= 0 && p_socket < 3)
	{
		OXTSocketHandle t_other = fcntl(p_socket, F_DUPFD, 3);
		OXTS_destroy_socket(p_socket);
		p_socket = t_other;
	}
	if (OXTS_valid_socket(p_socket))
		fcntl(p_socket, F_SETFD, FD_CLOEXEC);
	return p_socket;
}

#endif

#endif // SOCKET_SYSTEM_H
