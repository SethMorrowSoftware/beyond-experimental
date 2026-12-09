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

"""The Dictionary says whose version an entry's "Introduced" is
(dictionary_functions.js, introduced_text): "Introduced 2.0" read as a
version of OXT-Beyond, which is at 0.2.x (richmond62, openxtalk.org
p=27463). A version before 9.7 is LiveCode's, 9.7 and later the OXT-Beyond
engine's, and anything else is shown as written. The Changes section,
whose text names versions too ("introduced in version 2.6"), ends with a
note that says the same.

  python3 -m unittest discover -s tools/ci/tests -p test_dictionary_versions.py
"""

import os
import shutil
import subprocess
import unittest

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
SCRIPT = os.path.join(REPO, 'ide', 'Documentation', 'html_viewer', 'js',
                      'dictionary_functions.js')

RUN = r'''
const s = require('fs').readFileSync(process.argv[1], 'utf8');
const i = s.indexOf('var kChangesVersionNote');
const j = s.indexOf('// Add a background highlight to search terms');
if (i < 0 || j < i) { console.log('missing'); process.exit(0); }
eval(s.slice(i, j));
const out = {};
for (const v of JSON.parse(process.argv[2])) out[v] = introduced_text(v);
console.log(JSON.stringify(out));
'''


def source():
    with open(SCRIPT, encoding='utf-8') as f:
        return f.read()


@unittest.skipUnless(shutil.which('node'), 'needs node')
class TestIntroducedText(unittest.TestCase):
    def shown(self, *versions):
        import json
        out = subprocess.run(['node', '-e', RUN, SCRIPT, json.dumps(list(versions))],
                             capture_output=True, text=True, check=True).stdout.strip()
        self.assertNotEqual(out, 'missing')
        return json.loads(out)

    def test_versions_before_9_7_are_livecodes(self):
        self.assertEqual(self.shown('1.0', '2.0', '2.8.1', '8.1.10', '9.6'), {
            '1.0': 'LiveCode 1.0', '2.0': 'LiveCode 2.0', '2.8.1': 'LiveCode 2.8.1',
            '8.1.10': 'LiveCode 8.1.10', '9.6': 'LiveCode 9.6'})

    def test_9_7_and_later_are_the_oxt_beyond_engines(self):
        self.assertEqual(self.shown('9.7.1')['9.7.1'], 'OXT-Beyond (engine 9.7.1)')

    def test_anything_else_is_shown_as_written(self):
        # as entries of docs/ have it: "?.?" and "5.5 Added"
        self.assertEqual(self.shown('?.?', '5.5 Added', '10.0', ''), {
            '?.?': '?.?', '5.5 Added': '5.5 Added', '10.0': '10.0', '': ''})


class TestTheEntryUsesIt(unittest.TestCase):
    def test_the_introduced_row_goes_through_it(self):
        text = source()
        case = text.index('case "introduced":')
        self.assertIn('introduced_text(value)', text[case:text.index('break;', case)])

    def test_the_changes_section_ends_with_the_note(self):
        text = source()
        start = text.index('function markdown_section(')
        body = text[start:text.index('\n\t}\n', start)]
        self.assertIn('if (pWhich == "changes")', body)
        self.assertIn('kChangesVersionNote', body)
        self.assertRegex(text, r"var kChangesVersionNote = '[^']*LiveCode[^']*';")


if __name__ == '__main__':
    unittest.main()
