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

"""Check on Linux what the engine does with shapes that the mouse draws and
edits, when a script changes them between two moves of the mouse.

  python tools/ci/graphic_mouse_check.py --engine FILE [--log FILE]

The standalone engine runs tools/ci/graphic-mouse-check.livecodescript on
Xvfb screens of its own, once for each case, with the system's mouse
(xdotool). The editMode "polygon" of a graphic shows its points, which can be
dragged. A script that gave the graphic fewer points meanwhile had the next
one written to memory that was not the graphic's, and one that took them all
away ended the engine.

From its first point to its last a polygon that is drawn holds the mouse. When a
script deleted it, or went to another card, it never let go, and no other
window on the screen got a click until the engine quit. That is what
--pointer is for: whether another program can get the mouse ("free") or not
("held").

The cases for what sends a message to a script are in
tests/lcs/core/graphics/drawn-and-edited.livecodescript, for all systems.

Needs Xvfb and xdotool. Exit status 0 when every check passed, 1 otherwise.
Only the Python 3 standard library is used.
"""

import argparse
import concurrent.futures
import ctypes
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import grab_menu_check  # noqa: E402
from run_engine_tests import end_process  # noqa: E402

SCRIPT = os.path.join(HERE, 'graphic-mouse-check.livecodescript')
# What the script says in each case when all goes well
CASES = {
    'edit-usual': ['POINTS 50,50;150,50;150,150;130,230;50,150'],
    'edit-closed': ['POINTS 80,80;150,50;150,150;100,200;50,150;80,80'],
    'edit-fewer': ['POINTS 60,60;90,60'],
    'edit-none': ['POINTS '],
    'edit-break': ['POINTS 50,50;150,50;150,150;;50,150;90,90'],
    'draw-ended': ['POINTER held', 'POINTER held', 'POINTER free', 'POINTS 100,100;200,140;100,100'],
    'draw-deleted': ['POINTER held', 'POINTER free'],
    'draw-left': ['POINTER held', 'POINTER free'],
    'handles': ['HANDLE true', 'HANDLE false'],
}


def log(msg=''):
    print(msg, flush=True)


def pointer():
    """Whether another program can get the mouse: it is taken and let go at once."""
    x11 = ctypes.CDLL('libX11.so.6')
    x11.XOpenDisplay.restype = ctypes.c_void_p
    x11.XDefaultRootWindow.argtypes = [ctypes.c_void_p]
    x11.XDefaultRootWindow.restype = ctypes.c_ulong
    x11.XGrabPointer.argtypes = [ctypes.c_void_p, ctypes.c_ulong, ctypes.c_int, ctypes.c_uint, ctypes.c_int,
                                 ctypes.c_int, ctypes.c_ulong, ctypes.c_ulong, ctypes.c_ulong]
    x11.XCloseDisplay.argtypes = [ctypes.c_void_p]
    display = x11.XOpenDisplay(None)
    if not display:
        return 'no display'
    # (GrabModeAsync twice, and the time now; 0 is GrabSuccess, 1 AlreadyGrabbed)
    status = x11.XGrabPointer(display, x11.XDefaultRootWindow(display), 0, 0, 1, 1, 0, 0, 0)
    x11.XCloseDisplay(display)
    return {0: 'free', 1: 'held'}.get(status, 'status %d' % status)


def judge(case, output, exit_code):
    """(passed, what, detail) for one case, from what the script wrote and how the
    engine ended."""
    lines = output.splitlines()
    wanted = CASES[case] + ['DONE']
    return (lines == wanted and exit_code == 0, case,
            'the script said %r, wanted %r; the engine\'s exit status was %s' % (lines, wanted, exit_code))


def run(engine, case):
    screen, display = grab_menu_check.start_xvfb()
    try:
        env = dict(os.environ, DISPLAY=display, OXT_GRAPHIC_CASE=case, OXT_GRAPHIC_CHECK=os.path.abspath(__file__))
        env.pop('GDK_SCALE', None)
        try:
            done = subprocess.run([engine, SCRIPT], env=env, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=60)
            return judge(case, done.stdout.decode('utf-8', 'replace'), done.returncode)
        except subprocess.TimeoutExpired as e:
            return judge(case, (e.stdout or b'').decode('utf-8', 'replace'), 'none after a minute')
    finally:
        end_process(screen)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--engine', help='the standalone engine to run')
    ap.add_argument('--log', help='write the results to this file too')
    ap.add_argument('--pointer', action='store_true', help='say whether a program holds the mouse of this display')
    args = ap.parse_args(argv)

    if args.pointer:
        print(pointer(), end='')
        return 0
    if not args.engine:
        ap.error('--engine is needed')
    if not sys.platform.startswith('linux'):
        log('The graphic mouse check is for Linux only')
        return 0
    missing = [t for t in ('Xvfb', 'xdotool') if shutil.which(t) is None]
    if missing:
        log('FAIL missing: %s' % ', '.join(missing))
        return 1

    engine = os.path.abspath(args.engine)
    with concurrent.futures.ThreadPoolExecutor(3) as pool:
        results = list(pool.map(lambda case: run(engine, case), CASES))
    lines = ['%s %s%s' % ('PASS' if ok else 'FAIL', what, '' if ok else ': ' + detail) for ok, what, detail in results]
    lines.append('%d of %d checks passed' % (sum(ok for ok, _, _ in results), len(results)))
    text = '\n'.join(lines)
    log(text)
    if args.log:
        with open(args.log, 'w', encoding='utf-8') as f:
            f.write(text + '\n')
    return 0 if all(ok for ok, _, _ in results) else 1


if __name__ == '__main__':
    sys.exit(main())
