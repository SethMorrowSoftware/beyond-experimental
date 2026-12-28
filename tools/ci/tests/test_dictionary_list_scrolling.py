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

"""The cells of the Dictionary's list do not scroll for themselves.

The list has a line for each entry, more than 5,000 of them with the
extensions installed, and up to 0.2.10-experimental.1 each of its cells had
overflow: auto (ide/Documentation/html_viewer/css/lcdoc.css). WebKitGTK,
the browser widget's browser on 64-bit ARM Linux, goes through a page's
scrolling areas when its window becomes active or inactive, and through all
of them again for each one (Page::stopKeyboardScrollAnimation, 2.52.6).
While the page was still narrow most cells were too small for their words,
and the page was busy for minutes: blank, and no answer to a script.

So no rule gives the list's rows or cells a scroll bar of their own, and a
name too long for its column goes on in the next line. That the page a
browser shows has none is the everyday task dictionary-search's
(tools/ci/everyday-tasks.livecodescript).

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
CSS = os.path.join(REPO, 'ide', 'Documentation', 'html_viewer', 'css')

# What stands once for each entry: a row or a cell of the list
PER_ENTRY = re.compile(r'#table_list\b.*\b(?:tr|td|th)\b')
SCROLLS = re.compile(r'(?:^|;)\s*overflow(?:-[xy])?\s*:[^;]*\b(?:auto|scroll)\b')


def rules(css):
    """The (selector, declarations) of each rule, without the comments"""
    css = re.sub(r'/\*.*?\*/', '', css, flags=re.S)
    for selectors, body in re.findall(r'([^{}]+)\{([^{}]*)\}', css):
        for selector in selectors.split(','):
            yield selector.strip(), body


def scrolling_cells(css):
    return [s for s, body in rules(css) if PER_ENTRY.search(s) and SCROLLS.search(body)]


class DictionaryListScrollingTest(unittest.TestCase):

    def test_no_cell_of_the_list_scrolls(self):
        for name in ('lcdoc.css', 'oxt-dark.css'):
            with open(os.path.join(CSS, name), encoding='utf-8') as f:
                self.assertEqual(scrolling_cells(f.read()), [], name)

    def test_a_long_name_wraps(self):
        with open(os.path.join(CSS, 'lcdoc.css'), encoding='utf-8') as f:
            wrapped = [s for s, body in rules(f.read()) if re.search(r'overflow-wrap\s*:\s*(break-word|anywhere)', body)]
        self.assertIn('#table_list td', wrapped)

    def test_the_rule_there_was_is_found(self):
        self.assertEqual(scrolling_cells('#table_list tbody, #table_list tr, #table_list td {\n\toverflow: auto;\n}\n'),
                         ['#table_list tr', '#table_list td'])
        self.assertEqual(scrolling_cells('#table_container { overflow-y: scroll; }\n'
                                         '/* #table_list td { overflow: auto } */\n'
                                         '#table_list td { overflow: hidden; }'), [])


if __name__ == '__main__':
    unittest.main()
