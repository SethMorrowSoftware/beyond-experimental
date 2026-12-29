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

"""tools/ci/palette_above_check.py: how it judges what it saw, and that the
workflow runs it (forum p27887: under labwc on a Raspberry Pi the Property
Inspector went behind the stack that was clicked).

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.dirname(HERE))

import palette_above_check as pac  # noqa: E402


class JudgeTest(unittest.TestCase):
    def test_as_expected_passes(self):
        for expected in (pac.LABWC, pac.LATE, pac.KWIN, pac.OTHER):
            self.assertTrue(all(ok for ok, _, _ in pac.judge('x', dict(expected), expected)))

    def test_0_2_9_fails_under_labwc_only(self):
        # A palette did not follow the stack, whatever the window manager
        failed = [what for ok, what, _ in pac.judge('x', dict(pac.OTHER), pac.LABWC) if not ok]
        self.assertTrue(any('A clicked' in what for what in failed))
        self.assertTrue(any('B clicked' in what for what in failed))
        self.assertTrue(all(ok for ok, _, _ in pac.judge('x', dict(pac.OTHER), pac.OTHER)))

    def test_the_newest_stacks_palettes_fail_under_kde(self):
        # They were not the stack's in use there either, and went to a hidden stack
        failed = [what for ok, what, _ in pac.judge('x', dict(pac.OTHER), pac.KWIN) if not ok]
        self.assertTrue(any('A clicked' in what for what in failed))
        self.assertTrue(any('a hidden stack made' in what for what in failed))

    def test_a_stack_without_the_backdrop_fails(self):
        seen = dict(pac.OTHER, **{pac.AGAIN: 'none'})
        failed = [what for ok, what, _ in pac.judge('x', seen, pac.OTHER) if not ok]
        self.assertEqual(failed, ['x, %s: it belongs to the backdrop' % pac.AGAIN])

    def test_not_raised_again_fails(self):
        seen = dict(pac.LABWC, **{'B clicked': ('B', [])})
        failed = [what for ok, what, _ in pac.judge('x', seen, pac.LABWC) if not ok]
        self.assertEqual(len(failed), 1)
        self.assertIn('B clicked', failed[0])

    def test_missing_step_or_error_fails(self):
        seen = dict(pac.LABWC)
        del seen['A clicked']
        self.assertFalse(all(ok for ok, _, _ in pac.judge('x', seen, pac.LABWC)))
        self.assertFalse(pac.judge('x', {'error': 'ERROR x'}, pac.LABWC)[0][0])


class WorkflowTest(unittest.TestCase):
    def test_workflow_runs_the_check(self):
        with open(os.path.join(ROOT, '.github/workflows/build-linux.yml'), encoding='utf-8') as f:
            self.assertIn('tools/ci/palette_above_check.py', f.read())


if __name__ == '__main__':
    unittest.main()
