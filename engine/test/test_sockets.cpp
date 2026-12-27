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

// OXT-Beyond: what the sockets ask of the engine that they are in, and what they tell
// its scripts (command-host.h). The engine is one that this test makes: there is no
// screen and no script, and the time goes on when a command waits. What scripts get is
// in tests/lcs/core/network, and what comes while a command waits in test_socket_io.cpp.

#include "gtest/gtest.h"

#include "prefix.h"

#if defined(__linux__)

#include "system_in_memory.h"

#include "command-host.h"
#include "exec.h"
#include "mcio.h"
#include "mcstring.h"
#include "network-settings.h"
#include "notify.h"
#include "object.h"
#include "undolst.h"

#include "socket.h"
#include "socket_events.h"
#include "socket_list.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

namespace
{

typedef std::vector<std::string> Log;

class Host : public MCScriptHost
{
public:
	Host(SystemInMemory& p_system)
		: m_system(p_system)
	{
	}

	// All that was asked and told, in order
	Log log;
	// What happens the next time that a command waits
	std::function<void(void)> during;
	// Whether the command has to stop
	bool stop = false;

	bool Wait(double p_seconds, bool p_until_something) override
	{
		char t_line[64];
		snprintf(t_line, sizeof(t_line), "wait %g s%s", p_seconds, p_until_something ? " for something" : "");
		log.push_back(t_line);
		if (stop)
			return true;

		// (as the engine does whenever it has waited)
		m_system.now += p_seconds;
		MCS_time();
		std::function<void(void)> t_during;
		std::swap(t_during, during);
		if (t_during != nullptr)
			t_during();
		return false;
	}

	void KeepPlaying(void) override
	{
		log.push_back("play");
	}

	void SetResult(const char *p_text) override
	{
		log.push_back(std::string("the result is \"") + p_text + "\"");
		m_result_is_clear = false;
	}

	void ClearResult(void) override
	{
		log.push_back("no result");
		m_result_is_clear = true;
	}

	bool IsResultClear(void) override
	{
		return m_result_is_clear;
	}

	void Send(MCObject *p_object, MCNameRef p_message, MCStringRef p_first, MCStringRef p_second) override
	{
		EXPECT_EQ(p_object, owner);
		std::string t_line = Text(p_message) + " " + SystemInMemory::Text(p_first);
		if (p_second != nullptr)
			t_line += ", " + SystemInMemory::Text(p_second);
		log.push_back(t_line);
	}

	void SendData(MCObject *p_object, MCNameRef p_message, MCNameRef p_from, MCDataRef p_data, MCNameRef p_to) override
	{
		EXPECT_EQ(p_object, owner);
		std::string t_line = Text(p_message) + " " + Text(p_from) +
			", [" + std::string((const char *)MCDataGetBytePtr(p_data), MCDataGetLength(p_data)) + "]";
		if (p_to != nullptr)
			t_line += ", " + Text(p_to);
		log.push_back(t_line);
	}

	static std::string Text(MCNameRef p_name)
	{
		return SystemInMemory::Text(MCNameGetString(p_name));
	}

	// Whose sockets they are
	MCObject *owner = nullptr;

private:
	SystemInMemory& m_system;
	bool m_result_is_clear = true;
};

class Owner : public MCObject
{
public:
	bool visit_self(MCObjectVisitor *) override
	{
		return true;
	}
};

class sockets : public ::testing::Test
{
protected:
	void SetUp() override
	{
		ASSERT_TRUE(MCInitialize());
		m_system = new SystemInMemory;
		m_host = new Host(*m_system);
		m_old_host = MCsockets.GetScriptHost();
		MCsockets.SetScriptHost(m_host);
		MCNetworkInitializeSettings();
		MCNetworkChangeSocketTimeout(1);
		ASSERT_TRUE(MCNotifyInitialize());
		m_old_closed = MCM_socket_closed;
		m_old_error = MCM_socket_error;
		m_old_timeout = MCM_socket_timeout;
		MCM_socket_closed = MCNAME("socketClosed");
		MCM_socket_error = MCNAME("socketError");
		MCM_socket_timeout = MCNAME("socketTimeout");
		MCUndoInitialize();
		MCDeletedObjectsSetup();
		m_host->owner = new Owner;
		MCS_time();
	}

	void TearDown() override
	{
		if (m_other_end != -1)
			close(m_other_end);
		MCSocketsDeleteAll();
		delete m_host->owner;
		MCDeletedObjectsTeardown();
		MCUndoFinalize();
		MCM_socket_closed = m_old_closed;
		MCM_socket_error = m_old_error;
		MCM_socket_timeout = m_old_timeout;
		MCNotifyFinalize();
		MCNetworkFinalizeSettings();
		MCsockets.SetScriptHost(m_old_host);
		delete m_host;
		delete m_system;
		MCFinalize();
	}

	// A socket "a" that is connected to m_other_end. It is in the list, as one that a
	// script has opened
	MCSocket *Connected(void)
	{
		int t_ends[2];
		EXPECT_EQ(0, socketpair(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK, 0, t_ends));
		m_other_end = t_ends[1];
		MCSocket *t_socket = new MCSocket(MCNAME("a"), nullptr, m_host->owner, nullptr, False, t_ends[0], False, False, False);
		t_socket->connected = True;
		EXPECT_TRUE(MCsockets.Add(t_socket));
		return t_socket;
	}

