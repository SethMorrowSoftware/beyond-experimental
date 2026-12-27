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

"""The login box of the browser widget on Windows, for media_check.py: pages
that need a login, and what looks at the box and answers it.

tools/ci/media-check.livecodescript opens the pages (checkLogin). The box is
no stack but a dialog of Windows (libbrowser/src/libbrowser_cef_win.cpp), so
the script cannot see it. It writes what it wants into the file
<OXT_MEDIA_LOGIN>.<n>, n counting from 1, and goes on handling messages, which
the box needs too. A thread of media_check.py does it and writes what came of
it into <OXT_MEDIA_LOGIN>.<n>.done:

  look             wait for a box: "box", and a line for each thing it says
  login NAME WORD  type these into the box and press Log In: "closed"
  cancel           press Cancel: "closed"
  gone             wait until there is no box: "gone"

When that has not come after SECONDS it is "no box" or "still open". Only the
Python 3 standard library is used.
"""

import base64
import os
import threading
import time

# PATH/AREA/ is a page that opens with this login, and each area asks for it
# anew. Without it there is a page that has a picture of the same area, for
# which nobody must be asked again.
PATH = '/login/'
NAME, WORD = 'oxt', 'sesame'
SECONDS = 15


def login_page(path, authorization):
    """The answer to a request for a page below PATH: its status, its headers
    and its HTML."""
    area = path[len(PATH):].split('/')[0]
    login = base64.b64encode(('%s:%s' % (NAME, WORD)).encode('ascii')).decode('ascii')
    if authorization == 'Basic ' + login:
        return 200, {}, '<h1>welcome to %s</h1>' % area
    return (401, {'WWW-Authenticate': 'Basic realm="the area %s"' % area},
            '<h1>no entry to %s</h1><img src="%s%s/picture">' % (area, PATH, area))


class Boxes:
    """The login boxes on the screen (user32, through ctypes)."""

    TITLE = 'Authentication Required'
    # The box's controls (libbrowser_win.rc.h), and Windows' own two buttons
    TEXTS = (('reason', 1000), ('realm', 1001), ('secure', 1002))
    USERNAME, PASSWORD = 1003, 1004
    IDOK, IDCANCEL = 1, 2
    WM_SETTEXT, WM_GETTEXT, WM_COMMAND = 0x000C, 0x000D, 0x0111
    GW_OWNER, GWL_STYLE, ES_PASSWORD = 4, -16, 0x0020

    def __init__(self):
        import ctypes
        from ctypes import wintypes
        self.ct = ctypes
        self.user32 = ctypes.WinDLL('user32')
        self.user32.FindWindowW.argtypes = [wintypes.LPCWSTR, wintypes.LPCWSTR]
        self.user32.FindWindowW.restype = wintypes.HWND
        self.user32.GetDlgItem.argtypes = [wintypes.HWND, ctypes.c_int]
        self.user32.GetDlgItem.restype = wintypes.HWND
        self.user32.GetWindow.argtypes = [wintypes.HWND, wintypes.UINT]
        self.user32.GetWindow.restype = wintypes.HWND
        self.user32.GetWindowLongW.argtypes = [wintypes.HWND, ctypes.c_int]
        for name in ('IsWindow', 'IsWindowVisible', 'IsWindowEnabled'):
            getattr(self.user32, name).argtypes = [wintypes.HWND]
        self.user32.SendMessageTimeoutW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, ctypes.c_void_p,
                                                    wintypes.UINT, wintypes.UINT, ctypes.c_void_p]
        self.user32.SendMessageTimeoutW.restype = ctypes.c_ssize_t

    def send(self, window, message, number=0, buffer=None):
        # (with a limit, for an engine that no longer handles messages)
        self.user32.SendMessageTimeoutW(window, message, number, buffer, 0, 5000, None)

    def find(self):
        """The box that is open, or None."""
        box = self.user32.FindWindowW('#32770', self.TITLE)
        return box if box and self.user32.IsWindowVisible(box) else None

    def is_open(self, box):
        return bool(self.user32.IsWindow(box))

    def says(self, box):
        """What the box says, as lines of NAME=VALUE."""
        lines = []
        for name, item in self.TEXTS:
            buffer = self.ct.create_unicode_buffer(1000)
            self.send(self.user32.GetDlgItem(box, item), self.WM_GETTEXT, len(buffer), buffer)
            lines.append('%s=%s' % (name, buffer.value))
        style = self.user32.GetWindowLongW(self.user32.GetDlgItem(box, self.PASSWORD), self.GWL_STYLE)
        lines.append('password=%s' % ('hidden' if style & self.ES_PASSWORD else 'shown'))
        stack = self.user32.GetWindow(box, self.GW_OWNER)
        lines.append('stack=%s' % ('enabled' if stack and self.user32.IsWindowEnabled(stack) else 'disabled'))
        return lines

    def fill(self, box, name, word):
        for item, text in ((self.USERNAME, name), (self.PASSWORD, word)):
            self.send(self.user32.GetDlgItem(box, item), self.WM_SETTEXT, 0, self.ct.create_unicode_buffer(text))

    def press(self, box, log_in):
        self.send(box, self.WM_COMMAND, self.IDOK if log_in else self.IDCANCEL)


class Answers(threading.Thread):
    """Does what the script asks for in the files path.1, path.2 and so on,
    until stop()."""

    def __init__(self, path, boxes, seconds=SECONDS, every=0.05):
        super().__init__(daemon=True)
        self.path, self.boxes, self.seconds, self.every = path, boxes, seconds, every
        self.ended = threading.Event()

    def run(self):
        number = 1
        while not self.ended.wait(self.every):
            name = '%s.%d' % (self.path, number)
            try:
                with open(name, encoding='utf-8') as f:
                    asked = f.read()
            except OSError:
                continue  # not there yet, or the engine has it open
            if not asked.endswith('\n'):
                continue
            answer = self.answer(*asked.split())
            # The script finds the whole answer or none
            with open(name + '.part', 'w', encoding='utf-8', newline='\n') as f:
                f.write(answer)
            os.replace(name + '.part', name + '.done')
            number += 1

    def stop(self):
        self.ended.set()
        self.join()

    def until(self, look):
        """What look() finds, asked again until it finds something or the time
        is over."""
        end = time.monotonic() + self.seconds
        found = look()
        while not found and time.monotonic() < end and not self.ended.wait(self.every):
            found = look()
        return found

    def answer(self, what, *login):
        if what == 'gone':
            return 'gone' if self.until(lambda: not self.boxes.find()) else 'still open'
        box = self.until(self.boxes.find)
        if not box:
            return 'no box'
        if what == 'look':
            return '\n'.join(['box'] + self.boxes.says(box))
        if login:
            self.boxes.fill(box, *login)
        self.boxes.press(box, log_in=what == 'login')
        return 'closed' if self.until(lambda: not self.boxes.is_open(box)) else 'still open'
