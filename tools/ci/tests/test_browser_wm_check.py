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

"""Which suspends the browser window manager check (tools/ci/browser_wm_check.py)
takes for a fault: every one but those that come as a stack closes, which the
window manager makes (see its step 2).

    python3 -m unittest test_browser_wm_check     (in tools/ci/tests)
"""

import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
CI = os.path.dirname(HERE)
sys.path.insert(0, CI)
import browser_wm_check as check  # noqa: E402

RUN = ['READY 1', 'PAGE WMCheckA xyz', 'FIELD 1 abcdef', 'CLOSE WMCheckA', 'CLOSED WMCheckA', 'READY 2', 'READY 3',
       'FIELD 3 ghi', 'READY 4', 'DONE']
PAIR = ['EVENT suspend: WMCheckA ', 'EVENT resume: WMCheckA ']


def with_pair_after(line):
    i = RUN.index(line) + 1
    return RUN[:i] + PAIR + RUN[i:]


class TheSuspends(unittest.TestCase):

    def test_a_run_without_one(self):
        self.assertEqual(check.suspends(RUN), [])

    def test_one_that_comes_as_the_stack_closes_does_not_count(self):
        self.assertEqual(check.suspends(with_pair_after('CLOSE WMCheckA')), [])

    def test_every_other_one_counts(self):
        for line in RUN:
            if line not in ('CLOSE WMCheckA', 'DONE'):
                with self.subTest(after=line):
                    lines = with_pair_after(line)
                    self.assertEqual(check.suspends(lines), [RUN.index(line) + 1])
                    self.assertIn('>> EVENT suspend', check.around(lines, RUN.index(line) + 1))

    def test_the_script_marks_each_close(self):
        with open(check.SCRIPT, encoding='utf-8') as f:
            lines = [v.strip() for v in f]
        closes = [i for i, v in enumerate(lines) if v.startswith('close stack ')]
        self.assertTrue(closes)
        for i in closes:
            name = lines[i].split('"')[1]
            self.assertEqual(lines[i - 1], 'logLine "CLOSE %s"' % name)
            self.assertEqual(lines[i + 1:i + 3], ['wait 1 second with messages', 'logLine "CLOSED %s"' % name])


if __name__ == '__main__':
    unittest.main()
