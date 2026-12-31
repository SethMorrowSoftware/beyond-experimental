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


"""Check on Linux that a stack which changed while it was hidden shows what
it has now: another card, or another colour on its card.

  python tools/ci/hidden_card_check.py --engine FILE [--log FILE]

A hidden stack is not drawn, and the window of one with acceleratedRendering
is painted from its tile cache: once shown, it went on showing what it had
when it was hidden (engine/src/exec-interface-stack.cpp, SetVisible). And one
that was hidden before its last change was drawn is drawn once more, on the
card it is at by then: the layers of that card had their numbers from an
earlier frame, which could be past the end of the tile cache's map
(engine/src/tilecache.cpp, OXTTileCacheRenderScenery). OXTB7, whose IDE draws
every window this way on Linux, ended with a crash as the Property Inspector
opened (LittleNemo on the forum, 2026-12-28, p27994).

The standalone engine runs tools/ci/hidden-card-check.livecodescript on an
Xvfb screen of its own, which writes a PASS or FAIL line for each thing it
checks, then DONE.

Needs Xvfb. Exit status 0 when every check passed, 1 otherwise. Only the
Python 3 standard library is used.
"""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import time

import palette_above_check as pac

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, 'hidden-card-check.livecodescript')


def judge(lines, ended):
    """The lines to write, all of them PASS when it is well"""
    out = [line for line in lines if line != 'DONE']
    if 'DONE' not in lines:
        out.append('FAIL the script ran to its end: %s' % ended)
    return out


def run(engine, script=SCRIPT, variable='OXT_HC_OUT'):
    """What the script wrote to the file that the variable names, judged.
    (selected_text_check.py runs its own this way)"""
    work = tempfile.mkdtemp(prefix='oxt-hidden-card-')
    display = next(':%d' % n for n in range(91, 140) if not os.path.exists('/tmp/.X%d-lock' % n))
    out = os.path.join(work, 'out.txt')
    env = dict(os.environ, DISPLAY=display, **{variable: out})
    env.pop('WAYLAND_DISPLAY', None)
    xvfb = subprocess.Popen(['Xvfb', display, '-screen', '0', '1280x1024x24', '-dpi', '96', '-nolisten', 'tcp'],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        pac.wait_for(lambda: os.path.exists('/tmp/.X11-unix/X' + display[1:]))
        time.sleep(0.5)
        try:
            ended = 'the engine ended with %d' % subprocess.run(
                [engine, script], cwd=work, env=env, timeout=120,
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
        except subprocess.TimeoutExpired:
            ended = 'it ran out of time'
        lines = []
        if os.path.isfile(out):
            with open(out, encoding='utf-8', errors='replace') as f:
                lines = [line.strip() for line in f if line.strip()]
        return judge(lines, ended)
    finally:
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
        pac.log('The hidden card check is for Linux only')
        return 0
    if shutil.which('Xvfb') is None:
        pac.log('Missing: Xvfb')
        return 1

    out = run(os.path.abspath(args.engine))
    for line in out:
        pac.log(line)
        if not line.startswith('PASS') and os.environ.get('GITHUB_ACTIONS'):
            pac.log('::error::hidden card check: %s' % line[5:])
    if args.log:
        os.makedirs(os.path.dirname(os.path.abspath(args.log)), exist_ok=True)
        with open(args.log, 'w', encoding='utf-8') as f:
            f.write('\n'.join(out) + '\n')
    return 0 if all(line.startswith('PASS') for line in out) else 1


if __name__ == '__main__':
    sys.exit(main())
