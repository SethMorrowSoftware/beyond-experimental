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

"""Check on Linux that a handler can close its stack, go to another card or
delete the menu while a menu is open, and that the program goes on then. And
that an open menu closes when another program gets the keyboard.

  python tools/ci/menu_handlers_check.py --engine FILE [--log FILE]

The standalone engine runs tools/ci/menu-handlers-check.livecodescript on an
Xvfb screen, once for each case below. This script opens the menu of the
button with the system's mouse and uses it with the mouse or the keyboard
(xdotool). A handler of one of the messages that come then does what the case
says. The engine crashed at that up to 0.2.10, or the program took no more
clicks. A case passes when the handler did it, the engine is still running, a
click on a button of another stack arrives, and no menu is open any more. In
the last one the handler deletes a stack that has nothing to do with the menu,
which has to go on. Up to 0.2.10 it stayed on the screen, and what was chosen
in it did not arrive.

The runs after them have no handler. A menu is open, and the keyboard goes
somewhere else. Where the desktop is one of Wayland a program for X11 hears no
more than that when the user clicks a program for Wayland, and the menu stayed
open in front of it. This script stands in for the window manager there, as in
palette_above_check.py. (gnome_check.py clicks such a program in GNOME.)

tests/lcs/core/interface/menus-and-handlers.livecodescript has the same with
the engine's own "click" and "type", which take another way than the events
of the system.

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
from grab_menu_check import log, read_lines, start_xvfb, wait_for, x  # noqa: E402
from palette_above_check import Screen  # noqa: E402

SCRIPT = os.path.join(HERE, 'menu-handlers-check.livecodescript')

CLOSES = 'closes the stack'
AGAIN = 'opens the stack again'
LEAVES = 'leaves the card'
DELETES = 'deletes the menu'
OTHER = 'deletes another stack'

# The kind of menu, how it is used, the message and what its handler does
CASES = (
    ('pulldown', 'keys', 'rawKeyDown', CLOSES),
    ('pulldown', 'keys', 'returnKey', LEAVES),
    ('popup', 'keys', 'arrowKey', CLOSES),
    ('popup', 'keys', 'rawKeyDown', AGAIN),
    ('option', 'keys', 'arrowKey', LEAVES),
    ('option', 'keys', 'returnKey', AGAIN),
    ('panel', 'keys', 'arrowKey', CLOSES),
    ('panel', 'keys', 'rawKeyDown', DELETES),
    ('panel', 'click', 'suspendStack', CLOSES),
    ('panel', 'click', 'mouseUp', DELETES),
    ('panel', 'drag', 'focusOut', DELETES),
    ('panel', 'drag', 'mouseUp', DELETES),
    ('command', 'click', 'focusIn', CLOSES),
    ('command', 'click', 'focusIn', AGAIN),
    ('command', 'keys', 'rawKeyDown', LEAVES),
    ('pulldown', 'drag', 'mouseLeave', OTHER),
)

# Places on the screen
BUTTON = (160, 140)
ITEM = (165, 185)
PLAIN = (700, 140)
BESIDE = (900, 700)

# What X says of the keyboard when no window has it, and when it goes with the mouse
NONE, POINTER_ROOT = 0, 1
# The window manager's name, who has the keyboard, where the mouse is, and if the menu stays open
KEYBOARD = (
    ('no window manager, the keyboard goes with the mouse', None, POINTER_ROOT, BESIDE, True),
    ('labwc, the mouse goes into the menu', 'wlroots wm', POINTER_ROOT, ITEM, True),
    ('labwc, a program for Wayland is clicked', 'wlroots wm', POINTER_ROOT, BESIDE, False),
    ('another window manager, a program for Wayland is clicked', 'GNOME Shell', NONE, BESIDE, False),
)


def steps_of(how):
    """What is done with the mouse and the keyboard, as xdotool's words."""
    at_button = ('mousemove', str(BUTTON[0]), str(BUTTON[1]))
    at_item = ('mousemove', str(ITEM[0]), str(ITEM[1]))
    if how == 'keys':
        return (at_button, ('click', '1'), ('key', 'Down'), ('key', 'Down'), ('key', 'Return'), ('key', 'Escape'))
    if how == 'click':
        return (at_button, ('click', '1'), at_item, ('click', '1'))
    return (at_button, ('mousedown', '1'), at_item, ('mouseup', '1'))


def verdict(name, lines, exit_code, picks=False):
    """The check of one case, as (ok, what, detail): from the lines that the
    script wrote and the engine's exit code (None while it runs). picks: the
    menu has to go on, so that a menuPick comes."""
    clicks = [l[len('CLICK '):] for l in lines if l.startswith('CLICK ')]
    did = 'DEED' in lines
    if exit_code is not None:
        return [(False, name, 'the engine ended with exit code %s' % exit_code)]
    if not did:
        return [(False, name, 'its handler did nothing: %s' % (' | '.join(lines) or '(no lines)'))]
    if picks and 'PICK' not in lines:
        return [(False, name, 'nothing was chosen in the menu: %s' % ' | '.join(lines))]
    if not clicks:
        return [(False, name, 'the program takes no more clicks')]
    if clicks[-1] != '""':
        return [(False, name, 'a menu is still open: %s' % clicks[-1])]
    return [(True, name, '')]


