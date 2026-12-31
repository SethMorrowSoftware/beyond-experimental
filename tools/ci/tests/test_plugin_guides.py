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

"""The guides the xTalk Assistant and the xTalk MCP Bridge give a model
(xtalk-guide.md and bridge-guide.md), where they speak of the IDE they
are in.

Both plugins also run in LiveCode Community 9.6's IDE and in HyperXTalk's,
so the two files do not say which IDE they are in: the plugins' scripts
end the text with a line that does, and give what is true of OXT-Beyond
alone (the lines between two marker lines of xtalk-guide.md) only there.
This checks what can be checked without an engine: that the marker lines
are a pair, where the bridge carries them, and spelt as the two scripts
spell them; that the paragraph between them names every xTalk Suite
library OXT-Beyond has built in, with its handlers' prefix, and no other
(tools/oxt/xtalk-extensions.json), so that it cannot go stale; that what
it calls OXT-Beyond's own is marked so in the Dictionary; and that the old
sentences, which said "inside OXT-Beyond" in every IDE, are gone.
tests/lcs/xtalkassistant/guide.livecodescript and
tests/lcs/mcpbridge/tools.livecodescript run the scripts on an engine.

  python3 -m unittest discover -s tools/ci/tests
"""

import json
import os
import re
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
ASSISTANT = os.path.join(ROOT, 'ide', 'Extensions', 'org.openxtalk.plugin.xtalkassistant')
BRIDGE = os.path.join(ROOT, 'ide', 'Extensions', 'org.openxtalk.plugin.mcpbridge')
MEMBERS = os.path.join(ROOT, 'tools', 'oxt', 'xtalk-extensions.json')
DICTIONARY = os.path.join(ROOT, 'docs', 'dictionary')

FROM = '<!-- OXT-Beyond only: from here -->'
TO = '<!-- OXT-Beyond only: to here -->'

# The bridge's tools that its guide leaves to their own descriptions, which
# say when each is used
BRIDGE_TOOLS_NOT_IN_THE_GUIDE = ['xtalk_guide', 'ide_info']


def read(*parts):
    with open(os.path.join(*parts), encoding='utf-8') as f:
        return f.read().replace('\r\n', '\n')


def flat(text):
    """Text with its line breaks and runs of spaces made single spaces."""
    return re.sub(r'\s+', ' ', text)


