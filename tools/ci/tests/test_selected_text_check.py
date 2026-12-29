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

"""tools/ci/selected_text_check.py: its script writes where the check looks,
and the workflow runs it (forum p28020: the selected part of text with a
backgroundColor of its own was drawn on that, not on the selection's colour).

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.dirname(HERE))

import selected_text_check as stc  # noqa: E402


class ScriptTest(unittest.TestCase):
    def test_the_script_writes_where_the_check_looks(self):
        with open(stc.SCRIPT, encoding='utf-8') as f:
            script = f.read()
        with open(stc.__file__, encoding='utf-8') as f:
            self.assertIn("'OXT_ST_OUT'", f.read())
        self.assertIn('$OXT_ST_OUT', script)
        self.assertIn('"DONE"', script)


class WorkflowTest(unittest.TestCase):
    def test_workflow_runs_the_check(self):
        with open(os.path.join(ROOT, '.github/workflows/build-linux.yml'), encoding='utf-8') as f:
            self.assertIn('tools/ci/selected_text_check.py', f.read())


if __name__ == '__main__':
    unittest.main()
