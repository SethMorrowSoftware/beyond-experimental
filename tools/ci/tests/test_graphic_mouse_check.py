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

"""The verdicts of tools/ci/graphic_mouse_check.py, with made-up lines, that its
script has each of its cases, and that the Linux builds run it. The check itself
draws shapes with the system's mouse and a built engine there.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import sys
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import graphic_mouse_check as gmc  # noqa: E402

WORKFLOWS = os.path.join(REPO, '.github', 'workflows')


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


class Verdicts(unittest.TestCase):
    def test_every_case_as_wanted(self):
        for case, lines in gmc.CASES.items():
            with self.subTest(case):
                self.assertTrue(gmc.judge(case, '\n'.join(lines + ['DONE']) + '\n', 0)[0])

    def test_another_line_fails(self):
        ok, what, detail = gmc.judge('draw-deleted', 'POINTER held\nPOINTER held\nDONE\n', 0)
        self.assertEqual((ok, what), (False, 'draw-deleted'))
        self.assertIn("['POINTER held', 'POINTER held', 'DONE']", detail)

    def test_an_engine_that_ended_early_fails(self):
        self.assertFalse(gmc.judge('edit-none', '', 255)[0])
        self.assertFalse(gmc.judge('edit-none', 'POINTS \nDONE\n', -11)[0])
        self.assertFalse(gmc.judge('edit-none', 'POINTS \n', 'none after a minute')[0])


class ScriptAgrees(unittest.TestCase):
    def test_cases(self):
        text = read(gmc.SCRIPT)
        known = set(re.findall(r'pHow is "([\w-]+)"', text))
        for case in gmc.CASES:
            kind, _, how = case.partition('-')
            with self.subTest(case):
                if how:
                    self.assertIn('pCase begins with "%s-"' % kind, text)
                    # (the usual one is what is left when no other is asked for)
                    self.assertTrue(how in known or how == 'usual', how)
                else:
                    self.assertIn('pCase is "%s"' % case, text)
        self.assertEqual({c.partition('-')[2] for c in gmc.CASES} - {'', 'usual'}, known)


class Workflows(unittest.TestCase):
    """The Linux builds, with GTK 2 and with GTK 3, run the check; it is none of the
    others' business."""

    def test_linux(self):
        for name in ('build-linux.yml', 'linux-gtk3.yml'):
            with self.subTest(name):
                self.assertIn('tools/ci/graphic_mouse_check.py --engine', read(os.path.join(WORKFLOWS, name)))

    def test_the_others(self):
        for name in ('build-windows.yml', 'build-macos.yml'):
            with self.subTest(name):
                text = read(os.path.join(WORKFLOWS, name))
                self.assertIn("- 'tools/ci/graphic_mouse_check.py'", text)
                self.assertIn("- 'tools/ci/graphic-mouse-check.livecodescript'", text)


if __name__ == '__main__':
    unittest.main()
