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

"""A session of GNOME on Wayland without a screen, for the check of what runs in one
(gnome_check.py).

GNOME's Shell is what Wayland's programs talk to. It shows their windows and those of
programs for X11, for which it starts Xwayland, and what is typed, copied and dragged goes
through it. This is the real one, with a monitor that is only in its memory.

The pointer and the keyboard are those that the Shell gives to a program for remote
desktops, so a key and a click go the way that a user's go. What the windows are, the Shell
says itself: it runs lines of JavaScript here.

The session has a bus, a home folder, settings and an input method (IBus) of its own, and
nothing of a desktop that it is started on.

Needs gnome-shell, gnome-settings-daemon (it tells X11's programs what the settings are),
ibus and python3-gi. The Shell has to be GNOME 41's or a later one.
"""

import json
import os
import signal
import subprocess
import time

SCREEN = '1280x1024'
XSETTINGS = '/usr/libexec/gsd-xsettings'
# What programs get of the environment that this runs in
KEPT = ('PATH', 'LANG', 'LC_ALL', 'LD_LIBRARY_PATH', 'USER', 'LOGNAME', 'TMPDIR')
# So that nothing is asked at the first start, and the screen does not go dark
QUIET = (('org.gnome.desktop.session', 'idle-delay', '0'),
         ('org.gnome.shell', 'welcome-dialog-last-shown-version', "'99'"))
# The numbers that Linux gives to the keys (linux/input-event-codes.h). What each types is up to
# the keyboard's layout
KEYS = {'escape': 1, 'e': 18, 'return': 28, 'control': 29, 'a': 30, 'apostrophe': 40, 'grave': 41, 'shift': 42,
        'c': 46, 'v': 47, 'n': 49, 'space': 57}
LEFT_BUTTON = 0x110

REMOTE = 'org.gnome.Mutter.RemoteDesktop'
WINDOWS = '''global.get_window_actors().map(a => a.meta_window).filter(w => !w.is_override_redirect()).map(w => {
    const f = w.get_frame_rect(), of = w.get_transient_for();
    return { title: w.get_title(), x11: w.get_client_type() == imports.gi.Meta.WindowClientType.X11,
             frame: [f.x, f.y, f.width, f.height], focus: w.has_focus(), of: of ? of.get_title() : null }; })'''
MOVE = '''(() => { const w = global.get_window_actors().map(a => a.meta_window).find(w => w.get_title() == %s);
    if (!w) return false;
    w.move_frame(true, %d, %d); w.activate(global.get_current_time()); return true; })()'''


class NoSession(RuntimeError):
    pass


def environment(folder):
    """What the programs of a session in that folder get. The two buses are its own as well: the
    Shell does not start without the system's, and this one has nothing on it."""
    env = {name: os.environ[name] for name in KEPT if name in os.environ}
    env.update({
        'HOME': os.path.join(folder, 'home'), 'XDG_RUNTIME_DIR': os.path.join(folder, 'run'),
        'DBUS_SESSION_BUS_ADDRESS': 'unix:path=' + os.path.join(folder, 'run', 'bus'),
        'DBUS_SYSTEM_BUS_ADDRESS': 'unix:path=' + os.path.join(folder, 'run', 'system-bus'),
        'XDG_CURRENT_DESKTOP': 'GNOME', 'XDG_SESSION_DESKTOP': 'gnome', 'XDG_SESSION_TYPE': 'wayland',
        'XDG_DATA_DIRS': '/usr/local/share:/usr/share', 'GSETTINGS_BACKEND': 'dconf', 'LIBGL_ALWAYS_SOFTWARE': '1'})
    return env


