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

"""libURL's certificate checks in the IDE. libUrlSetSSLVerification sets
one switch for the whole IDE (revliburl.livecodescript keeps it in a
script local, and each request takes the switch as it is when the request
starts), so an IDE script that turns it off turns it off for every later
https request of the session: the user's own scripts, and the IDE's
downloads. RevOnline, the library of LiveCode's old stack-sharing service,
did that before every query it made and never turned it back on
(tools/oxt/ide-stack-patches/revonline-certificates-checked.txt; a
security review, 9 December 2026). What the
source can show without an engine:

  - no script of the IDE, in a script-only stack or inside a binary one
    (stack-scripts/, made from the stacks), turns the checks off;
  - RevOnline's login, which sends a digest of the password, goes to an
    https address for every licence.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import unittest

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
REVONLINE = os.path.join(REPO, 'stack-scripts', 'ide', 'Toolset', 'palettes', 'revonlinelibrary.rev.bst',
                         'scripts', 'stack_revOnlineLibrary.livecodescript')
PATCH = os.path.join(REPO, 'tools', 'oxt', 'ide-stack-patches', 'revonline-certificates-checked.txt')
# Where the IDE's scripts are: the script-only stacks, and the scripts of the
# binary stacks as text
ROOTS = ('ide', 'ide-support', 'stack-scripts')
# The one script that may name the switch in code: libURL, which defines it
DEFINES = os.path.join(REPO, 'ide-support', 'revliburl.livecodescript')


def read(path):
    with open(path, encoding='utf-8-sig', errors='replace') as f:
        return f.read()


def code(text):
    """The script without its comments (/* */ blocks, and what follows
    --, # or // on a line, outside a string), for what it does and not
    what is said of it."""
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    out = []
    for line in text.split('\n'):
        in_string = False
        for i, c in enumerate(line):
            if c == '"':
                in_string = not in_string
            elif not in_string and (line.startswith('--', i) or line.startswith('//', i) or c == '#'):
                line = line[:i]
                break
        out.append(line)
    return '\n'.join(out)


def handler(text, name):
    m = re.search(r'^(?:private +)?(?:on|command|function) +%s\b.*?^end +%s\b' % (re.escape(name), re.escape(name)),
                  text, re.M | re.S)
    if m is None:
        raise AssertionError('no handler %s' % name)
    return m.group(0)


def ide_scripts():
    for root in ROOTS:
        for folder, dirs, files in os.walk(os.path.join(REPO, root)):
            for name in files:
                if name.endswith('.livecodescript'):
                    yield os.path.join(folder, name)


class CertificateChecks(unittest.TestCase):
    def test_no_ide_script_turns_them_off(self):
        found = []
        for path in ide_scripts():
            if os.path.samefile(path, DEFINES):
                continue
            for n, line in enumerate(code(read(path)).split('\n'), 1):
                if re.search(r'\blibUrlSetSSLVerification\b', line, re.I):
                    found.append('%s:%d: %s' % (os.path.relpath(path, REPO), n, line.strip()))
        self.assertEqual(found, [], 'an IDE script sets libURL\'s certificate checks for the whole IDE')

    def test_the_scan_sees_the_ide(self):
        # (a scan that found no scripts would pass whatever they held)
        paths = list(ide_scripts())
        self.assertGreater(len(paths), 1000)
        self.assertIn(os.path.normpath(REVONLINE), [os.path.normpath(p) for p in paths])

    def test_libURL_still_has_the_switch(self):
        # A script of the user's may still turn the checks off for itself
        self.assertRegex(read(DEFINES), r'(?m)^on libUrlSetSSLVerification pWhich$')


class RevOnline(unittest.TestCase):
    def setUp(self):
        self.text = read(REVONLINE)

    def test_its_queries_leave_the_checks_alone(self):
        for name in ('rvoQueryServerDo', 'rvoQueryServerDoLocking'):
            body = handler(self.text, name)
            self.assertNotIn('libUrlSetSSLVerification', code(body), name)
            # (and the handlers are the ones that query the server)
            self.assertIn('revOnlineSecureCGIUrl()', body, name)

    def test_the_login_goes_over_https(self):
        body = code(handler(self.text, 'revOnlineSecureCGIUrl'))
        urls = re.findall(r'"([a-z]+)://', body)
        self.assertTrue(urls)
        self.assertEqual(set(urls), {'https'}, urls)

    def test_the_patch_is_the_record(self):
        # The stack is binary: the patch file says what changed in it
        patch = read(PATCH)
        self.assertIn('file: Toolset/palettes/revonlinelibrary.rev', patch)
        self.assertIn('object: stack "revOnlineLibrary"', patch)


if __name__ == '__main__':
    unittest.main()
