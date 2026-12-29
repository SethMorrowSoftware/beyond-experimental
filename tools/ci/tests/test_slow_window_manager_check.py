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

"""tools/ci/slow_window_manager_check.py: how it judges what the stacks saw,
and that the workflow runs it (forum p27997: a stack took its window's old
rect back as it opened when the window manager answered late).

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.dirname(HERE))

import slow_window_manager_check as swm  # noqa: E402

GOOD = {(mode, asked): list(saw) for mode in swm.MODES for asked, saw in swm.EXPECTED.items()}


def failed(seen):
    return [what for ok, what, _ in swm.judge(seen) if not ok]


class JudgeTest(unittest.TestCase):
    def test_what_was_asked_for_passes(self):
        self.assertEqual(failed(GOOD), [])

    def test_the_old_place_or_size_fails(self):
        # what the engine did before, in 0.2.10
        before = dict(GOOD)
        before['palette', 'a size'] = ['resize 112x300', 'resize 84x300', 'open 200,150,284,450', 'resize 112x300',
                                       'later 200,150,312,450']
        self.assertEqual(len(failed(before)), 1)
        self.assertIn('a palette stack that asks for a size', failed(before)[0])

    def test_a_missing_stack_or_an_error_fails(self):
        seen = dict(GOOD)
        del seen['modeless', 'both']
        self.assertEqual(len(failed(seen)), 1)
        self.assertEqual(len(failed(dict(GOOD, error=['ERROR x']))), 1)

    def test_the_lines_of_the_script(self):
        text = 'STACK palette a size\nresize 112x300\nopen 1,2,3,4\nSTACK modeless both\nlater 1,2,3,4\n'
        want = {('palette', 'a size'): ['resize 112x300', 'open 1,2,3,4'], ('modeless', 'both'): ['later 1,2,3,4']}
        self.assertEqual(swm.parse(text + 'DONE\n'), want)
        self.assertIn('error', swm.parse(text))
        self.assertEqual(swm.parse('')['error'], ['the engine wrote nothing'])

    def test_the_script_asks_for_the_same(self):
        with open(swm.SCRIPT, encoding='utf-8') as f:
            script = f.read()
        self.assertIn('in "%s"' % ','.join(swm.EXPECTED), script)
        self.assertIn('in "%s"' % ','.join(swm.MODES), script)


class WorkflowTest(unittest.TestCase):
    def test_workflow_runs_the_check(self):
        with open(os.path.join(ROOT, '.github/workflows/build-linux.yml'), encoding='utf-8') as f:
            self.assertIn('tools/ci/slow_window_manager_check.py', f.read())


if __name__ == '__main__':
    unittest.main()
