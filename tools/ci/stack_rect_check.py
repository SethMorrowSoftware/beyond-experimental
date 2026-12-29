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

"""Check on Linux that a stack has the place and the size a script gave it,
also when the script does not wait in between.

  python tools/ci/stack_rect_check.py --engine FILE
      [--wm mutter,metacity,xfwm4,openbox,none] [--log FILE] [--report-only]

The standalone engine runs tools/ci/stack-rect-check.livecodescript on an
Xvfb screen of its own under each window manager, all of them side by side,
and once without one. The script makes stacks, gives them a rect and opens
them in one go, and changes, hides, shows, closes and opens one that is open.
After each it says the stack's rect and that of its window (xwininfo).

A window manager is a program of its own, which does what it is asked for a
window some time later. The engine took the window's place and size of the
moment for what it would have:

- a stack made, given its rect and gone to in one go was 256 by 256 under
  mutter, GNOME's window manager, 13 times of 15, and higher up by its title
  bar under metacity when it had been closed in between;
- a stack made wider and narrower again in one go stayed wide under all of
  them;
- a stack hidden and shown in one go went up by its title bar under mutter
  and metacity, each time.

- a stack that a script moved to where the window manager does not leave a
  window, off the screen, kept the place it had asked for while the script
  waited: KDE's window manager put it back to where it was, and the engine
  believed that only when some other event came.

A person may have a say as well while a stack opens: one that is maximized,
gets another width from a script and is restored has its size of before again.

Needs Xvfb, dbus-run-session, xdotool, xwininfo, xprop and the window managers.
Exit status 0 when every check passed, 1 otherwise (0 with --report-only, which reports what
failed: a release's run). Only the Python 3 standard library is used.
"""

import argparse
import concurrent.futures
import os
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, 'stack-rect-check.livecodescript')
WMS = {
    'mutter': ['mutter', '--x11', '--replace', '--sm-disable'],
    'metacity': ['metacity', '--replace'],
    'xfwm4': ['xfwm4', '--compositor=off', '--replace'],
    'openbox': ['openbox', '--replace'],
    'none': [],
}
# What the script does with its stacks, and how often it says where one is
# when all goes well
CASES = {
    'made': 8,
    'made-went': 8,
    'made-closed-went': 8,
    'maximized-restored': 1,
    'settled': 1,
    'wider-narrower': 2,
    'taller-shorter': 1,
    'there-and-back': 1,
    'hidden-shown': 4,
    'moved-hidden': 1,
    'closed-opened': 2,
    'larger': 1,
    'smaller': 1,
    'moved': 1,
    'off-the-screen': 3,
}
# The stacks that say their rect in their openStack handler (one that is made is
# open already, so that going to it sends no openStack)
OPEN_CASES = ('made-closed-went',)


def log(msg=''):
    print(msg, flush=True)


def parse(lines):
    """The script's RECT and OPEN lines by case, its MAXIMIZED and its ERROR lines."""
    rects, opened, maximized, errors = {}, {}, [], []
    for line in lines:
        parts = line.split(' ')
        if parts[0] == 'RECT' and len(parts) == 5:
            rects.setdefault(parts[1], []).append(tuple(parts[2:]))
        elif parts[0] == 'OPEN' and len(parts) == 4:
            opened.setdefault(parts[1], []).append(tuple(parts[2:]))
        elif parts[0] == 'MAXIMIZED':
            maximized.append(' '.join(parts[1:]))
        elif parts[0] == 'ERROR':
            errors.append(line[len('ERROR '):])
    return rects, opened, maximized, errors


def judge(lines, has_titles=True):
    """(passed, what, detail) for each thing the script did. Without a window
    manager no window has a title bar to be maximized with."""
    rects, opened, maximized, errors = parse(lines)
    results = [('DONE' in lines and not errors, 'the script ran to its end', 'errors %r, lines %r' % (errors, lines[-5:]))]
    for case, times in CASES.items():
        said = rects.get(case, [])
        wrong = ['the stack %s, its window %s, wanted %s' % (stack, window, wanted)
                 for wanted, stack, window in said if stack != wanted or window != wanted]
        if not wrong and len(said) != times:
            wrong = ['said %d times where it is, not %d' % (len(said), times)]
        results.append((not wrong, '%s: the stack and its window are where they should be' % case, '; '.join(wrong)))
    for case in OPEN_CASES:
        said = opened.get(case, [])
        wrong = ['%s, wanted %s' % (rect, wanted) for wanted, rect in said if rect != wanted]
        if not said:
            wrong = ['openStack was not sent']
        results.append((not wrong, '%s: the stack has its rect in its openStack' % case, '; '.join(wrong)))
    if has_titles:
        results.append((maximized == ['true'], 'two clicks on the title bar maximize a window', 'said %r' % maximized))
    return results


