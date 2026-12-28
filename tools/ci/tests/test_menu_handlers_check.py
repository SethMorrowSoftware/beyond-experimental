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

"""The verdicts of tools/ci/menu_handlers_check.py, with made-up lines, that
its script knows every case, and that the Linux builds run it. The check
itself uses the menus of a built engine with the system's mouse and keyboard
there.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import sys
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import menu_handlers_check as mhc  # noqa: E402

WORKFLOWS = os.path.join(REPO, '.github', 'workflows')


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


class Verdicts(unittest.TestCase):
    def failure(self, lines, exit_code=None, picks=False):
        (ok, what, detail), = mhc.verdict('a case', lines, exit_code, picks)
        self.assertEqual(what, 'a case')
        return None if ok else detail

    def test_the_program_goes_on(self):
        self.assertIsNone(self.failure(['READY', 'DEED', 'CLICK ""']))

    def test_a_crash_fails(self):
        self.assertIn('exit code 255', self.failure(['READY', 'DEED'], 255))

    def test_a_program_that_takes_no_more_clicks_fails(self):
        self.assertIn('no more clicks', self.failure(['READY', 'DEED']))

    def test_a_menu_that_stays_open_fails(self):
        self.assertIn('button "Menu"', self.failure(['READY', 'DEED', 'CLICK "button "Menu""']))

    def test_a_menu_that_is_to_go_on_must_bring_a_choice(self):
        self.assertIsNone(self.failure(['READY', 'DEED', 'PICK', 'CLICK ""'], None, True))
        self.assertIn('nothing was chosen', self.failure(['READY', 'DEED', 'CLICK ""'], None, True))

    def test_a_handler_that_did_nothing_fails(self):
        # the menu did not open, or the message did not come: the run proved
        # nothing
        self.assertIn('did nothing', self.failure(['READY', 'CLICK ""']))
        self.assertIn('DEED ERROR 347', self.failure(['READY', 'DEED ERROR 347', 'CLICK ""']))


class Keyboard(unittest.TestCase):
    def failure(self, lines, stays, exit_code=None):
        (ok, what, detail), = mhc.keyboard_verdict('a desktop', lines, exit_code, stays)
        self.assertEqual(what, 'a desktop: an open menu %s' % ('stays' if stays else 'closes'))
        return None if ok else detail

    def test_a_menu_that_is_open_takes_the_click(self):
        self.assertIsNone(self.failure(['READY'], True))
        self.assertEqual(self.failure(['READY'], False), 'it stayed open')

    def test_the_click_arrives_when_it_has_closed(self):
        self.assertIsNone(self.failure(['READY', 'CLICK ""'], False))
        self.assertEqual(self.failure(['READY', 'CLICK ""'], True), 'it closed')

    def test_a_crash_fails(self):
        self.assertIn('exit code -11', self.failure(['READY'], True, -11))


class Cases(unittest.TestCase):
    def test_the_script_knows_what_each_does(self):
        script = read(mhc.SCRIPT)
        for case in mhc.CASES:
            with self.subTest(case):
                self.assertIn('case "%s"' % case[3], script)

    def test_every_kind_of_menu_and_every_way(self):
        self.assertEqual({c[0] for c in mhc.CASES}, {'pulldown', 'popup', 'option', 'panel', 'command'})
        self.assertEqual({c[1] for c in mhc.CASES}, {'keys', 'click', 'drag'})
        self.assertEqual({c[3] for c in mhc.CASES}, {mhc.CLOSES, mhc.AGAIN, mhc.LEAVES, mhc.DELETES,
                                                         mhc.OTHER})

    def test_every_way_begins_at_the_button(self):
        for how in ('keys', 'click', 'drag'):
            with self.subTest(how):
                self.assertEqual(mhc.steps_of(how)[0], ('mousemove', '160', '140'))


class Workflows(unittest.TestCase):
    def test_runs_in_the_linux_builds(self):
        for name in ('build-linux.yml', 'linux-gtk3.yml'):
            with self.subTest(name):
                self.assertIn('python3 tools/ci/menu_handlers_check.py --engine', read(os.path.join(WORKFLOWS, name)))


if __name__ == '__main__':
    unittest.main()
