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

"""What a look through the IDE screenshots of every platform found
(December 2026), held here so that it stays fixed:

- the script editor's handler list was 100 pixels wide by default, which
  after its icons and scroll bar showed six or seven letters of a name
  ("mouseU", "dragE") on Windows, Linux and macOS; it is 160 now, and a
  width the user dragged to is still the one used (sePrefGet reads the
  saved preference first);
- Preferences > Files & Memory: the "MacOS?" and "Developer tools?" boxes,
  which OpenXTalk Lite paints red or dark green, had labels in the theme's
  dark text colour on that fill; their labels are white;
- Preferences > Compatibility on Linux: the "Check Dependencies" button was
  saved white with black text, a white block in a dark appearance, and its
  "Success?" box black text on the green or red result; the button takes the
  theme's colours and the box's label is white.

tools/oxt/ide-stack-patch.sh --check, which CI runs, holds the stack to the
patch; this holds the patch and the script to what they fix.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
SE_UTILS = os.path.join('ide', 'Toolset', 'palettes', 'script editor', 'behaviors',
                        'revseutilities.livecodescript')
SE_STACK = os.path.join('ide', 'Toolset', 'palettes', 'script editor', 'behaviors',
                        'revsestackbehavior.livecodescript')
MAC_ICONS_PATCH = os.path.join('tools', 'oxt', 'ide-stack-patches',
                               'revpreferencesgui-mac-icons-label-colour.txt')
LINUX_DEPS_PATCH = os.path.join('tools', 'oxt', 'ide-stack-patches',
                                'revpreferencesgui-linux-dependencies-colours.txt')
MAC_ICONS_SCRIPT = os.path.join('stack-scripts', 'ide', 'Toolset', 'palettes', 'revpreferencesgui.rev.bst',
                                'scripts', 'stack_revPreferencesGUI_button_id_1525.livecodescript')


def read(rel):
    with open(os.path.join(REPO, rel), encoding='utf-8') as f:
        return f.read()


class HandlerListWidth(unittest.TestCase):

    def test_default_is_wide_enough_for_a_name(self):
        m = re.findall(r'^\s*put (\d+) into tPrefs\["leftSplit"\]', read(SE_UTILS), re.M)
        self.assertEqual(len(m), 1, 'one default for leftSplit')
        self.assertGreaterEqual(int(m[0]), 150)

    def test_the_editor_still_reads_the_saved_width(self):
        # the default is only a default: the layout asks sePrefGet, which
        # gives a saved width first
        self.assertEqual(read(SE_STACK).count('sePrefGet("leftSplit")'), 2)


class MacIconsLabels(unittest.TestCase):

    def test_both_labels_white(self):
        text = read(MAC_ICONS_PATCH)
        for name in ('ismac', 'developerTools'):
            block = re.search(r'object: button "%s" of card "Files & Memory"\n'
                              r'property: foregroundColor\nfrom: \n?to: white\n' % name, text)
            self.assertIsNotNone(block, name)

    def test_the_handler_still_colours_and_checks(self):
        # only the labels changed: the red and green fills and the checks stay
        script = read(MAC_ICONS_SCRIPT)
        for line in ('set the backgroundColor of me to "darkgreen"',
                     'set the backgroundColor of me to "red"',
                     'xcode-select -p'):
            self.assertIn(line, script)


class LinuxDependencyColours(unittest.TestCase):

    def test_the_button_takes_the_themes_colours(self):
        # an empty colour inherits, so the button follows light and dark
        block = re.search(r'object: button "test" of group "depbit" of card "Compatibility"\n'
                          r'property: backgroundColor\nfrom: 255,255,255\nto: \n'
                          r'property: foregroundColor\nfrom: 0,0,0\nto: \n', read(LINUX_DEPS_PATCH))
        self.assertIsNotNone(block)

    def test_the_result_label_is_white(self):
        block = re.search(r'object: button "Success" of group "depbit" of card "Compatibility"\n'
                          r'property: foregroundColor\nfrom: 0,0,0\nto: white\n', read(LINUX_DEPS_PATCH))
        self.assertIsNotNone(block)


if __name__ == '__main__':
    unittest.main()
