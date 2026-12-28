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

"""Check on Linux what the pointer tool does with the system's mouse when a script
comes between.

  python tools/ci/pointer_tool_mouse_check.py --engine FILE [--log FILE]

The standalone engine runs tools/ci/pointer-tool-mouse-check.livecodescript on
Xvfb screens of its own, once for each case, with the system's mouse
(xdotool). A case says what is done with the mouse, and perhaps the message
whose handler comes between and what that does: in "copy newButton released" a
button is copied with the Control key, and the mouse button comes up while the
copy's handler of newButton waits.

Only the system's mouse can do that. The pointer goes on while a handler waits
or a dialog is open, or the button comes up, and the engine has to know of it
when the handler is through. It did not for copies, which went on with the
pointer then without a button, nor for a copy in a group, which stopped after
its first step, nor for an object that a handler had taken out of the pointer's
hand, nor when a menu that a handler had opened got the release, or the right
button was clicked meanwhile.

What scripts can do in the middle of a drag by the drag command is in
tests/lcs/core/interface/pointer-tool-handlers.livecodescript, for all systems.

Needs Xvfb and xdotool. Exit status 0 when every check passed, 1 otherwise.
Only the Python 3 standard library is used.
"""

import argparse
import concurrent.futures
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import grab_menu_check  # noqa: E402
from run_engine_tests import end_process  # noqa: E402

SCRIPT = os.path.join(HERE, 'pointer-tool-mouse-check.livecodescript')

# The messages that come when an object is moved, sized, copied or made, and when a frame
# is drawn around it
MOVED = 'mouseDown {0},selectedObjectChanged {0},moveControl {0},mouseUp {0}'
SIZED = 'mouseDown {0},resizeControl {0},mouseUp {0}'
COPIED = ('mouseDown {0},selectedObjectChanged {0},newButton {0},selectedObjectChanged {0},'
          'moveControl {0},mouseUp {0}')
MADE = 'mouseDown {0},selectedObjectChanged {0},newButton {0},mouseUp {0}'
DRAWN = 'mouseDown Card,selectedObjectChanged {0},mouseUp Card'
# The mouse button comes up before the pointer has the copy
COPIED_TOO_LATE = ('mouseDown {0},selectedObjectChanged {0},newButton {0},mouseUp {0},'
                   'selectedObjectChanged {0},moveControl {0}')

