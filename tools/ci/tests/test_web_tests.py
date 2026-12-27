#!/usr/bin/env python3
# Copyright (C) 2026 OXT-Beyond contributors.
#
# This file is part of OXT-Beyond.
#
# OXT-Beyond is free software; you can redistribute it and/or modify it
# under the terms of the GNU General Public License v3 as published by the
# Free Software Foundation.
#
# OXT-Beyond is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General
# Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

"""tools/ci/web_tests.py, which runs the tests of tests/lcs in the web
engine: which of the page's errors it takes for the end of the engine. It
opens the page again at the next test then. After an error that it does not
know as one, it waits for the test's time limit, and the test is reported as
one that took too long."""

import os
import sys
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, CI)

import web_tests  # noqa: E402


class EndsEngine(unittest.TestCase):

    def test_an_abort_of_the_engine(self):
        for text in ('RuntimeError: unreachable',
                     'RuntimeError: memory access out of bounds',
                     'RuntimeError: table index is out of bounds',
                     'Aborted(Assertion failed)'):
            self.assertTrue(web_tests.ends_engine(text), text)

    def test_a_full_stack(self):
        for text in ('Maximum call stack size exceeded',
                     'RangeError: Maximum call stack size exceeded',
                     'RangeError: Maximum call stack size exceeded.',
                     'InternalError: too much recursion'):
            self.assertTrue(web_tests.ends_engine(text), text)

    def test_an_error_of_the_page(self):
        for text in ('TypeError: x is not a function',
                     'RangeError: Invalid array length',
                     'NotAllowedError: play() failed'):
            self.assertFalse(web_tests.ends_engine(text), text)


if __name__ == '__main__':
    unittest.main()