	void OtherEndWrites(const std::string& p_text)
	{
		EXPECT_EQ((ssize_t)p_text.size(), write(m_other_end, p_text.data(), p_text.size()));
	}

	void OtherEndCloses(void)
	{
		close(m_other_end);
		m_other_end = -1;
	}

	// Deals with what has come for a socket: with all of it, as it looks until there is
	// nothing left for a moment
	static void Handle(MCSocket *p_socket)
	{
		for (int i = 0; i < 100 && (p_socket->eventswanted() & kMCSocketEventRead) != 0; i++)
		{
			fd_set t_read;
			FD_ZERO(&t_read);
			FD_SET(p_socket->fd, &t_read);
			// (it can take a moment from one socket of this computer to another)
			struct timeval t_moment = {0, i == 0 ? 500000 : 0};
			if (select(p_socket->fd + 1, &t_read, nullptr, nullptr, &t_moment) <= 0)
				return;
			p_socket->handleevents(kMCSocketEventRead);
		}
	}

	// "read from socket": what it gives
	std::string Read(MCSocket *p_socket, const char *p_until, MCNameRef p_message = nullptr)
	{
		MCExecContext t_context(m_host->owner, nil, nil);
		MCAutoDataRef t_data;
		t_data.Give(MCS_read_socket(p_socket, t_context, 0, p_until, p_message));
		if (*t_data == nil)
			return "(nothing)";
		return std::string((const char *)MCDataGetBytePtr(*t_data), MCDataGetLength(*t_data));
	}

	// "open socket": whether there is one
	bool Open(const char *p_name, MCNameRef p_message = nullptr)
	{
		MCSocket *t_socket = MCS_open_socket(MCNAME(p_name), nullptr, False, m_host->owner, p_message, False, False, kMCEmptyString, nullptr);
		delete t_socket;
		return t_socket != nullptr;
	}

	// "accept connections on port 0": the system chooses the port
	MCSocket *Accept(bool p_datagrams, struct sockaddr_in& r_address)
	{
		MCSocket *t_socket = MCS_accept(0, m_host->owner, MCNAME("came"), p_datagrams, False, False, kMCEmptyString);
		if (t_socket == nullptr)
			return nullptr;
		EXPECT_TRUE(MCsockets.Add(t_socket));
		memset(&r_address, 0, sizeof(r_address));
		r_address.sin_family = AF_INET;
		r_address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		r_address.sin_port = htons(atoi(Host::Text(t_socket->name).c_str()));
		return t_socket;
	}

	// The name that a script knows m_other_end by
	std::string OtherEnd(void)
	{
		struct sockaddr_in t_address;
		socklen_t t_length = sizeof(t_address);
		EXPECT_EQ(0, getsockname(m_other_end, (struct sockaddr *)&t_address, &t_length));
		return "127.0.0.1:" + std::to_string(ntohs(t_address.sin_port));
	}

	// What was asked and told since the last time
	Log Asked(void)
	{
		Log t_log;
		std::swap(t_log, m_host->log);
		return t_log;
	}

	SystemInMemory *m_system = nullptr;
	Host *m_host = nullptr;
	int m_other_end = -1;

private:
	MCScriptHost *m_old_host = nullptr;
	MCNameRef m_old_closed = nullptr, m_old_error = nullptr, m_old_timeout = nullptr;
};

} // namespace

////////////////////////////////////////////////////////////////////////////////
// A command that waits

TEST_F(sockets, a_read_waits_until_there_is_enough)
{
	MCSocket *t_socket = Connected();
	m_host->during = [&]
	{
		OtherEndWrites("on");
		Handle(t_socket);
		m_host->during = [&]
		{
			OtherEndWrites("e\ntwo\n");
			Handle(t_socket);
		};
	};
	EXPECT_EQ("one\n", Read(t_socket, "\n"));
	EXPECT_EQ(Log({"wait 0 s for something", "play", "wait 0.25 s for something"}), Asked());

	// (The engine has its turn all the same)
	EXPECT_EQ("two\n", Read(t_socket, "\n"));
	EXPECT_EQ(Log({"wait 0 s for something"}), Asked());
}

TEST_F(sockets, a_read_is_interrupted)
{
	MCSocket *t_socket = Connected();
	m_host->stop = true;
	EXPECT_EQ("(nothing)", Read(t_socket, "\n"));
	EXPECT_EQ(Log({"wait 0 s for something", "the result is \"interrupted\""}), Asked());
}

TEST_F(sockets, a_read_takes_too_long)
{
	MCSocket *t_socket = Connected();
	EXPECT_EQ("(nothing)", Read(t_socket, "\n"));
	Log t_expected = {"wait 0 s for something"};
	// (more than a second)
	for (int i = 0; i < 5; i++)
		t_expected.insert(t_expected.end(), {"play", "wait 0.25 s for something"});
	t_expected.push_back("the result is \"timeout\"");
	EXPECT_EQ(t_expected, Asked());
}

