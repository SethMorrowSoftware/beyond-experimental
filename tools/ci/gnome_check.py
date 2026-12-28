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

"""Check a standalone engine in a session of GNOME on Wayland, beside a program of GNOME's own.

  python3 tools/ci/gnome_check.py --engine FILE [--log FILE] [--only WORDS]

GNOME on Wayland is the desktop of Ubuntu, Fedora and Debian. The engine is a program for
X11, which GNOME shows through Xwayland, so GNOME's Shell is between it and the programs that
are for Wayland: what is copied and dragged goes from the one kind to the other, and what is
typed comes through GNOME's input method. The other checks have an X server without that. This
one starts GNOME's Shell itself, without a screen (gnome_session.py), and a program of GTK 3 for
Wayland (gnome_peer.py). The engine runs tools/ci/clipboard-exchange-check.livecodescript, which
does the lines of script that are written here.

Up to 0.2.10 an engine of GTK 3 did not start where a user has the desktop's programs told to
use Wayland (GDK_BACKEND); an accent was typed as well as the letter that has it; what had been
copied was gone once the app had quit; what was dragged out of a stack did not arrive in a
program for Wayland, nor did a text that was dragged from one into a stack; an open menu
stayed in front of such a program when that was clicked; nothing had the keyboard once a web
page that had it was hidden, or (with GTK 2) its stack closed; and where a movie should have
been that GStreamer plays, one saw what was behind the stack.

The engine is one of the package (Runtime/Linux/x86-64/Standalone), or of a build folder: the
browser widget comes from there too. Needs gnome-shell, gnome-settings-daemon, ibus with its
part for the engine's GTK (ibus-gtk or ibus-gtk3), python3-gi and gir1.2-gtk-3.0,
gstreamer1.0-plugins-good and gstreamer1.0-x, and libwebkit2gtk-4.1-0 where the engine has no
CEF. Exit status 0 when every check passed, 1 otherwise.
"""

import contextlib
import os
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

from clipboard_exchange import (  # noqa: E402
    TEXT, WINDOW, Engine, Test, Wrong, arguments, checks_of, log, png, report, run, same)
from drawing_diff import read_png  # noqa: E402
from gnome_session import XSETTINGS, NoSession, Session  # noqa: E402

PEER = os.path.join(HERE, 'gnome_peer.py')
NEEDED = ('gnome-shell', 'dbus-daemon', 'gsettings', 'ibus', XSETTINGS)
# A keyboard with keys for accents, whose other keys are as on an American one
KEYBOARD = (('org.gnome.desktop.input-sources', 'sources', "[('xkb', 'us+intl')]"),)

# The other program's window: its title, how large it is, and where it is put
OTHER, OTHER_SIZE, OTHER_PLACE = 'Of GNOME', '300x200', (700, 100)
# In it, from the window's corner: what gives, and what takes
GIVES, TAKES = (70, 130), (230, 130)
# In the engine's stack: its field, and its button. (The stack is at 100,100. The part of it that is
# the title of its window is above that.)
FIELD, BUTTON = (100, 50), (300, 50)
# Where the check of menus puts one
MENU = (70, 212)
# The browser widget, with what it needs, and a page that is all text box
WIDGET = ('com.livecode.library.widgetutils', 'com.livecode.widget.browser')
PAGE = b"""<!DOCTYPE html>
<title>Page</title>
<textarea style="position: fixed; inset: 0" oninput="liveCode.pageHas(this.value)"></textarea>
"""
# A movie, how large it is, and the colours that it always has in its middle: at how many pixels from the left
MOVIE, MOVIE_SIZE = os.path.join(HERE, 'media', 'oxt-check-silent.avi'), (320, 240)
BARS = {100: (255, 0, 255), 140: (0, 0, 255), 180: (255, 255, 0), 220: (0, 255, 0)}

WORDS = 'Grüße, 10 €'.encode()
DATA = {'words': WORDS,
        'html': b'<b>bold</b>',
        'picture': png(20, 20, (255, 0, 0)),
        'plain': b'Aus dem Stack',
        'paths': b'/tmp/one file.txt\n/tmp/other.txt',
        'files': b'file:///tmp/one%20file.txt\r\nfile:///tmp/other.txt\r\n',
        'page.html': PAGE}
PLAIN = 'text/plain;charset=utf-8'

CHECKS = []


check = checks_of(CHECKS)


