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

"""Extending a selection of whole lines with Shift (openxtalk.org p=27869):
read from the files without an engine. The two ways of extending with Shift
ready such a selection first, and tools/ci/line_selection_check.py's
verdicts, with made-up lines. The check itself selects with the system's
mouse and keyboard on a built engine in build-linux.yml.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import sys
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import line_selection_check as lsc  # noqa: E402

FIELDF = os.path.join(REPO, 'engine', 'src', 'fieldf.cpp')
WORKFLOWS = os.path.join(REPO, '.github', 'workflows')


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


class Engine(unittest.TestCase):
    def body(self, name):
        return re.search(r'\nvoid OXTField::%s\([^\n]*\)\n\{(.*?)\n\}' % name, read(FIELDF), re.S).group(1)

    def test_shift_readies_a_selection_of_lines_before_it_extends(self):
        for name in ('startselection', 'fmove'):
            with self.subTest(name):
                body = self.body(name)
                self.assertLess(body.index('readylineextend('), body.index('extend = True;'))
        # it does nothing while the state says that a selection is being made
        fmove = self.body('fmove')
        self.assertLess(fmove.index('readylineextend('), fmove.index('state |= CS_SELECTING;'))


class CheckVerdicts(unittest.TestCase):
    def test_the_same_selected_and_copied(self):
        self.assertTrue(lsc.verdict('a', 'one\ntwo\n', 'COPY one%0D%0Atwo%0D%0A one%0D%0Atwo%0D%0A')[0])
        self.assertTrue(lsc.verdict('a', 'one two', 'COPY one+two one+two')[0])

    def test_an_empty_line_copied_fails(self):
        # as up to 0.2.9
        ok, _, detail = lsc.verdict('a', 'one\ntwo\n', 'COPY one%0D%0Atwo%0D%0A one%0D%0A%0D%0A')
        self.assertFalse(ok)
        self.assertIn('copied', detail)

    def test_another_selection_fails(self):
        ok, _, detail = lsc.verdict('a', 'one\ntwo\n', 'COPY two two')
        self.assertFalse(ok)
        self.assertIn("not 'one\\ntwo\\n'", detail)

    def test_nothing_selected_leaves_the_clipboard(self):
        self.assertTrue(lsc.verdict('a', '', 'COPY  %28as+before%29')[0])
        self.assertFalse(lsc.verdict('a', '', 'COPY  ')[0])

    def test_any_selection(self):
        self.assertTrue(lsc.verdict('a', None, 'COPY s+is s+is')[0])
        self.assertFalse(lsc.verdict('a', None, 'COPY s+is s')[0])
        self.assertFalse(lsc.verdict('a', None, 'COPY  %28as+before%29')[0])

    def test_no_line_fails(self):
        self.assertFalse(lsc.verdict('a', 'one', None)[0])

    def test_the_script_and_the_check_agree(self):
        script = read(lsc.SCRIPT)
        self.assertIn('repeat with tLine = 1 to %d\n' % len(lsc.LINES), script)
        self.assertIn('"%s"' % lsc.BEFORE, script)
        self.assertIn('to %d,%d,' % (100, lsc.TOP), script)
        self.assertIn('set the textHeight of field "Lines" to %d\n' % lsc.LINE_HEIGHT, script)

    def test_runs_in_the_linux_build(self):
        self.assertIn('python3 tools/ci/line_selection_check.py --engine',
                      read(os.path.join(WORKFLOWS, 'build-linux.yml')))


if __name__ == '__main__':
    unittest.main()
