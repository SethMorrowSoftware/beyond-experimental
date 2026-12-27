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

"""Text that the Linux engines give to the system and get from it: arguments,
the environment, the names of files, and commands.

The engine turns it into the encoding of the locale and back. In LiveCode, and
in OXT-Beyond up to 0.2.10, text that this encoding does not have took more
with it than itself:

  - A program that is given no language (LANG and the like) has the locale
    "C", whose encoding is ASCII: a web server starts its programs so, and a
    small container is so when the language it names is not installed. One
    accent in a command or in the name of a variable ended the engine, and so
    did one in an argument or in the name of the engine's own folder. With one
    in a name, the list of its folder was empty and the file could not be
    opened. These are UTF-8 there now, of which ASCII is a part.
  - Linux takes any bytes in a name, an argument and a variable. Where some
    are no text in the encoding (a name from an old disk, in UTF-8), the
    folder's list was empty, the engine ended at once, and a script had no
    variable that came after that one. The server engine did not start for a
    page whose address or cookies had such bytes. Each such byte is U+FFFD now
    (but in an argument of the server engine it is left out, as before).
  - Some text still can't be given to the system: half a character in UTF-8
    (codeunit 1 of an emoji), and what the encoding lacks where it is another
    one, such as ISO-8859-1. That ended the engine too, and in "open process"
    it ended the processes that were open. It is an error now, or a file, a
    program or a user that is not there.

A page's address and cookies can also have characters that are text, but not of
the engine's native encoding, and that nobody escaped. One of them garbled all
of $_GET or $_COOKIE. It is there now as the escaped one would be.

The tests RUN on the engines in the folder that OXT_BUILD_BIN names, as the
build workflows do, and skip without one.

  OXT_BUILD_BIN=linux-x86_64-bin \\
    python3 -m unittest tools/ci/tests/test_linux_system_text.py
"""

import os
import shutil
import subprocess
import sys
import tempfile
import unittest

try:
    import pty
except ImportError:  # Windows, where these tests skip themselves
    pty = None

BIN = os.environ.get('OXT_BUILD_BIN', '')
CAFE = 'caf\u00e9-\U0001f600'
NO_LANGUAGE = ({}, {'LC_ALL': 'C'}, {'LANG': 'xx_YY.UTF-8'})
UTF8 = {'LC_ALL': 'C.UTF-8'}


class Engine(object):
    """One of the build's engines, and how it runs a script."""

    def __init__(self, name):
        self.name = name
        self.path = os.path.abspath(os.path.join(BIN, name))
        self.server = name.startswith('server')
        # What the first argument after the script is called in it
        self.argument = '$0' if self.server else '$2'

    def run(self, body, folder, env, arguments=(), extra=(), path=None):
        """The body runs with tOut, which is what this returns. ENV is the
        whole environment, but for the variables that find programs and the
        user's folder. PATH is another place of the same engine."""
        lines = 'local tOut\n%s\nwrite textEncode(tOut & "END", "UTF-8") to stdout\n' % body
        if self.server:
            script, text = os.path.join(folder, 'script.lc'), '<?lc\n%s?>' % lines
            argv = [path or self.path, script]
        else:
            script, text = os.path.join(folder, 'script.livecodescript'), \
                'script "Text"\non startUp\n%squit 0\nend startUp\n' % lines
            argv = [path or self.path, '-ui', script]
        with open(script, 'w', encoding='utf-8', newline='\n') as f:
            f.write(text)
        everything = {'PATH': os.environ.get('PATH', ''), 'HOME': folder}
        everything.update(env)
        everything.update(extra)
        return subprocess.run(argv + list(arguments), env=everything, cwd=folder, timeout=60,
                              stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.PIPE)


