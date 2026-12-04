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

"""tools/ci/gyp_compare.py's verdicts on the kinds of difference gyp's
generators make when only the order of a list changes, each taken from
the first run of gyp-compare.yml (Python 2's gyp against Python 3's),
and on a difference that is not order and must fail.

  python3 -m unittest discover -s tools/ci/tests
"""

import importlib.util
import os
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location(
    'gyp_compare', os.path.join(HERE, '..', 'gyp_compare.py'))
gyp_compare = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gyp_compare)
classify = gyp_compare.classify


class GypCompareClassify(unittest.TestCase):
    def test_identical_lines_reordered(self):
        self.assertEqual(classify(['a', 'b'], ['b', 'a']), 'line order')

    def test_words_on_a_line_reordered(self):
        self.assertEqual(classify(['x: a b c'], ['x: c a b']), 'word order')

    def test_last_word_carries_the_semicolon(self):
        # An action's mkdir: the directory that ends the list carries the
        # shell's semicolon, and a different directory ends it in each.
        old = ['cd e; mkdir -p m/lci gen m; "lc" --bootstrap']
        new = ['cd e; mkdir -p m m/lci gen; "lc" --bootstrap']
        self.assertEqual(classify(old, new), 'word order')

    def test_list_continued_one_word_to_a_line(self):
        # LOCAL_STATIC_LIBRARIES: a word that moves moves between lines,
        # and only the last line has no backslash.
        old = ['L := \\', '\tkernel \\', '\tgrts-host \\', '\tffi-host', '']
        new = ['L := \\', '\tkernel \\', '\tffi-host \\', '\tgrts-host', '']
        self.assertEqual(classify(old, new), 'word order')

    def test_both_kinds_in_one_file(self):
        old = ['a b;', 'L := \\', '\tx \\', '\ty', 'z']
        new = ['z', 'L := \\', '\ty \\', '\tx', 'b a;']
        self.assertEqual(classify(old, new), 'word order')

    def test_a_changed_word_fails(self):
        self.assertIsNone(classify(['run python x'], ['run python3 x']))

    def test_a_word_moved_to_another_line_fails(self):
        self.assertIsNone(classify(['a: x', 'b: y'], ['a: y', 'b: x']))

    def test_a_dropped_word_fails(self):
        self.assertIsNone(classify(['L := \\', '\tx \\', '\ty'],
                                   ['L := \\', '\tx']))


if __name__ == '__main__':
    unittest.main()
