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

"""tools/ci/hidden_card_check.py: how it judges the script's lines, and that
the workflow runs it (forum p27994: a stack that changed its card while it was
hidden was drawn with the numbers of another frame's layers).

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.dirname(HERE))

import hidden_card_check as hcc  # noqa: E402


class JudgeTest(unittest.TestCase):
    def test_a_whole_run_passes(self):
        self.assertEqual(hcc.judge(['PASS a', 'PASS b', 'DONE'], 'the engine ended with 0'), ['PASS a', 'PASS b'])

    def test_a_fail_stays(self):
        self.assertEqual(hcc.judge(['PASS a', 'FAIL b', 'DONE'], ''), ['PASS a', 'FAIL b'])

    def test_a_crash_fails(self):
        out = hcc.judge([], 'the engine ended with -6')
        self.assertEqual(out, ['FAIL the script ran to its end: the engine ended with -6'])


class ScriptTest(unittest.TestCase):
    def test_the_script_writes_where_the_check_looks(self):
        with open(hcc.SCRIPT, encoding='utf-8') as f:
            script = f.read()
        self.assertIn('$OXT_HC_OUT', script)
        self.assertIn('"DONE"', script)


class WorkflowTest(unittest.TestCase):
    def test_workflow_runs_the_check(self):
        with open(os.path.join(ROOT, '.github/workflows/build-linux.yml'), encoding='utf-8') as f:
            self.assertIn('tools/ci/hidden_card_check.py', f.read())


if __name__ == '__main__':
    unittest.main()
