# Copyright (C) 2026 OXT-Beyond contributors.
#
# This file is part of OXT-Beyond.
#
# OXT-Beyond is free software; you can redistribute it and/or modify it under
# the terms of the GNU General Public License v3 as published by the Free
# Software Foundation.
#
# OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
# WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
# FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
# details.
#
# You should have received a copy of the GNU General Public License
# along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

"""The engine tests that need the internet skip themselves where
tools/ci/run_engine_tests.py found none: the runner asks the operating
system, within a time limit, and passes its answer to the engines it starts
in OXT_TEST_NO_INTERNET, which tests/_testlib.livecodescript reads
("internet"). Every test that reaches livecode.com or google.com asks for
it first.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import socket
import sys
import threading
import time
import unittest
from unittest import mock

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import run_engine_tests  # noqa: E402

NETWORK = os.path.join(REPO, 'tests', 'lcs', 'core', 'network', 'network.livecodescript')
EXT_URLS = os.path.join(REPO, 'tests', 'lcs', 'ext', 'ext-urls.livecodescript')
TESTLIB = os.path.join(REPO, 'tests', '_testlib.livecodescript')
NEEDS_IT = 'TestSkipIfNot "internet"'


def read(path):
    with open(path, encoding='utf-8-sig') as f:
        return f.read()


def test_handlers(text):
    """{name: body} of the "on Test..." handlers of a script, without the
    lines that are comments."""
    handlers = {}
    for m in re.finditer(r'^on (Test\w+)[^\n]*\n(.*?)^end \1\b', text, re.M | re.S):
        handlers[m.group(1)] = '\n'.join(x for x in m.group(2).split('\n')
                                         if not x.strip().startswith(('--', '//', '#')))
    return handlers


class Probe(unittest.TestCase):
    def test_a_server_that_answers_is_reached(self):
        server = socket.socket()
        try:
            server.bind(('127.0.0.1', 0))
            server.listen(1)
            self.assertTrue(run_engine_tests.internet_reachable(server.getsockname(), timeout=10))
        finally:
            server.close()

    def test_a_port_nothing_listens_on_is_not(self):
        server = socket.socket()
        server.bind(('127.0.0.1', 0))
        address = server.getsockname()
        server.close()
        self.assertFalse(run_engine_tests.internet_reachable(address, timeout=10))

    def test_a_name_that_is_not_in_dns_is_not(self):
        # .invalid is never a name in DNS (RFC 2606)
        self.assertFalse(run_engine_tests.internet_reachable(('oxt-beyond.invalid', 80), timeout=10))

    def test_a_lookup_that_never_answers_does_not_hold_the_run(self):
        release = threading.Event()

        def never_answers(address, timeout=None):
            release.wait(30)
            raise OSError('no answer')

        started = time.monotonic()
        try:
            with mock.patch.object(run_engine_tests.socket, 'create_connection', never_answers):
                self.assertFalse(run_engine_tests.internet_reachable(('livecode.com', 80), timeout=0.5))
        finally:
            release.set()
        self.assertLess(time.monotonic() - started, 5)

    def test_it_tries_the_host_the_tests_use(self):
        self.assertEqual(run_engine_tests.INTERNET_PROBE, ('livecode.com', 80))
        self.assertIn('"www.livecode.com:80|"', read(NETWORK))


class Decision(unittest.TestCase):
    def test_none_reached_makes_it_1(self):
        env = {}
        self.assertFalse(run_engine_tests.decide_internet(env, lambda: False))
        self.assertEqual(env, {'OXT_TEST_NO_INTERNET': '1'})

    def test_reached_makes_it_0(self):
        env = {}
        self.assertTrue(run_engine_tests.decide_internet(env, lambda: True))
        self.assertEqual(env, {'OXT_TEST_NO_INTERNET': '0'})

    def test_a_value_set_beforehand_is_kept_and_nothing_is_tried(self):
        for value, runs in (('1', False), ('0', True), ('yes', True)):
            env = {'OXT_TEST_NO_INTERNET': value}
            self.assertEqual(run_engine_tests.decide_internet(env, self.fail), runs, value)
            self.assertEqual(env, {'OXT_TEST_NO_INTERNET': value})

    def test_an_empty_value_is_not_set(self):
        env = {'OXT_TEST_NO_INTERNET': ''}
        self.assertFalse(run_engine_tests.decide_internet(env, lambda: False))
        self.assertEqual(env, {'OXT_TEST_NO_INTERNET': '1'})

    def test_the_engines_inherit_it(self):
        with mock.patch.dict(os.environ, {'OXT_TEST_NO_INTERNET': '1'}):
            self.assertEqual(run_engine_tests.child_env()['OXT_TEST_NO_INTERNET'], '1')

    def test_the_runner_decides_before_it_starts_an_engine(self):
        source = read(os.path.join(CI, 'run_engine_tests.py'))
        main = source[source.index('\ndef main('):]
        self.assertLess(main.index('decide_internet(os.environ)'), main.index('compile_test_modules('))


class Tests(unittest.TestCase):
    def test_the_library_reads_the_runners_variable(self):
        self.assertEqual(run_engine_tests.NO_INTERNET, 'OXT_TEST_NO_INTERNET')
        self.assertRegex(read(TESTLIB), r'case "internet"\n\s+return \$OXT_TEST_NO_INTERNET is not "1"\n')

    def test_every_network_test_that_reaches_an_outside_host_asks_for_the_internet_first(self):
        reaching = {}
        for name, body in test_handlers(read(NETWORK)).items():
            hosts = [m.start() for m in re.finditer(r'livecode\.com|google\.com', body)]
            if hosts:
                reaching[name] = body
                self.assertIn(NEEDS_IT, body, name)
                self.assertLess(body.index(NEEDS_IT), min(hosts), name)
        # the scan found what it is about (a pattern that matched nothing
        # would pass every file)
        self.assertEqual(sorted(reaching), sorted([
            'TestNetwork4', 'TestNetwork13', 'TestPeerAddress', 'TestPeerAddressIsEmptyOnMobile',
            'TestOpenSocketFrom', 'TestOpenSocketFromMultipleHostsSamePort',
            'TestOpenSocketFromSameHostDifferentPort', 'TestOpenSocketFromWithAddress',
            'TestOpenSocketFromWithAddressAndPort', 'TestOpenSocketFromMultipleHostsSameAddress',
            'TestOpenSocketFromSameHostDifferentAddress']))

    def test_the_tests_that_need_no_outside_host_still_run_offline(self):
        handlers = test_handlers(read(NETWORK))
        for name in ('TestNetworkDNSServers', 'TestNetworkDNSServersAnswers', 'TestOpenSocketFromWithLSOF',
                     'TestOpenSocketFromWithAddressUsingLocalServer', 'TestAcceptConnectionsInEphemeralPortRange',
                     'TestHostAddressToNameWithNoHost', 'TestOpenSocketWithNoHost'):
            self.assertIn(name, handlers)
            self.assertNotIn(NEEDS_IT, handlers[name], name)

    def test_the_download_url_tests_ask_for_the_internet_first(self):
        handlers = test_handlers(read(EXT_URLS))
        for name in ('TestMergExtURL', 'TestTSNetURL'):
            self.assertTrue(handlers[name].lstrip().startswith(NEEDS_IT), name)

    def test_the_requirement_has_its_own_test(self):
        handlers = test_handlers(read(NETWORK))
        body = handlers['TestInternetRequirementFollowsTheRunner']
        for value in ('"1"', '"0"', 'empty'):
            self.assertIn('__InternetRequirementWith(%s)' % value, body)
        self.assertIn('"SKIP test requires internet"', body)


if __name__ == '__main__':
    unittest.main()
