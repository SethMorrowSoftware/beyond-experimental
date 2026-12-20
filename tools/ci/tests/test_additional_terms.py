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

"""The additional term under GPLv3 section 7(b) (ADDITIONAL-TERMS.md): the
file is there and says what it covers, LICENSE is still the plain GPLv3
text, the notices it asks to be kept are there and point to it (section 7
asks for "a notice indicating where to find the applicable terms"), the
About window's text (the Appropriate Legal Notices) carries the
attribution it names, and every package ships the file beside LICENSE.

  python3 -m unittest discover -s tools/ci/tests
"""

import hashlib
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, 'tools', 'oxt'))

TERMS = 'ADDITIONAL-TERMS.md'
URL = 'https://github.com/SethMorrowSoftware/OpenXTalk-Beyond'
# sha256 of the FSF's gpl-3.0.txt: the term goes beside LICENSE, never in it
GPL3_SHA256 = '3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986'


def read(rel):
    with open(os.path.join(REPO, rel), encoding='utf-8') as f:
        return f.read()


class TheTerms(unittest.TestCase):

    def test_the_terms_file_is_there_and_says_what_it_covers(self):
        text = read(TERMS)
        self.assertIn('section 7(b)', text)
        self.assertIn(URL, text)
        self.assertIn('OXT-Beyond contributors', text)
        # it is limited to the contributors' own material, and leaves
        # LiveCode Ltd's and others' code, and the apps people make, alone
        self.assertIn('does **not** apply', text)
        self.assertIn("LiveCode Ltd's", text)
        self.assertIn('standalone application', text)
        # the notices it asks to be kept exist
        for rel in ('NOTICE-OF-MODIFICATIONS.md', 'ide/about.dat', 'LICENSE',
                    'LICENSE-EXCEPTION.md', 'CONTRIBUTING.md'):
            self.assertTrue(os.path.isfile(os.path.join(REPO, rel)), rel)

    def test_licence_is_the_unchanged_gplv3(self):
        with open(os.path.join(REPO, 'LICENSE'), 'rb') as f:
            # a Windows checkout may turn its line endings into CRLF
            data = f.read().replace(b'\r\n', b'\n')
        self.assertEqual(hashlib.sha256(data).hexdigest(), GPL3_SHA256)

    def test_the_notices_point_to_the_terms(self):
        for rel in ('README.md', 'NOTICE-OF-MODIFICATIONS.md', 'CONTRIBUTING.md', 'ide/about.dat',
                    '.github/pull_request_template.md'):
            self.assertIn(TERMS, read(rel), rel)

    def test_the_about_window_carries_the_attribution(self):
        # about.dat: "%" is a line break, "<ln>" a link; line 1 is the name
        lines = read('ide/about.dat').split('%')
        self.assertEqual(lines[0], 'OXT-Beyond Experimental')
        heading = lines.index('OXT-Beyond project and contributors:')
        self.assertEqual(lines[heading + 1], '<ln>' + URL)
        self.assertIn('section 7(b)', lines[-1])

    def test_no_personal_byline(self):
        # the attribution is the community's (project rule)
        for rel in (TERMS, 'ide/about.dat'):
            self.assertNotIn('Seth Morrow', read(rel), rel)


class ThePackages(unittest.TestCase):

    def test_every_package_ships_the_terms(self):
        import package
        import package_server
        self.assertIn(TERMS, package.LICENCE_FILES)
        self.assertIn((TERMS, TERMS), package_server.LICENCES)
        self.assertIn("'%s'" % TERMS, read('tools/ci/package-windows.ps1'))
        self.assertIn("'%s'" % TERMS, read('tools/ci/test-installer.ps1'))
        self.assertIn("'%s'" % TERMS, read('tools/web-ide/build_site.py'))


if __name__ == '__main__':
    unittest.main()
