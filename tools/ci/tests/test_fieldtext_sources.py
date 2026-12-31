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
"""Where the engine lays the text of a field out and draws it:
engine/src/fieldtext-layout.cpp and fieldtext-painting.cpp.

What a field's text is, how it is edited and what its properties are has the other
source files of fields, paragraphs and blocks. They ask how wide or how high
something is, but do not measure it, and they do not draw
(docs/development/engine-modernization-plan.md, phase 6).

  python3 -m unittest discover -s tools/ci/tests
"""

import glob
import os
import re
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCES = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(HERE))), 'engine', 'src')

LAYOUT = 'fieldtext-layout.cpp'
PAINTING = 'fieldtext-painting.cpp'

# What is called on a drawing context (to ask which kind it is draws nothing)
DRAWS = re.compile(r'\b(?:p_|t_)?dc\s*->\s*(?!gettype\b)\w+|\bOXTFontDraw\w*(?=\s*\()')
MEASURES = re.compile(r'\bOXTFont(?:Measure|Break)\w*(?=\s*\()')


def code(text):
    """The text without its comments and strings, with its lines."""
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    return re.sub(r'"(\\.|[^"\\\n])*"', '""', text)


def calls(pattern, text):
    """[(line, call)] of the calls that PATTERN finds."""
    text = code(text)
    return [(text.count('\n', 0, m.start()) + 1, re.sub(r'\s+', '', m.group(0))) for m in pattern.finditer(text)]


class TheSources(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.text = {}
        for pattern in ('field*.cpp', 'paragraf*.cpp', 'block.cpp', 'line.cpp', 'segment.cpp', 'styledtext.cpp'):
            for path in glob.glob(os.path.join(SOURCES, pattern)):
                with open(path, encoding='utf-8', errors='replace') as f:
                    cls.text[os.path.basename(path)] = f.read()

    def outside(self, pattern, *inside):
        return {name: found for name, found in ((name, calls(pattern, text)) for name, text in sorted(self.text.items())
                                                if name not in inside) if found}

    def test_only_the_painting_draws(self):
        self.assertEqual(self.outside(DRAWS, PAINTING), {},
                         'What draws the text of a field belongs in engine/src/' + PAINTING)

    def test_only_the_layout_and_the_painting_measure(self):
        self.assertEqual(self.outside(MEASURES, LAYOUT, PAINTING), {},
                         'What measures the text of a field belongs in engine/src/' + LAYOUT)

    def test_they_are_seen_there(self):
        """The checks above see nothing where they are blind, too."""
        self.assertGreater(len(calls(DRAWS, self.text[PAINTING])), 50)
        self.assertGreater(len(calls(MEASURES, self.text[LAYOUT])), 3)
        for name in ('field.cpp', 'fieldf.cpp', 'fields.cpp', 'paragraf.cpp', 'paragrafattr.cpp', 'block.cpp',
                     'line.cpp', 'segment.cpp', 'fieldtext-places.cpp'):
            self.assertIn(name, self.text)

    def test_what_is_a_call(self):
        text = '''
void OXTField::something(OXTDC *dc)
{
	// dc->fillrect(rect);
	/* dc->drawline(1, 2, 3, 4); */
	if (dc != NULL && dc -> gettype() == CONTEXT_TYPE_PRINTER)
		dc -> setclip(rect);
	p_dc->drawtext(0, 0, OXTSTR("dc->save()"));
	int4 t_width = OXTFontMeasureText(m_font, OXTSTR(" "), t_transform);
	OXTFontMetrics t_metrics;
}
'''
        self.assertEqual(calls(DRAWS, text), [(7, 'dc->setclip'), (8, 'p_dc->drawtext')])
        self.assertEqual(calls(MEASURES, text), [(9, 'OXTFontMeasureText')])


if __name__ == '__main__':
    unittest.main()
