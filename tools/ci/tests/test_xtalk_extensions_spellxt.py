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

"""spellxt, the xTalk Suite's spelling library (Hunspell behind
org.openxtalk.library.spellxt), as tools/oxt/xtalk-extensions.json bundles
it and the web engine links it.

On the web it is the same library as on a desktop: a dictionary is two
files in the page's own file system, and the rest is words in, words out.
So nothing in it sleeps, and the shim and Hunspell's classes are taken out
of Asyncify's instrumentation, which only a function that never sleeps may
be. No network.

  python3 -m unittest discover -s tools/ci/tests
"""

import ast
import fnmatch
import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, 'tools', 'oxt'))
sys.path.insert(0, os.path.join(REPO, 'tools', 'web-ide'))

import xtalk_extensions  # noqa: E402
import xtalk_web_libraries as xwl  # noqa: E402

MODULE = 'org.openxtalk.library.spellxt'
# Hunspell's classes, each a family of names in the .wasm
CLASSES = ('Hunspell', 'HunspellImpl', 'AffixMgr', 'HashMgr', 'SuggestMgr', 'PfxEntry', 'SfxEntry', 'RepList',
           'FileMgr')


def read(*parts):
    with open(os.path.join(REPO, *parts), encoding='utf-8') as f:
        return f.read()


def constant(name, text):
    return re.search(r'^constant %s = "([^"]*)"' % re.escape(name), text, re.M).group(1).split(',')


def engine_lists(text):
    """The three lists of em-xtalk-web.cpp, each in the order written"""
    declared = re.findall(r'__attribute__\(\(weak\)\) const OXTSLibraryStaticExport \*(\w+)_web_exports\(void\);', text)
    names = re.findall(r'\{ nullptr, "(\w+)", nullptr \},', text)
    table = text[text.index('t_exports[])(void) ='):]
    table = table[:table.index('};')]
    functions = re.findall(r'^\s*(\w+)_web_exports,\s*$', table, re.M)
    return declared, names, functions


def asyncify_lists():
    """(the engine's own patterns, the xTalk Suite's)"""
    found = {}
    for n in ast.parse(read('util', 'emscripten-javascriptify.py')).body:
        if isinstance(n, ast.Assign):
            for t in n.targets:
                if getattr(t, 'id', None) in ('asyncify_remove', 'asyncify_remove_xtalk'):
                    found[t.id] = ast.literal_eval(n.value)
    return found['asyncify_remove'], found['asyncify_remove_xtalk']


class SpellxtWebTest(unittest.TestCase):

    def setUp(self):
        self.data = xtalk_extensions.load_manifest()
        self.member = next(m for m in self.data['members'] if m['name'] == 'spellxt')
        self.libs = {lib['name']: lib for lib in xwl.load()[1]['libraries']}
        self.cpp = read('engine', 'src', 'em-xtalk-web.cpp')
        self.builder = read('ide-support', 'revsaveasemscriptenstandalone.livecodescript')

    def test_the_archive_is_pinned_at_the_extensions_commit(self):
        self.assertIn('spellxt', self.libs)
        lib = self.libs['spellxt']
        self.assertEqual(lib['repository'], 'SethMorrowSoftware/xtalk-suite')
        self.assertEqual(lib['path'], 'spellxt/src/code/wasm32-emscripten/spellxt.a')
        # The extension's .lcb refuses a library of another ABI, so the two
        # come from one commit
        self.assertEqual(lib['commit'], self.member['commit'])
        # one compiler for everything linked into one module
        self.assertEqual(lib['emscripten'], xwl.emscripten_version())

    def test_the_engine_registers_it_by_one_index(self):
        declared, names, functions = engine_lists(self.cpp)
        for found in (declared, names, functions):
            self.assertEqual(found.count('spellxt'), 1, found)
        self.assertEqual(names.index('spellxt'), functions.index('spellxt'))

    def test_a_row_out_of_step_is_seen(self):
        # The reader above must see a function row that is missing
        _, names, functions = engine_lists(self.cpp.replace('\t\tspellxt_web_exports,\n', ''))
        self.assertIn('spellxt', names)
        self.assertNotIn('spellxt', functions)

    def test_the_fetcher_and_the_standalone_builder_know_it(self):
        self.assertIn('spellxt', xwl.KNOWN)
        self.assertEqual(tuple(constant('kXTalkWebLibraries', self.builder)), xwl.KNOWN)
        self.assertIn(MODULE, constant('kXTalkWebExtensions', self.builder))

    def test_asyncify_leaves_out_the_shim_and_hunspell(self):
        patterns = asyncify_lists()[1]
        for name in ['spx_open', 'spx_check_text', 'spx_suggest'] + \
                ['%s::%s(char const*)' % (c, c) for c in CLASSES]:
            self.assertTrue(any(fnmatch.fnmatchcase(name, p) for p in patterns), name)

    def test_its_patterns_reach_nothing_of_the_engines(self):
        # A function taken out of Asyncify's instrumentation that sleeps
        # stops the engine: no C or C++ source of the engine and its
        # libraries may define a name that spellxt's patterns reach
        defined = re.compile(r'\bspx_\w+\s*\(|\b(?:class|struct)\s+(?:%s)\b|\b(?:%s)::' % ((('|'.join(CLASSES)),) * 2))
        self.assertTrue(defined.search('int AffixMgr::parse_file('))
        self.assertTrue(defined.search('class RepList {'))
        found = []
        for top in ('engine', 'libfoundation', 'libscript', 'libgraphics', 'libbrowser', 'revdb', 'revxml', 'revzip'):
            for folder, _, files in os.walk(os.path.join(REPO, top)):
                for name in files:
                    if name.endswith(('.c', '.cpp', '.cc', '.h', '.hpp', '.mm', '.m')):
                        path = os.path.join(folder, name)
                        with open(path, encoding='utf-8', errors='replace') as f:
                            if defined.search(f.read()):
                                found.append(os.path.relpath(path, REPO))
        self.assertEqual(found, [])

    def test_the_lean_engine_is_linked_as_before(self):
        # Its patterns are the suite's list's only, which the engine
        # without the suite's libraries is not given
        for p in asyncify_lists()[0]:
            self.assertFalse(p.startswith('spx_') or p.split('::')[0] in CLASSES, p)

    def test_the_browser_check_has_its_step(self):
        check = read('tools', 'ci', 'web-ide-xtalk.livecodescript')
        steps = constant('kSteps', check)
        self.assertIn('spell', steps)
        # before the steps that need a network, so a relay that is down
        # cannot hide it
        self.assertLess(steps.index('spell'), steps.index('nostr'))
        body = re.search(r'(?ms)^on xt_spell\b(.*?)^end xt_spell', check)
        self.assertIsNotNone(body, 'no xt_spell handler')
        body = body.group(1)
        for call in ('spellLibraryVersion', 'spellOpen', 'spellLastError', 'spellCheck', 'spellCheckText',
                     'flaggedRanges', 'spellSuggest', 'spellAddWord', 'spellRemoveWord', 'spellClose',
                     'spellOpenCount'):
            self.assertIn(call, body, call)


if __name__ == '__main__':
    unittest.main()