# For each case the object that is selected at the end, the messages, and each object that has
# another place then
CASES = {
    'move': ('Button', MOVED, 'Button 70,70,150,110'),
    'size': ('Button', SIZED, 'Button 40,40,140,100'),
    'copy': ('Button', COPIED, 'Button 70,70,150,110'),
    'copy-in-group': ('One', COPIED, 'One 210,210,250,240'),
    'new': ('New', MADE, 'New 340,60,391,101'),
    'frame': ('Button', DRAWN, ''),

    # The mouse button comes up while a handler waits
    'move mouseDown released': (
        'Button', 'mouseDown {0},mouseUp {0},selectedObjectChanged {0}', ''),
    'move mouseMove released': ('Button', MOVED, 'Button 50,50,130,90'),
    'size mouseMove released': ('Button', SIZED, 'Button 40,40,130,90'),
    'copy newButton released': ('Button', COPIED_TOO_LATE, 'Button 50,50,130,90'),
    'copy mouseMove released': (
        'Button', 'mouseDown {0},selectedObjectChanged {0},newButton {0},selectedObjectChanged {0},'
        'mouseUp {0},moveControl {0}', 'Button 50,50,130,90'),
    'copy-in-group newButton released': ('One', COPIED_TOO_LATE, 'One 205,205,245,235'),
    'new mouseMove released': ('New', MADE, 'New 340,60,341,61'),
    'frame mouseMove released': ('Button', DRAWN, ''),

    # The pointer goes on while a handler waits
    'move mouseMove moved': ('Button', MOVED, 'Button 70,70,150,110'),
    'copy newButton moved': ('Button', COPIED, 'Button 70,70,150,110'),
    'copy-in-group newButton moved': ('One', COPIED, 'One 210,210,250,240'),

    # And the mouse button comes up there
    'move mouseMove moved-released': ('Button', MOVED, 'Button 80,80,160,120'),
    'size mouseMove moved-released': ('Button', SIZED, 'Button 40,40,160,120'),
    'copy newButton moved-released': ('Button', COPIED_TOO_LATE, 'Button 80,80,160,120'),
    'copy-in-group newButton moved-released': ('One', COPIED_TOO_LATE, 'One 235,235,275,265'),

    # It comes up while a handler has a dialog open
    'move mouseMove dialog': ('Button', MOVED, 'Button 50,50,130,90'),
    'size mouseMove dialog': ('Button', SIZED, 'Button 40,40,130,90'),
    'copy newButton dialog': ('Button', COPIED_TOO_LATE, 'Button 50,50,130,90'),
    'copy-in-group newButton dialog': ('One', COPIED_TOO_LATE, 'One 205,205,245,235'),
    'new mouseMove dialog': ('New', MADE, 'New 340,60,341,61'),
    'frame mouseMove dialog': ('Button', DRAWN, ''),

    # The right button is clicked meanwhile. Its mouseUp comes too
    'move mouseMove right-click': (
        'Button', 'mouseDown {0},selectedObjectChanged {0},mouseUp {0},moveControl {0},mouseUp {0}',
        'Button 70,70,150,110'),
    'size mouseMove right-click': (
        'Button', 'mouseDown {0},mouseUp {0},resizeControl {0},mouseUp {0}', 'Button 40,40,140,100'),
    'copy mouseMove right-click': (
        'Button', 'mouseDown {0},selectedObjectChanged {0},newButton {0},selectedObjectChanged {0},'
        'mouseUp {0},moveControl {0},mouseUp {0}', 'Button 70,70,150,110'),
    'new mouseMove right-click': (
        'New', 'mouseDown {0},selectedObjectChanged {0},mouseUp {0},newButton {0},mouseUp {0}',
        'New 340,60,391,101'),

    # A handler opens a menu, which gets the pointer and the release from there on
    'move mouseDown menu': (
        'Button', 'mouseDown {0},selectedObjectChanged {0},mouseUp {0},mouseUp Menu', ''),
    'size mouseDown menu': ('Button', SIZED + ',mouseUp Menu', ''),
    'copy newButton menu': ('Button', COPIED + ',mouseUp Menu', 'Button 50,50,130,90'),
    'copy-in-group newButton menu': ('One', COPIED + ',mouseUp Menu', 'One 205,205,245,235'),
    'move mouseMove stack-menu': ('Button', MOVED + ',mouseUp Menu card', 'Button 50,50,130,90'),
    'size mouseMove stack-menu': ('Button', SIZED + ',mouseUp Menu card', 'Button 40,40,130,90'),
    'copy mouseMove stack-menu': ('Button', COPIED + ',mouseUp Menu card', 'Button 50,50,130,90'),
    'new mouseMove stack-menu': ('New', MADE + ',mouseUp Menu card', 'New 340,60,341,61'),

    # A handler takes the object out of the pointer's hand
    'move mouseDown visits': ('Button', MOVED, 'Button 70,70,150,110'),
    'size mouseDown visits': (
        'Button', 'mouseDown {0},selectedObjectChanged {0},resizeControl {0},mouseUp {0}', 'Button 40,40,140,100'),
    'move mouseDown groups': ('Button', MOVED, 'New group 66,66,154,114;Button 70,70,150,110'),
    'size mouseDown groups': (
        'Button', 'mouseDown {0},selectedObjectChanged {0},resizeControl {0},mouseUp {0}',
        'New group 36,36,144,104;Button 40,40,140,100'),
    'copy-in-group mouseDown ungroups': (
        'One,Two', 'mouseDown One,selectedObjectChanged One,selectedObjectChanged Two,newButton One,'
        'newButton Two,selectedObjectChanged One,moveControl One,mouseUp One',
        'One 210,210,250,240;Two 270,260,310,300'),
    'move mouseDown chooses': (
        'Button', 'mouseDown {0},selectedObjectChanged {0},mouseUp {0},moveControl {0}', 'Button 70,70,150,110'),
    'copy mouseDown chooses': (
        'Button', 'mouseDown {0},selectedObjectChanged {0},newButton {0},selectedObjectChanged {0},'
        'mouseUp {0},moveControl {0}', 'Button 70,70,150,110'),
    # (The first mouseUp is the click's)
    'move selectedObjectChanged clicks': (
        'Button', 'mouseDown {0},selectedObjectChanged {0},mouseUp {0},moveControl {0},mouseUp {0}',
        'Button 70,70,150,110'),
    'copy newButton clicks': (
        'Button', 'mouseDown {0},selectedObjectChanged {0},newButton {0},mouseUp {0},selectedObjectChanged {0},'
        'moveControl {0},mouseUp {0}', 'Button 70,70,150,110'),
}


def log(msg=''):
    print(msg, flush=True)


def wanted(case):
    """What the script says when all goes well: at the end nothing goes with the pointer."""
    selected, messages, changed = CASES[case]
    return ['MESSAGES ' + messages.format(selected), 'CHANGED ' + changed, 'SELECTED ' + selected, 'THEN ', 'DONE']


def judge(case, output, exit_code):
    """(passed, what, detail) for one case, from what the script wrote and how the
    engine ended."""
    lines = output.splitlines()
    return (lines == wanted(case) and exit_code == 0, case,
            'the script said %r, wanted %r; the engine\'s exit status was %s' % (lines, wanted(case), exit_code))


def run(engine, case):
    screen, display = grab_menu_check.start_xvfb()
    try:
        env = dict(os.environ, DISPLAY=display, OXT_POINTER_CASE=case)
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
    ap.add_argument('--engine', required=True, help='the standalone engine to run')
    ap.add_argument('--log', help='write the results to this file too')
    args = ap.parse_args(argv)

    if not sys.platform.startswith('linux'):
        log('The pointer tool mouse check is for Linux only')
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
