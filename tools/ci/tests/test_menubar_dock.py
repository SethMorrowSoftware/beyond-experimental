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

"""The IDE's menu bar and the Mac's Dock, read as text
(ide/Toolset/palettes/menubar/revmenubar.livecodescript).

tMenuBar_WDdecorations put the docked menu bar at the left of the screen,
so with the Dock on the left it sat under the Dock, where LiveCode's own
bar keeps clear of it (forum, bwmilby, 0.2.8-experimental.2; dp.2 on an
Intel Mac too). It now takes its left from revMenubarClearOfDock, on a Mac
only, framed or docked, after every other place has been chosen and before
the left is set. What revMenubarClearOfDock answers is checked by the
engine, in tests/lcs/menubar/dock.livecodescript; this checks that it is
called where it must be.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..', '..')
MENUBAR = os.path.join(ROOT, 'ide', 'Toolset', 'palettes', 'menubar', 'revmenubar.livecodescript')


def read(path):
    with open(path, encoding='utf-8-sig') as f:
        return f.read()


def handler(text, name):
    m = re.search(r'^(?:private )?(?:function|on|command) %s\b.*?^end %s\s*$' % (name, name), text, re.M | re.S)
    if not m:
        raise AssertionError('no handler %s' % name)
    return m.group(0)


class MenubarDockTest(unittest.TestCase):

    def setUp(self):
        self.text = read(MENUBAR)
        self.place = handler(self.text, 'tMenuBar_WDdecorations')

    def test_left_is_cleared_of_the_dock_before_it_is_set(self):
        call = self.place.find('revMenubarClearOfDock(tOldLeft')
        self.assertNotEqual(call, -1, 'tMenuBar_WDdecorations does not call revMenubarClearOfDock')
        set_left = self.place.find('set the left of this stack to tOldLeft')
        self.assertNotEqual(set_left, -1)
        self.assertLess(call, set_left)
        # after both the framed and the docked places are chosen
        self.assertGreater(call, self.place.find('--end allowances for macOS'))

    def test_only_on_a_mac(self):
        before = self.place[:self.place.find('revMenubarClearOfDock(tOldLeft')]
        last_if = before.rfind('\n   if ')
        self.assertIn('the platform contains "mac"', before[last_if:])

    def test_with_the_working_screenrect_of_the_bars_screen(self):
        call = self.place[self.place.find('revMenubarClearOfDock(tOldLeft'):]
        call = call[:call.find(' into tOldLeft')]
        self.assertIn('the working screenRects', call)
        self.assertIn('the screen of this stack', call)

    def test_the_handler_and_its_constant(self):
        self.assertEqual(len(re.findall(r'^function revMenubarClearOfDock pLeft, pWidth, pWorkingRect$',
                                        self.text, re.M)), 1)
        const = self.text.find('constant kMenubarDockStripMax')
        self.assertNotEqual(const, -1)
        # (declared before the handler that reads it)
        self.assertLess(const, self.text.find('function revMenubarClearOfDock'))


if __name__ == '__main__':
    unittest.main()
