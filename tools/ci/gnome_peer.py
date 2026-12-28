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

"""A program of the desktop's own beside the engine, for the check in a session of GNOME
(gnome_check.py): one of GTK 3, for Wayland.

  gnome_peer.py TITLE WIDTHxHEIGHT FILE [FORM=FILE]...

It has one window. What is dragged from its left half has the forms (text/uri-list and so
on) with what is in their files. Its right half takes what is dropped there in the first
of the forms of TAKEN that it comes in, and writes that to the first FILE. The lines of
its input say what else it does:

  copy text FILE      copies the text
  copy picture FILE   copies the picture
  paste FORM          writes what has been copied to the first FILE

It writes "READY" when its window is there, "FOCUS" when that gets the keyboard, "COPIED",
"DRAGS" when something of it is dragged, "GIVEN done|none" when that ended, "OFFERED" and the
forms (JSON) when something is dropped, and "GOT" with the form and how much it is.
"""

import json
import sys
import threading

import gi
gi.require_version('Gdk', '3.0')
gi.require_version('Gtk', '3.0')
from gi.repository import Gdk, GdkPixbuf, GLib, Gtk  # noqa: E402

TAKEN = ('text/uri-list', 'text/html', 'image/png', 'text/plain;charset=utf-8', 'text/plain')


def say(*words):
    print(*words, flush=True)


class Window(Gtk.Window):
    def __init__(self, title, size, taken, forms):
        super().__init__(title=title)
        self.taken = taken
        self.forms = forms
        self.set_default_size(*(int(n) for n in size.split('x')))
        halves = Gtk.Box(homogeneous=True)
        self.add(halves)
        gives, takes = Gtk.EventBox(), Gtk.EventBox()
        for half, words in ((gives, 'gives'), (takes, 'takes')):
            half.add(Gtk.Label(label=words))
            halves.add(half)
        gives.drag_source_set(Gdk.ModifierType.BUTTON1_MASK, [], Gdk.DragAction.COPY)
        gives.drag_source_set_target_list(Gtk.TargetList.new(
            [Gtk.TargetEntry.new(form, 0, n) for n, (form, _) in enumerate(forms)]))
        gives.connect('drag-begin', lambda *_: say('DRAGS'))
        gives.connect('drag-data-get', self.give)
        gives.connect('drag-end', lambda _, drag: say('GIVEN', 'done' if drag.get_selected_action() else 'none'))
        takes.drag_dest_set(0, [], Gdk.DragAction.COPY)
        takes.connect('drag-motion', self.is_over)
        takes.connect('drag-drop', self.is_dropped)
        takes.connect('drag-data-received', self.arrives)
        self.connect('focus-in-event', lambda *_: say('FOCUS'))
        self.connect('destroy', Gtk.main_quit)
        self.clipboard = Gtk.Clipboard.get(Gdk.SELECTION_CLIPBOARD)

    def give(self, _, drag, selection, n, time):
        form, name = self.forms[n]
        with open(name, 'rb') as f:
            selection.set(Gdk.Atom.intern(form, False), 8, f.read())

    @staticmethod
    def is_over(_, drag, x, y, time):
        Gdk.drag_status(drag, Gdk.DragAction.COPY, time)
        return True

    @staticmethod
    def is_dropped(half, drag, x, y, time):
        offered = [atom.name() for atom in drag.list_targets()]
        say('OFFERED', json.dumps(offered))
        form = next((form for form in TAKEN if form in offered), None)
        if form is None:
            Gtk.drag_finish(drag, False, False, time)
        else:
            half.drag_get_data(drag, Gdk.Atom.intern(form, False), time)
        return True

    def arrives(self, _, drag, x, y, selection, info, time):
        self.keep(selection)
        Gtk.drag_finish(drag, True, False, time)

    def keep(self, selection):
        data = selection.get_data() if selection.get_length() >= 0 else b''
        with open(self.taken, 'wb') as f:
            f.write(data)
        say('GOT', selection.get_target().name(), len(data))

    def do(self, line):
        word, _, rest = line.rstrip('\n').partition(' ')
        if word == 'paste':
            self.clipboard.request_contents(Gdk.Atom.intern(rest, False), lambda _, selection, *more: self.keep(selection))
        elif word == 'copy':
            kind, _, name = rest.partition(' ')
            if kind == 'picture':
                self.clipboard.set_image(GdkPixbuf.Pixbuf.new_from_file(name))
            else:
                with open(name, encoding='utf-8') as f:
                    self.clipboard.set_text(f.read(), -1)
            # (GNOME takes it only from the program that has the keyboard, so it has to know before that goes)
            self.get_display().sync()
            say('COPIED')


def main(title, size, taken, *forms):
    window = Window(title, size, taken, [form.rpartition('=')[::2] for form in forms])
    window.show_all()

    def read():
        for line in sys.stdin:
            GLib.idle_add(window.do, line)
        GLib.idle_add(Gtk.main_quit)
    threading.Thread(target=read, daemon=True).start()
    say('READY')
    Gtk.main()


if __name__ == '__main__':
    main(*sys.argv[1:])
