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

"""Check on Linux that an app with a backdrop does not take its windows away
while the window manager still sees to them.

  python tools/ci/backdrop_quit_check.py --engine FILE [--log FILE]

While the backdrop is shown each stack's window belongs to it. When the app
quits, or a script takes the backdrop away and quits, the stacks belong to
nobody again and then all windows go. Mutter, GNOME's window manager, sees to
the first of these some time later and looks for the window that the group of
the stack goes by. Up to 0.2.10 that was gone by then, about one time in 20,
and mutter crashed; in a Wayland session everything the user had open went
with it. The engine now asks the window manager how wide a frame would be
(_NET_REQUEST_FRAME_EXTENTS), which it answers when it has seen to all that
came before, and waits for that, but for no longer than a quarter of a second.

One time in 20 is no check, so this script is the window manager itself, one
that takes 100 milliseconds for everything. The standalone engine runs
tools/ci/backdrop-quit-check.livecodescript on an Xvfb screen without another
one. In each of CASES the script hears what comes of the windows: the stack's
must belong to nobody any more, and the window of its group must still be there
when the window manager gets to that. An app without a backdrop asks nothing,
and neither does one with a window manager that does not know the question. One
that never answers doesn't keep the app.

Needs Xvfb and python3-xlib. Exit status 0 when every check passed, 1
otherwise.
"""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, 'backdrop-quit-check.livecodescript')
STACK = 'BQMain'
QUESTION = '_NET_REQUEST_FRAME_EXTENTS'
# How long this window manager takes for what it hears, in seconds
SLOW = 0.1
# The longest that an app may stay for one that never answers
PATIENCE = 2
# What the backdrop does when the app quits (OXT_BQ_BACKDROP), and what the
# window manager is: "slow", "silent" (knows the question, never answers it) or
# "old" (doesn't know it)
CASES = (('shown', 'slow'), ('taken away', 'slow'), ('', 'slow'), ('shown', 'silent'), ('shown', 'old'))


def name_of(backdrop, manager):
    return 'the backdrop is %s, the window manager is %s' % (backdrop or 'not used', manager)


def verdicts(backdrop, manager, heard, seconds, code):
    """[(passed, what, detail)] for what came of the windows. "heard" has FREE
    (the stack belongs to nobody any more), ASKED, STILL THERE or TOO LATE (the
    window of the group when the window manager gets to it) and GONE (that window
    is gone), in the order they came"""
    name = name_of(backdrop, manager)
    detail = 'heard %s' % (', '.join(heard) or 'nothing')
    out = [(code == 0, '%s: the app quits' % name, 'exit status %s' % code),
           (heard[-1:] == ['GONE'], '%s: its windows go' % name, detail)]
    if backdrop:
        out.append(('FREE' in heard, '%s: the stack belongs to nobody any more' % name, detail))
    if backdrop and manager == 'slow':
        out.append((heard.index('STILL THERE') > heard.index('FREE') if {'STILL THERE', 'FREE'} <= set(heard) else False,
                    '%s: the window of its group is there until that is seen to' % name, detail))
    if not backdrop or manager == 'old':
        out.append(('ASKED' not in heard, '%s: nothing is asked' % name, detail))
    if manager == 'silent':
        out.append((seconds < PATIENCE, '%s: the app does not wait for ever' % name, '%.1f seconds' % seconds))
    return out