class Session:
    def __init__(self, folder, settings=()):
        """Starts one whose files are in that folder. The settings are (schema, key, value)."""
        from gi.repository import Gio, GLib
        self.glib = GLib
        self.programs = []
        self.bus = self.remote = None
        self.env = environment(folder)
        done = os.path.join(self.env['HOME'], '.config', 'gnome-initial-setup-done')
        os.makedirs(os.path.dirname(done))
        os.makedirs(self.env['XDG_RUNTIME_DIR'], 0o700)
        with open(done, 'w', encoding='utf-8') as f:
            f.write('yes')
        buses = [self.env['DBUS_%s_BUS_ADDRESS' % name] for name in ('SESSION', 'SYSTEM')]
        self.log = open(os.path.join(folder, 'session.log'), 'wb')
        try:
            for bus in buses:
                self.start(['dbus-daemon', '--session', '--address=' + bus, '--nofork', '--nopidfile'])
            self.wait_until(lambda: all(os.path.exists(bus.partition('=')[2]) for bus in buses), 'its buses')
            for schema, key, value in (*QUIET, *settings):
                self.set(schema, key, value)
            self.bus = Gio.DBusConnection.new_for_address_sync(
                buses[0], Gio.DBusConnectionFlags.AUTHENTICATION_CLIENT | Gio.DBusConnectionFlags.MESSAGE_BUS_CONNECTION)
            self.start(['gnome-shell', '--headless', '--wayland', '--unsafe-mode', '--virtual-monitor', SCREEN])
            self.wait_until(self.is_up, "GNOME's Shell", 90)
            for name in ('DISPLAY', 'WAYLAND_DISPLAY', 'XAUTHORITY'):
                value = self.js("imports.gi.GLib.getenv('%s')" % name)
                if value:
                    self.env[name] = value
            self.start([XSETTINGS])
            self.remote = self.call(REMOTE, '/org/gnome/Mutter/RemoteDesktop', REMOTE, 'CreateSession')[0]
            self.act('Start')
            # (it has a pointer and a keyboard once each has been used, which programs have to hear of. With
            # GNOME 50 none hears of the first click. In the middle there is nothing yet that it opens)
            self.click(*(int(n) // 2 for n in SCREEN.split('x')))
            self.keys('shift')
            time.sleep(1)
        except BaseException:
            self.end()
            raise

    def end(self):
        for program in reversed(self.programs):
            try:
                os.killpg(program.pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
            program.wait()
        self.log.close()

    def start(self, command):
        """A program of the session. It ends with it, and so does what it starts."""
        program = subprocess.Popen(command, env=self.env, stdin=subprocess.DEVNULL, stdout=self.log, stderr=self.log,
                                   start_new_session=True)
        self.programs.append(program)
        return program

    def set(self, schema, key, value):
        subprocess.run(['gsettings', 'set', schema, key, value], env=self.env, stdout=self.log, stderr=self.log)

    def wait_until(self, is_so, what, seconds=20):
        """What is_so() gives once that is something"""
        end = time.time() + seconds
        while True:
            is_there = is_so()
            if is_there:
                return is_there
            if any(program.poll() is not None for program in self.programs):
                raise NoSession('a program of the session ended: %s' % ', '.join(
                    '%s with %s' % (program.args[0], program.returncode)
                    for program in self.programs if program.poll() is not None))
            if time.time() > end:
                raise NoSession('waited %d seconds for %s' % (seconds, what))
            time.sleep(0.05)

    # The Shell

    def call(self, name, path, interface, method, kinds=None, *values):
        given = self.glib.Variant(kinds, values) if kinds else None
        return self.bus.call_sync(name, path, interface, method, given, None, 0, 20000, None).unpack()

    def js(self, code):
        """What a line of JavaScript is in the Shell"""
        is_done, text = self.call('org.gnome.Shell', '/org/gnome/Shell', 'org.gnome.Shell', 'Eval', '(s)', code)
        if not is_done:
            raise NoSession('the Shell says %s to: %s' % (text, code))
        return json.loads(text) if text else None

    def is_up(self):
        """Whether it shows the windows. (It shows them all beside each other at first.)"""
        try:
            return self.js('Main.layoutManager._startingUp || Main.overview.animationInProgress ? false : '
                           'Main.overview.visible ? (Main.overview.hide(), false) : true')
        except (self.glib.Error, NoSession):
            return False

    def windows(self):
        """Those of programs, the one in front last: "title", whether it is of X11 ("x11"), its
        "frame", whether it has the keyboard ("focus"), and the title of the one that it is a
        dialog of ("of")"""
        return self.js(WINDOWS)

    def window(self, title):
        return next((window for window in self.windows() if window['title'] == title), None)

    def menus(self):
        """How many windows there are that X11's programs show themselves, without the desktop: menus
        and tooltips"""
        return self.js('global.get_window_actors().filter(a => a.meta_window.is_override_redirect()).length')

    def place(self, title, x, y):
        """Puts a window there, once it is shown, and gives it the keyboard"""
        self.wait_until(lambda: self.window(title), 'the window "%s"' % title)
        time.sleep(0.2)
        self.js(MOVE % (json.dumps(title), x, y))
        self.wait_until(lambda: self.window(title)['frame'][:2] == [x, y] and self.window(title)['focus'],
                        'the window "%s" at its place' % title)
        time.sleep(0.2)

    def picture(self, x, y, width, height):
        """What the screen shows there, as a PNG file's data"""
        path = os.path.join(self.env['XDG_RUNTIME_DIR'], 'picture.png')
        done, path = self.call('org.gnome.Shell.Screenshot', '/org/gnome/Shell/Screenshot', 'org.gnome.Shell.Screenshot',
                               'ScreenshotArea', '(iiiibs)', x, y, width, height, False, path)
        if not done:
            raise NoSession('the Shell makes no picture of the screen')
        with open(path, 'rb') as f:
            return f.read()

    def has_accents(self):
        """Waits until an accent and its letter are put together. The Shell has IBus do that, but now
        and then it says so before IBus listens, and no program gets an accent in that session."""
        def ibus(*engine):
            return subprocess.run(['ibus', 'engine', *engine], env=self.env, stdout=self.log, stderr=self.log).returncode == 0
        self.wait_until(lambda: ibus() or ibus('xkb:us:intl:eng'), 'IBus')

    # The user

    def act(self, method, kinds=None, *values):
        self.call(REMOTE, self.remote, REMOTE + '.Session', method, kinds, *values)

    def keys(self, *names):
        """These together: the last is pressed while the others are held"""
        for down in (True, False):
            for name in names if down else reversed(names):
                self.act('NotifyKeyboardKeycode', '(ub)', KEYS[name], down)
                time.sleep(0.02)

    def move(self, x, y):
        for _ in range(5):
            at = self.js('global.get_pointer()')
            if (round(at[0]), round(at[1])) == (x, y):
                break
            self.act('NotifyPointerMotionRelative', '(dd)', float(x - at[0]), float(y - at[1]))
            time.sleep(0.02)

    def press(self, down):
        self.act('NotifyPointerButton', '(ib)', LEFT_BUTTON, down)
        time.sleep(0.05)

    def click(self, x, y):
        self.move(x, y)
        self.press(True)
        self.press(False)

    def drag(self, start, end, steps=12):
        """From one place to another, as slowly as programs need it to take part"""
        self.move(*start)
        self.press(True)
        time.sleep(0.1)
        for n in range(1, steps + 1):
            self.move(*(round(a + (b - a) * n / steps) for a, b in zip(start, end)))
            time.sleep(0.03)
        time.sleep(0.4)
        self.press(False)
