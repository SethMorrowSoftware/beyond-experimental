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

"""Tests of tools/ci/standalone_same_check.py: what it reads of a folder,
what it calls the same, and the copy of an IDE it builds with.

  python3 -m unittest tools.ci.tests.test_standalone_same
"""

import os
import shutil
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import standalone_same_check as same  # noqa: E402


class Compare(unittest.TestCase):
    A = {'app/App': (10, 'aa'), 'app/notes.txt': (3, 'bb'), 'ran app/App': (9, 'rr')}

    def test_the_same_three_times_is_the_same(self):
        report, problems = same.compare(dict(self.A), dict(self.A), dict(self.A))
        self.assertEqual(problems, [])
        self.assertIn('3 the same to the byte, 0 left out', report[-2])
        self.assertIn('1 programs started, each with the same report', report[-1])

    def test_a_file_that_differs_after_is_a_problem(self):
        after = dict(self.A, **{'app/notes.txt': (3, 'cc')})
        report, problems = same.compare(dict(self.A), dict(self.A), after)
        self.assertEqual(len(problems), 1)
        self.assertIn('app/notes.txt differs', problems[0])

    def test_a_file_not_the_same_twice_before_is_left_out_and_named(self):
        again = dict(self.A, **{'app/App': (10, 'ab')})
        after = dict(self.A, **{'app/App': (10, 'ac')})
        report, problems = same.compare(dict(self.A), again, after)
        self.assertEqual(problems, [])
        self.assertTrue(any('left out: app/App' in line for line in report))
        self.assertIn('2 the same to the byte, 1 left out', report[-2])

    def test_a_file_missing_or_new_after_is_a_problem(self):
        after = dict(self.A)
        del after['app/notes.txt']
        after['app/more.txt'] = (1, 'dd')
        report, problems = same.compare(dict(self.A), dict(self.A), after)
        self.assertEqual(sorted(problems), ['built after, not before: app/more.txt',
                                            'built before, not after: app/notes.txt'])

    def test_a_program_that_reports_otherwise_after_is_a_problem(self):
        after = dict(self.A, **{'ran app/App': (9, 'zz')})
        report, problems = same.compare(dict(self.A), dict(self.A), after)
        self.assertEqual(len(problems), 1)
        self.assertIn('ran app/App differs', problems[0])

    def test_a_program_with_no_report_is_a_problem(self):
        a = dict(self.A, **{'ran app/App': (0, 'ee')})
        report, problems = same.compare(dict(a), dict(a), dict(a))
        self.assertTrue(any('wrote no report' in p for p in problems))

    def test_nothing_built_is_a_problem(self):
        report, problems = same.compare({}, {}, {})
        self.assertIn('nothing was built', problems)


class Folders(unittest.TestCase):
    def setUp(self):
        self.work = tempfile.mkdtemp(prefix='same-test-')

    def tearDown(self):
        shutil.rmtree(self.work, ignore_errors=True)

    def write(self, *parts, text='x'):
        path = os.path.join(self.work, *parts)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'w') as f:
            f.write(text)
        return path

    def test_tree_reads_every_file_by_its_bytes(self):
        self.write('built', 'a', 'one.txt', text='one')
        self.write('built', 'a', 'deep', 'two.txt', text='two!')
        found = same.tree(os.path.join(self.work, 'built'))
        self.assertEqual(sorted(found), ['a/deep/two.txt', 'a/one.txt'])
        self.assertEqual(found['a/one.txt'][0], 3)
        self.assertNotEqual(found['a/one.txt'][1], found['a/deep/two.txt'][1])

    def test_the_copy_has_the_other_builder_and_the_install_keeps_its_own(self):
        builder = self.write('install', *same.BUILDER.split(os.sep), text='the old builder')
        self.write('install', 'Toolset', 'home.livecodescript', text='home')
        new = self.write('new.livecodescript', text='the new builder')
        dest = os.path.join(self.work, 'copy')
        same.copy_install(os.path.join(self.work, 'install'), dest, new)
        with open(os.path.join(dest, same.BUILDER)) as f:
            self.assertEqual(f.read(), 'the new builder')
        with open(builder) as f:
            self.assertEqual(f.read(), 'the old builder')
        self.assertTrue(os.path.isfile(os.path.join(dest, 'Toolset', 'home.livecodescript')))

    def test_an_install_without_the_builder_is_refused(self):
        self.write('install', 'Toolset', 'home.livecodescript')
        new = self.write('new.livecodescript')
        with self.assertRaises(SystemExit):
            same.copy_install(os.path.join(self.work, 'install'), os.path.join(self.work, 'copy'), new)


class Stacks(unittest.TestCase):
    def test_the_stacks_built_are_not_marked_to_stay_on_a_server(self):
        with open(same.SCRIPT, encoding='utf-8') as f:
            text = f.read()
        mark = '-- beyond-remote:' + ' server-only'
        for line in text.splitlines():
            self.assertNotEqual(line.strip(), mark)
        # the words are there, where they mark nothing
        self.assertIn('ssMark()', text)
        self.assertTrue(all(ord(c) < 128 for c in text))


if __name__ == '__main__':
    unittest.main()
