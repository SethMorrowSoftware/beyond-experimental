"""The search boxes of the IDE's newer windows: the words in the middle.

Home's pages of lessons, guides and examples (revlearn), Community Stacks
and Release Notes each have a search box in their side bar: a rounded box, a
magnifying glass, a hint and the field that is typed in. Each window placed
the hint and the field by numbers of its own, and in all three the words
stood five points above the middle of the box, beside a magnifying glass
that was in the middle. The place is the kit's now (lkSearchLine), and every
search box asks it.

That the place is the middle, ide/tests/core/releasenotes.livecodescript
measures in the pixels of the window.
"""

import os
import re
import unittest

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
PALETTES = os.path.join(REPO, 'ide', 'Toolset', 'palettes')
KIT = os.path.join('learn', 'revlearnkit.livecodescript')
WINDOWS = [
    os.path.join('learn', 'revlearn.livecodescript'),
    os.path.join('community', 'revcommunitystacks.livecodescript'),
    os.path.join('updates', 'revreleasenotes.livecodescript'),
]


def read(path):
    with open(os.path.join(PALETTES, path), encoding='utf-8-sig') as f:
        return f.read()


def kit_windows():
    """Every script of the palettes that calls the kit's lkInput"""
    found = []
    for folder, _, names in os.walk(PALETTES):
        for name in sorted(names):
            path = os.path.relpath(os.path.join(folder, name), PALETTES)
            if name.endswith('.livecodescript') and path != KIT and 'lkInput(' in read(path):
                found.append(path)
    return found


class SearchBoxTests(unittest.TestCase):
    def test_the_kit_has_the_place(self):
        self.assertEqual(len(re.findall(r'(?m)^function lkSearchLine pBox$', read(KIT))), 1)

    def test_every_search_box_asks_for_it(self):
        for path in WINDOWS:
            text = read(path)
            with self.subTest(window=path):
                self.assertRegex(text, r'(?m)^ *get lkLabel\("searchHint", lkSearchLine\(the rect of tObj\),')
                self.assertRegex(text, r'(?m)^ *put lkInput\("search", lkSearchLine\(the rect of tObj\),')
                # tObj is the box there
                box = text.index('put lkBox("searchBg",')
                hint = text.index('get lkLabel("searchHint",')
                between = text[box:hint].split('\n')[1:]
                self.assertEqual([line for line in between if line.rstrip().endswith('into tObj')], [])

    def test_no_other_window_has_one_of_its_own(self):
        with_search = [path for path in kit_windows() if 'lkInput("search"' in read(path)]
        self.assertEqual(sorted(with_search), sorted(WINDOWS))


if __name__ == '__main__':
    unittest.main()