def free_displays(count):
    """Numbers of X displays that no server has."""
    found = []
    for n in range(91, 200):
        if not os.path.exists('/tmp/.X%d-lock' % n) and not os.path.exists('/tmp/.X11-unix/X%d' % n):
            found.append(n)
            if len(found) == count:
                break
    return found


def run(engine, wm, display):
    """The results under one window manager, on a display of its own."""
    folder = tempfile.mkdtemp(prefix='oxt-stack-rect-')
    env = dict(os.environ, DISPLAY=':%d' % display, OXT_SRC_DIR=folder)
    env.pop('GDK_SCALE', None)
    log_file = os.path.join(folder, 'log.txt')
    procs = []

    def start(cmd, **kwargs):
        procs.append(subprocess.Popen(cmd, env=env, **kwargs))
        return procs[-1]

    try:
        quiet = {'stdout': subprocess.DEVNULL, 'stderr': subprocess.DEVNULL}
        start(['Xvfb', ':%d' % display, '-screen', '0', '1440x900x24', '-nolisten', 'tcp'], **quiet)
        time.sleep(1.5)
        if WMS[wm]:
            # (with a session bus of its own: xfwm4 gets its settings from xfconf,
            # and does not start without)
            start(['dbus-run-session', '--'] + WMS[wm], **quiet)
            time.sleep(3)
        with open(os.path.join(folder, 'engine-output.txt'), 'w') as output:
            process = start([engine, SCRIPT], cwd=folder, stdout=output, stderr=subprocess.STDOUT)
            try:
                process.wait(180)
            except subprocess.TimeoutExpired:
                pass
        try:
            with open(log_file, encoding='utf-8', errors='replace') as f:
                lines = f.read().splitlines()
        except OSError:
            lines = []
        return [(ok, '%s: %s' % (wm, what), detail) for ok, what, detail in judge(lines, bool(WMS[wm]))]
    finally:
        for p in reversed(procs):
            if p.poll() is None:
                p.terminate()
                try:
                    p.wait(10)
                except subprocess.TimeoutExpired:
                    p.kill()
                    p.wait()
        shutil.rmtree(folder, ignore_errors=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--engine', required=True, help='the standalone engine to run')
    ap.add_argument('--wm', default=','.join(WMS), help='the window managers, comma-separated ("none": without one)')
    ap.add_argument('--log', help='write the results to this file too')
    ap.add_argument('--report-only', action='store_true',
                    help='report a fault found without failing (a release with a known fault)')
    args = ap.parse_args(argv)

    if not sys.platform.startswith('linux'):
        log('The stack rect check is for Linux only')
        return 0
    engine = os.path.abspath(args.engine)
    wms = [w.strip() for w in args.wm.split(',') if w.strip()]
    missing = [t for t in ('Xvfb', 'dbus-run-session', 'xdotool', 'xwininfo', 'xprop') if shutil.which(t) is None]
    missing += [w for w in wms if w not in WMS or (WMS[w] and shutil.which(WMS[w][0]) is None)]
    if missing:
        log('FAIL missing: %s' % ', '.join(missing))
        return 1

    with concurrent.futures.ThreadPoolExecutor(len(wms)) as pool:
        runs = [pool.submit(run, engine, wm, display) for wm, display in zip(wms, free_displays(len(wms)))]
        results = [result for one in runs for result in one.result()]

    lines = ['%s %s%s' % ('PASS' if ok else 'FAIL', what, (': ' + detail) if detail and not ok else '')
             for ok, what, detail in results]
    failed = [r for r in results if not r[0]]
    lines.append('%d of %d checks passed' % (len(results) - len(failed), len(results)))
    text = '\n'.join(lines)
    log(text)
    if args.log:
        with open(args.log, 'w', encoding='utf-8') as f:
            f.write(text + '\n')
    if failed and not args.report_only:
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