class GnomeTest(Test):
    """An engine in a session of GNOME, and gnome_peer.py beside it"""
    def __init__(self, engine):
        super().__init__(engine, DATA)

    def open_screen(self):
        folder = self.path('session')
        try:
            self.session = Session(folder, KEYBOARD)
        except NoSession as e:
            with open(os.path.join(folder, 'session.log'), encoding='utf-8', errors='replace') as f:
                raise RuntimeError('%s. The end of its log:\n%s' % (e, ''.join(f.readlines()[-12:]))) from e
        self.env = dict(self.session.env)

    def close_screen(self):
        self.session.end()

    def engine_env(self):
        # (some users have the desktop's programs told so. The engine is one for X11)
        return dict(self.env, GDK_BACKEND='wayland', OXT_PLAYER_BACKEND='gstreamer')

    def other_command(self):
        return [sys.executable, PEER]

    def extensions(self):
        """The folder with the extensions that belong to the engine"""
        folder = os.path.dirname(self.engine_path)
        folders = [os.path.normpath(os.path.join(folder, *names))
                   for names in (('..', '..', '..', 'Extensions'), ('packaged_extensions',))]
        for found in folders:
            if os.path.isdir(os.path.join(found, WIDGET[-1])):
                return found
        raise Wrong('there is no browser widget in %s' % ' or '.join(folders))

    def at(self, place):
        """A place in the stack, on the screen"""
        x, y = (int(n) for n in self.do('say the left of stack "%s" && the top of stack "%s"' % (WINDOW, WINDOW)).split())
        return x + place[0], y + place[1]

    def click(self, place):
        self.session.click(*self.at(place))
        self.do('wait 100 milliseconds with messages')

    def becomes(self, get, wanted, what='it'):
        """That something is so in a while: a desktop takes its time, on a busy machine more of it"""
        end = time.time() + 10
        while get() != wanted and time.time() < end:
            time.sleep(0.05)
        same(get(), wanted, what)

    @contextlib.contextmanager
    def program(self, *forms):
        """The other program, with the keyboard. (Only one that has it may copy and paste.) What is
        dragged from it has these forms."""
        with self.other(OTHER, OTHER_SIZE, self.path('got'), *self.forms(forms)) as other:
            other.wait_for('READY')
            self.session.place(OTHER, *OTHER_PLACE)
            self.session.click(*self.of_other(TAKES))
            other.wait_for('FOCUS')
            yield other

    @staticmethod
    def of_other(place):
        return tuple(a + b for a, b in zip(OTHER_PLACE, place))

    def tells(self, other, line, answer):
        """What the other program does when it is told to"""
        other.proc.stdin.write((line + '\n').encode())
        other.proc.stdin.flush()
        return other.wait_for(answer)

    def is_pasted(self, form):
        """What the other program gets of what has been copied"""
        with self.program() as other:
            self.tells(other, 'paste ' + form, 'GOT')
        return self.read('got')

    def is_dragged(self, kind, name):
        """What the other program gets when something of the stack's is dragged onto it: its form, the
        data, and what the engine says of the drag"""
        self.do('set the uKind of stack "Exchange" to "%s"\n'
                'set the uData of stack "Exchange" to URL "binfile:%s"' % (kind, self.path(name)))
        with self.program() as other:
            self.session.drag(self.at(BUTTON), self.of_other(TAKES))
            form = other.wait_for('GOT').split()[1]
            return form, self.read('got'), self.ended()

    def is_dropped(self, *forms, place=BUTTON):
        """What the script says of what is dragged onto the stack from the other program"""
        self.do('set the uDropped of stack "Exchange" to empty')
        with self.program(*forms) as other:
            self.session.drag(self.of_other(GIVES), self.at(place))
            same(other.wait_for('GIVEN'), 'GIVEN done', 'the other program\'s drag')
        keys, _, first = self.do('say the uDropped of stack "Exchange"').partition(b' ')
        return keys.decode().split(','), first


@check('it starts where the desktop\'s programs are told to use Wayland, and has the keyboard')
def starts(t):
    t.do('say 1')
    window = t.session.wait_until(lambda: t.session.window(WINDOW), 'the stack')
    same(window['x11'], True, 'whether its window is one of X11')
    t.session.wait_until(lambda: t.session.window(WINDOW)['focus'], 'the stack to have the keyboard')


@check('an accent that is typed is part of its letter')
def accents(t):
    t.click(FIELD)
    with open('/proc/%d/maps' % t.engine.proc.pid, encoding='utf-8') as f:
        if 'im-ibus.so' not in f.read():
            raise Wrong('the engine does not use the input method of GNOME (the part of IBus for its GTK is not installed?)')
    t.session.has_accents()
    for keys in (['a'], ['apostrophe'], ['e'], ['apostrophe'], ['space'], ['shift', 'grave'], ['n'], ['a']):
        t.session.keys(*keys)
    t.becomes(lambda: t.do('say textEncode(field "Words", "UTF-8")').decode(), "aé'ña", 'what is typed')


