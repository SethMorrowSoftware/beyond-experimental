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

#ifdef _SERVER

#include "gtest/gtest.h"

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "osspec.h"

#include "srvcgi.h"
#include "srvoutput.h"
#include "srvsession.h"

// The headers and cookies that the server engine keeps until it sends them (srvoutput.cpp). What
// a browser gets of them, and of the text, is in tools/ci/server_check.py.

// The headers and cookies of this process: other tests may have put some
struct ServerOutput : public ::testing::Test
{
	uint32_t m_headers = 0;
	uint32_t m_cookies = 0;

	void SetUp() override
	{
		ASSERT_TRUE(OXTInitialize());
		m_headers = OXTServerGetHeaderCount();
		m_cookies = OXTServerGetCookieCount();
	}

	void TearDown() override
	{
		OXTFinalize();
	}
};

TEST_F(ServerOutput, HeaderTakesThePlaceOfTheLastOneWithItsName)
{
	OXTServerPutHeader(OXTSTR("X-Test-One: a"), false);
	OXTServerPutHeader(OXTSTR("X-Test-Two: b"), false);
	ASSERT_EQ(m_headers + 2, OXTServerGetHeaderCount());

	OXTServerPutHeader(OXTSTR("x-test-one: c"), false);
	ASSERT_EQ(m_headers + 2, OXTServerGetHeaderCount());
	EXPECT_STREQ("x-test-one: c", OXTServerGetHeader(m_headers));
	EXPECT_STREQ("X-Test-Two: b", OXTServerGetHeader(m_headers + 1));

	OXTServerPutHeader(OXTSTR("X-Test-One: d"), true);
	ASSERT_EQ(m_headers + 3, OXTServerGetHeaderCount());
	EXPECT_STREQ("X-Test-One: d", OXTServerGetHeader(m_headers + 2));

	// The last one, not the first
	OXTServerPutHeader(OXTSTR("X-Test-One: e"), false);
	ASSERT_EQ(m_headers + 3, OXTServerGetHeaderCount());
	EXPECT_STREQ("x-test-one: c", OXTServerGetHeader(m_headers));
	EXPECT_STREQ("X-Test-One: e", OXTServerGetHeader(m_headers + 2));

	OXTServerPutHeader(OXTSTR("no colon"), true);
	EXPECT_EQ(m_headers + 3, OXTServerGetHeaderCount());
}

TEST_F(ServerOutput, CookieKeepsWhatItWasPutWith)
{
	ASSERT_TRUE(OXTServerSetCookie(OXTSTR("test1"), OXTSTR("a b"), 77, OXTSTR("/p"), OXTSTR("example.org"), true, false));
	ASSERT_TRUE(OXTServerSetCookie(OXTSTR("test2"), OXTSTR("c"), 0, kOXTEmptyString, kOXTEmptyString, false, true));
	ASSERT_EQ(m_cookies + 2, OXTServerGetCookieCount());

	const OXTServerCookie& t_one = OXTServerGetCookie(m_cookies);
	EXPECT_STREQ("test1", t_one . name);
	EXPECT_STREQ("a+b", t_one . value);
	EXPECT_STREQ("/p", t_one . path);
	EXPECT_STREQ("example.org", t_one . domain);
	EXPECT_EQ(77u, t_one . expires);
	EXPECT_TRUE(t_one . secure);
	EXPECT_FALSE(t_one . http_only);
	EXPECT_EQ(intenum_t(kOXTServerCookieSameSiteNone), t_one . same_site);

	const OXTServerCookie& t_two = OXTServerGetCookie(m_cookies + 1);
	EXPECT_STREQ("test2", t_two . name);
	EXPECT_STREQ("", t_two . path);
	EXPECT_FALSE(t_two . secure);
	EXPECT_TRUE(t_two . http_only);
}

TEST_F(ServerOutput, SessionCookieIsLiveCodesUntilAScriptSaysOtherwise)
{
	EXPECT_FALSE(OXTServerGetSessionSettings() . cookie_secure);
	EXPECT_EQ(intenum_t(kOXTServerCookieSameSiteNone), OXTServerGetSessionSettings() . cookie_same_site);
	EXPECT_FALSE(OXTServerGetSessionSettings() . strict_mode);

	ASSERT_TRUE(OXTServerSetSessionCookie(OXTSTR("testsession"), OXTSTR("id"), 0));
	ASSERT_EQ(m_cookies + 1, OXTServerGetCookieCount());
	const OXTServerCookie& t_cookie = OXTServerGetCookie(m_cookies);
	EXPECT_STREQ("testsession", t_cookie . name);
	EXPECT_FALSE(t_cookie . secure);
	EXPECT_TRUE(t_cookie . http_only);
	EXPECT_EQ(intenum_t(kOXTServerCookieSameSiteNone), t_cookie . same_site);
}

// An engine that no web server started
TEST_F(ServerOutput, NoDocumentRootWithoutARequest)
{
	EXPECT_EQ(nullptr, cgi_get_document_root());
}

#endif
