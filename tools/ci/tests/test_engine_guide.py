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

"""docs/development/engine-guide.md leads somebody new through the engine. What
it names is still where it says, each question that a layer asks of those above
it is on it, and what it has on the ground stands there.

  python3 -m unittest discover -s tools/ci/tests
"""

import json
import os
import re
import sys
import unittest

TESTS = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TESTS)
from test_script_pipeline import REPO, SOURCE, has, names, read  # noqa: E402

PAGE = os.path.join(REPO, 'docs', 'development', 'engine-guide.md')
LINKS = os.path.join(REPO, 'tools', 'ci', 'engine-links-baseline.json')
ANY_FILE = r'\w[\w-]*\.(?:h|cpp|mm)'
GROUND = range(1, 10)


def prose(page):
    """The page without the pieces of code"""
    return re.sub(r'^```.*?^```', '', page, flags=re.S | re.M)


def layers(page):
    """{number: the files that its row of the table says to start with}"""
    rows = re.findall(r'^\| (\d+) \|[^|]*\|[^|]*\|([^|]*)\|$', page, re.M)
    return {int(number): re.findall(r'`(%s)`' % ANY_FILE, files) for number, files in rows}


def anchors(page):
    """The addresses of its headings, as GitHub makes them"""
    found = re.findall(r'^#+ (.+)$', prose(page), re.M)
    return {re.sub(r'[^\w\- ]', '', heading.lower()).replace(' ', '-') for heading in found}


class EngineGuide(unittest.TestCase):
    def setUp(self):
        self.page = read(PAGE)

    def test_what_it_names_is_where_it_says(self):
        found = names(prose(self.page))
        self.assertGreater(len(found), 80)
        missing = []
        for name, file in sorted(found):
            path = os.path.join(SOURCE, file)
            if not os.path.isfile(path) or not has(read(path), name, file):
                missing.append('%s is not in engine/src/%s' % (name, file))
        self.assertEqual(missing, [])

    def test_the_files_that_it_names_are_there(self):
        gone = [file for file in sorted(set(re.findall(r'`(%s)`' % ANY_FILE, self.page)))
                if not os.path.isfile(os.path.join(SOURCE, file))]
        gone += [path for path in sorted(set(re.findall(r'\b(?:engine|tools|docs|tests)/[\w./-]+\w', self.page)))
                 if not os.path.exists(os.path.join(REPO, path))]
        self.assertEqual(gone, [])

    def test_no_name_of_the_engine_stands_without_a_file(self):
        placed = {name for name, _ in names(prose(self.page))}
        self.assertEqual(sorted(set(re.findall(r'`(OXT\w+(?:::\w+)?)`', self.page)) - placed), [])

    def test_its_links_lead_somewhere(self):
        own = anchors(self.page)
        for target in re.findall(r'\]\(([^)]+)\)', prose(self.page)):
            with self.subTest(link=target):
                if target.startswith('https://'):
                    continue
                file, _, anchor = target.partition('#')
                there = os.path.normpath(os.path.join(os.path.dirname(PAGE), file)) if file else PAGE
                self.assertTrue(os.path.isfile(there))
                if anchor:
                    self.assertIn(anchor, anchors(read(there)) if file else own)

    def test_it_has_every_question_that_a_layer_asks(self):
        """X_clear_globals connects the layers. One that is connected there, and
        is not in the guide's table of the hosts, is one that nobody finds"""
        start = re.search(r'^void X_clear_globals\(void\)\n\{(.*?)^\}', read(os.path.join(SOURCE, 'globals.cpp')),
                          re.S | re.M)
        connected = set(re.findall(r'\b(OXTEngineConnect\w+)\(\)', start.group(1)))
        self.assertGreater(len(connected), 8)
        table = '\n'.join(line for line in self.page.splitlines() if line.startswith('|'))
        self.assertEqual({name for name in connected if '`%s`' % name not in table}, set())

    def test_the_ground_is_where_it_says(self):
        """The files of the table: those of layers 1 to 9 need neither the
        dispatcher nor the chunks, and the others do"""
        links = json.loads(read(LINKS))
        table = layers(self.page)
        self.assertEqual(sorted(table), list(range(1, 14)))
        for number, files in table.items():
            sources = ['src/' + file for file in files if not file.endswith('.h')]
            self.assertTrue(sources, number)
            for source in sources:
                with self.subTest(layer=number, source=source):
                    self.assertIn(source, links['ground' if number in GROUND else 'above'])

    def test_it_would_see_what_is_wrong(self):
        page = ('# The Way of a Click, in short\n| 2 | Low | `not.h` | `a.cpp`, `b.mm` |\n'
                '```cpp\n// `OXTgone` (`gone.h`)\n```\n| 10 | High | | `c.cpp` |\n| 24 | fields, `d.cpp` |\n')
        self.assertEqual(layers(page), {2: ['a.cpp', 'b.mm'], 10: ['c.cpp']})
        self.assertEqual(anchors(page), {'the-way-of-a-click-in-short'})
        self.assertEqual(names(prose(page)), set())


if __name__ == '__main__':
    unittest.main()
