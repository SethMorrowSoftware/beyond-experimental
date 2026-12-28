"""The notices of the Academy, Learn and xTalk Chat: one look, one place.

Each of the three windows has a pill at its foot for a word on what just
happened, and each drew it by numbers and colours of its own, the same in all
three: the words stood five points above the middle, and on the dark page the
pill had the page's own colour. The look and the place are Learn's kit's now
(lkToastBox, lkToastLine), and every notice asks it.

What the two answer, ide/tests/core/learnkit.livecodescript measures.
"""

import os
import re
import unittest

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
IDE = os.path.join(REPO, 'ide')
KIT = os.path.join('Toolset', 'palettes', 'learn', 'revlearnkit.livecodescript')
WINDOWS = [
    os.path.join('Extensions', 'org.openxtalk.plugin.xtalkchat', 'xtalkchat-window.livecodescript'),
    os.path.join('Toolset', 'palettes', 'academy', 'revacademy.livecodescript'),
    os.path.join('Toolset', 'palettes', 'learn', 'revlearn.livecodescript'),
]


def read(path):
    with open(os.path.join(IDE, path), encoding='utf-8-sig') as f:
        return f.read()


class NoticeTests(unittest.TestCase):
    def test_the_kit_has_the_look_and_the_place(self):
        kit = read(KIT)
        self.assertEqual(len(re.findall(r'(?m)^function lkToastBox pName, pGroup$', kit)), 1)
        self.assertEqual(len(re.findall(r'(?m)^function lkToastLine pLeft, pTop, pWidth$', kit)), 1)

    def test_every_notice_asks_for_them(self):
        for path in WINDOWS:
            text = read(path)
            with self.subTest(window=path):
                self.assertEqual(len(re.findall(r'(?m)^ *get lkToastBox\("toast_bg", "toast"\)$', text)), 1)
                self.assertEqual(re.findall(r'(?m)^ *set the rect of field "toast_label" to (.*)$', text),
                                 ['lkToastLine(tLeft, tTop, tWidth)'])
                self.assertNotIn('lkBox("toast_bg"', text)

    def test_no_other_window_has_one_of_its_own(self):
        found = []
        for folder, _, names in os.walk(IDE):
            for name in names:
                path = os.path.relpath(os.path.join(folder, name), IDE)
                if name.endswith('.livecodescript') and not path.startswith('tests' + os.sep) \
                        and '"toast_bg"' in read(path):
                    found.append(path)
        self.assertEqual(sorted(found), WINDOWS)


if __name__ == '__main__':
    unittest.main()
