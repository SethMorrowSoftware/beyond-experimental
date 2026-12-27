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

"""tools/ci/backdrop_quit_check.py: what it makes of what a window manager
hears when an app with a backdrop quits, with made-up events. The check itself
runs the engine in build-linux.yml.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import sys
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import backdrop_quit_check as bqc  # noqa: E402

GOOD = ['FREE', 'ASKED', 'STILL THERE', 'GONE']


def wrong(backdrop, manager, heard, seconds=0.2, code=0):
    """What is not as it should be, without the case's name"""
    return [what.split(': ')[1] for ok, what, _ in bqc.verdicts(backdrop, manager, heard, seconds, code) if not ok]


class Verdicts(unittest.TestCase):
    def test_an_app_that_waits(self):
        for backdrop in ('shown', 'taken away'):
            self.assertEqual(wrong(backdrop, 'slow', GOOD), [])

    def test_an_app_that_does_not_wait(self):
        early = ['the window of its group is there until that is seen to']
        # 0.2.10
        self.assertEqual(wrong('shown', 'slow', ['FREE', 'GONE']), early)
        # it asks and does not wait for the answer
        self.assertEqual(wrong('shown', 'slow', ['FREE', 'ASKED', 'TOO LATE', 'GONE']), early)
        # it asks before the stack is free, so the answer is about nothing
        self.assertEqual(wrong('taken away', 'slow', ['ASKED', 'STILL THERE', 'FREE', 'GONE']), early)

    def test_nothing_is_asked_without_a_backdrop(self):
        self.assertEqual(wrong('', 'slow', ['GONE']), [])
        self.assertEqual(wrong('', 'slow', ['ASKED', 'STILL THERE', 'GONE']), ['nothing is asked'])

    def test_window_managers_that_do_not_answer(self):
        self.assertEqual(wrong('shown', 'silent', ['FREE', 'ASKED', 'GONE'], 0.4), [])
        self.assertEqual(wrong('shown', 'silent', ['FREE', 'ASKED', 'GONE'], 9), ['the app does not wait for ever'])
        self.assertEqual(wrong('shown', 'old', ['FREE', 'GONE']), [])
        self.assertEqual(wrong('shown', 'old', ['FREE', 'ASKED', 'GONE']), ['nothing is asked'])

    def test_an_app_that_stays_or_crashes(self):
        self.assertEqual(wrong('', 'slow', []), ['its windows go'])
        self.assertEqual(wrong('', 'slow', ['GONE'], code=-11), ['the app quits'])
        self.assertEqual(wrong('shown', 'old', ['GONE']), ['the stack belongs to nobody any more'])

    def test_every_kind_is_tried(self):
        self.assertEqual({manager for _, manager in bqc.CASES}, {'slow', 'silent', 'old'})
        self.assertEqual({backdrop for backdrop, manager in bqc.CASES if manager == 'slow'}, {'shown', 'taken away', ''})

    def test_runs_in_the_linux_build(self):
        with open(os.path.join(REPO, '.github', 'workflows', 'build-linux.yml'), encoding='utf-8') as f:
            self.assertIn('python3 tools/ci/backdrop_quit_check.py --engine', f.read())


if __name__ == '__main__':
    unittest.main()
