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

"""Every xTalk Suite extension that OXT-Beyond ships
(tools/oxt/xtalk-extensions.json) is in each place that lists them: the
README's table, the licence notices, the xTalk Assistant's guide, and the
Components window's text. tools/oxt/xtalk_suite.py adds a new extension to
the manifest; the words about it are a person's to write, and this fails
until they are. That the manifest itself has every extension of the suite
is asked of the suite, before a release (tag-release.yml) and once a day,
and not here: a test needs no network, and a pull request must not fail
because the suite gained an extension that morning.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, 'tools', 'oxt'))

import components  # noqa: E402
import xtalk_extensions as xe  # noqa: E402
import xtalk_suite as xs  # noqa: E402

GUIDE = ('ide', 'Extensions', 'org.openxtalk.plugin.xtalkassistant', 'xtalk-guide.md')
ANDROID = {'arm64-android', 'armv7-android', 'x86_64-android', 'x86-android'}
DESKTOP = {'x86_64-win32', 'x86-win32', 'x86_64-linux', 'x86-linux', 'arm64-linux', 'universal-mac'}


def read(*parts):
    with open(os.path.join(REPO, *parts), encoding='utf-8') as f:
        return f.read()


def section(text, title):
    """The text of the section with that title."""
    part = text[re.search(r'(?m)^#{2,3} %s$' % re.escape(title), text).start():]
    end = re.search(r'\n#{1,3} ', part[4:])
    return part[:end.start() + 4] if end else part


def rows(text):
    """The first cell's names of each table row of text, with the row."""
    return [(re.findall(r'`([^`]+)`', line.split('|')[1]), line) for line in text.splitlines()
            if line.startswith('| `')]


def words(text):
    return re.sub(r'\s+', ' ', text)


class EveryListHasEveryMember(unittest.TestCase):
    def setUp(self):
        self.members = xe.load_manifest()['members']

    def missing_rows(self, table):
        """[member] whose extensions are not together in one row of table."""
        have = [set(names) for names, _ in table]
        return [m['name'] for m in self.members if {e['id'] for e in m['extensions']} not in have]

    def test_the_readme(self):
        part = section(read('README.md'), 'xTalk Suite extensions')
        self.assertEqual(self.missing_rows(rows(part)), [])
        # and each row's link goes where the member is taken from
        for m in self.members:
            line = next(line for names, line in rows(part) if m['extensions'][0]['id'] in names)
            link = 'https://github.com/' + m['repository']
            if m['repository'] == xs.SUITE_REPOSITORY:
                link += '/tree/main/' + m['name']
            self.assertIn('(%s)' % link, line, m['name'])

    def test_the_readmes_stack_names(self):
        # the script libraries' stack names, which a user's own copy of one
        # would clash with
        part = words(section(read('README.md'), 'xTalk Suite extensions'))
        named = re.search(r'keep the stack names the members document \(([^)]*)\)', part).group(1)
        self.assertEqual(sorted(re.findall(r'`([^`]+)`', named)),
                         sorted(e['stack'] for m in self.members for e in m['extensions'] if e['kind'] == 'lcs'))

    def test_the_readmes_android_list(self):
        part = words(section(read('README.md'), 'xTalk Suite extensions'))
        named = re.search(r'of the LCB libraries \(([^)]*)\) also have them for Android', part).group(1)
        listed = {n.lower() for n in re.split(r', | and ', named)}
        have = {m['name'].lower() for m in self.members
                if any(xe.library_platform(f) in ANDROID for f in xe.member_files(m, 'library'))}
        self.assertEqual(listed, have)

    def test_the_licence_notices(self):
        table = rows(section(read('THIRD-PARTY-NOTICES.md'), 'xTalk Suite extensions'))
        self.assertEqual(self.missing_rows(table), [])
        for m in self.members:
            line = next(line for names, line in table if m['extensions'][0]['id'] in names)
            # every licence file a package ships is named for its reader
            for f in xe.member_files(m, 'licence'):
                shown = f.get('name') or f['path'].rsplit('/', 1)[-1]
                self.assertIn('`%s`' % shown, line, m['name'])

    def test_the_assistants_guide(self):
        text = words(read(*GUIDE))
        part = text[text.index("The xTalk Suite's libraries are built in"):]
        part = part[:part.index('<!-- OXT-Beyond only: to here -->')]
        for m in self.members:
            # its name, then the start of its handlers' names
            self.assertRegex(part, r'(?i)\b%s `\w+`' % re.escape(m['name']))

    def test_the_components_window(self):
        self.assertEqual(sorted(components.MEMBER_ABOUT), sorted(m['name'].lower() for m in self.members))
        for name, (about, _) in components.MEMBER_ABOUT.items():
            self.assertRegex(about, r'^[ -~]{20,400}\.$', name)

    def test_the_licence_field_says_what_is_linked(self):
        # xtalk_suite.py writes the first part, "MIT (<holder>)"
        for m in self.members:
            if xe.member_files(m, 'library'):
                self.assertNotRegex(m['licence'], r'^MIT( \([^)]*\))?$', m['name'])

    def test_what_a_person_writes_is_where_the_tool_says(self):
        for path, _ in xs.BY_HAND:
            self.assertTrue(os.path.isfile(os.path.join(REPO, *path.split('/'))), path)


