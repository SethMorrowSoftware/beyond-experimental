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

"""What the rows of the Property Inspector are called.

A property that no label is written for is shown by its name in scripts:
the SVG icon widget's page said "scaledWidth" and "scaledHeight" among rows
such as "Fix aspect ratio". And two menus in one row had one label between
them and no room for their words.
"""

import os
import re
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__)))))
DEFINITIONS = os.path.join(REPO, 'ide', 'Toolset', 'resources',
                           'supporting_files', 'property_definitions')

# The widgets that the IDE's own windows are made of. They are not in the
# Tools palette, and their properties are set by those windows' scripts.
OF_THE_IDE = {
    'com.livecode.widget.gradientrampeditor',
    'com.livecode.widget.iconpicker',
    'com.livecode.widget.paletteactions',
    'com.livecode.widget.tile',
}


def rows(name):
    """The lines of a definition file, as lists of their cells."""
    with open(os.path.join(DEFINITIONS, name), encoding='utf-8') as f:
        return [line.rstrip('\r\n').split('\t') for line in f]


def widgets():
    """The source file, the name and the text of each widget that is built
    for the IDE (extensions.gyp has others too, in comments)."""
    with open(os.path.join(REPO, 'extensions', 'extensions.gyp'), encoding='utf-8') as f:
        built = re.findall(r"^\s*'(widgets/[\w/]+\.lcb)'", f.read(), re.M)
    for path in sorted(built):
        with open(os.path.join(REPO, 'extensions', path), encoding='utf-8') as f:
            text = f.read()
        name = re.search(r'^widget\s+([\w.]+)', text, re.M)
        if name.group(1) not in OF_THE_IDE:
            yield 'extensions/' + path, name.group(1), text


class LabelTest(unittest.TestCase):

    def test_the_widgets_are_found(self):
        names = [name for _, name, _ in widgets()]
        self.assertGreater(len(names), 10)
        self.assertIn('com.livecode.widget.svgpath', names)

    def test_each_property_of_a_widget_has_a_label(self):
        # (the IDE knows a label for the properties that other objects have
        # too, and a name like URL is its own)
        known = {row[0] for row in rows('propertyInfo.tsv') if len(row) > 1 and row[1]}
        for path, name, text in widgets():
            told = set(re.findall(r'^metadata\s+(\w+)\.label\s+is\s+"[^"]+"', text, re.M))
            hidden = set(re.findall(r'^metadata\s+(\w+)\.user_visible\s+is\s+"false"', text, re.M))
            for prop in re.findall(r'^property\s+"?(\w+)"?\s+get\b', text, re.M):
                with self.subTest(widget=name, property=prop):
                    self.assertTrue(prop in told or prop in hidden or prop in known or prop.isupper(),
                                    '%s has no label in %s' % (prop, path))

    def test_a_data_grids_two_sort_menus_have_a_row_each(self):
        found = {row[0].split(':')[0]: row for row in rows('com.livecode.interface.classic.DataGrid.tsv')
                 if row[0].startswith('column sort ')}
        self.assertEqual(sorted(found), ['column sort direction', 'column sort type'])
        for name, label in (('column sort direction', 'Sort direction'), ('column sort type', 'Sort type')):
            with self.subTest(property=name):
                self.assertEqual(found[name][1], label)
                self.assertEqual(found[name][3], 'com.livecode.pi.enum')
                # (the name of a row that several properties share)
                self.assertEqual(found[name][6], '')


if __name__ == '__main__':
    unittest.main()
