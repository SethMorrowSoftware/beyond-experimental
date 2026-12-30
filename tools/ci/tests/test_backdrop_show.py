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

"""tools/ci/backdrop_show_check.py without Windows: what passes and what
fails, with made-up windows, that its script has what it waits for, and that
the Windows builds run it.

  python3 -m unittest discover -s tools/ci/tests
"""

import contextlib
import io
import os
import re
import sys
import unittest
from unittest import mock

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import backdrop_show_check as check  # noqa: E402


def read(*path):
    with open(os.path.join(REPO, *path), encoding='utf-8') as f:
        return f.read()


class Engine:
    """One that writes what the script would, step by step"""
    pid = 7

    def __init__(self, desktop):
        self.desktop = desktop

    def __call__(self, command, cwd, env):
        self.folder, self.ended = env['OXT_BS_DIR'], False
        self.desktop.shown, self.desktop.keyboard = False, None
        self.desktop.backdrop = env['OXT_BS_BACKDROP']
        self.write('READY 1')
        return self

    def write(self, line):
        with open(os.path.join(self.folder, 'log.txt'), 'a', encoding='utf-8') as f:
            f.write(line + '\n')

    def poll(self):
        for step, line in ((1, 'READY 2'), (2, 'DONE')):
            path = os.path.join(self.folder, 'go-%d' % step)
            if os.path.exists(path):
                os.remove(path)
                self.desktop.shown = True
                self.write(line)
        return None

    def wait(self, timeout=None):
        return 0


class Desktop:
    """That of an engine as it is now, or of one up to 0.2.10 ("old")"""

    def __init__(self, old=False, refused=''):
        self.old, self.refused = old, refused

    def on_screen(self, process):
        behind = [check.OTHER] + ([check.BACKDROP] if self.backdrop else [])
        if not self.shown:
            return behind
        if self.old and self.keyboard and self.backdrop:
            return behind + [check.SHOWN]
        return [check.SHOWN] + behind

    def give_keyboard(self, process, name):
        self.keyboard = name
        return self.refused


class BackdropShowCheckTest(unittest.TestCase):
    def run_it(self, desktop):
        """(exit status, what it wrote)"""
        out = io.StringIO()
        with mock.patch.object(check, 'Desktop', lambda: desktop), \
                mock.patch.object(check.subprocess, 'Popen', Engine(desktop)), \
                mock.patch.object(check.sys, 'platform', 'win32'), \
                mock.patch.object(check.time, 'sleep'), \
                mock.patch.dict(os.environ, {'GITHUB_ACTIONS': ''}), contextlib.redirect_stdout(out):
            status = check.main(['--engine', 'engine'])
        return status, out.getvalue()

    def test_an_engine_that_shows_it_in_front(self):
        status, out = self.run_it(Desktop())
        self.assertEqual((status, out.count('PASS ')), (0, 3), out)

    def test_an_engine_that_shows_it_behind_the_backdrop(self):
        status, out = self.run_it(Desktop(old=True))
        self.assertEqual((status, out.count('PASS '), out.count('FAIL ')), (1, 2, 1), out)
        self.assertIn('FAIL a hidden stack is shown, it has the keyboard while it is hidden: from the front '
                      "the windows are ['BSOther', 'the backdrop', 'BSShown']", out)

    def test_the_keyboard_has_to_be_there(self):
        status, out = self.run_it(Desktop(refused='it did not get the keyboard'))
        self.assertEqual((status, out.count('it did not get the keyboard')), (1, 2), out)

    def test_the_script_has_what_the_check_waits_for(self):
        script = read('tools', 'ci', 'backdrop-show-check.livecodescript')
        for line in ('READY 1', 'READY 2', 'DONE'):
            self.assertIn('logLine "%s"' % line, script)
        for name in (check.OTHER, check.SHOWN):
            self.assertIn('makeStack "%s"' % name, script)
        for name in re.findall(r'OXT_BS_\w+(?==)', read('tools', 'ci', 'backdrop_show_check.py')):
            self.assertIn('$' + name, script)
        self.assertIn('"%s"' % check.BACKDROP_CLASS, read('engine', 'src', 'w32dc.h'))

    def test_the_windows_builds_run_it(self):
        workflow = read('.github', 'workflows', 'build-windows.yml')
        for folder in ('win-x86_64-bin', 'win-x86-bin'):
            self.assertRegex(workflow, r'python tools/ci/backdrop_show_check\.py '
                                       r'--engine %s/standalone-community\.exe ' % folder)


if __name__ == '__main__':
    unittest.main()