class TheGate(unittest.TestCase):
    def test_no_release_leaves_an_extension_out(self):
        text = read('.github', 'workflows', 'tag-release.yml')
        self.assertIn('python3 tools/oxt/xtalk_suite.py status --members-only', text)
        self.assertLess(text.index('xtalk_suite.py status --members-only'), text.index('git tag -a "$TAG"'))

    def test_building_says_how(self):
        text = read('BUILDING.md')
        self.assertIn('**Every extension of the suite.**', text)
        self.assertIn('xtalk_suite.py update', text)

    def test_nothing_is_left_out(self):
        # An entry here is a decision: say why in the pull request, and
        # change this test with it
        self.assertEqual(xs.NOT_OFFERED, {})


class TheTwelveOfDecember2026(unittest.TestCase):
    """What is particular to the extensions that joined together when this
    list was first held to the suite's."""

    def setUp(self):
        self.members = {m['name']: m for m in xe.load_manifest()['members']}

    def libraries(self, name):
        out = {}
        for f in xe.member_files(self.members[name], 'library'):
            out.setdefault(xe.library_platform(f), []).append(f['path'].rsplit('/', 1)[-1])
        return out

    def test_the_platforms_of_each(self):
        for name, platforms in (('pdfxt', DESKTOP | ANDROID), ('jsxt', DESKTOP | ANDROID), ('spellxt', DESKTOP | ANDROID),
                                ('oscxt', DESKTOP), ('lanxt', DESKTOP), ('gpioxt', DESKTOP), ('camxt', DESKTOP),
                                ('serialxt', DESKTOP), ('aixt', DESKTOP - {'x86-win32', 'x86-linux'}),
                                ('artnetxt', set()), ('docxt', set()), ('mqttxt', set())):
            self.assertEqual(set(self.libraries(name)), platforms, name)

    def test_pdfium_ships_beside_pdfxt_everywhere(self):
        # pdfxt loads it from its own folder; without it every call is
        # refused. The shim is first: the first library is the one the
        # binding names
        for platform, names in self.libraries('pdfxt').items():
            self.assertEqual([n.rsplit('.', 1)[0] for n in names], ['pdfxt', 'pdfium'], platform)

    def test_a_probe_that_names_the_system_takes_every_systems_answer(self):
        # one manifest is checked on Windows, macOS and Linux
        for name, answers in (('serialxt', ('serialxt ABI 1; Linux', 'serialxt ABI 1; Windows', 'serialxt ABI 1; macOS')),
                              ('gpioxt', ('gpioxt ABI 1; lg 0.2.2', 'gpioxt ABI 1; simulator only'))):
            for answer in answers:
                self.assertRegex(answer, self.members[name]['extensions'][0]['expect'])
            self.assertNotRegex(name + ' ABI', self.members[name]['extensions'][0]['expect'])

    def test_showcontrols_ids_are_kept(self):
        # the ids its stacks have always used
        self.assertEqual(self.members['oscxt']['extensions'][0]['id'], 'org.openxtalk.library.osc')
        self.assertEqual(self.members['artnetxt']['extensions'][0]['id'], 'org.openxtalk.library.artnet')

    def test_no_windows_library_needs_a_runtime_dll(self):
        for name in self.members:
            for f in xe.member_files(self.members[name], 'library'):
                self.assertEqual(xe.foreign_dlls(xe.member_files(self.members[name], 'library'), f), [], f['path'])


if __name__ == '__main__':
    unittest.main()
