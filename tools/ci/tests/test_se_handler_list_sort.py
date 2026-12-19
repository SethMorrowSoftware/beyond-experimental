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

"""The script editor's handler list sorts as Preferences says (bwmilby,
openxtalk.org p=27737). Preferences' "Handler List" menu saves the label of
the item chosen; the handler list compared it with "order-of-appearence",
which no item was, so "Order-of-appearance" sorted by type. Each item of
the menu, read from the stack, is matched here against the values the
handler list's update handler tests, as the engine's "is" compares them
(case aside), without an engine.

  python3 -m unittest discover -s tools/ci/tests
"""

import gzip
import os
import re
import unittest

REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
PREFS = os.path.join(REPO, 'ide', 'Toolset', 'palettes', 'revpreferencesgui.rev')
BEHAVIOR = os.path.join(REPO, 'ide', 'Toolset', 'palettes', 'script editor', 'behaviors',
                        'revsehandlerlistbehavior.livecodescript')
PREF = 'editor,sortHandlerList'


def stack_bytes():
    with open(PREFS, 'rb') as f:
        data = f.read()
    return gzip.decompress(data) if data[:2] == b'\x1f\x8b' else data


def menu_items():
    """The items of the button whose cPref is the handler list's sort."""
    data = stack_bytes()
    at = data.find(PREF.lower().encode())
    if at < 0:
        raise AssertionError('no control of Preferences saves %s' % PREF)
    # The button's text (its menu) is stored just before its properties
    before = data[max(0, at - 400):at]
    # (its text is "(Alphabetical", the item the window opens on, then the
    # others, one a line)
    m = re.search(rb'\(?Alphabetical\n([^\x00-\x09]*)', before)
    if not m:
        raise AssertionError('the Handler List menu was not found before %s' % PREF)
    return ['Alphabetical'] + m.group(1).decode('latin-1').split('\n')


def branches():
    """[values tested in order]; the else branch is 'by type'."""
    with open(BEHAVIOR, encoding='utf-8') as f:
        text = f.read()
    out = []
    for line in text.splitlines():
        line = line.strip()
        if line.startswith('--') or 'sePrefGet("%s")' % PREF not in line:
            continue
        m = re.search(r'\bis among the items of "([^"]*)"', line)
        if m:
            out.append([v.lower() for v in m.group(1).split(',')])
            continue
        m = re.search(r'\bis "([^"]*)"', line)
        if m:
            out.append([m.group(1).lower()])
    return out


def sort_for(value):
    for i, values in enumerate(branches()):
        if value.lower() in values:
            return ('alphabetical', 'order-of-appearance')[i]
    return 'by type'


class HandlerListSort(unittest.TestCase):
    def test_the_menu_has_three_choices(self):
        self.assertEqual([i.lower() for i in menu_items()], ['alphabetical', 'order-of-appearance', 'by type'])

    def test_each_choice_sorts_as_it_says(self):
        for item in menu_items():
            self.assertEqual(sort_for(item), item.lower(), item)

    def test_a_value_saved_with_the_old_spelling_still_sorts_by_appearance(self):
        self.assertEqual(sort_for('order-of-appearence'), 'order-of-appearance')

    def test_no_value_saved_sorts_by_type_as_before(self):
        self.assertEqual(sort_for(''), 'by type')


if __name__ == '__main__':
    unittest.main()
