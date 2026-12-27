"""The newer windows that open in the middle of the screen: below its menu bar.

Seven windows of the IDE are drawn with Learn's kit and open in the middle of
the screen, a little above it. Each kept its title bar on the screen by itself,
30 points below the screen's top, where a Mac has its menu bar: on a screen of
768 points Share Stack's title bar was behind it. The kit says where the top of
such a window may be now (lkMiddleTop), and every one of them asks it.

What it answers, ide/tests/core/learnkit.livecodescript measures.
"""

import os
import re
import unittest

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
IDE = os.path.join(REPO, 'ide')
PALETTES = os.path.join(IDE, 'Toolset', 'palettes')
KIT = os.path.join(PALETTES, 'learn', 'revlearnkit.livecodescript')
WINDOWS = {
    os.path.join('about', 'revabout.livecodescript'): 20,
    os.path.join('community', 'revcommunitystacks.livecodescript'): 20,
    os.path.join('components', 'revcomponents.livecodescript'): 20,
    os.path.join('components', 'revcomponentsprogress.livecodescript'): 60,
    os.path.join('kitdialog', 'revkitdialog.livecodescript'): 30,
    os.path.join('share', 'revsharestack.livecodescript'): 30,
    os.path.join('updates', 'revreleasenotes.livecodescript'): 20,
}


def read(path):
    with open(path, encoding='utf-8-sig') as f:
        return f.read()


class WindowPlaceTests(unittest.TestCase):
    def test_the_kit_says_where(self):
        kit = read(KIT)
        found = re.findall(r'(?ms)^function lkMiddleTop pHeight, pUp, pScreen, pWorking$(.*?)^end lkMiddleTop$', kit)
        self.assertEqual(len(found), 1)
        self.assertIn('put the working screenRect into pWorking', found[0])

    def test_every_window_in_the_middle_asks(self):
        for path, up in WINDOWS.items():
            with self.subTest(window=path):
                text = read(os.path.join(PALETTES, path))
                self.assertEqual(
                    re.findall(r'(?m)^ *set the topLeft of me to (.*)$', text),
                    ['(item 1 of tScreen + item 3 of tScreen - the width of me) div 2, '
                     'lkMiddleTop(the height of me, %d)' % up])
                # (it has the kit as its behavior by then)
                self.assertIn('"revLearnKit"', text)

    def test_no_other_script_of_the_ide_centers_a_window_by_itself(self):
        found = []
        for root, folders, files in os.walk(IDE):
            folders[:] = [f for f in folders if f != 'tests']
            for name in files:
                if name.endswith('.livecodescript'):
                    path = os.path.join(root, name)
                    if re.search(r'set the loc of (me|this stack) to \(item 1 of t\w+ \+ item 3 of t\w+\) div 2',
                                 read(path)):
                        found.append(os.path.relpath(path, IDE))
        self.assertEqual(found, [])


if __name__ == '__main__':
    unittest.main()
