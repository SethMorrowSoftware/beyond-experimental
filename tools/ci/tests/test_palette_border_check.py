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

"""tools/ci/palette_border_check.py: how it reads the script's lines, that
the script and the check agree on the windows, and the engine's fix the
check was written for (forum p27847: under labwc on a Raspberry Pi the
Property Inspector had no title bar): a palette asks for its border.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.dirname(HERE))

import palette_border_check as pbc  # noqa: E402


def read(path):
    with open(os.path.join(ROOT, path), encoding='utf-8') as f:
        return f.read()


class JudgeTest(unittest.TestCase):
    def lines(self, **got):
        return ['HINTS %s %d' % (case, got.get(case, want)) for case, want in pbc.EXPECTED.items()] + ['DONE']

    def test_all_as_expected_passes(self):
        self.assertTrue(all(ok for ok, _, _ in pbc.judge(self.lines())))

    def test_palette_without_border_fails(self):
        # 0.2.9 and OXTB7 7.4.5: the Inspector's case asked for 92, no border
        results = pbc.judge(self.lines(**{'resizable-palette': 92}))
        failed = [what for ok, what, _ in results if not ok]
        self.assertEqual(failed, ['resizable-palette asks for decorations 94'])

    def test_unfinished_or_error_fails(self):
        self.assertFalse(pbc.judge(self.lines()[:-1])[0][0])
        self.assertFalse(pbc.judge(['ERROR x'] + self.lines())[0][0])
        self.assertFalse(pbc.judge([])[0][0])


class AgreementTest(unittest.TestCase):
    def test_script_opens_every_case_the_check_judges(self):
        script = read('tools/ci/palette-border-check.livecodescript')
        cases = re.findall(r'^\s*pbcCase "([a-z-]+)"', script, re.M)
        self.assertEqual(sorted(cases), sorted(pbc.EXPECTED))

    def test_workflow_runs_the_check(self):
        self.assertIn('tools/ci/palette_border_check.py', read('.github/workflows/build-linux.yml'))

    def test_engine_gives_a_palette_its_border(self):
        src = read('engine/src/lnx-window.cpp')
        self.assertRegex(src, r'case WM_PALETTE:\s*\n(\s*//[^\n]*\n)*'
                              r'\s*t_style\.decorations \|= GDK_DECOR_MENU \| GDK_DECOR_BORDER;')


if __name__ == '__main__':
    unittest.main()