def run_case(engine_path, env, case):
    kind, how, message, deed = case
    name = '%s menu, %s: %s %s' % (kind, how, message, deed)
    work = tempfile.mkdtemp(prefix='oxt-menu-handlers-')
    log_path = os.path.join(work, 'log.txt')
    engine = None
    try:
        x(['xdotool', 'mousemove', '900', '700'], env)
        env = dict(env, OXT_MENU_HANDLERS_LOG=log_path, OXT_MENU_HANDLERS_KIND=kind,
                   OXT_MENU_HANDLERS_MESSAGE=message, OXT_MENU_HANDLERS_DEED=deed)
        engine = subprocess.Popen([engine_path, SCRIPT], env=env, cwd=work,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        if not wait_for(log_path, 'READY', engine):
            return [(False, name, 'no READY line (engine exit code %s)' % engine.poll())]
        time.sleep(0.3)
        for step in steps_of(how):
            x(['xdotool'] + list(step), env)
            time.sleep(0.12)
        # (The first click only closes a menu that is still open)
        end = time.time() + 5
        x(['xdotool', 'mousemove', str(PLAIN[0]), str(PLAIN[1])], env)
        while engine.poll() is None and time.time() < end:
            time.sleep(0.2)
            if any(l.startswith('CLICK ') for l in read_lines(log_path)):
                break
            x(['xdotool', 'click', '1'], env)
        return verdict(name, read_lines(log_path), engine.poll(), deed == OTHER)
    finally:
        if engine is not None and engine.poll() is None:
            engine.kill()
            engine.wait()
        shutil.rmtree(work, ignore_errors=True)


def keyboard_verdict(name, lines, exit_code, stays):
    """The check of a run whose keyboard went away, as (ok, what, detail): from
    the lines there were after one click on the plain button. An open menu
    takes that one, and only closes at it."""
    name = '%s: an open menu %s' % (name, 'stays' if stays else 'closes')
    if exit_code is not None:
        return [(False, name, 'the engine ended with exit code %s' % exit_code)]
    closed = 'CLICK ""' in lines
    return [(closed != stays, name, 'it closed' if closed else 'it stayed open')]


def run_keyboard(engine_path, case):
    name, wm_name, keyboard, mouse, stays = case
    work = tempfile.mkdtemp(prefix='oxt-menu-handlers-')
    log_path = os.path.join(work, 'log.txt')
    xvfb, display = start_xvfb()
    engine = screen = None
    try:
        screen = Screen(display)
        if wm_name:
            screen.start_wm(wm_name)
        env = dict(os.environ, DISPLAY=display, OXT_MENU_HANDLERS_LOG=log_path, OXT_MENU_HANDLERS_KIND='option',
                   OXT_MENU_HANDLERS_MESSAGE='rawKeyUp', OXT_MENU_HANDLERS_DEED='nothing')
        x(['xdotool', 'mousemove', *map(str, BESIDE)], env)
        engine = subprocess.Popen([engine_path, SCRIPT], env=env, cwd=work,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        if not wait_for(log_path, 'READY', engine):
            return [(False, name, 'no READY line (engine exit code %s)' % engine.poll())]
        time.sleep(0.3)
        screen.focus(int(next(l for l in read_lines(log_path) if l.startswith('WINDOW ')).split()[1]))
        for step in (('mousemove', *map(str, BUTTON)), ('click', '1'), ('mousemove', *map(str, mouse))):
            x(['xdotool', *step], env)
            time.sleep(0.3)
        screen.focus(keyboard)
        time.sleep(0.5)
        x(['xdotool', 'mousemove', *map(str, PLAIN)], env)
        time.sleep(0.2)
        x(['xdotool', 'click', '1'], env)
        time.sleep(0.5)
        return keyboard_verdict(name, read_lines(log_path), engine.poll(), stays)
    finally:
        if engine is not None and engine.poll() is None:
            engine.kill()
            engine.wait()
        if screen is not None:
            screen.close()
        xvfb.kill()
        xvfb.wait()
        shutil.rmtree(work, ignore_errors=True)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--engine', required=True, help='the standalone engine to run')
    ap.add_argument('--log', help='write the results to this file too')
    args = ap.parse_args(argv)

    if not sys.platform.startswith('linux'):
        log('The check of handlers and menus is for Linux only')
        return 0
    missing = [t for t in ('Xvfb', 'xdotool') if shutil.which(t) is None]
    if missing:
        log('FAIL missing: %s' % ', '.join(missing))
        return 1

    results = []
    xvfb = None
    try:
        xvfb, display = start_xvfb()
        env = dict(os.environ, DISPLAY=display)
        for case in CASES:
            results.extend(run_case(os.path.abspath(args.engine), env, case))
        for case in KEYBOARD:
            results.extend(run_keyboard(os.path.abspath(args.engine), case))
    except RuntimeError as e:
        results.append((False, 'the run', str(e)))
    finally:
        if xvfb is not None and xvfb.poll() is None:
            xvfb.kill()
            xvfb.wait()

    lines = ['%s %s%s' % ('PASS' if ok else 'FAIL', what, (': ' + detail) if detail and not ok else '')
             for ok, what, detail in results]
    failed = [r for r in results if not r[0]]
    lines.append('%d of %d checks passed' % (len(results) - len(failed), len(results)))
    text = '\n'.join(lines)
    log(text)
    if args.log:
        os.makedirs(os.path.dirname(os.path.abspath(args.log)), exist_ok=True)
        with open(args.log, 'w', encoding='utf-8') as f:
            f.write(text + '\n')
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
