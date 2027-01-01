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

"""Check on Linux that palettes stay with the stack in use under labwc and KDE.

  python tools/ci/palette_above_check.py --engine FILE [--log FILE]

labwc, the Raspberry Pi OS desktop, keeps a window above another only when
it is transient for it, so the Property Inspector went behind the stack
that was clicked (LittleNemo on the forum, 2026-12-23, p27887). There the
engine makes each palette transient for the stack in use, and asks for the
palette to be raised with it and the keyboard given back to the stack
(engine/src/lnxmisc.cpp, OXTLinuxSetPalettesOwner).

KDE's window manager (KWin) hides a palette that is not transient for the
window in use. The palettes were the newest stack's: they went away as an
older one was clicked, and all the time once a script had made a hidden
stack. So there, too, they are made the stack's in use, and with that KWin
raises them itself. It raises the stack that a palette belongs to with the
palette, too: so they are the stack's before its resumeStack is sent. A
script that raised one there brought the stack used before to the front
(davidf on the forum, 2026-12-31, p28090: the IDE's menu bar, behind a
stack that is full screen).

And under every window manager a stack that opens while the backdrop is
shown is transient for that, also when its window was there before. It
was not, and could end up behind the backdrop.

The standalone engine runs tools/ci/palette-above-check.livecodescript on
an Xvfb screen of its own, four times. This script stands in for the window
manager: it gives the screen a window manager's name, puts the keyboard in
one stack and then the other, and reads the palette's WM_TRANSIENT_FOR and
the requests to raise a window (_NET_ACTIVE_WINDOW). With labwc's name
("wlroots wm") the palette must follow the stack, also when the name comes
after the windows have opened; with KDE's too, but nothing is asked to be
raised; with another name everything must be as it was before.

Needs Xvfb and libX11. Exit status 0 when every check passed, 1 otherwise.
Only the Python 3 standard library is used.
"""

import argparse
import ctypes
import ctypes.util
import os
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, 'palette-above-check.livecodescript')

ATOM, WINDOW = 4, 33
PROPERTY_NOTIFY, CLIENT_MESSAGE = 28, 33
SUBSTRUCTURE_NOTIFY = 1 << 19
PROPERTY_CHANGE = 1 << 22


def log(msg=''):
    print(msg, flush=True)


class ClientMessage(ctypes.Structure):
    _fields_ = [('type', ctypes.c_int), ('serial', ctypes.c_ulong), ('send_event', ctypes.c_int),
                ('display', ctypes.c_void_p), ('window', ctypes.c_ulong),
                ('message_type', ctypes.c_ulong), ('format', ctypes.c_int), ('l', ctypes.c_long * 5)]


class PropertyNotify(ctypes.Structure):
    _fields_ = [('type', ctypes.c_int), ('serial', ctypes.c_ulong), ('send_event', ctypes.c_int),
                ('display', ctypes.c_void_p), ('window', ctypes.c_ulong), ('atom', ctypes.c_ulong)]


class XEvent(ctypes.Union):
    _fields_ = [('type', ctypes.c_int), ('xclient', ClientMessage), ('xproperty', PropertyNotify),
                ('pad', ctypes.c_long * 24)]


