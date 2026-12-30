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

"""Check on Linux that a field shows what it should after keys were pressed in
it, between edits that a script makes.

  python tools/ci/field_keys_check.py --engine FILE [--log FILE]

After a key or an edit a field draws only the lines again that it takes to be
changed. When it took too few, the window showed what was there before: with
the arrow keys and Shift a selection that went on from a hidden line was not
to be seen, and two lines of a list could look selected at once. The other
tests of this (tests/lcs/core/field/layout-after-edits.livecodescript) cannot
press the arrow keys.

The standalone engine runs tools/ci/field-keys-check.livecodescript on an Xvfb
screen of its own. The stack presses the keys on the system's keyboard
(xdotool). After each step it compares what the window shows with what it
shows when all of it is drawn again. Two checks are the faults above. The
others do many things by chance, but the same in every run. A line that says
FAIL names all that was done to that field.

It also presses the keys of a scrollbar: Home took each to 0, not to where it
begins. And the keys that paste, the arrow keys while the textArrows are false, and a
key in a field that has just been locked.

Needs Xvfb and xdotool. Exit status 0 when every check passed, 1 otherwise.
"""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from grab_menu_check import log, read_lines, start_xvfb  # noqa: E402

SCRIPT = os.path.join(HERE, 'field-keys-check.livecodescript')
SECONDS = 180


def verdict(lines, exit_code):
    """The checks, as (ok, what it says), from the lines the script wrote. A run
    that did not come to its end is one more that failed."""
    results = [(line.startswith('PASS '), line.split(' ', 1)[1])
               for line in lines if line.startswith(('PASS ', 'FAIL '))]
    if 'END' not in lines:
        state = 'it was stopped after %d seconds' % SECONDS if exit_code is None else 'exit code %s' % exit_code
        results.append((False, 'the script comes to its end: %s' % state))
    return results


def run(engine_path):
    work = tempfile.mkdtemp(prefix='oxt-field-keys-')
    log_path = os.path.join(work, 'log.txt')
    xvfb = engine = None
    try:
        xvfb, display = start_xvfb()
        env = dict(os.environ, DISPLAY=display, OXT_FIELD_KEYS_LOG=log_path)
        engine = subprocess.Popen([engine_path, SCRIPT], env=env, cwd=work,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        end = time.time() + SECONDS
        while time.time() < end and engine.poll() is None:
            time.sleep(0.2)
        return verdict(read_lines(log_path), engine.poll())
    except RuntimeError as e:
        return [(False, str(e))]
    finally:
        for proc in (engine, xvfb):
            if proc is not None and proc.poll() is None:
                proc.kill()
                proc.wait()
        shutil.rmtree(work, ignore_errors=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--engine', required=True, help='the standalone engine to run')
    ap.add_argument('--log', help='write the results to this file too')
    args = ap.parse_args(argv)

    if not sys.platform.startswith('linux'):
        log('The field keys check is for Linux only')
        return 0
    missing = [t for t in ('Xvfb', 'xdotool') if shutil.which(t) is None]
    if missing:
        log('FAIL missing: %s' % ', '.join(missing))
        return 1

    results = run(os.path.abspath(args.engine))
    out = ['%s %s' % ('PASS' if ok else 'FAIL', what) for ok, what in results]
    passed = sum(1 for ok, _ in results if ok)
    out.append('%d of %d checks passed' % (passed, len(results)))
    text = '\n'.join(out)
    log(text)
    if args.log:
        os.makedirs(os.path.dirname(os.path.abspath(args.log)), exist_ok=True)
        with open(args.log, 'w', encoding='utf-8') as f:
            f.write(text + '\n')
    return 0 if passed == len(results) else 1


if __name__ == '__main__':
    sys.exit(main())