class PluginGuideTests(unittest.TestCase):

    def setUp(self):
        self.guide = read(ASSISTANT, 'xtalk-guide.md')
        self.bridge_guide = read(BRIDGE, 'bridge-guide.md')

    def block(self):
        """What the guide says of OXT-Beyond alone."""
        lines = self.guide.split('\n')
        return '\n'.join(lines[lines.index(FROM) + 1:lines.index(TO)])

    def test_the_marker_lines_are_a_pair_in_the_parts_the_bridge_carries(self):
        lines = self.guide.split('\n')
        self.assertEqual(lines.count(FROM), 1)
        self.assertEqual(lines.count(TO), 1)
        self.assertLess(lines.index(FROM), lines.index(TO))
        # The bridge gives parts 2 to 5 of this guide inside its own
        # (mcbToolGuide), so the paragraph must be in one of them
        self.assertLess(self.guide.index('\n## 2.'), self.guide.index(FROM))
        self.assertLess(self.guide.index(TO), self.guide.index('\n## 6.'))
        # No other line is a comment of this kind, in either file: one
        # spelt a little differently would be given to the model
        for text in (self.guide, self.bridge_guide):
            for line in text.split('\n'):
                if 'OXT-Beyond only' in line:
                    self.assertIn(line, (FROM, TO))
        self.assertNotIn('OXT-Beyond only', self.bridge_guide)
        # A paragraph of its own: an empty line before the first marker
        # line and before the second, so that the guide reads the same
        # with the lines between them or without
        self.assertEqual(lines[lines.index(FROM) - 1], '')
        self.assertEqual(lines[lines.index(TO) - 1], '')
        self.assertNotEqual(lines[lines.index(FROM) + 1], '')
        self.assertNotEqual(lines[lines.index(TO) + 1], '')

    def test_both_scripts_spell_the_marker_lines_as_the_guide_does(self):
        for script in (os.path.join(ASSISTANT, 'xtalkassistant-core.livecodescript'),
                       os.path.join(BRIDGE, 'mcpbridge-tools.livecodescript')):
            text = read(script)
            self.assertIn('constant kGuideBeyondFrom = "%s"' % FROM, text, script)
            self.assertIn('constant kGuideBeyondTo = "%s"' % TO, text, script)

    def test_every_built_in_suite_library_is_named_with_its_prefix_and_no_other(self):
        with open(MEMBERS, encoding='utf-8') as f:
            members = json.load(f)['members']
        self.assertGreaterEqual(len(members), 33)
        expected = {}
        for member in members:
            # The handlers' prefix is how the call in the first extension's
            # probe begins: sxVersion(), b2Version(), mssqlLibraryVersion(),
            # the number of bytes in artnetBuildPoll()
            probe = member['extensions'][0]['probe']
            match = re.search(r'\b([a-z][a-z0-9]*?)[A-Z]\w*\(', probe)
            self.assertIsNotNone(match, probe)
            expected[member['name']] = match.group(1)
        block = flat(self.block())
        # A library is named as its name and then its prefix as code
        named = dict(re.findall(r'(\w+) `([a-z][a-z0-9]*)`(?= |,|\.)', block[block.index("The xTalk Suite's libraries"):]))
        self.assertEqual(named, expected)

    def test_the_guide_has_room_for_its_last_line(self):
        # tests/lcs/xtalkassistant/guide.livecodescript measures it on an
        # engine, which adds the last line: this finds a guide that is too
        # long without one, as when a library is added to the paragraph
        text = '\n'.join(line for line in read(ASSISTANT, 'xtalk-guide.md').split('\n') if line not in (FROM, TO))
        self.assertLess(len(text), 32768 - 90, 'shorten it: %d characters' % len(text))

    def test_what_the_guide_calls_new_is_marked_so_in_the_dictionary(self):
        block = flat(self.block())
        for phrase, entry in (('matches wildcard', ('operator', 'matches.lcdoc')),
                              ('`matches regex`', ('operator', 'matches.lcdoc')),
                              ('`the microseconds`', ('function', 'microseconds.lcdoc')),
                              ('`the sql date`', ('keyword', 'sql.lcdoc'))):
            self.assertIn(phrase, block)
            self.assertRegex(read(DICTIONARY, *entry), r'(?m)^Introduced: *9\.7\.1$', entry)
        # Literal arrays have no entry of their own: the [] entry says
        # where they come from
        self.assertIn('literal arrays', block)
        self.assertIn('Literal arrays are as in LiveCode 10',
                      flat(read(DICTIONARY, 'keyword', 'left-square-bracketright-square-bracket.lcdoc')))
        # The words the model reads in an entry are the lookup tool's
        self.assertIn('"Introduced in 9.7.1" is OXT-Beyond\'s own', block)
        self.assertIn('put "Introduced in" && pEntry["Introduced"]',
                      read(ASSISTANT, 'xtalkassistant-core.livecodescript'))

    def test_the_guides_do_not_say_which_ide_they_are_in(self):
        for text in (self.guide, self.bridge_guide):
            self.assertIn('The last line of this guide names the IDE', flat(text))
            for old in ('inside OXT-Beyond', 'working in OXT-Beyond', 'exists in OXT-Beyond',
                        'xTalk Script for OXT-Beyond', 'software with OXT-Beyond',
                        "OXT-Beyond's engine before", 'the user is not using LiveCode'):
                self.assertNotIn(old, flat(text))
        # The bridge's own part on its tools names no IDE at all
        tools = self.bridge_guide[self.bridge_guide.index('\n## 7.'):]
        self.assertNotIn('OXT-Beyond', tools)
        # What says that OXT-Beyond is the IDE, and what its engine's
        # version is, is between the marker lines
        outside = self.guide.replace(self.block(), '')
        self.assertNotIn('BeyondEngine', outside)
        self.assertNotIn('BeyondEngine', self.bridge_guide)
        self.assertIn('9.7.1-BeyondEngine', self.block())

    def test_the_guide_does_not_promise_the_suite_libraries_to_a_core_install(self):
        # A Core download leaves the xTalk Suite's extensions out
        # (tools/oxt/components.py, core_keeps), and Tools > Components...
        # adds the ones the user wants: a guide that called them built in,
        # and no more, had a model call handlers that are not there
        block = flat(self.block())
        self.assertIn("The xTalk Suite's libraries are built in (in a Core install, only the ones "
                      'the user added with Tools > Components...), each with its own prefix', block)
        # The menu item, by the name the guide gives it, in the Tools menu
        self.assertIn('put "Components..." & return after tTools',
                      read(ROOT, 'ide', 'Toolset', 'palettes', 'menubar', 'revmenubar.livecodescript'))
        self.assertIn('def core_keeps(', read(ROOT, 'tools', 'oxt', 'components.py'))

    def test_each_guide_names_every_tool_the_model_is_given(self):
        # A tool that the guide leaves out is found by its description
        # alone, and used where another one does better: make_changes, with
        # a script sent whole, where edit_script changes one handler of it
        script = read(ASSISTANT, 'xtalkassistant.livecodescript')
        tools = re.findall(r'put "([a-z_]+)" into tTools\[\d+\]\["name"\]', script)
        self.assertIn('edit_script', tools)
        self.assertEqual([name for name in tools if '`%s`' % name not in self.guide], [])
        server = read(BRIDGE, 'mcp', 'server.js')
        # (the prompts, which have names too, come after the tools)
        tools = re.findall(r"^    name: '([a-z_]+)'", server[:server.index("name: 'fix_last_error'")], re.M)
        self.assertIn('open_stack', tools)
        self.assertEqual([name for name in tools if '`%s`' % name not in self.bridge_guide], BRIDGE_TOOLS_NOT_IN_THE_GUIDE)


if __name__ == '__main__':
    unittest.main()