@unittest.skipUnless(BIN and sys.platform.startswith('linux'), 'needs OXT_BUILD_BIN, the folder of a Linux build')
class TextOfTheSystem(unittest.TestCase):
    engines = [Engine('standalone-community'), Engine('server-community')]

    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix='oxt-text-')
        self.addCleanup(shutil.rmtree, os.fsencode(self.tmp), True)

    def folder(self, *names):
        """A new folder with a file of each name, whose text is x."""
        folder = tempfile.mkdtemp(dir=self.tmp)
        for name in names:
            with open(os.path.join(os.fsencode(folder), os.fsencode(name)), 'w') as f:
                f.write('x')
        return folder

    def told(self, engine, body, env, folder=None, **more):
        p = engine.run(body, folder or self.tmp, env, **more)
        out = p.stdout.decode('utf-8', 'replace')
        self.assertTrue(p.returncode == 0 and out.endswith('END'), '%s with %s ended with %s\n%s\n%s' % (
            engine.name, env, p.returncode, out[-600:], p.stderr.decode('utf-8', 'replace')[-600:]))
        return out[:-len('END')].splitlines()

    def test_text_with_accents_where_no_language_is_set(self):
        for engine in self.engines:
            for env in NO_LANGUAGE + (UTF8,):
                with self.subTest(engine=engine.name, env=env):
                    folder = self.folder(CAFE + '.txt', 'plain.txt')
                    os.mkdir(os.path.join(folder, CAFE))
                    body = '''local tFolder, tNames
put $OXT_FOLDER into tFolder
put "argument:" && %s & return after tOut
put "variable:" && $OXT_TEXT & return after tOut
put textDecode(shell("printf 'command: %%s\\n' '" & $OXT_TEXT & "'"), "UTF-8") after tOut
put $OXT_TEXT & "!" into $OXT_NEW
put textDecode(shell("printf 'new variable: %%s\\n' " & quote & "$OXT_NEW" & quote), "UTF-8") after tOut
put files(tFolder) into tNames
sort lines of tNames
put "files:" && replaceText(tNames, return, "|") & return after tOut
put "folders:" && line 2 of folders(tFolder) & return after tOut
put "read:" && url ("binfile:" & tFolder & slash & $OXT_TEXT & ".txt") & return after tOut
put "y" into url ("binfile:" & tFolder & slash & $OXT_TEXT & ".new")
put "made:" && the result & (there is a file (tFolder & slash & $OXT_TEXT & ".new")) & return after tOut
open process "touch" && tFolder & slash & $OXT_TEXT & ".process" for neither
repeat 200 times
   if there is a file (tFolder & slash & $OXT_TEXT & ".process") then exit repeat
   wait 50 milliseconds
end repeat
put "process:" && (there is a file (tFolder & slash & $OXT_TEXT & ".process")) & return after tOut
''' % engine.argument
                    lines = self.told(engine, body, env, arguments=[CAFE],
                                      extra={'OXT_FOLDER': folder, 'OXT_TEXT': CAFE})
                    self.assertEqual(lines, [
                        'argument: ' + CAFE, 'variable: ' + CAFE, 'command: ' + CAFE, 'new variable: ' + CAFE + '!',
                        'files: ' + CAFE + '.txt|plain.txt', 'folders: ' + CAFE, 'read: x', 'made: true',
                        'process: true'])
                    for kind in ('.new', '.process'):
                        self.assertTrue(os.path.exists(os.path.join(folder, CAFE + kind)))

    def test_an_engine_in_a_folder_with_accents(self):
        for engine in self.engines:
            folder = os.path.join(self.folder(), CAFE)
            os.mkdir(folder)
            there = os.path.join(folder, engine.name)
            try:
                os.link(engine.path, there)
            except OSError:  # on another disk
                shutil.copy2(engine.path, there)
            for env in NO_LANGUAGE + (UTF8,):
                with self.subTest(engine=engine.name, env=env):
                    lines = self.told(engine, 'put specialFolderPath("engine") & return into tOut\n'
                                              'put files(specialFolderPath("engine")) & return after tOut\n',
                                      env, folder=folder, path=there)
                    self.assertEqual((lines[0], sorted(lines[1:])),
                                     (folder, sorted(os.listdir(folder))))
            os.remove(there)

    def test_bytes_that_are_no_text(self):
        for engine in self.engines:
            for env in ({}, UTF8):
                with self.subTest(engine=engine.name, env=env):
                    folder = self.folder(b'bad\xe9.txt', 'good.txt', CAFE)
                    # (the variables come to the engine in this order)
                    lines = self.told(engine, '''local tNames
put "argument:" && %s & return after tOut
put "variables:" && $OXT_A && $OXT_B && $OXT_C & return after tOut
put files($OXT_FOLDER) into tNames
sort lines of tNames
put "files:" && replaceText(tNames, return, "|") & return after tOut
''' % engine.argument, env, arguments=[b'bad\xe9'],
                                      extra={'OXT_FOLDER': folder, 'OXT_A': 'one', 'OXT_B': b'tw\xe9o', 'OXT_C': 'three'})
                    self.assertEqual(lines, ['argument: ' + ('bad' if engine.server else 'bad\ufffd'),
                                             'variables: one tw\ufffdo three',
                                             'files: bad\ufffd.txt|%s|good.txt' % CAFE])

    def test_a_page_with_an_address_and_cookies_that_nobody_escaped(self):
        engine = self.engines[1]
        page = os.path.join(self.tmp, 'page.lc')
        with open(page, 'w', newline='\n') as f:
            f.write('<?lc\nput "ran=" & $_GET["after"] & $_COOKIE["after"] & ";" & $_SERVER["REQUEST_URI"] & ";"\n'
                    'put urlEncode($_GET["q"]) & ";" & urlEncode($_COOKIE["c"]) & ";"\n?>')
        utf8, escaped = '\u65e5\u672c'.encode('utf-8'), b'%E6%97%A5%E6%9C%AC'
        # What comes, and what $_GET and $_COOKIE have of it
        texts = ((b'plain', b'plain'), (escaped, escaped), (utf8, escaped), ('\u00e9'.encode('utf-8'), b'%E9'),
                 (b'\xe9', b'%EF%BF%BD'))
        for env in ({}, UTF8):
            for text, wanted in texts:
                with self.subTest(env=env, text=text):
                    request = {'GATEWAY_INTERFACE': 'CGI/1.1', 'REQUEST_METHOD': 'GET', 'SERVER_PROTOCOL': 'HTTP/1.1',
                               'QUERY_STRING': b'q=' + text + b'&after=y', 'HTTP_COOKIE': b'c=' + text + b'; after=es',
                               'SCRIPT_FILENAME': page, 'PATH_TRANSLATED': page, 'DOCUMENT_ROOT': self.tmp,
                               'REQUEST_URI': '/page.lc'}
                    p = subprocess.run([engine.path], env=dict(env, PATH=os.environ.get('PATH', ''), **request),
                                       cwd=self.tmp, timeout=60, stdin=subprocess.DEVNULL,
                                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
                    self.assertEqual((p.returncode, p.stdout.split(b'\n\n')[-1]),
                                     (0, b'ran=yes;/page.lc;' + wanted + b';' + wanted + b';'), p.stdout + p.stderr)

    def test_text_that_cannot_be_given_to_the_system(self):
        half, chinese = 'codeunit 1 of numToCodepoint(0x1F600)', 'numToCodepoint(0x4E00)'
        for env, text in (({}, half), (UTF8, half), (self.latin1(), chinese)):
            for engine in self.engines:
                with self.subTest(engine=engine.name, env=env):
                    if env is None:
                        self.skipTest('a locale with ISO-8859-1 cannot be made here')
                    folder = self.folder('plain.txt')
                    port, tty = pty.openpty()
                    self.addCleanup(os.close, port)
                    self.addCleanup(os.close, tty)
                    lines = self.told(engine, '''local tText, tError
put %s into tText
try
   get shell("printf " & tText)
   put "command: no error" & return after tOut
catch tError
   put "command: an error" & return after tOut
end try
put "before" into $OXT_NEW
put tText into $OXT_NEW
put "variable:" && shell("printf %%s " & quote & "$OXT_NEW" & quote) & return after tOut
put "files:" && files($OXT_FOLDER & slash & tText) & return after tOut
put "files:" && files($OXT_FOLDER) & return after tOut
put "user:" && (there is a folder ("~" & tText)) & return after tOut
open process "cat" for update
open process ("true" && tText) for read
read from process ("true" && tText) until eof
write "still there" & return to process "cat"
read from process "cat" for 1 line in 10 seconds
put "other process:" && line 1 of it & return after tOut
close process "cat"
set the serialControlString to "BAUD=9600" && tText
open driver $OXT_TTY for read
put "port:" && the result & return after tOut
set the serialControlString to "BAUD=9600"
open driver $OXT_TTY for read
put "port:" && the result & return after tOut
''' % text, env, extra={'OXT_FOLDER': folder, 'OXT_TTY': os.ttyname(tty)})
                    self.assertEqual(lines, ['command: an error', 'variable: before', 'files: ', 'files: plain.txt',
                                             'user: false', 'other process: still there',
                                             "port: can't open that file", 'port: '])

    def test_another_encoding(self):
        """It is given an accent that it has, and a variable whose name it
        does not have is there for the script alone."""
        env = self.latin1()
        if env is None:
            self.skipTest('a locale with ISO-8859-1 cannot be made here')
        for engine in self.engines:
            with self.subTest(engine=engine.name):
                self.assertEqual(self.told(engine, '''local tName
put word 1 to -1 of shell("printf " & numToCodepoint(233) & " | od -An -tx1") & return into tOut
put "$OXT" & numToCodepoint(0x4E00) into tName
do "put 1 into" && tName
do "put" && tName & " & return after tOut"
''', env), ['e9', '1'])

    def latin1(self):
        """The environment for a language whose encoding is ISO-8859-1, or
        None where there is no such language and none can be made."""
        locales = tempfile.mkdtemp(dir=self.tmp)
        env = {'LOCPATH': locales, 'LC_ALL': 'latin1'}
        try:
            subprocess.run(['localedef', '-c', '-i', 'en_US', '-f', 'ISO-8859-1', os.path.join(locales, 'latin1')],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            made = subprocess.run(['locale', 'charmap'], env=dict(env, PATH=os.environ.get('PATH', '')),
                                  stdout=subprocess.PIPE, stderr=subprocess.DEVNULL).stdout.strip()
        except OSError:
            return None
        return env if made == b'ISO-8859-1' else None


if __name__ == '__main__':
    unittest.main()
