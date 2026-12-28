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

"""Which suspends the browser window manager check (tools/ci/browser_wm_check.py)
takes for a fault: every one but those that come as a stack closes, which the
window manager makes (see its step 2). And that it looks at each browser, the
widget's two and revBrowser, with a script that makes the one it is told to.

    python3 -m unittest test_browser_wm_check     (in tools/ci/tests)
"""

import os
import sys
import tempfile
import time
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
CI = os.path.dirname(HERE)
sys.path.insert(0, CI)
import browser_wm_check as check  # noqa: E402
import hidpi_check  # noqa: E402

RUN = ['READY 1', 'PAGE WMCheckA xyz', 'FIELD 1 abcdef', 'CLOSE WMCheckA', 'CLOSED WMCheckA', 'READY 2', 'READY 3',
       'FIELD 3 ghi', 'READY 4', 'DONE']
PAIR = ['EVENT suspend: WMCheckA ', 'EVENT resume: WMCheckA ']


def with_pair_after(line):
    i = RUN.index(line) + 1
    return RUN[:i] + PAIR + RUN[i:]


class TheSuspends(unittest.TestCase):

    def test_a_run_without_one(self):
        self.assertEqual(check.suspends(RUN), [])

    def test_one_that_comes_as_the_stack_closes_does_not_count(self):
        self.assertEqual(check.suspends(with_pair_after('CLOSE WMCheckA')), [])

    def test_every_other_one_counts(self):
        for line in RUN:
            if line not in ('CLOSE WMCheckA', 'DONE'):
                with self.subTest(after=line):
                    lines = with_pair_after(line)
                    self.assertEqual(check.suspends(lines), [RUN.index(line) + 1])
                    self.assertIn('>> EVENT suspend', check.around(lines, RUN.index(line) + 1))

    def test_the_script_marks_each_close(self):
        with open(check.SCRIPT, encoding='utf-8') as f:
            lines = [v.strip() for v in f]
        closes = [i for i, v in enumerate(lines) if v.startswith('close stack ')]
        self.assertTrue(closes)
        for i in closes:
            name = lines[i].split('"')[1]
            self.assertEqual(lines[i - 1], 'logLine "CLOSE %s"' % name)
            self.assertEqual(lines[i + 1:i + 3], ['wait 1 second with messages', 'logLine "CLOSED %s"' % name])


