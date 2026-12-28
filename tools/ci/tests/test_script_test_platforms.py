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

"""The systems that a script test names, to be left out there or run there alone
(TestSkipIf and TestSkipIfNot "platform"): each has to be one that "the platform"
gives. With another name the test never runs, or is never left out, and nobody hears
of it.

  python3 -m unittest tools/ci/tests/test_script_test_platforms.py
"""

import glob
import os
import re
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))


def read(*path):
    with open(os.path.join(REPO, *path), encoding='utf-8') as f:
        return f.read()


class Platforms(unittest.TestCase):
    NAMED = r'\bTestSkipIf(?:Not)?\s+"platform"\s*,\s*"([^"]*)"'

    def test_each_is_a_system_of_the_engine(self):
        # (LiveCode's engine for iPhones runs these tests too)
        systems = {x.lower() for x in re.findall(r'#define PLATFORM_STRING "(\w+)"', read('engine', 'src', 'sysdefs.h'))} | {'iphone'}
        self.assertLess({'win32', 'macos', 'linux', 'android', 'html5'}, systems)
        found = 0
        for folder in ('tests', 'extensions'):
            for path in glob.glob(os.path.join(REPO, folder, '**', '*.livecodescript'), recursive=True):
                for named in re.findall(self.NAMED, read(path)):
                    found += 1
                    for system in named.split(','):
                        self.assertIn(system.lower(), systems, os.path.relpath(path, REPO))
        self.assertGreater(found, 200)


if __name__ == '__main__':
    unittest.main()
