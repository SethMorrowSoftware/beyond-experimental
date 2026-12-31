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

"""Check on Windows that a stack that is shown is in front of the backdrop.

  python tools/ci/backdrop_show_check.py --engine FILE [--log FILE]

The standalone engine runs tools/ci/backdrop-show-check.livecodescript: with
one stack open over the backdrop, another is opened hidden and then shown, as
the IDE opens its palettes. In between this script gives the hidden one the
keyboard, as a browser in it does while its page loads. Afterwards the order
of the windows on the screen must be the stack that was shown, the other one
and the backdrop. For comparison the same is done without the keyboard, and
without the backdrop.

Up to 0.2.10 the one that had the keyboard was behind the backdrop, and came
to the front when something was clicked: the IDE's Dictionary was not seen
when it was opened (OXTScreenDC::restackwindows).

Needs a desktop. Exit status 0 when every check passed, 1 otherwise. Only the
Python 3 standard library is used.
"""

import argparse
import ctypes
import os
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, 'backdrop-show-check.livecodescript')
OTHER, SHOWN, BACKDROP = 'BSOther', 'BSShown', 'the backdrop'
BACKDROP_CLASS = 'MCBackdropWinClass'
# Name, the backdrop, whether the hidden stack gets the keyboard
CASES = (('it has the keyboard while it is hidden', 'gray', True),
         ('it does not have the keyboard', 'gray', False),
         ('it has the keyboard, and there is no backdrop', '', True))


def log(msg=''):
    print(msg, flush=True)


def wanted(backdrop):
    """The windows as they are to be, from the front"""
    return [SHOWN, OTHER] + ([BACKDROP] if backdrop else [])


class Desktop:
    """The windows of a program, from outside of it"""

    def __init__(self):
        from ctypes import wintypes
        self.types = wintypes
        self.user = ctypes.WinDLL('user32', use_last_error=True)
        self.kernel = ctypes.WinDLL('kernel32', use_last_error=True)
        self.each = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
        for name in ('GetFocus', 'SetFocus'):
            getattr(self.user, name).restype = wintypes.HWND
        self.user.SetFocus.argtypes = [wintypes.HWND]
        self.user.EnumWindows.argtypes = [self.each, wintypes.LPARAM]
        self.user.IsWindowVisible.argtypes = [wintypes.HWND]
        for name in ('GetClassNameW', 'GetWindowTextW'):
            getattr(self.user, name).argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
        self.user.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
        self.user.AttachThreadInput.argtypes = [wintypes.DWORD, wintypes.DWORD, wintypes.BOOL]

    def text(self, function, window):
        text = ctypes.create_unicode_buffer(200)
        function(window, text, 200)
        return text.value

    def windows(self, process):
        """[(window, name, visible)] of the check's own ones, from the front"""
        out = []

        def one(window, _):
            owner = self.types.DWORD()
            self.user.GetWindowThreadProcessId(window, ctypes.byref(owner))
            if owner.value == process:
                name = (BACKDROP if self.text(self.user.GetClassNameW, window) == BACKDROP_CLASS
                        else self.text(self.user.GetWindowTextW, window).rstrip(' *'))
                if name in (OTHER, SHOWN, BACKDROP):
                    out.append((window, name, bool(self.user.IsWindowVisible(window))))
            return True
        self.user.EnumWindows(self.each(one), 0)
        return out

    def on_screen(self, process):
        return [name for _, name, visible in self.windows(process) if visible]

    def give_keyboard(self, process, name):
        """What a browser in a window does as its page loads. The window is the active
        one then, hidden or not. Returns what went wrong, or empty"""
        found = [(window, visible) for window, called, visible in self.windows(process) if called == name]
        if len(found) != 1 or found[0][1]:
            return 'there is no hidden window %s: %r' % (name, self.windows(process))
        window = found[0][0]
        # (a thread is asked about its input before it can share that of another one)
        self.user.GetFocus()
        here = self.kernel.GetCurrentThreadId()
        there = self.user.GetWindowThreadProcessId(window, None)
        if not self.user.AttachThreadInput(here, there, True):
            return 'the input of the engine cannot be shared (error %d)' % ctypes.get_last_error()
        try:
            self.user.SetFocus(window)
            has_it = self.user.GetFocus() == window
        finally:
            self.user.AttachThreadInput(here, there, False)
        return '' if has_it else '%s did not get the keyboard' % name


