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

"""The names of the IDE menu bar's own handlers, read as text
(ide/Toolset/palettes/menubar/revmenubar.livecodescript).

The handlers OpenXTalk Lite added to the menu bar were named with single
letters in front (tOpenNavigator, hSwitchedAway, fIDEWindows...), the
prefixes that name variables, and other scripts sent them without quotes
("send hConditionalDataGrid to stack ..."), which strict compilation
refuses (forum, bwmilby, December 2026). They are named mb... now, every
caller in the IDE sends the new name quoted, and the old names are kept
at the end of the script, each only calling the handler it became, so a
plugin or a stack of its own that sends one still works.

That the whole script compiles with the explicitVariables on is checked
by the engine, in tests/lcs/menubar/strict.livecodescript.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
MENUBAR = os.path.join(ROOT, 'ide', 'Toolset', 'palettes', 'menubar', 'revmenubar.livecodescript')
OLD_NAMES_MARK = "-- OXT-Beyond: the names these handlers had before December 2026."

# The old name and the handler it forwards to
RENAMED = {
    'tApplyGridSetting': 'mbApplyGridSetting',
    'tApplyMBCardScript': 'mbApplyCardScript',
    'tCheckBuntuWdBug': 'mbCheckUbuntuWindowBug',
    'tCheckForUpdPre': 'mbCheckForUpdatesPreference',
    'tFullyCloseStack': 'mbFullyCloseStack',
    'tIDEGetBuildVersion': 'mbIDEGetBuildVersion',
    'tIgnoreThemingInThisStack': 'mbIgnoreThemingInThisStack',
    'tMBSetIconsAndText': 'mbSetIconsAndText',
    'tMBSetThemeDark': 'mbSetThemeDark',
    'tMBSetThemeDefault': 'mbSetThemeDefault',
    'tMBSetThemeLight': 'mbSetThemeLight',
    'tMenuBar_AdjustWDSize': 'mbAdjustWindowSize',
    'tMenuBar_MakeDragHandle': 'mbMakeDragHandle',
    'tMenuBar_WDdecorations': 'mbWindowDecorations',
    'tNavigatorPick': 'mbNavigatorPick',
    'tNewDictionaryDisplay': 'mbNewDictionaryDisplay',
    'tOpenAbout': 'mbOpenAbout',
    'tOpenAcademy': 'mbOpenAcademy',
    'tOpenAllGuides': 'mbOpenAllGuides',
    'tOpenDemos': 'mbOpenDemos',
    'tOpenHome': 'mbOpenHome',
    'tOpenNavigator': 'mbOpenNavigator',
    'tOpenNewGuides': 'mbOpenNewGuides',
    'tOpenOnlineDict': 'mbOpenOnlineDict',
    'tOpenReplicate': 'mbOpenReplicate',
    'tOpenThemePrefs': 'mbOpenThemePrefs',
    'tOpenUnlock': 'mbOpenUnlock',
    'tSetOffsets': 'mbSetOffsets',
    'tTidyUpStacks': 'mbTidyUpStacks',
    'tVisOffsets': 'mbShowOffsets',
    'hCheckMacUp': 'mbCheckMacUp',
    'hConditionalDataGrid': 'mbConditionalDataGrid',
    'hFixUpRestoreState': 'mbFixUpRestoreState',
    'hSwitchedAway': 'mbSwitchedAway',
    'hSwitchedBack': 'mbSwitchedBack',
    'fIDEWindows': 'mbIDEWindows',
    'MBMakeStackVisibleDelayed': 'mbMakeStackVisible',
}
# Renamed with no forwarder: a private handler, which nothing else could
# call, and the handlers of the scripts the menu bar writes into its own
# card and Tools button, which it writes again at every start
RENAMED_ONLY = ('pIsThisAGif', 'hSetMBOffsets', 'tRestoreBtn')

HANDLER = re.compile(r'^[ \t]*(?:private[ \t]+)?(?:on|command|function|getprop|setprop|before|after)[ \t]+(\w+)',
                     re.M | re.I)


def read(path):
    with open(path, encoding='utf-8-sig') as f:
        return f.read()


def ide_scripts():
    """Every script of the IDE as text: the script-only stacks and
    libraries of ide/, the scripts of its binary stacks (stack-scripts/)
    and the tests and tools that drive it"""
    for top in ('ide', 'stack-scripts', 'tests', os.path.join('tools', 'ci')):
        for folder, dirs, files in os.walk(os.path.join(ROOT, top)):
            dirs[:] = [d for d in dirs if not d.startswith(('.', '_'))]
            for name in files:
                if name.endswith(('.livecodescript', '.lc', '.py')):
                    yield os.path.join(folder, name)


class MenubarNamesTest(unittest.TestCase):

    def setUp(self):
        self.text = read(MENUBAR)
        at = self.text.find(OLD_NAMES_MARK)
        self.assertNotEqual(at, -1, 'the old names are not at the end of the menu bar')
        self.own = self.text[:at]
        self.old = self.text[at:]

    def test_own_handlers_have_no_single_letter_prefix(self):
        for name in HANDLER.findall(self.own):
            if name.lower().startswith(('mb', 'rev', 'ide')):
                continue
            self.assertIsNone(re.match(r'[a-z][A-Z]', name),
                              '%s: the single-letter prefix of a variable' % name)
            self.assertNotIn(name, RENAMED, '%s is an old name' % name)

    def test_every_old_name_forwards_to_its_handler(self):
        own = {n.lower() for n in HANDLER.findall(self.own)}
        for old, new in RENAMED.items():
            m = re.search(r'^(on|function) %s\b(.*)\n   %s\b(.*)\nend %s$' % (old, new, old),
                          self.old, re.M)
            self.assertIsNotNone(m, '%s does not call %s' % (old, new))
            self.assertEqual(m.group(2).strip(), m.group(3).strip(),
                             '%s does not pass its parameters on' % old)
            self.assertIn(new.lower(), own, '%s calls %s, which is not there' % (old, new))
        # nothing else is in the block
        self.assertEqual(sorted(HANDLER.findall(self.old)), sorted(RENAMED))

    def test_no_script_uses_an_old_name(self):
        old = re.compile(r'\b(%s)\b' % '|'.join(list(RENAMED) + list(RENAMED_ONLY)))
        found = []
        for path in ide_scripts():
            if os.path.samefile(path, os.path.abspath(__file__)):
                continue
            text = read(path)
            if os.path.samefile(path, MENUBAR):
                text = self.own
            for number, line in enumerate(text.split('\n'), 1):
                for m in old.finditer(line):
                    found.append('%s:%d: %s' % (os.path.relpath(path, ROOT), number, m.group(1)))
        self.assertEqual(found, [])

    def test_menu_bar_messages_are_quoted(self):
        # "send mbX to ..." names a variable mbX, which is not there
        unquoted = re.compile(r'\b(?:send|dispatch)[ \t]+(?:function[ \t]+)?(mb\w+)', re.I)
        found = []
        for path in ide_scripts():
            if path.endswith('.py'):
                continue
            for number, line in enumerate(read(path).split('\n'), 1):
                for m in unquoted.finditer(line):
                    found.append('%s:%d: %s' % (os.path.relpath(path, ROOT), number, m.group(1)))
        self.assertEqual(found, [])

    def test_scripts_the_menu_bar_writes_quote_their_messages(self):
        # The scripts it sets on its card, the drag handle, its menu group
        # and the Tools button are written as text: a message they send is
        # QUOTE & name & QUOTE there
        for line in self.own.split('\n'):
            stripped = line.strip()
            if not stripped.startswith('"'):
                continue
            m = re.search(r'\bsend ([A-Za-z]\w*)', stripped)
            self.assertIsNone(m, 'a written script sends %s unquoted: %s' % (m and m.group(1), stripped))


if __name__ == '__main__':
    unittest.main()
