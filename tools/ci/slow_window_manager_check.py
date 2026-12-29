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


"""Check on Linux that a window opens at the place and size its stack asked for.

  python tools/ci/slow_window_manager_check.py --engine FILE [--log FILE]

A window manager moves and sizes a window a moment after a program asks
for it. A stack that asked in preOpenStack took the window's old place and
size back as it opened, because the engine read them before the window
manager had done it: "the rect" was wrong in openStack, there was a
resizeStack too many, and a script that sized the stack in openStack was
left with another size. (In OXTB7 the Tools palette was cut off by it on a
Raspberry Pi Zero: LittleNemo on the forum, 2026-12-28, p27997.)

The standalone engine runs tools/ci/slow-window-manager-check.livecodescript
on an Xvfb screen of its own. This script is the window manager, and does
what the windows ask for 0.1 seconds later. The livecodescript writes what
each stack saw, and what each must see is in EXPECTED below.

Needs Xvfb and libX11. Exit status 0 when every check passed, 1 otherwise.
Only the Python 3 standard library is used.
"""

import argparse
import ctypes
import os
import shutil
import subprocess
import sys
import tempfile
import time

import palette_above_check as pac

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, 'slow-window-manager-check.livecodescript')
DELAY = 0.1

MAP_REQUEST, CONFIGURE_REQUEST = 20, 23
SUBSTRUCTURE_REDIRECT = 1 << 20

# What a stack saw when it asked for this in preOpenStack: each resizeStack,
# the rect in openStack, the rect once the window manager was done
EXPECTED = {
    'nothing': ['open 200,150,284,450', 'later 200,150,284,450'],
    'a size': ['resize 112x300', 'open 200,150,312,450', 'later 200,150,312,450'],
    'a place': ['open 300,220,384,520', 'later 300,220,384,520'],
    'both': ['resize 112x300', 'open 300,220,412,520', 'later 300,220,412,520'],
}
MODES = ('toplevel', 'palette', 'modeless')


class MapRequest(ctypes.Structure):
    _fields_ = [('type', ctypes.c_int), ('serial', ctypes.c_ulong), ('send_event', ctypes.c_int),
                ('display', ctypes.c_void_p), ('parent', ctypes.c_ulong), ('window', ctypes.c_ulong)]


class ConfigureRequest(ctypes.Structure):
    _fields_ = MapRequest._fields_ + [
        ('x', ctypes.c_int), ('y', ctypes.c_int), ('width', ctypes.c_int), ('height', ctypes.c_int),
        ('border_width', ctypes.c_int), ('above', ctypes.c_ulong), ('detail', ctypes.c_int),
        ('value_mask', ctypes.c_ulong)]


class WindowChanges(ctypes.Structure):
    _fields_ = [('x', ctypes.c_int), ('y', ctypes.c_int), ('width', ctypes.c_int), ('height', ctypes.c_int),
                ('border_width', ctypes.c_int), ('sibling', ctypes.c_ulong), ('stack_mode', ctypes.c_int)]


ERROR_HANDLER = ctypes.CFUNCTYPE(ctypes.c_int, ctypes.c_void_p, ctypes.c_void_p)


class SlowWindowManager(pac.Screen):
    def __init__(self, display):
        super().__init__(display)
        x, ptr = self.x, ctypes.c_void_p
        x.XConfigureWindow.argtypes = [ptr, ctypes.c_ulong, ctypes.c_uint, ctypes.POINTER(WindowChanges)]
        x.XMapWindow.argtypes = [ptr, ctypes.c_ulong]
        # a window may be gone by the time it is its turn
        self.ignore = ERROR_HANDLER(lambda display, event: 0)
        x.XSetErrorHandler.argtypes = [ERROR_HANDLER]
        x.XSetErrorHandler(self.ignore)
        self.start_wm('Slow')
        x.XSelectInput(self.d, self.root, SUBSTRUCTURE_REDIRECT | pac.SUBSTRUCTURE_NOTIFY)
        x.XSync(self.d, 0)
        self.waiting = []

    def step(self):
        """Note what was asked for, and do what was asked for DELAY ago."""
        event = pac.XEvent()
        while self.x.XPending(self.d):
            self.x.XNextEvent(self.d, ctypes.byref(event))
            if event.type == CONFIGURE_REQUEST:
                e = ctypes.cast(ctypes.byref(event), ctypes.POINTER(ConfigureRequest)).contents
                self.waiting.append((time.time() + DELAY, e.window, e.value_mask,
                                     WindowChanges(e.x, e.y, e.width, e.height, e.border_width, e.above, e.detail)))
            elif event.type == MAP_REQUEST:
                e = ctypes.cast(ctypes.byref(event), ctypes.POINTER(MapRequest)).contents
                self.waiting.append((time.time() + DELAY, e.window, 0, None))
        while self.waiting and self.waiting[0][0] <= time.time():
            _, window, mask, changes = self.waiting.pop(0)
            if changes is None:
                self.x.XMapWindow(self.d, window)
            else:
                self.x.XConfigureWindow(self.d, window, mask, ctypes.byref(changes))
        self.x.XSync(self.d, 0)


