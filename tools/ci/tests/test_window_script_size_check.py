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

"""tools/ci/window_script_size_check.py: how it reads the script's lines, that
the script and the check agree on the stacks, and that the Linux builds run it.
(What a window was asked for is remembered in engine/src/lnx-window.cpp;
engine/test/test_desktop_stack.cpp tries that without a window manager.)

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))

import window_script_size_check as wss  # noqa: E402

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))


def read(*parts):
    with open(os.path.join(REPO, *parts), encoding='utf-8', errors='replace') as f:
        return f.read()


class Reading(unittest.TestCase):
    def test_lines(self):
        ready, windows, errors = wss.parse([
            'INFO platform=Linux version=9.7.1',
            'READY WSSMade 6291460 200,150,500,350 200,150,500,350',
            'READY WSSGone 6291461 220,150,476,406 220,150,520,350',
            'READY WSSParts 6291462 220,150,476,406',
            'WINDOWS WSSSoon 6291463,6291464',
            'ERROR no go-WSSGone',
            'DONE'])
        self.assertEqual(ready, {'WSSMade': ('6291460', '200,150,500,350', '200,150,500,350'),
                                 'WSSGone': ('6291461', '220,150,476,406', '220,150,520,350')})
        self.assertEqual(windows, {'WSSSoon': ['6291463', '6291464']})
        self.assertEqual(errors, ['no go-WSSGone'])

    def test_is_it_on_the_screen(self):
        said = ('\nxwininfo: Window id: 0x600004 "WSSMade"\n\n  Absolute upper-left X:  200\n'
                '  Width: 300\n  Height: 200\n  Border width: 0\n  Map State: %s\n  Override Redirect State: no\n')
        self.assertEqual(wss.on_screen(said % 'IsViewable'), (300, 200))
        self.assertIsNone(wss.on_screen(said % 'IsUnMapped'))
        # a window that is lost altogether
        self.assertIsNone(wss.on_screen(''))


class ScriptAgrees(unittest.TestCase):
    def setUp(self):
        self.text = read('tools', 'ci', 'window-script-size-check.livecodescript')

    def test_cases_in_their_order(self):
        self.assertEqual(re.findall(r'^\s*showCase "(\w+)", ', self.text, re.M), [name for name, _ in wss.CASES])

    def test_no_wanted_size_is_a_new_stacks(self):
        # 256 by 256 is what a window has when the fault is there
        for rect in re.findall(r'^\s*showCase "\w+", "([\d,]+)"', self.text, re.M):
            width, height = wss.rect_size(rect)
            self.assertNotEqual(width, 256)
            self.assertNotEqual(height, 256)

    def test_changes_back_follow_at_once(self):
        # nothing that waits, or that sends another request, between a change
        # and the one that takes it back
        for name in ('WSSBack', 'WSSPixel', 'WSSMoved'):
            self.assertRegex(self.text, r'settle\n'
                             r'   set the (\w+) of stack "%s" to [^\n]+\n'
                             r'   set the \1 of stack "%s" to [^\n]+\n'
                             r'   put the rect of stack "%s" into tRect\n' % (name, name, name))

    def test_a_stack_opens_again_after_it_was_closed_at_once(self):
        # nothing that waits between the opening and the closing
        self.assertRegex(self.text, r'create stack "WSSAgain"\n'
                         r'   set the rect of stack "WSSAgain" to [^\n]+\n'
                         r'   close stack "WSSAgain"\n'
                         r'   settle\n'
                         r'   go stack "WSSAgain"\n')

    def test_groups_in_their_order(self):
        self.assertEqual(re.findall(r'^\s*showGroup "(\w+)"', self.text, re.M), [name for name, _, _ in wss.GROUPS])
        # the size that makeStack gives them
        rect = re.search(r'command makeStack pName\n.*\n   set the rect of stack pName to ([\d,]+)\n', self.text)
        self.assertEqual({size for _, _, size in wss.GROUPS}, {wss.rect_size(rect.group(1)), None})


class Workflows(unittest.TestCase):
    def test_the_linux_build_runs_it(self):
        # (linux-gtk3.yml, where there is one, is held to it by
        # test_linux_gtk3_workflow.py)
        self.assertIn('python3 tools/ci/window_script_size_check.py --engine',
                      read('.github', 'workflows', 'build-linux.yml'))


if __name__ == '__main__':
    unittest.main()