class Screen:
    """The X screen, with this script in the window manager's place."""

    def __init__(self, display):
        x = self.x = ctypes.CDLL(ctypes.util.find_library('X11') or 'libX11.so.6')
        ulong, ptr, cint = ctypes.c_ulong, ctypes.c_void_p, ctypes.c_int
        x.XOpenDisplay.restype = ptr
        x.XOpenDisplay.argtypes = [ctypes.c_char_p]
        x.XDefaultRootWindow.restype = ulong
        x.XDefaultRootWindow.argtypes = [ptr]
        x.XInternAtom.restype = ulong
        x.XInternAtom.argtypes = [ptr, ctypes.c_char_p, cint]
        x.XCreateSimpleWindow.restype = ulong
        x.XCreateSimpleWindow.argtypes = [ptr, ulong, cint, cint, cint, cint, cint, ulong, ulong]
        x.XChangeProperty.argtypes = [ptr, ulong, ulong, ulong, cint, cint, ptr, cint]
        x.XSelectInput.argtypes = [ptr, ulong, ctypes.c_long]
        x.XSetInputFocus.argtypes = [ptr, ulong, cint, ulong]
        x.XGetTransientForHint.argtypes = [ptr, ulong, ctypes.POINTER(ulong)]
        x.XSync.argtypes = [ptr, cint]
        x.XPending.argtypes = [ptr]
        x.XNextEvent.argtypes = [ptr, ctypes.POINTER(XEvent)]
        x.XCloseDisplay.argtypes = [ptr]
        self.d = x.XOpenDisplay(display.encode())
        if not self.d:
            raise OSError('no X display %s' % display)
        self.root = x.XDefaultRootWindow(self.d)
        self.active = self.atom('_NET_ACTIVE_WINDOW')
        # what has changed of a window that is watched, in that order, since asked() was called
        self.watched = {self.atom('WM_TRANSIENT_FOR'): 'owner', self.atom('_NET_WM_NAME'): 'title'}
        self.changes = []
        x.XSelectInput(self.d, self.root, SUBSTRUCTURE_NOTIFY)
        x.XSync(self.d, 0)

    def start_wm(self, wm_name):
        """Say that a window manager of that name has started."""
        x, ptr = self.x, ctypes.c_void_p
        wm = x.XCreateSimpleWindow(self.d, self.root, -10, -10, 1, 1, 0, 0, 0)
        for window in (self.root, wm):
            self.longs(window, '_NET_SUPPORTING_WM_CHECK', WINDOW, [wm])
        self.longs(self.root, '_NET_SUPPORTED', ATOM,
                   [self.atom('_NET_SUPPORTING_WM_CHECK'), self.active])
        name = wm_name.encode()
        x.XChangeProperty(self.d, wm, self.atom('_NET_WM_NAME'), self.atom('UTF8_STRING'), 8, 0,
                          ctypes.cast(ctypes.c_char_p(name), ptr), len(name))
        x.XSync(self.d, 0)

    def atom(self, name):
        return self.x.XInternAtom(self.d, name.encode(), 0)

    def longs(self, window, name, kind, values):
        data = (ctypes.c_ulong * len(values))(*values)
        self.x.XChangeProperty(self.d, window, self.atom(name), kind, 32, 0,
                               ctypes.cast(data, ctypes.c_void_p), len(values))

    def focus(self, window):
        """Put the keyboard in the window, as a click on it does."""
        self.x.XSetInputFocus(self.d, window, 1, 0)
        self.x.XSync(self.d, 0)

    def watch(self, window):
        """Note from now on when its owner or its title is changed."""
        self.x.XSelectInput(self.d, window, PROPERTY_CHANGE)
        self.x.XSync(self.d, 0)

    def owner(self, window):
        """The window it is transient for, 0 for none."""
        found = ctypes.c_ulong(0)
        self.x.XGetTransientForHint(self.d, window, ctypes.byref(found))
        return found.value

    def asked(self):
        """The windows asked to be raised since the last call."""
        self.x.XSync(self.d, 0)
        windows, event = [], XEvent()
        self.changes = []
        while self.x.XPending(self.d):
            self.x.XNextEvent(self.d, ctypes.byref(event))
            if event.type == CLIENT_MESSAGE and event.xclient.message_type == self.active:
                windows.append(event.xclient.window)
            elif event.type == PROPERTY_NOTIFY and event.xproperty.atom in self.watched:
                self.changes.append(self.watched[event.xproperty.atom])
        return windows

    def close(self):
        self.x.XCloseDisplay(self.d)


