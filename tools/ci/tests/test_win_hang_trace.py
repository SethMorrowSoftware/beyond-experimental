#!/usr/bin/env python3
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

"""The hang trace of the Windows engine tests: what tools/ci/win_crashtrace.py
reads of a 32-bit and of a 64-bit thread, and how tools/ci/run_engine_tests.py
runs a test that ran out of time again. The walk itself needs Windows and
runs in the Windows jobs.

  python3 -m unittest tools/ci/tests/test_win_hang_trace.py
"""

import ctypes
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

import run_engine_tests  # noqa: E402
import win_crashtrace  # noqa: E402


class ContextLayout(unittest.TestCase):
    def test_a_32_bit_thread_is_read_as_a_wow64_context(self):
        layout = win_crashtrace.context_layout(True)
        self.assertEqual(layout['machine'], 0x014C)
        self.assertEqual(layout['size'], 716)
        self.assertEqual((layout['flags_offset'], layout['flags']), (0, 0x00010007))
        # WOW64_CONTEXT: the flags, six debug registers, the 112 bytes of the
        # floating point area, four segment registers, six general ones,
        # then Ebp, Eip, SegCs, EFlags, Esp
        general = 4 + 6 * 4 + 112 + 4 * 4 + 6 * 4
        self.assertEqual(layout['frame'], general)
        self.assertEqual(layout['pc'], general + 4)
        self.assertEqual(layout['stack'], general + 16)
        self.assertIs(layout['register'], ctypes.c_uint32)
        self.assertLessEqual(layout['stack'] + 4, layout['size'])

    def test_a_64_bit_thread_is_read_as_before(self):
        layout = win_crashtrace.context_layout(False)
        self.assertEqual(layout['machine'], 0x8664)
        self.assertEqual(layout['size'], 1232)
        self.assertEqual((layout['flags_offset'], layout['flags']), (0x30, 0x0010000B))
        self.assertEqual((layout['stack'], layout['frame'], layout['pc']), (0x98, 0xA0, 0xF8))
        self.assertIs(layout['register'], ctypes.c_uint64)


class HangTrace(unittest.TestCase):
    def setUp(self):
        self.calls = []
        self.answers = []
        self.saved = run_engine_tests.run_process

        def fake(cmd, cwd, env, timeout):
            self.calls.append((cmd, cwd, timeout))
            return self.answers.pop(0)
        run_engine_tests.run_process = fake

    def tearDown(self):
        run_engine_tests.run_process = self.saved

    def test_the_test_is_run_again_under_the_tracer_and_its_lines_are_kept(self):
        self.answers = [(4, '', 'win_crashtrace: stopped after 120 s\nwin_crashtrace: thread 7 (the first):\n'
                                '  #0  0x0000000000401000  engine.exe!Poll+0x10\nnoise\n')]
        lines = run_engine_tests.hang_trace(['engine.exe', '-ui', 'x'], 'C:/tests', ['C:/bin'], 300)
        self.assertEqual(lines, ['win_crashtrace: stopped after 120 s', 'win_crashtrace: thread 7 (the first):',
                                 '  #0  0x0000000000401000  engine.exe!Poll+0x10'])
        cmd, cwd, timeout = self.calls[0]
        self.assertEqual(cmd[1:6], [os.path.join(os.path.dirname(HERE), 'win_crashtrace.py'),
                                    '--timeout', '120', '--hang-trace', '--symbols'])
        self.assertEqual(cmd[-4:], ['--', 'engine.exe', '-ui', 'x'])
        self.assertEqual((cwd, timeout), ('C:/tests', 180))

    def test_a_shorter_time_limit_is_kept(self):
        self.answers = [(4, '', 'win_crashtrace: stopped after 30 s\n')]
        run_engine_tests.hang_trace(['engine.exe'], '.', [], 30)
        self.assertEqual(self.calls[0][0][2:4], ['--timeout', '30'])

    def test_a_hang_that_does_not_come_again_is_tried_three_times_and_said(self):
        self.answers = [(0, '', ''), (0, '', ''), (0, '', '')]
        lines = run_engine_tests.hang_trace(['engine.exe'], '.', [], 300)
        self.assertEqual(len(self.calls), 3)
        self.assertEqual(len(lines), 1)
        self.assertIn('ended by itself each of the 3 times', lines[0])

    def test_it_stops_at_the_first_run_that_hangs(self):
        self.answers = [(0, '', ''), (4, '', 'win_crashtrace: thread 1 (the first):\n'), (0, '', '')]
        lines = run_engine_tests.hang_trace(['engine.exe'], '.', [], 300)
        self.assertEqual(len(self.calls), 2)
        self.assertEqual(lines, ['win_crashtrace: thread 1 (the first):'])


if __name__ == '__main__':
    unittest.main()