@check('a text that is copied in a stack is pasted in a program of GNOME')
def copied(t):
    t.do('set the clipboardData["text"] to textDecode(URL "binfile:%s", "UTF-8")' % t.path('words'))
    same(t.is_pasted(PLAIN), WORDS)


@check('and so is a picture')
def copied_picture(t):
    t.do('set the clipboardData["image"] to URL "binfile:%s"' % t.path('picture'))
    same(t.is_pasted('image/png'), DATA['picture'])


@check('and the other way round')
def pasted(t):
    with t.program() as other:
        t.tells(other, 'copy text ' + t.path('words'), 'COPIED')
        t.click(FIELD)
        same(t.do(TEXT), WORDS)
        t.session.click(*t.of_other(TAKES))
        t.tells(other, 'copy picture ' + t.path('picture'), 'COPIED')
        t.click(FIELD)
        same(t.do('create image "Seen"\nset the text of image "Seen" to the clipboardData["image"]\n'
                  'say the width of image "Seen" && the height of image "Seen"\ndelete image "Seen"'), b'20 20', 'the picture')


@check('a text that is dragged out of a stack arrives in a program of GNOME')
def dragged(t):
    same(t.is_dragged('text', 'plain'), (PLAIN, b'Aus dem Stack', 'copy'))


@check('and so do files')
def dragged_files(t):
    same(t.is_dragged('files', 'paths'), ('text/uri-list', DATA['files'], 'copy'))


@check('and the other way round')
def dropped(t):
    keys, text = t.is_dropped(PLAIN + '=words')
    # (the script has it in the characters of the system before Unicode)
    same((keys[0], text), ('text', WORDS.decode().encode('latin-1', 'replace')))
    keys, _ = t.is_dropped('text/html=html', PLAIN + '=words')
    same([key for key in ('html', 'text') if key in keys], ['html', 'text'], 'what there is of a text with a style')


@check('and files')
def dropped_files(t):
    keys, paths = t.is_dropped('text/uri-list=files')
    same((keys[0], paths), ('files', DATA['paths']))


@check('a dialog is in front of its stack, which has the keyboard again after it')
def dialog(t):
    t.click(FIELD)
    t.do('set the script of stack "Exchange" to "on openIt" & return & "answer file " & quote & quote & return & "end openIt"\n'
         'send "openIt" to stack "Exchange" in 1 millisecond')
    t.becomes(lambda: [w['focus'] for w in t.session.windows() if w['of'] == WINDOW], [True], 'whether the dialog has the keyboard')
    t.session.keys('escape')
    t.becomes(lambda: [(w['title'], w['focus']) for w in t.session.windows()], [(WINDOW, True)],
              'the windows and whether they have the keyboard')


@check('a menu closes when a program of GNOME is clicked, and nothing of it is picked')
def menu(t):
    t.do('create button "Menu"\n'
         'set the style of button "Menu" to "menu"\n'
         'set the menuMode of button "Menu" to "pulldown"\n'
         'set the text of button "Menu" to "One" & return & "Two"\n'
         'set the rect of button "Menu" to %d,%d,%d,%d\n'
         'set the script of button "Menu" to "on menuPick" & return & "set the uPicked of me to true" & return & "end menuPick"'
         % (MENU[0] - 50, MENU[1] - 12, MENU[0] + 50, MENU[1] + 12))
    with t.program() as other:
        t.click(MENU)
        t.becomes(t.session.menus, 1, 'how many menus are open')
        t.session.click(*t.of_other(TAKES))
        other.wait_for('FOCUS')
        t.becomes(t.session.menus, 0, 'how many are open then')
        same(t.do('wait 200 milliseconds with messages\nsay the uPicked of button "Menu"'), b'', 'what is picked')
    # (The next click opens it, and does not close what was open)
    t.click(MENU)
    t.becomes(t.session.menus, 1, 'how many menus are open after the next click')
    t.session.keys('escape')
    t.becomes(t.session.menus, 0, 'how many are open after Escape')
    t.do('delete button "Menu"')