TEST_F(sockets, a_read_meets_the_end)
{
	MCSocket *t_socket = Connected();
	OtherEndWrites("on");
	OtherEndCloses();
	m_host->during = [&] { Handle(t_socket); };
	EXPECT_EQ("on", Read(t_socket, "\n"));
	EXPECT_EQ("the result is \"eof\"", m_host->log.back());
}

////////////////////////////////////////////////////////////////////////////////
// What scripts are told

TEST_F(sockets, a_read_with_a_message)
{
	MCSocket *t_socket = Connected();
	Read(t_socket, "\n", MCNAME("first"));
	Read(t_socket, "\n", MCNAME("second"));
	EXPECT_EQ(Log({"no result", "no result"}), Asked());

	OtherEndWrites("one\ntwo\n");
	Handle(t_socket);
	EXPECT_EQ(Log({"first a, [one\n]", "second a, [two\n]"}), Asked());

	OtherEndCloses();
	Handle(t_socket);
	EXPECT_EQ(Log({"socketClosed a"}), Asked());
}

TEST_F(sockets, nothing_comes_for_too_long)
{
	MCSocket *t_socket = Connected();
	Read(t_socket, "\n", MCNAME("first"));
	Asked();
	IO_cleansockets(m_system->now + 0.5);
	EXPECT_EQ(Log(), Asked());
	IO_cleansockets(m_system->now + 1.5);
	EXPECT_EQ(Log({"socketTimeout a"}), Asked());
}

TEST_F(sockets, a_datagram)
{
	struct sockaddr_in t_address;
	MCSocket *t_socket = Accept(true, t_address);
	ASSERT_NE(nullptr, t_socket);
	m_other_end = socket(AF_INET, SOCK_DGRAM, 0);
	ASSERT_EQ(5, sendto(m_other_end, "hello", 5, 0, (struct sockaddr *)&t_address, sizeof(t_address)));
	Handle(t_socket);
	EXPECT_EQ(Log({"came " + OtherEnd() + ", [hello], " + Host::Text(t_socket->name)}), Asked());
}

TEST_F(sockets, a_connection)
{
	struct sockaddr_in t_address;
	MCSocket *t_socket = Accept(false, t_address);
	ASSERT_NE(nullptr, t_socket);
	m_other_end = socket(AF_INET, SOCK_STREAM, 0);
	ASSERT_EQ(0, connect(m_other_end, (struct sockaddr *)&t_address, sizeof(t_address)));
	Handle(t_socket);
	EXPECT_EQ(Log({"came " + OtherEnd() + ", " + Host::Text(t_socket->name)}), Asked());
}

////////////////////////////////////////////////////////////////////////////////
// Names

TEST_F(sockets, what_is_no_name)
{
	EXPECT_FALSE(Open(""));
	EXPECT_EQ(Log({"the result is \"can't resolve hostname\""}), Asked());
	m_host->ClearResult();
	EXPECT_FALSE(Open("127.0.0.1:nothing"));
	EXPECT_EQ(Log({"no result", "the result is \"not a valid port\""}), Asked());
	m_host->ClearResult();
	EXPECT_FALSE(Open("127.0.0.1:65536", MCNAME("opened")));
	EXPECT_EQ(Log({"no result", "the result is \"not a valid port\""}), Asked());
}

// A name is asked for in a thread, and the engine goes on
TEST_F(sockets, the_name_of_an_address)
{
	std::function<void(void)> t_look = [&]
	{
		usleep(1000);
		MCNotifyDispatch(false);
		m_host->during = t_look;
	};
	m_host->during = t_look;
	MCAutoStringRef t_name;
	EXPECT_TRUE(MCS_aton(MCSTR("127.0.0.1"), &t_name));
	Log t_asked = Asked();
	ASSERT_FALSE(t_asked.empty());
	EXPECT_EQ("the result is \"\"", t_asked.back());
	t_asked.pop_back();
	EXPECT_FALSE(t_asked.empty());
	EXPECT_EQ(Log(t_asked.size(), "wait 1 s for something"), t_asked);
}

// (The server engine asks for an address itself)
TEST_F(sockets, the_address_of_a_name_with_a_message)
{
	MCAutoListRef t_addresses;
	EXPECT_TRUE(MCS_ntoa(MCSTR("127.0.0.1"), m_host->owner, MCNAME("found"), &t_addresses));
	EXPECT_TRUE(MCListIsEmpty(*t_addresses));
	Log t_asked = Asked();
#if defined(MODE_SERVER)
	EXPECT_EQ(Log({"found 127.0.0.1, 127.0.0.1", "the result is \"\""}), t_asked);
#else
	EXPECT_EQ(Log({"the result is \"\""}), t_asked);
	for (int i = 0; i < 10000 && m_host->log.empty(); i++)
	{
		usleep(1000);
		MCNotifyDispatch(false);
	}
	EXPECT_EQ(Log({"found 127.0.0.1, 127.0.0.1"}), Asked());
#endif
}

////////////////////////////////////////////////////////////////////////////////

#endif
