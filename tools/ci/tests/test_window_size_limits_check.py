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

"""tools/ci/window_size_limits_check.py: how it reads the engine's CPU time,
xdotool's answer and the script's lines, that the script and the check
agree on the stacks and their sizes, and the engine's fix the check was
written for (the forum's report of 2026-12-09: the Property Inspector's
Effects tab kept a core of the CPU busy on Ubuntu): a stack that is not
resizable is not held to its minimum and maximum on a configure event.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))

import window_size_limits_check as wsl  # noqa: E402

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))


class Reading(unittest.TestCase):
    def test_size_from_xdotool(self):
        text = 'Window 6292468\n  Position: 251,326 (screen: 0)\n  Geometry: 308x240\n'
        self.assertEqual(wsl.parse_size(text), (308, 240))

    def test_no_size_from_an_error(self):
        self.assertIsNone(wsl.parse_size('X Error of failed request: BadWindow'))
        self.assertIsNone(wsl.parse_size('  Geometry: wide'))

    def test_rect_size(self):
        self.assertEqual(wsl.rect_size('100,100,408,340'), (308, 240))
        self.assertIsNone(wsl.rect_size(''))
        self.assertIsNone(wsl.rect_size('1,2,3'))

    def test_lines(self):
        ready, rects, errors = wsl.parse([
            'INFO platform=Linux version=9.7.1',
            'READY WSLTaller 6291460 100,100,408,340',
            'RECT WSLTaller 100,100,408,340',
            'ERROR no go-WSLNarrower',
            'DONE'])
        self.assertEqual(ready, {'WSLTaller': ('6291460', '100,100,408,340')})
        self.assertEqual(rects, {'WSLTaller': '100,100,408,340'})
        self.assertEqual(errors, ['no go-WSLNarrower'])

    @unittest.skipUnless(os.path.exists('/proc/self/stat'), 'needs /proc')
    def test_cpu_seconds_of_this_process(self):
        before = wsl.cpu_seconds(os.getpid())
        self.assertIsNotNone(before)
        total = 0
        for i in range(2000000):
            total += i
        self.assertGreaterEqual(wsl.cpu_seconds(os.getpid()), before)

    def test_cpu_seconds_of_no_process(self):
        self.assertIsNone(wsl.cpu_seconds(2 ** 30))


class ScriptAgrees(unittest.TestCase):
    """The stacks the script opens, in its order, with the sizes it gives
    them, are the check's CASES."""

    def test_cases(self):
        with open(wsl.SCRIPT, encoding='utf-8') as f:
            text = f.read()
        found = re.findall(r'^\s*showCase "(\w+)", "\w+", "(\d+),(\d+),(\d+),(\d+)", "(\w+)", (\d+)',
                           text, re.M)
        self.assertEqual([(name, (int(r) - int(l), int(b) - int(t))) for name, l, t, r, b, _, _ in found],
                         list(wsl.CASES))
        # each stack's size is outside the limit the script gives it
        for name, l, t, r, b, limit, value in found:
            width, height = int(r) - int(l), int(b) - int(t)
            value = int(value)
            outside = {'maxHeight': height > value, 'minHeight': height < value,
                       'maxWidth': width > value, 'minWidth': width < value}[limit]
            self.assertTrue(outside, '%s: %s %d is not outside its size' % (name, limit, value))
        self.assertIn('set the resizable of stack pName to false', text)


class EngineFix(unittest.TestCase):
    """engine/src/lnx-events.cpp, HandleConfigure: a stack that is not resizable
    is reshaped and left at its size before the limits are applied."""

    def test_configure_skips_the_limits_of_a_stack_not_resizable(self):
        with open(os.path.join(REPO, 'engine', 'src', 'lnx-events.cpp'), encoding='utf-8', errors='replace') as f:
            text = f.read()
        start = text.index('void OXTScreenDC::HandleConfigure(')
        body = text[start:text.index('\n}\n', start)]
        guard = body.find('if (!t_stack->getflag(F_RESIZABLE))')
        self.assertGreater(guard, 0, 'no check of F_RESIZABLE in HandleConfigure')
        self.assertLess(guard, body.index('gdk_window_constrain_size'))
        self.assertLess(guard, body.index('gdk_window_unmaximize'))
        branch = body[guard:body.index('}', guard)]
        self.assertIn('wreshape', branch)
        self.assertIn('return;', branch)


if __name__ == '__main__':
    unittest.main()
