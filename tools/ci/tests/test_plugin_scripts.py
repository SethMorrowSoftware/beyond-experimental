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

"""What the engine does not say about the scripts of the xTalk Assistant
and the xTalk MCP Bridge.

They name no constant and no script variable above the line that declares
it. The engine reads a script from its top. In a handler above the line
"constant kName = ...", kName is no constant yet: it is the text "kName",
and a script variable (local sName, outside the handlers) is a variable of
that handler alone. Nothing says so: the script compiles, and the handler
compares with, or keeps, the wrong thing. These scripts are thousands of
lines long, and a section moved or added in the middle is enough.

They throw nothing inside a catch or a finally. OXT-Beyond passes such an
error on to the caller, but LiveCode 9.6.3 and HyperXTalk, which the
plugins' packages are for as well, lose it and go on after the "end try",
as though nothing had failed. The tests run on OXT-Beyond's engine and
cannot show it.

  python3 -m unittest tools/ci/tests/test_plugin_scripts.py
"""

import glob
import os
import re
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
PLUGINS = ('org.openxtalk.plugin.xtalkassistant', 'org.openxtalk.plugin.mcpbridge')

BEGINS = re.compile(r'\s*(?:private\s+)?(?:on|command|function|getprop|setprop|before|after)\s+([^\s,(]+)', re.I)
ENDS = re.compile(r'\s*end\s+(\S+)', re.I)
DECLARES = re.compile(r'\s*(local|global|constant)\s+(.*)', re.I)
THROWS = re.compile(r'(?:^\s*|\bthen\s+|\belse\s+)throw\b', re.I)


def code_lines(script):
    """The lines of a script with their comments taken out and the text of
    each literal left out, as many as the script has."""
    lines = []
    in_block = False
    for line in script.split('\n'):
        out = []
        in_text = False
        at = 0
        while at < len(line):
            if in_block:
                if line.startswith('*/', at):
                    in_block = False
                    at += 1
            elif in_text:
                in_text = line[at] != '"'
            elif line[at] == '"':
                in_text = True
                out.append('""')
            elif line[at] == '#' or line.startswith(('--', '//'), at):
                break
            elif line.startswith('/*', at):
                in_block = True
                at += 1
            else:
                out.append(line[at])
            at += 1
        lines.append(''.join(out))
    return lines


def named_too_early(script):
    """(name, line it is declared on, line it is named on) for each name
    declared outside the handlers of a script and named above that."""
    lines = code_lines(script.replace('\r\n', '\n').replace('\r', '\n'))
    declared = {}
    handler = None
    for number, line in enumerate(lines, 1):
        if handler is not None:
            ended = ENDS.match(line)
            if ended and ended.group(1).lower() == handler:
                handler = None
            continue
        begun = BEGINS.match(line)
        if begun:
            handler = begun.group(1).lower()
            continue
        declares = DECLARES.match(line)
        if not declares:
            continue
        rest = declares.group(2)
        following = number
        while rest.rstrip().endswith('\\') and following < len(lines):
            rest = rest.rstrip()[:-1] + ' ' + lines[following]
            following += 1
        if declares.group(1).lower() == 'constant':
            names = re.findall(r'(\w+)\s*=', rest)
        else:
            names = [name.split('=')[0].split()[0] for name in rest.split(',') if name.strip()]
        for name in names:
            declared.setdefault(name.lower(), (name, number))
    early = []
    for name, number in declared.values():
        named = re.compile(r'(?<![\w.])%s(?!\w)' % re.escape(name), re.I)
        early.extend((name, number, at) for at, line in enumerate(lines[:number - 1], 1) if named.search(line))
    return early


def thrown_and_lost(script):
    """The numbers of the lines of a script that throw inside the catch or
    the finally part of a try."""
    lost = []
    parts = []
    for number, line in enumerate(code_lines(script.replace('\r\n', '\n').replace('\r', '\n')), 1):
        words = line.lower().split()
        if words[:1] == ['try']:
            parts.append('try')
        elif words[:1] in (['catch'], ['finally']) and parts:
            parts[-1] = words[0]
        elif words[:2] == ['end', 'try'] and parts:
            parts.pop()
        elif THROWS.search(line) and parts and parts[-1] != 'try':
            lost.append(number)
    return lost