class WindowManager:
    """Hears of the windows of a screen as a window manager does, and is slow"""

    def __init__(self, display, manager):
        from Xlib import X, Xatom, error
        from Xlib.display import Display
        self.X, self.Xatom, self.error = X, Xatom, error
        self.manager = manager
        self.display = Display(display)
        # (a window can go at any time)
        self.display.set_error_handler(lambda *_: None)
        self.root = self.display.screen().root
        self.root.change_attributes(event_mask=X.SubstructureNotifyMask)
        known = ['_NET_WM_NAME'] + ([] if manager == 'old' else [QUESTION])
        self.root.change_property(self.atom('_NET_SUPPORTED'), Xatom.ATOM, 32, [self.atom(name) for name in known])
        self.display.sync()

    def atom(self, name):
        return self.display.intern_atom(name)

    def window(self, number):
        return self.display.create_resource_object('window', number)

    def is_there(self, number):
        try:
            self.window(number).get_attributes()
            return True
        except self.error.XError:
            return False

    def watch(self, title):
        """Begins to hear of the window with this title, and of the one that its group goes by"""
        for window in self.root.query_tree().children:
            if (window.get_wm_name() or '').rstrip(' *') == title:
                break
        else:
            raise RuntimeError('there is no window "%s"' % title)
        self.stack = window
        self.group = window.get_wm_hints().window_group.id
        for each in (window, self.window(self.group)):
            each.change_attributes(event_mask=self.X.PropertyChangeMask | self.X.StructureNotifyMask)
        self.display.sync()

    def hear(self, seconds=10):
        """What comes of them, until the group's window is gone"""
        X = self.X
        heard = []
        end = time.time() + seconds
        while time.time() < end:
            if not self.display.pending_events():
                time.sleep(0.005)
                continue
            event = self.display.next_event()
            if (event.type == X.PropertyNotify and event.window == self.stack and
                    event.atom == self.Xatom.WM_TRANSIENT_FOR and event.state == X.PropertyDelete):
                heard.append('FREE')
            elif event.type == X.DestroyNotify and event.window.id == self.group:
                return heard + ['GONE']
            elif event.type == X.ClientMessage and event.client_type == self.atom(QUESTION):
                heard.append('ASKED')
                if self.manager == 'silent':
                    continue
                self.display.flush()
                time.sleep(SLOW)
                heard.append('STILL THERE' if self.is_there(self.group) else 'TOO LATE')
                event.window.change_property(self.atom('_NET_FRAME_EXTENTS'), self.Xatom.CARDINAL, 32, [0, 0, 0, 0])
                self.display.flush()
        return heard


def wait_for(path, seconds=30):
    """Is this file there in time?"""
    end = time.time() + seconds
    while not os.path.exists(path) and time.time() < end:
        time.sleep(0.05)
    return os.path.exists(path)


def run(engine, backdrop, manager):
    """verdicts() for one of CASES, on a screen of its own"""
    folder = tempfile.mkdtemp(prefix='oxt-backdrop-quit-')
    ready = os.path.join(folder, 'ready')
    # (the screen takes a free number, and says which when it can be used)
    says, said = os.pipe()
    screen = subprocess.Popen(['Xvfb', '-displayfd', str(said), '-screen', '0', '1024x768x24', '-nolisten', 'tcp'],
                              pass_fds=[said], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    os.close(said)
    app = None
    try:
        with os.fdopen(says) as number:
            display = ':' + number.readline().strip()
        env = dict(os.environ, DISPLAY=display, OXT_BQ_DIR=folder, OXT_BQ_BACKDROP=backdrop)
        window_manager = WindowManager(display, manager)
        app = subprocess.Popen([engine, SCRIPT], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        opened, wrong = wait_for(ready), ''
        if opened:
            time.sleep(0.1)
            with open(ready, encoding='utf-8', errors='replace') as f:
                wrong = f.read()
        if not opened or wrong:
            return [(False, '%s: the stack opens' % name_of(backdrop, manager), wrong or 'it did not in time')]
        window_manager.watch(STACK)
        began = time.time()
        open(os.path.join(folder, 'go'), 'w').close()
        heard = window_manager.hear()
        seconds = time.time() - began
        try:
            code = app.wait(20)
        except subprocess.TimeoutExpired:
            code = 'none, it still runs'
        return verdicts(backdrop, manager, heard, seconds, code)
    finally:
        for process in (app, screen):
            if process is not None and process.poll() is None:
                process.terminate()
                try:
                    process.wait(10)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()
        shutil.rmtree(folder, ignore_errors=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--engine', required=True, help='the standalone engine to run')
    ap.add_argument('--log', help='write the results to this file too')
    args = ap.parse_args(argv)

    if not sys.platform.startswith('linux'):
        print('The backdrop quit check is for Linux only')
        return 0
    if shutil.which('Xvfb') is None:
        print('FAIL missing: Xvfb')
        return 1

    results = []
    for backdrop, manager in CASES:
        results += run(os.path.abspath(args.engine), backdrop, manager)
    lines = ['%s %s%s' % ('PASS' if ok else 'FAIL', what, '' if ok else ': ' + detail) for ok, what, detail in results]
    failed = [r for r in results if not r[0]]
    lines.append('%d of %d checks passed' % (len(results) - len(failed), len(results)))
    text = '\n'.join(lines)
    print(text, flush=True)
    if args.log:
        with open(args.log, 'w', encoding='utf-8') as f:
            f.write(text + '\n')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