@check('a web page that is clicked gets what is typed, and a stack does when the page goes')
def web_page(t):
    # (what is typed goes to a stack's field for as long as it has not lost the keyboard, which it
    # has to have had for that)
    starts(t)
    page = 'of stack "Page"'
    t.do('put empty into field "Words"\n' +
         ''.join('load extension from file "%s/%s/module.lcm"\n'
                 'if the result is not empty then throw the result\n' % (t.extensions(), name) for name in WIDGET) +
         'create stack "Page"\n'
         'set the label of stack "Page" to "Page"\n'
         'set the rect of stack "Page" to 550,100,850,300\n'
         'set the script of stack "Page" to "on browserDocumentLoadComplete" & return & "set the uIsLoaded of me to true" & return &'
         ' "end browserDocumentLoadComplete" & return &'
         ' "on pageHas pText" & return & "set the uText of me to pText" & return & "end pageHas" & return &'
         ' "on keyDown pKey" & return & "set the uKey of me to pKey" & return & "end keyDown"\n'
         'create widget "Browser" as "%s" in card 1 of stack "Page"\n'
         'set the rect of widget "Browser" of stack "Page" to the rect of card 1 of stack "Page"\n'
         'set the javascriptHandlers of widget "Browser" of stack "Page" to "pageHas"\n'
         'go stack "Page"\n'
         'set the url of widget "Browser" of stack "Page" to "file://%s"' % (WIDGET[-1], t.path('page.html')))
    says = lambda what: t.do('wait 50 milliseconds with messages\nsay %s' % what)
    have_keyboard = lambda: [w['title'] for w in t.session.windows() if w['focus']]

    def click_page():
        t.session.click(*(int(n) for n in t.do('say the loc of stack "Page"').split(b',')))
        # (the page is another program's, which is told of the click by itself)
        t.do('wait 300 milliseconds with messages')
    t.becomes(lambda: says('the uIsLoaded ' + page), b'true', 'whether the page is there')
    t.click(FIELD)
    click_page()
    t.session.keys('a')
    t.becomes(lambda: says('the uText ' + page), b'a', 'what the page has')
    t.do('hide widget "Browser" ' + page)
    t.becomes(have_keyboard, ['Page'], 'what has the keyboard once the page is hidden')
    t.session.keys('e')
    t.becomes(lambda: says('the uKey ' + page), b'e', 'what its stack has')
    t.do('show widget "Browser" ' + page)
    click_page()
    t.session.keys('n')
    t.becomes(lambda: says('the uText ' + page), b'an', 'what the page has then')
    t.do('close stack "Page"\nset the defaultStack to "%s"' % WINDOW)
    t.becomes(have_keyboard, [WINDOW], 'what has the keyboard once the stack is closed')
    t.session.keys('e')
    t.becomes(lambda: t.do('say field "Words"'), b'e', 'what the next stack has')


@check('a movie is seen where its player is')
def movie(t):
    width, height = MOVIE_SIZE
    # (below what the desktop says at the top of the screen)
    x, y = 550, 400
    t.do('create stack "Movie"\n'
         'set the rect of stack "Movie" to %d,%d,%d,%d\n'
         'create player "Movie" in card 1 of stack "Movie"\n'
         'set the showController of player "Movie" of stack "Movie" to false\n'
         'set the showBorder of player "Movie" of stack "Movie" to false\n'
         'set the rect of player "Movie" of stack "Movie" to the rect of card 1 of stack "Movie"\n'
         'go stack "Movie"\n'
         'set the filename of player "Movie" of stack "Movie" to "%s"\n'
         'set the looping of player "Movie" of stack "Movie" to true\n'
         'start player "Movie" of stack "Movie"' % (x, y, x + width, y + height, MOVIE))

    def bars():
        t.do('wait 50 milliseconds with messages')
        _, _, pixels = read_png(t.session.picture(x, y + height // 2, width, 1))
        # (a movie's colours are near what they were made as)
        return [tuple(255 if part > 127 else 0 for part in pixels[4 * at:4 * at + 3]) for at in BARS]
    t.becomes(bars, list(BARS.values()), 'the colours of the movie')
    t.do('delete stack "Movie"\nset the defaultStack to "%s"' % WINDOW)


@check('what was copied is still there after the app has quit')
def quits(t):
    second = Engine(t)
    second.do('set the clipboardData["text"] to "It stays"\nwait 100 milliseconds with messages')
    same(second.quit(), 0, 'the exit code')
    same(t.is_pasted(PLAIN), b'It stays')


def main(argv=None):
    args = arguments(__doc__.splitlines()[0]).parse_args(argv)
    missing = [name for name in NEEDED if shutil.which(name) is None]
    if missing:
        log('Not here: %s' % ', '.join(missing))
        return 1
    log(subprocess.run(['gnome-shell', '--version'], stdout=subprocess.PIPE, check=True).stdout.decode().strip())
    return report(run(GnomeTest(os.path.abspath(args.engine)), CHECKS, args.only), args.log)


if __name__ == '__main__':
    sys.exit(main())
