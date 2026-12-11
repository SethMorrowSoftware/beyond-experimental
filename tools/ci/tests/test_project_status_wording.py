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

"""OXT-Beyond is the OpenXTalk project's own IDE: its repository, the
openxtalk.org site and the forum are run by the same people. The README,
HISTORY.md and the welcome pages used to call it "an independent
continuation" and "not an official release of the OpenXTalk project", which
confused readers. This test keeps such wording out of the documents people
read first, and keeps the LiveCode Ltd trademark notice, which is a separate
matter and must stay.

  python3 -m unittest discover -s tools/ci/tests -p test_project_status_wording.py
"""

import glob
import os
import re
import unittest

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))

FILES = ['README.md', 'HISTORY.md', 'tools/pages/welcome/src/build.py'] + sorted(
    os.path.relpath(p, REPO) for p in glob.glob(os.path.join(REPO, 'tools', 'pages', 'welcome', '*.html')))

# Wording that says OXT-Beyond is not the OpenXTalk project's own.
REFUSED = [
    r'independent\s+continuation',
    r'\bunofficial\b',
    r'not\s+an?\s+official\s+(OpenXTalk|release)',
]


def text(rel):
    with open(os.path.join(REPO, rel), encoding='utf-8') as f:
        return re.sub(r'\s+', ' ', f.read())


class TestProjectStatusWording(unittest.TestCase):

    def test_files_exist(self):
        self.assertGreaterEqual(len(FILES), 7, FILES)
        for rel in FILES:
            self.assertTrue(os.path.isfile(os.path.join(REPO, rel)), rel)

    def test_no_unofficial_wording(self):
        for rel in FILES:
            body = text(rel)
            for pattern in REFUSED:
                m = re.search(pattern, body, re.IGNORECASE)
                self.assertIsNone(m, '%s says %r' % (rel, m and body[max(0, m.start() - 60):m.end() + 60]))

    def test_livecode_trademark_notice_kept(self):
        self.assertIn('not affiliated with, sponsored by or endorsed by LiveCode Ltd', text('README.md'))
        for rel in FILES[3:]:
            self.assertIn('not affiliated with, sponsored by or endorsed by LiveCode Ltd', text(rel), rel)

    def test_refusal_catches_the_old_wording(self):
        old = ('OXT-Beyond is an independent continuation of OpenXTalk Lite. It is not '
               'an official release of the OpenXTalk project at openxtalk.org.')
        hits = [p for p in REFUSED if re.search(p, old, re.IGNORECASE)]
        self.assertEqual(len(hits), 2, hits)


if __name__ == '__main__':
    unittest.main()
