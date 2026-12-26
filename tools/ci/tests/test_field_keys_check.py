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

"""The verdicts of tools/ci/field_keys_check.py, with made-up lines, and that
the Linux builds run it. The check itself presses the system's keys in a
field of a built engine there.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import sys
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import field_keys_check as fkc  # noqa: E402

WORKFLOWS = os.path.join(REPO, '.github', 'workflows')


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


class Verdicts(unittest.TestCase):
    def test_every_check_passed(self):
        self.assertEqual(fkc.verdict(['PASS a hilite', 'PASS edits and keys, field 1', 'KEYS 40', 'END'], 0),
                         [(True, 'a hilite'), (True, 'edits and keys, field 1')])

    def test_a_check_that_failed_says_what_was_done(self):
        results = fkc.verdict(['PASS a hilite', 'FAIL edits and keys, field 1: press Up; ', 'END'], 0)
        self.assertEqual(results[1], (False, 'edits and keys, field 1: press Up; '))

    def test_a_run_that_stopped_early_fails(self):
        # the engine crashed, or it hangs and is stopped
        for code, words in ((-11, 'exit code -11'), (None, 'it was stopped')):
            with self.subTest(code):
                results = fkc.verdict(['PASS a hilite'], code)
                self.assertEqual(len(results), 2)
                self.assertFalse(results[1][0])
                self.assertIn(words, results[1][1])

    def test_no_line_at_all_fails(self):
        self.assertEqual([ok for ok, _ in fkc.verdict([], 0)], [False])


class Script(unittest.TestCase):
    def test_what_it_does_by_chance_is_the_same_in_every_run(self):
        script = read(fkc.SCRIPT)
        body = re.search(r'\ncommand checkAnything pField\n(.*?)\nend checkAnything\n', script, re.S).group(1)
        self.assertLess(body.index('set the randomSeed to'), body.index('doStep anyEdit()'))

    def test_every_edit_of_the_list_can_come(self):
        script = read(fkc.SCRIPT)
        body = re.search(r'\nfunction anyEdit\n(.*?)\nend anyEdit\n', script, re.S).group(1)
        cases = [int(n) for n in re.findall(r'^ +case (\d+)$', body, re.M)]
        self.assertEqual(cases, list(range(1, len(cases) + 1)))
        self.assertIn('switch random(%d)' % len(cases), body)


class Workflows(unittest.TestCase):
    def test_runs_in_the_linux_builds(self):
        for name in ('build-linux.yml', 'linux-gtk3.yml'):
            with self.subTest(name):
                self.assertIn('python3 tools/ci/field_keys_check.py --engine', read(os.path.join(WORKFLOWS, name)))


if __name__ == '__main__':
    unittest.main()