class PluginScriptsTest(unittest.TestCase):
    def scripts(self):
        """(path from the root, text) of each script of the two plugins."""
        for plugin in PLUGINS:
            files = sorted(glob.glob(os.path.join(ROOT, 'ide', 'Extensions', plugin, '*.livecodescript')))
            self.assertGreaterEqual(len(files), 3, plugin)
            for path in files:
                with open(path, encoding='utf-8') as f:
                    yield os.path.relpath(path, ROOT), f.read()

    def test_no_name_is_used_above_its_declaration(self):
        for path, script in self.scripts():
            self.assertEqual(named_too_early(script), [], '%s: move the declaration above the first handler that '
                             'names it (name, line declared, line named)' % path)

    def test_nothing_is_thrown_inside_a_catch(self):
        for path, script in self.scripts():
            self.assertEqual(thrown_and_lost(script), [], '%s: keep the error in a variable and throw it after the '
                             '"end try", on these lines' % path)


class NamedTooEarlyTest(unittest.TestCase):
    """What the check itself sees and does not see."""

    def test_a_name_above_its_line(self):
        self.assertEqual(named_too_early('script "x"\non a\n   put kB into tC\nend a\nconstant kB = "b"\n'), [('kB', 5, 3)])
        self.assertEqual(named_too_early('on a\n   put 1 into sB[2]\nend a\nlocal sA, sB\n'), [('sB', 4, 2)])
        self.assertEqual(named_too_early('on a\n  put KB & 1\nend a\nconstant kA = 1, kB = 2\n'), [('kB', 4, 2)])
        self.assertEqual(named_too_early('on a\n  put sC\nend a\nlocal sA = "x", \\\n   sC\n'), [('sC', 4, 2)])

    def test_a_name_below_its_line(self):
        self.assertEqual(named_too_early('constant kB = "b"\nlocal sA\non a\n   put kB into sA\nend a\n'), [])

    def test_what_is_no_use_of_the_name(self):
        # A comment, a literal, another name with it inside, and a variable
        # that a handler declares for itself
        self.assertEqual(named_too_early('-- kB says\n/* kB\nkB */\n# kB\non a // kB\n   put "kB" & tkB & kB2 & the kB.x of me\nend a\n'
                                         'constant kBB = 1\n'), [])
        self.assertEqual(named_too_early('on a\n   put "it is /* kB" & 1\nend a\nconstant kB = 1\n'), [])
        self.assertEqual(named_too_early('on a\n   local sA\n   put 1 into sA\nend a\non b\nend b\n'), [])


class ThrownAndLostTest(unittest.TestCase):
    """What the check itself sees and does not see."""

    def test_a_throw_in_a_catch_or_a_finally(self):
        self.assertEqual(thrown_and_lost('on a\n  try\n    b\n  catch tE\n    throw tE\n  end try\nend a\n'), [5])
        self.assertEqual(thrown_and_lost('try\nb\ncatch tE\nif tE is 1 then throw tE\nend try\n'), [4])
        self.assertEqual(thrown_and_lost('try\nb\nfinally\nTHROW "x"\nend try\n'), [4])
        # (what a try inside the catch throws, its own catch gets)
        self.assertEqual(thrown_and_lost('try\nb\ncatch tE\ntry\nthrow 1\ncatch tF\nend try\nthrow tE\nend try\n'), [8])

    def test_a_throw_anywhere_else(self):
        self.assertEqual(thrown_and_lost('try\nthrow 1\ncatch tE\nend try\nif tE is not empty then\nthrow tE\nend if\n'), [])
        self.assertEqual(thrown_and_lost('try\nb\ncatch tE\n-- throw tE\nput "throw" & tE\nput throwable into tF\nend try\n'), [])
        self.assertEqual(thrown_and_lost('try\nb\ncatch tE\nend try\ntry\nthrow tE\ncatch tF\nend try\n'), [])


if __name__ == '__main__':
    unittest.main()
