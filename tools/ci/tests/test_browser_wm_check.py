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

"""tools/ci/browser_wm_check.py: a suspend is shown with where in the run
it came (the step before it and the line after it), so that a failure
says when the application lost the keyboard."""

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))

import browser_wm_check  # noqa: E402


class WhereASuspendCame(unittest.TestCase):

    def test_the_step_before_and_the_line_after(self):
        lines = ['INFO platform=Linux', 'READY 1', 'FIELD 1 abcdef', 'RECT WMCheckA 1,2,3,4',
                 'EVENT suspend: WMCheckA', 'EVENT resume: WMCheckA', 'READY 2', 'DONE']
        self.assertEqual(browser_wm_check.around(lines, 4),
                         'FIELD 1 abcdef / >> EVENT suspend: WMCheckA / EVENT resume: WMCheckA')

    def test_one_at_the_start_or_the_end(self):
        lines = ['INFO platform=Linux', 'EVENT suspend: WMKeeper']
        self.assertEqual(browser_wm_check.around(lines, 1),
                         'INFO platform=Linux / >> EVENT suspend: WMKeeper')
        self.assertEqual(browser_wm_check.around(['EVENT suspend: WMCheckB'], 0), '>> EVENT suspend: WMCheckB')


if __name__ == '__main__':
    unittest.main()
