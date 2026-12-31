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
"""Where the engine saves stacks and opens them: engine/src/stackfile.cpp, and
stackfile-*.cpp for what is in a stack.

An object's own source file does not say how it is written into a stack file. All
that a file holds stands together, so that somebody who changes an object does not
change the files by accident, and that what an old version of the format has can be
read in one place (docs/development/engine-modernization-plan.md, phase 6).

  python3 -m unittest discover -s tools/ci/tests
"""

import glob
import os
import re
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCES = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(HERE))), 'engine', 'src')

# What is in a stack file and has a source file of its own beside the objects'
VALUES = {
    'array-legacy.cpp': 'arrays, as the formats before 7.0 have them',
    'bitmapeffect.cpp': 'shadows and glows',
    'fonttable.cpp': 'the table of the fonts, which is made anew each time a stack is saved',
    'gradient.cpp': 'gradients',
    'pickle.cpp': 'objects and styled text on the clipboard, which are the same as in a file',
}

# A function's name and what it takes, where it is written out
FUNCTION = re.compile(r'^(?!\s*(?:else|if|while|for|return|switch)\b)[^\n;{}#()=]*?\b([\w:~]+)\s*'
                      r'\(([^;{}()]*)\)\s*(?:const\s*)?\{', re.M)
STREAM = re.compile(r'\b(?:IO_handle|OXTObjectInputStream|OXTObjectOutputStream)\b')
# What is in the names of the functions that write or read a part of a stack file.
# (A class can have an import too, which reads a picture or a sound.)
SAVES_OR_LOADS = re.compile(r'(?:^|::)(?:extended)?(?:save|load)|(?:Save|Load|Pickle|Unpickle|Serialize|Unserialize)(?![a-z])|pickle_')


def code(text):
    """The text without its comments and strings, with its lines."""
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    return re.sub(r'"(\\.|[^"\\\n])*"', '""', text)


def functions(text):
    """The functions that write into a stack file or read from one."""
    return [m.group(1) for m in FUNCTION.finditer(code(text))
            if STREAM.search(m.group(2)) and SAVES_OR_LOADS.search(m.group(1))]


class TheSources(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.found = {}
        for path in sorted(glob.glob(os.path.join(SOURCES, '*.cpp')) + glob.glob(os.path.join(SOURCES, '*.mm'))):
            with open(path, encoding='utf-8', errors='replace') as f:
                names = functions(f.read())
            if names:
                cls.found[os.path.basename(path)] = names

    def test_objects_are_saved_and_loaded_in_the_stack_files_sources(self):
        others = {name: names for name, names in self.found.items()
                  if not name.startswith('stackfile') and name not in VALUES}
        self.assertEqual(others, {}, 'What saves an object or loads it belongs in one of '
                                     'engine/src/stackfile-*.cpp, whose first lines say what is where')

    def test_they_are_seen_there(self):
        """The check above sees nothing where it is blind, too."""
        for name, function in (('stackfile-stack.cpp', 'OXTStack::save_stack'), ('stackfile-object.cpp', 'OXTObject::load'),
                               ('stackfile-cards.cpp', 'OXTCard::saveobjects'), ('stackfile-cards.cpp', 'OXTGroup::extendedload'),
                               ('stackfile-button.cpp', 'OXTButton::extendedsave'), ('stackfile-widget.cpp', 'OXTWidget::load'),
                               ('stackfile-controls.cpp', 'OXTGraphic::extendedsave'),
                               ('stackfile-field.cpp', 'OXTParagraph::save'), ('stackfile-media.cpp', 'OXTImage::load'),
                               ('stackfile-scrollbar.cpp', 'OXTScrollbar::save')):
            self.assertIn(function, self.found.get(name, []), name)

    def test_each_value_is_still_there(self):
        self.assertEqual(sorted(set(VALUES) - set(self.found)), [])

    def test_a_new_kind_of_object(self):
        self.assertEqual(functions('''
IO_stat OXTDial::extendedsave(OXTObjectOutputStream& p_stream, uint4 p_part, uint32_t p_version)
{
	return IO_NORMAL;
}

IO_stat OXTDial::load(IO_handle stream, uint32_t version)
{
}

// IO_stat OXTDial::save(IO_handle stream, uint4 p_part, bool p_force_ext, uint32_t p_version) {
Boolean OXTDial::import(OXTStringRef fname, IO_handle stream)
{
	if (load(stream, 1)) {
	}
}

void OXTDial::saveundo(void)
{
}
'''), ['OXTDial::extendedsave', 'OXTDial::load'])


if __name__ == '__main__':
    unittest.main()