class TheBrowsers(unittest.TestCase):

    def test_revbrowser_runs_at_a_scale_of_1_only(self):
        self.assertEqual(check.runs_of('widget,revbrowser', 'xfwm4,openbox, mutter,mutter@2'),
                         [('widget', 'xfwm4'), ('widget', 'openbox'), ('widget', 'mutter'), ('widget', 'mutter@2'),
                          ('revbrowser', 'xfwm4'), ('revbrowser', 'openbox'), ('revbrowser', 'mutter')])
        self.assertEqual(check.runs_of('revbrowser', 'mutter'), [('revbrowser', 'mutter')])

    def test_what_runs(self):
        with open(check.__file__, encoding='utf-8') as f:
            text = f.read()
        self.assertIn("ap.add_argument('--browser', default='widget,revbrowser',", text)
        root = os.path.dirname(os.path.dirname(CI))
        # (linux-gtk3.yml, where there is one, is held to it by
        # test_linux_gtk3_workflow.py)
        with open(os.path.join(root, '.github', 'workflows', 'build-linux.yml'), encoding='utf-8') as f:
            step = f.read().split('- name: Browser window manager check\n')[1].split('\n\n')[0]
        # CEF is there on x86_64 only, and revBrowser has no other
        self.assertIn('case $ARCH in x86_64) browsers=%s ;; *) browsers=webkitgtk ;; esac\n' % ','.join(check.BROWSERS), step)
        self.assertIn(' --platform "linux-$ARCH" --browser $browsers ', step)
        self.assertNotIn('matrix.arch', step)

    def test_each_has_a_name_of_its_own(self):
        runs = [check.Run('mutter', scale, browser, '', '', self.folder(), '', '', None)
                for browser in check.BROWSERS for scale in (1, 2)]
        self.assertEqual(len({run.name for run in runs}), len(runs))
        self.assertEqual(len({run.dir for run in runs}), len(runs))
        self.assertEqual([run.name for run in runs if run.browser == 'webkitgtk'], ['mutter (WebKitGTK)', 'mutter@2 (WebKitGTK)'])

    def folder(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        return folder.name

    def test_the_script_makes_the_one_it_is_told_to(self):
        with open(check.SCRIPT, encoding='utf-8') as f:
            text = f.read()
        self.assertIn('$OXT_WM_BROWSER', text)
        self.assertIn('$OXT_WM_REVBROWSER', text)
        self.assertIn('revBrowserOpenCef(', text)
        self.assertIn('create widget ', text)


class WhereASuspendCame(unittest.TestCase):
    """A suspend is shown with where in the run it came (the step before it
    and the line after it), so that a failure says when the application lost
    the keyboard."""

    def test_the_step_before_and_the_line_after(self):
        lines = ['INFO platform=Linux', 'READY 1', 'FIELD 1 abcdef', 'RECT WMCheckA 1,2,3,4',
                 'EVENT suspend: WMCheckA', 'EVENT resume: WMCheckA', 'READY 2', 'DONE']
        self.assertEqual(check.around(lines, 4),
                         'FIELD 1 abcdef / >> EVENT suspend: WMCheckA / EVENT resume: WMCheckA')

    def test_one_at_the_start_or_the_end(self):
        lines = ['INFO platform=Linux', 'EVENT suspend: WMKeeper']
        self.assertEqual(check.around(lines, 1),
                         'INFO platform=Linux / >> EVENT suspend: WMKeeper')
        self.assertEqual(check.around(['EVENT suspend: WMCheckB'], 0), '>> EVENT suspend: WMCheckB')


@unittest.skipUnless(sys.platform.startswith('linux'), 'the stand-ins are shell scripts')
class TheWindowManager(unittest.TestCase):
    """The engine starts once the window manager says that it is there: a
    later one takes the keyboard from the windows for a moment, and the check
    then saw a suspend that nothing in the engine or the browser had made."""

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = folder.name
        # xprop, which has an answer once the file "ready" is there
        self.stand_in('xprop', 'if [ -f "%s/ready" ]; then echo "$2(WINDOW): window id # 0x200122"; '
                               'else echo "$2:  no such atom on any window."; fi' % self.folder)
        self.env = dict(os.environ, PATH=self.folder + os.pathsep + os.environ['PATH'])

    def stand_in(self, name, command):
        path = os.path.join(self.folder, name)
        with open(path, 'w') as f:
            f.write('#!/bin/sh\n%s\n' % command)
        os.chmod(path, 0o755)
        return path

    def test_a_slow_one_is_waited_for(self):
        slow = self.stand_in('slow-wm', 'sleep 2; : > "%s/ready"; exec sleep 60' % self.folder)
        start = time.time()
        proc = hidpi_check.start_window_manager([slow], self.env)
        self.addCleanup(proc.wait)
        self.addCleanup(proc.kill)
        self.assertGreater(time.time() - start, 2)
        self.assertIsNone(proc.poll())

    def test_one_that_ends_is_said_so(self):
        with self.assertRaisesRegex(RuntimeError, 'did not start'):
            hidpi_check.start_window_manager([self.stand_in('no-wm', 'exit 1')], self.env)

    def test_both_checks_start_it_so(self):
        for name in ('browser_wm_check.py', 'window_script_size_check.py'):
            with open(os.path.join(CI, name), encoding='utf-8') as f:
                text = f.read()
            self.assertIn('start_window_manager(WMS[self.wm], self.env)', text, name)
            self.assertNotIn('Popen(WMS', text, name)


if __name__ == '__main__':
    unittest.main()