def parse(text):
    """{(mode, what was asked for): [what the stack saw]} of the script's lines"""
    seen, key = {}, None
    for line in text.splitlines():
        if line.startswith('STACK '):
            mode, _, asked = line[6:].partition(' ')
            key = (mode, asked)
            seen[key] = []
        elif key is not None and line and line != 'DONE':
            seen[key].append(line)
    if 'DONE' not in text.splitlines():
        seen['error'] = text.strip().splitlines()[-1:] or ['the engine wrote nothing']
    return seen


def judge(seen):
    """(ok, what, detail) for each check."""
    results = []
    if 'error' in seen:
        results.append((False, 'the script opened its windows', seen['error'][0]))
    for mode in MODES:
        for asked, want in EXPECTED.items():
            got = seen.get((mode, asked))
            results.append((got == want, 'a %s stack that asks for %s: %s' % (mode, asked, ', '.join(want)),
                            'it was %s' % (', '.join(got) if got else 'nothing')))
    return results


def run(engine):
    work = tempfile.mkdtemp(prefix='oxt-slow-wm-')
    display = next(':%d' % n for n in range(91, 140) if not os.path.exists('/tmp/.X%d-lock' % n))
    out = os.path.join(work, 'out.txt')
    env = dict(os.environ, DISPLAY=display, OXT_SWM_OUT=out)
    env.pop('WAYLAND_DISPLAY', None)
    # 96 dpi, so that the engine draws at 100%
    xvfb = subprocess.Popen(['Xvfb', display, '-screen', '0', '1280x1024x24', '-dpi', '96', '-nolisten', 'tcp'],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    wm = child = None
    try:
        pac.wait_for(lambda: os.path.exists('/tmp/.X11-unix/X' + display[1:]))
        time.sleep(0.5)
        wm = SlowWindowManager(display)
        child = subprocess.Popen([engine, SCRIPT], cwd=work, env=env,
                                 stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        end = time.time() + 120
        while child.poll() is None and time.time() < end:
            wm.step()
            time.sleep(0.005)
        if not os.path.isfile(out):
            return parse('')
        with open(out, encoding='utf-8', errors='replace') as f:
            return parse(f.read())
    finally:
        if child is not None and child.poll() is None:
            child.kill()
            child.wait()
        if wm is not None:
            wm.close()
        xvfb.terminate()
        try:
            xvfb.wait(10)
        except subprocess.TimeoutExpired:
            xvfb.kill()
        shutil.rmtree(work, ignore_errors=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--engine', required=True, help='the standalone engine to run')
    ap.add_argument('--log', help='write the results to this file too')
    args = ap.parse_args(argv)

    if not sys.platform.startswith('linux'):
        pac.log('The slow window manager check is for Linux only')
        return 0
    if shutil.which('Xvfb') is None:
        pac.log('Missing: Xvfb')
        return 1

    results = judge(run(os.path.abspath(args.engine)))
    out = ['%s %s%s' % ('PASS' if ok else 'FAIL', what, '' if ok else ': ' + detail)
           for ok, what, detail in results]
    for line in out:
        pac.log(line)
        if line.startswith('FAIL') and os.environ.get('GITHUB_ACTIONS'):
            pac.log('::error::slow window manager check: %s' % line[5:])
    if args.log:
        os.makedirs(os.path.dirname(os.path.abspath(args.log)), exist_ok=True)
        with open(args.log, 'w', encoding='utf-8') as f:
            f.write('\n'.join(out) + '\n')
    return 0 if all(ok for ok, _, _ in results) else 1


if __name__ == '__main__':
    sys.exit(main())
