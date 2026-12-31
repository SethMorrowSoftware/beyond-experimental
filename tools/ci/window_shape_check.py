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

"""A stack larger than the picture of its windowShape, on Linux, with
another window moved over it. What the other window leaves is drawn again
into a bitmap of that piece alone, and the engine cleared what is right of
the picture and below it counted from the window's corner instead of the
piece's: it wrote past the end of the bitmap, and the program ended with
"double free or corruption" or "corrupted size vs. prev_size"
(OXTLinuxStackSurface::Unlock in engine/src/lnxstack.cpp). Two stacks from
the forum ("Hang On A Minute" and "Brain Fudge") ended the IDE so. LiveCode
9.6 has the same code.

  python3 tools/ci/window_shape_check.py --engine standalone --out DIR

Runs tools/ci/window-shape-check.livecodescript as the standalone engine's
stack on an Xvfb screen of its own. The engine must reach the script's end
and exit with 0, and the screen must then show the stack's colour where the
picture is, and not where it is clear, right of it or below it.

Exit status 0 when it does, 1 when not, 2 when the check itself could not
run. Only the Python 3 standard library is used.
"""

import argparse
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from window_opacity_check import start_xvfb  # noqa: E402

SCRIPT = os.path.join(HERE, 'window-shape-check.livecodescript')
STACK_COLOUR = (0, 255, 0)
# The PIXEL lines the script writes
PIXELS = 6


def log(text=''):
    print(text)
    sys.stdout.flush()


def judge(lines, returncode):
    """What is wrong with a run, as a list of lines: log.txt's lines as
    lists of fields, and the engine's exit status (None when it had to be
    stopped)."""
    faults = []
    kinds = [fields[0] for fields in lines]
    if returncode is None:
        faults.append('the engine did not finish')
    elif returncode != 0:
        faults.append('the engine ended with exit status %d' % returncode)
    if 'MOVED' not in kinds:
        faults.append('the engine did not get through the moves')
    for fields in lines:
        if fields[0] == 'ERROR':
            faults.append('the script: %s' % ' '.join(fields[1:]))
        elif fields[0] == 'PIXEL':
            name, expected, colour = fields[1:4]
            is_stack = tuple(int(c) for c in colour.split(',')) == STACK_COLOUR
            if is_stack != (expected == 'stack'):
                faults.append('%s: %s, which is %sthe stack\'s colour' % (name, colour, '' if is_stack else 'not '))
    if not faults and (kinds.count('PIXEL') != PIXELS or 'DONE' not in kinds):
        faults.append('the script did not look at every pixel')
    return faults


def run(engine, out, timeout):
    out = os.path.abspath(out)
    if os.path.isdir(out):
        shutil.rmtree(out)
    os.makedirs(out)
    xvfb, display = start_xvfb()
    if xvfb is None:
        log('::error::Xvfb did not start')
        return 2
    env = dict(os.environ, DISPLAY=display, OXT_WS_DIR=out)
    try:
        with open(os.path.join(out, 'engine-output.txt'), 'wb') as output:
            try:
                returncode = subprocess.run([os.path.abspath(engine), SCRIPT], cwd=out, env=env, stdout=output,
                                            stderr=subprocess.STDOUT, timeout=timeout).returncode
            except subprocess.TimeoutExpired:
                returncode = None
            except OSError as e:
                log('::error::the engine did not start: %s' % e)
                return 2
    finally:
        xvfb.kill()
        xvfb.wait()

    lines = []
    path = os.path.join(out, 'log.txt')
    if os.path.isfile(path):
        with open(path, encoding='utf-8', errors='replace') as f:
            lines = [line.rstrip('\n').split('\t') for line in f if line.strip()]
    for fields in lines:
        log('\t'.join(fields))
    log('--- the engine\'s output (first 3000 bytes)')
    with open(os.path.join(out, 'engine-output.txt'), 'rb') as f:
        log(f.read(3000).decode('utf-8', 'replace'))
    faults = judge(lines, returncode)
    for fault in faults:
        log('::error::a stack larger than its windowShape: %s' % fault)
    if not faults:
        log('Another window moved over a stack larger than its windowShape, and it was drawn right.')
    return 1 if faults else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--engine', required=True, help='the standalone engine (Linux)')
    ap.add_argument('--out', required=True, help='a folder for the run (emptied first)')
    ap.add_argument('--timeout', type=int, default=60, help='seconds for the whole run')
    args = ap.parse_args(argv)
    if shutil.which('Xvfb') is None:
        log('::error::the window shape check needs Xvfb')
        return 2
    return run(args.engine, args.out, args.timeout)


if __name__ == '__main__':
    sys.exit(main())
