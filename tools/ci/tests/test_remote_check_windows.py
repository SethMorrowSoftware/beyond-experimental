#!/usr/bin/env python3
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

"""tools/ci/remote_check.py counts tries against limits that the server
keeps in windows of the clock. A run of tries that crosses the end of a
window is counted in two halves and never reaches its limit, so the
check waits for the next window when too little of this one is left.
On 2026-12-24 it did not wait long enough on a slow Mac runner: the
tries were counted in windows of ten minutes and only the five-minute
ends were kept clear of, with 30 seconds of room.

  python3 -m unittest discover -s tools/ci/tests
"""

import inspect
import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
sys.path.insert(0, os.path.join(REPO, 'tools', 'remote'))
sys.path.insert(0, os.path.join(REPO, 'tools', 'ci'))
import remote_check  # noqa: E402


class WindowWait(unittest.TestCase):

    def test_no_wait_with_room_left(self):
        self.assertEqual(remote_check.window_wait(1200, 600, 150), 0)
        self.assertEqual(remote_check.window_wait(1200 + 450, 600, 150), 0)

    def test_waits_into_the_next_window_without_room(self):
        self.assertEqual(remote_check.window_wait(1200 + 451, 600, 150), 150)
        self.assertEqual(remote_check.window_wait(1200 + 599.5, 600, 150), 1.5)

    def test_the_wait_ends_inside_the_next_window(self):
        for now in (451, 500, 599, 599.99):
            wait = remote_check.window_wait(now, 600, 150)
            self.assertEqual((now + wait) // 600, 1, now)
            self.assertEqual(remote_check.window_wait(now + wait, 600, 150), 0, now)

    def test_the_run_of_2026_12_24_would_have_waited(self):
        # the sign-ins began 37 seconds before a ten-minute end; the
        # old guard kept clear of the last 30 seconds only
        self.assertGreater(remote_check.window_wait(600 - 37, 600, 150), 0)


class TheChecksUseIt(unittest.TestCase):

    def test_the_limits_check_writes_no_guard_out_by_hand(self):
        source = inspect.getsource(remote_check.check_limits)
        self.assertEqual(re.findall(r'if time\.time\(\) % \d+ > \d+', source), [])

    def test_the_tries_page_is_guarded_by_its_own_window(self):
        # tries.lc counts in windows of 600 seconds: its tries must be
        # kept clear of that end, with room for a slow runner
        source = inspect.getsource(remote_check.check_limits)
        before = source[:source.index("'tries.lc'")]
        guard = re.findall(r'clear_of_window_end\((\d+), (\d+)\)', before)
        self.assertEqual(len(guard), 1, guard)
        self.assertEqual(guard[0][0], '600')
        self.assertGreaterEqual(int(guard[0][1]), 120)
        self.assertIn('remoteLimit "signIn", 5, 600', source)


if __name__ == '__main__':
    unittest.main()
