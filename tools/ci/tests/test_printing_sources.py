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
"""Where the engine prints: engine/src/w32printer*.cpp, osxprinter*.cpp,
em-printer*.cpp (a web page) and customprinter*.cpp (Linux, mobile devices, and
printing into a PDF everywhere).

What a card draws on a page has a source file of its own for each system. The
printer's settings, its dialogs and the pages of a job have the others, so that
somebody who changes a dialog can't change a drawing by accident
(docs/development/engine-modernization-plan.md, phase 3).

  python3 -m unittest discover -s tools/ci/tests
"""

import glob
import os
import re
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCES = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(HERE))), 'engine', 'src')

# For each system: what the calls do, the one file that they are in, how they are
# found, and how many there are at least
KINDS = {
    'w32printer*.cpp': [
        ('draws on the page', 'w32printer-drawing.cpp',
         r'\b(?:(?:Ext)?TextOut[AW]|Poly(?:gon|line)|Rectangle|RoundRect|BitBlt|StretchBlt|StretchDIBits|'
         r'SelectObject|ExtCreatePen|CreateSolidBrush|CreatePatternBrush|SetBkMode|SetTextColor|ExtEscape|'
         r'SaveDC|RestoreDC|BeginPath|EndPath|FillPath|StrokePath)\s*\(', 20),
        ('asks Windows what a printer can do', 'w32printer-info.cpp',
         r'\b(?:DeviceCapabilities|DocumentProperties|OpenPrinter)W\s*\(', 10),
        ('shows a dialog', 'w32printer.cpp',
         r'\b(?:PrintDlg(?:Ex)?|PageSetupDlg)W\s*\(', 2),
        ('begins or ends a job or a page', 'w32printer.cpp',
         r'\b(?:StartDocW|StartPage|EndPage|EndDoc|AbortDoc)\s*\(', 5),
    ],
    'osxprinter*.cpp': [
        ('draws on the page', 'osxprinter-drawing.cpp', r'\bC[GT][A-Z]\w*\s*\(', 50),
        ('shows a dialog', 'osxprinter.cpp', r'\bOXTPlatformBegin(?:PageSetup|PrintSettings)Dialog\s*\(', 2),
        ('begins or ends a job or a page', 'osxprinter.cpp',
         r'\bPMSession(?:Begin|End)(?:CGDocument|Document|Page)(?:NoDialog)?\s*\(', 4),
    ],
    'em-printer*.cpp': [
        ('writes a PDF', 'em-printer-pdf.cpp', r'\bend(?:obj|stream)\b|\bdeflate\w*\s*\(', 4),
    ],
    'customprinter*.cpp': [
        ('mixes what the printer cannot draw', 'customprinter-context.cpp', r'\bOXTG(?:Context|Image|Raster)\w*\s*\(', 10),
        ('asks where the letters of a text are', 'customprinter-text.cpp', r'\bOXTTextLayout\s*\(', 1),
    ],
}


def code(text):
    """The text without its comments, with its lines."""
    text = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), text, flags=re.S)
    return re.sub(r'//[^\n]*', '', text)


def calls(pattern, text):
    """[(line, what)] for each place that PATTERN finds."""
    text = code(text)
    return [(text.count('\n', 0, m.start()) + 1, m.group(0).rstrip('( \t')) for m in re.finditer(pattern, text)]


class TheSources(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.text = {}
        for pattern in KINDS:
            cls.text[pattern] = {}
            for path in glob.glob(os.path.join(SOURCES, pattern)):
                with open(path, encoding='utf-8', errors='replace') as f:
                    cls.text[pattern][os.path.basename(path)] = f.read()

    def test_each_thing_is_done_in_one_file(self):
        for pattern, kinds in KINDS.items():
            for what, home, calls_, _ in kinds:
                elsewhere = {name: found for name, found in ((name, calls(calls_, text))
                                                             for name, text in sorted(self.text[pattern].items())
                                                             if name != home) if found}
                self.assertEqual(elsewhere, {}, 'What %s belongs in engine/src/%s' % (what, home))

    def test_it_is_seen_there(self):
        """The check above sees nothing where it is blind, too."""
        for pattern, kinds in KINDS.items():
            for what, home, calls_, least in kinds:
                self.assertGreaterEqual(len(calls(calls_, self.text[pattern][home])), least, (home, what))

    def test_what_is_a_call(self):
        text = '''
// SelectObject(t_dc, t_pen);
/* StartPage(m_dc);
   EndPage(m_dc); */
	if (StartPage (m_dc) <= 0)
		SelectObject(t_dc, t_pen);
	t_selected_object = nil;
'''
        draws, starts = (kind[2] for kind in (KINDS['w32printer*.cpp'][0], KINDS['w32printer*.cpp'][3]))
        self.assertEqual(calls(draws, text), [(6, 'SelectObject')])
        self.assertEqual(calls(starts, text), [(5, 'StartPage')])


if __name__ == '__main__':
    unittest.main()