class Run:
    """One of CASES, with an engine of its own"""

    def __init__(self, engine, desktop, backdrop, keyboard):
        self.engine, self.desktop, self.backdrop, self.keyboard = engine, desktop, backdrop, keyboard
        self.dir = tempfile.mkdtemp(prefix='oxt-backdrop-show-')
        self.process = None

    def lines(self):
        try:
            with open(os.path.join(self.dir, 'log.txt'), encoding='utf-8', errors='replace') as f:
                return f.read().splitlines()
        except OSError:
            return []

    def wait_line(self, line, seconds=60):
        end = time.time() + seconds
        while time.time() < end and self.process.poll() is None and line not in self.lines():
            time.sleep(0.1)
        return line in self.lines()

    def go(self, step):
        open(os.path.join(self.dir, 'go-%d' % step), 'w').close()

    def seen(self):
        """What is on the screen once that does not change any more"""
        before = None
        for _ in range(20):
            now = self.desktop.on_screen(self.process.pid)
            if now == before:
                break
            before = now
            time.sleep(0.5)
        return now

    def problem(self):
        """What is wrong, or empty"""
        env = dict(os.environ, OXT_BS_DIR=self.dir.replace('\\', '/'), OXT_BS_BACKDROP=self.backdrop)
        self.process = subprocess.Popen([self.engine, SCRIPT], cwd=self.dir, env=env)
        try:
            if not self.wait_line('READY 1'):
                return 'the stacks did not open: %r' % self.lines()
            first = [name for name in wanted(self.backdrop) if name != SHOWN]
            now = self.seen()
            if now != first:
                return 'before it is shown the windows are %r, not %r' % (now, first)
            if self.keyboard:
                why = self.desktop.give_keyboard(self.process.pid, SHOWN)
                if why:
                    return why
            self.go(1)
            if not self.wait_line('READY 2'):
                return 'the stack was not shown: %r' % self.lines()
            now = self.seen()
            self.go(2)
            if not self.wait_line('DONE') or any(line.startswith('ERROR') for line in self.lines()):
                return 'the script did not run to its end: %r' % self.lines()
            if now != wanted(self.backdrop):
                return 'from the front the windows are %r, not %r' % (now, wanted(self.backdrop))
            return ''
        finally:
            try:
                self.process.wait(10)
            except subprocess.TimeoutExpired:
                self.process.kill()
                self.process.wait(10)

    def cleanup(self):
        shutil.rmtree(self.dir, ignore_errors=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--engine', required=True, help='the standalone engine to run')
    ap.add_argument('--log', help='write the results to this file too')
    args = ap.parse_args(argv)

    if sys.platform != 'win32':
        log('The check of stacks shown over the backdrop is for Windows only')
        return 0
    engine, desktop = os.path.abspath(args.engine), Desktop()
    lines, problems = [], []
    for name, backdrop, keyboard in CASES:
        run = Run(engine, desktop, backdrop, keyboard)
        try:
            why = run.problem()
        finally:
            run.cleanup()
        lines.append('%s a hidden stack is shown, %s%s' % ('FAIL' if why else 'PASS', name, ': ' + why if why else ''))
        log(lines[-1])
        if why:
            problems.append(lines[-1][5:])
    lines.append('%d of %d checks passed' % (len(CASES) - len(problems), len(CASES)))
    log(lines[-1])

    if args.log:
        with open(args.log, 'w', encoding='utf-8') as f:
            f.write('\n'.join(lines) + '\n')
    if os.environ.get('GITHUB_ACTIONS') == 'true':
        for problem in problems:
            print('::error title=Stacks shown over the backdrop::%s' % problem)
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