def wait_for(test, seconds=20):
    end = time.time() + seconds
    while time.time() < end:
        if test():
            return True
        time.sleep(0.05)
    return False


def run(engine, wm_name, late=False):
    """What was seen, by step: (the palette's owner, the windows asked for),
    each window by its letter. late: the window manager starts after the
    windows have opened, as labwc's X11 side does when the engine is the
    first program to need it."""
    work = tempfile.mkdtemp(prefix='oxt-palette-above-')
    display = next(':%d' % n for n in range(91, 140) if not os.path.exists('/tmp/.X%d-lock' % n))
    env = dict(os.environ, DISPLAY=display, OXT_PAC_DIR=work)
    env.pop('WAYLAND_DISPLAY', None)
    log_file, do_file = os.path.join(work, 'log.txt'), os.path.join(work, 'do')
    xvfb = subprocess.Popen(['Xvfb', display, '-screen', '0', '1280x1024x24', '-nolisten', 'tcp'],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    screen = child = None
    seen = {}
    try:
        wait_for(lambda: os.path.exists('/tmp/.X11-unix/X' + display[1:]))
        time.sleep(0.5)
        screen = Screen(display)
        if not late:
            screen.start_wm(wm_name)
        child = subprocess.Popen([engine, SCRIPT], cwd=work, env=env,
                                 stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

        def line():
            try:
                with open(log_file, encoding='utf-8', errors='replace') as f:
                    return f.read().strip()
            except OSError:
                return ''
        wait_for(line, 60)
        parts = line().split()
        if len(parts) != 4 or parts[0] != 'WINDOWS':
            seen['error'] = line() or 'the engine wrote nothing'
            return seen
        a, b, palette = (int(p) for p in parts[1:])
        names = {0: 'none', a: 'A', b: 'B', palette: 'P'}
        screen.watch(palette)

        def note(step):
            time.sleep(0.7)
            seen[step] = (names.get(screen.owner(palette), 'other'),
                          [names.get(w, 'other') for w in screen.asked()])

        def do(what):
            with open(do_file + '.new', 'w') as f:
                f.write(what)
            os.replace(do_file + '.new', do_file)
            wait_for(lambda: not os.path.exists(do_file))

        note('opened')
        if late:
            screen.start_wm(wm_name)
        screen.focus(a)
        note('A clicked')
        screen.focus(palette)
        note('palette clicked')
        screen.focus(a)
        note('A clicked again')
        do('change B')
        note('B changed, A in use')
        screen.focus(b)
        note('B clicked')
        do('hidden stack')
        note('a hidden stack made')
        do('backdrop')
        note('a backdrop shown and taken away')
        screen.focus(a)
        note('A clicked after the backdrop')
        # (it had the keyboard before, so it gets a resumeStack, which gives the
        # palette another title)
        seen[RESUMED] = {('owner', 'title'): 'A', ('title', 'owner'): 'B'}.get(tuple(screen.changes),
                                                                              repr(screen.changes))
        do('raise off')
        screen.focus(b)
        note('B clicked, raisePalettes false')
        do('open A again')
        seen['A opened again on a backdrop'] = names.get(screen.owner(a), 'the backdrop')
        with open(do_file, 'w') as f:
            f.write('quit')
        return seen
    finally:
        if child is not None:
            try:
                child.wait(5)
            except subprocess.TimeoutExpired:
                child.kill()
                child.wait()
        if screen is not None:
            screen.close()
        xvfb.terminate()
        try:
            xvfb.wait(10)
        except subprocess.TimeoutExpired:
            xvfb.kill()
        shutil.rmtree(work, ignore_errors=True)


# What the palette belongs to after each step, and the windows asked for; for the
# last one what the stack belongs to
AGAIN = 'A opened again on a backdrop'
# and what the palette belongs to by the time that A's resumeStack is sent
RESUMED = "A clicked after the backdrop, in its resumeStack"
LABWC = {
    'opened': ('B', ['A', 'B']),  # each asks as it opens, as it always did
    'A clicked': ('A', ['P', 'A']),
    'palette clicked': ('A', []),
    'A clicked again': ('A', []),
    # as the IDE changes its menu bar just after a stack is clicked
    'B changed, A in use': ('A', []),
    'B clicked': ('B', ['P', 'B']),
    'a hidden stack made': ('B', []),
    'a backdrop shown and taken away': ('none', []),  # until the next click
    'A clicked after the backdrop': ('A', ['P', 'A']),
    'B clicked, raisePalettes false': ('A', []),
    AGAIN: 'the backdrop',
}
# (as they open there is no window manager to go by yet)
LATE = {step: want for step, want in LABWC.items() if step != 'opened'}
KWIN = {
    'opened': ('B', ['A', 'B']),
    'A clicked': ('A', []),
    'palette clicked': ('A', []),
    'A clicked again': ('A', []),
    'B changed, A in use': ('A', []),
    'B clicked': ('B', []),
    'a hidden stack made': ('B', []),
    'a backdrop shown and taken away': ('B', []),
    'A clicked after the backdrop': ('A', []),
    RESUMED: 'A',
    'B clicked, raisePalettes false': ('A', []),
    AGAIN: 'the backdrop',
}
# Elsewhere the palette is a stack's only once that stack's window has changed
OTHER = {
    'opened': ('none', ['A', 'B']),
    'A clicked': ('none', []),
    'palette clicked': ('none', []),
    'A clicked again': ('none', []),
    'B changed, A in use': ('B', []),
    'B clicked': ('B', []),
    'a hidden stack made': ('other', []),
    'a backdrop shown and taken away': ('none', []),  # until the next click
    'A clicked after the backdrop': ('none', []),
    'B clicked, raisePalettes false': ('none', []),
    AGAIN: 'the backdrop',
}


def judge(name, seen, expected):
    """(ok, what, detail) for each check of one run."""
    if 'error' in seen:
        return [(False, '%s: the script opened its windows' % name, seen['error'])]
    return [(seen.get(step) == want,
             '%s, %s: it belongs to %s' % (name, step, want) if step == AGAIN else
             '%s, %s: the palette belongs to %s' % (name, step, want) if step == RESUMED else
             '%s, %s: the palette belongs to %s, asked for: %s' %
             (name, step, want[0], ', '.join(want[1]) or 'nothing'),
             'it was %r' % (seen.get(step),))
            for step, want in expected.items()]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--engine', required=True, help='the standalone engine to run')
    ap.add_argument('--log', help='write the results to this file too')
    args = ap.parse_args(argv)

    if not sys.platform.startswith('linux'):
        log('The palette above check is for Linux only')
        return 0
    if shutil.which('Xvfb') is None:
        log('Missing: Xvfb')
        return 1

    engine = os.path.abspath(args.engine)
    results = (judge('labwc', run(engine, 'wlroots wm'), LABWC) +
               judge('labwc, started late', run(engine, 'wlroots wm', late=True), LATE) +
               judge("KDE's", run(engine, 'KWin'), KWIN) +
               judge('another window manager', run(engine, 'Openbox'), OTHER))
    out = ['%s %s%s' % ('PASS' if ok else 'FAIL', what, '' if ok else ': ' + detail)
           for ok, what, detail in results]
    for line in out:
        log(line)
        if line.startswith('FAIL') and os.environ.get('GITHUB_ACTIONS'):
            log('::error::palette above check: %s' % line[5:])
    if args.log:
        os.makedirs(os.path.dirname(os.path.abspath(args.log)), exist_ok=True)
        with open(args.log, 'w', encoding='utf-8') as f:
            f.write('\n'.join(out) + '\n')
    return 0 if all(ok for ok, _, _ in results) else 1


if __name__ == '__main__':
    sys.exit(main())
