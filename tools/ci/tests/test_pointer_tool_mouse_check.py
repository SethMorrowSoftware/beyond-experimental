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

"""The verdicts of tools/ci/pointer_tool_mouse_check.py, with made-up lines, that its
script knows each word of its cases, and that the Linux builds run it. The check itself
drags objects with the system's mouse and a built engine there.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import sys
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import pointer_tool_mouse_check as ptmc  # noqa: E402

WORKFLOWS = os.path.join(REPO, '.github', 'workflows')


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


class Verdicts(unittest.TestCase):
    def test_every_case_as_wanted(self):
        for case in ptmc.CASES:
            with self.subTest(case):
                self.assertTrue(ptmc.judge(case, '\n'.join(ptmc.wanted(case)) + '\n', 0)[0])

    def test_the_lines_of_a_case(self):
        self.assertEqual(ptmc.wanted('size'), [
            'MESSAGES mouseDown Button,resizeControl Button,mouseUp Button', 'CHANGED Button 40,40,140,100',
            'SELECTED Button', 'THEN ', 'DONE'])

    def test_an_object_that_goes_on_with_the_pointer_fails(self):
        lines = ptmc.wanted('copy newButton released')
        lines[3] = 'THEN Button 46,46,126,86'
        ok, what, detail = ptmc.judge('copy newButton released', '\n'.join(lines) + '\n', 0)
        self.assertEqual((ok, what), (False, 'copy newButton released'))
        self.assertIn("'THEN Button 46,46,126,86'", detail)

    def test_an_engine_that_ended_early_fails(self):
        lines = '\n'.join(ptmc.wanted('move')) + '\n'
        self.assertFalse(ptmc.judge('move', '', 255)[0])
        self.assertFalse(ptmc.judge('move', lines, -11)[0])
        self.assertFalse(ptmc.judge('move', lines, 'none after a minute')[0])


class ScriptAgrees(unittest.TestCase):
    def test_cases(self):
        text = read(ptmc.SCRIPT)
        _, drag, come = re.split(r'^private command _(?:Drag|Come)\b.*$', text, flags=re.M)
        drags, acts = (re.findall(r'^ +case "([\w-]+)"', part, re.M) for part in (drag, come))
        messages = re.findall(r'^on (\w+)\n +_Hear', text, re.M)
        words = [case.split() for case in ptmc.CASES]
        for case in words:
            with self.subTest(' '.join(case)):
                self.assertIn(len(case), (1, 3))
                if len(case) == 3:
                    self.assertIn(case[1], messages)
        self.assertEqual({case[0] for case in words}, set(drags))
        self.assertEqual({case[2] for case in words if len(case) == 3}, set(acts))


class Workflows(unittest.TestCase):
    """The Linux builds, with GTK 2 and with GTK 3, run the check; it is none of the
    others' business."""

    def test_linux(self):
        for name in ('build-linux.yml', 'linux-gtk3.yml'):
            with self.subTest(name):
                self.assertIn('tools/ci/pointer_tool_mouse_check.py --engine', read(os.path.join(WORKFLOWS, name)))

    def test_the_others(self):
        for name in ('build-windows.yml', 'build-macos.yml'):
            with self.subTest(name):
                text = read(os.path.join(WORKFLOWS, name))
                self.assertIn("- 'tools/ci/pointer_tool_mouse_check.py'", text)
                self.assertIn("- 'tools/ci/pointer-tool-mouse-check.livecodescript'", text)


if __name__ == '__main__':
    unittest.main()
