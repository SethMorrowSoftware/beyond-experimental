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

"""Tests of tools/ci/fuzz_graphics.py: the cases it makes, what it calls
a finding and keeps of one, and the job that runs it. The run of the
real thing is the job's own (it builds Skia, which takes minutes); the
program it runs is tested by test_graphics_ops.py."""

import contextlib
import io
import math
import os
import re
import shutil
import stat
import struct
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
CI = os.path.dirname(HERE)
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)
sys.path.insert(0, HERE)

import fuzz_graphics  # noqa: E402

PROGRAM = os.path.join(HERE, 'thirdparty', 'graphics_ops.cpp')


def program_source():
    with open(PROGRAM, encoding='utf-8') as f:
        return f.read()


def stand_in(folder, script):
    """A program in graphics_ops's place."""
    path = os.path.join(folder, 'program')
    with open(path, 'w') as f:
        f.write('#!/bin/sh\n' + script + '\n')
    os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)
    return path


class Cases(unittest.TestCase):

    def test_the_notable_numbers_are_the_programs(self):
        """A number is written as the byte of its place in the program's
        list, so the two lists must be one."""
        source = program_source()
        body = source[source.index('k_notable[] ='):]
        body = body[body.index('{') + 1:body.index('};')]
        body = re.sub(r'//[^\n]*', '', body)
        words = [w.strip() for w in body.split(',') if w.strip()]
        self.assertEqual(len(fuzz_graphics.NOTABLE), len(words), words)
        for value, word in zip(fuzz_graphics.NOTABLE, words):
            if math.isnan(value):
                self.assertTrue('NAN' in word.upper(), word)
            elif math.isinf(value):
                self.assertTrue('INF' in word.upper() and word.startswith('-') == (value < 0), word)
            elif '::max()' in word:
                self.assertEqual(word.startswith('-'), value < 0)
                self.assertEqual(struct.pack('<f', abs(value)), struct.pack('<f', 3.4028234663852886e38))
            else:
                self.assertEqual(struct.pack('<f', value), struct.pack('<f', float(word.rstrip('fF'))), word)

    def test_a_number_is_a_byte_or_a_float(self):
        for place, value in enumerate(fuzz_graphics.NOTABLE):
            if not math.isnan(value):
                self.assertEqual(bytes([place]), fuzz_graphics.number(value), value)
        self.assertEqual(1, len(fuzz_graphics.number(math.nan)))
        written = fuzz_graphics.number(12.3456)
        self.assertEqual(5, len(written))
        self.assertTrue(100 <= written[0] < 140)
        self.assertEqual(struct.pack('<f', 12.3456), written[1:])

    def test_a_call_is_its_byte_and_its_numbers(self):
        self.assertEqual(bytes([0]), fuzz_graphics.call('save'))
        written = fuzz_graphics.call('rectangle', 0, 1, 64, 64)
        self.assertEqual(bytes([31, 0, 1, 8, 8]), written)
        for name, (byte, what) in fuzz_graphics.CALLS.items():
            self.assertTrue(0 <= byte < 60, name)
            self.assertTrue(set(what) <= set('nb'), name)
        self.assertEqual(len(fuzz_graphics.CALLS), len(set(byte for byte, _ in fuzz_graphics.CALLS.values())))

    def test_a_case_comes_from_the_run_seed_alone(self):
        one = fuzz_graphics.make_case(fuzz_graphics.fuzz.case_rng('ab12', 1, 7))
        two = fuzz_graphics.make_case(fuzz_graphics.fuzz.case_rng('ab12', 1, 7))
        other = fuzz_graphics.make_case(fuzz_graphics.fuzz.case_rng('ab12', 2, 7))
        self.assertTrue(one == two)
        self.assertTrue(one != other)

    def test_the_cases_are_of_every_kind(self):
        cases = [fuzz_graphics.make_case(fuzz_graphics.fuzz.case_rng('s', 0, n)) for n in range(400)]
        kinds = {}
        for case in cases:
            kinds.setdefault(case['kind'], []).append(case)
            self.assertTrue(case['mode'] in ('ops', 'drawing'))
            self.assertTrue(isinstance(case['data'], bytes))
        self.assertEqual({'calls at random', 'calls with wild numbers', 'ordinary calls', 'a whole drawing',
                          'a damaged drawing'}, set(kinds))
        for kind, least in (('calls at random', 80), ('calls with wild numbers', 50), ('ordinary calls', 8),
                            ('a whole drawing', 20), ('a damaged drawing', 100)):
            self.assertTrue(len(kinds[kind]) >= least, (kind, len(kinds[kind])))
        for kind in kinds:
            self.assertEqual(1, len(set(case['mode'] for case in kinds[kind])), kind)
        self.assertTrue(len(set(case['data'] for case in cases)) > 380)

    def test_ordinary_calls_use_every_call(self):
        seen = set()
        for seed in range(300):
            data = fuzz_graphics.ordinary_ops(fuzz_graphics.fuzz.case_rng('o', 0, seed))
            self.assertTrue(len(data) > 0)
            seen.update(data)
        for name, (byte, _) in fuzz_graphics.CALLS.items():
            self.assertTrue(byte in seen, name)

    def test_a_wild_case_has_a_wild_number(self):
        wild = set(fuzz_graphics.number(value) for value in fuzz_graphics.WILD if not math.isnan(value))
        with_one = 0
        for seed in range(100):
            data = fuzz_graphics.wild_ops(fuzz_graphics.fuzz.case_rng('w', 0, seed))
            with_one += any(w in data for w in wild)
        self.assertTrue(with_one > 90, with_one)

    def test_a_drawing_has_its_header_and_damage_changes_it(self):
        changed = shorter = 0
        for seed in range(200):
            rng = fuzz_graphics.fuzz.case_rng('d', 0, seed)
            whole = fuzz_graphics.whole_drawing(rng)
            self.assertTrue(len(whole) >= 12, seed)
            damaged = fuzz_graphics.damage_drawing(rng, whole)
            changed += damaged != whole
            shorter += len(damaged) < len(whole)
        self.assertTrue(changed > 190, changed)
        self.assertTrue(5 < shorter < 150, shorter)


@unittest.skipUnless(os.name == 'posix', 'the stand-ins are shell scripts')
class Findings(unittest.TestCase):

    def setUp(self):
        self.tmp = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.tmp)

    def run_main(self, script, *more):
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            status = fuzz_graphics.main(['--program', stand_in(self.tmp, script), '--cases', '3', '--jobs', '2',
                                         '--seed', 'feed', '--out', os.path.join(self.tmp, 'out')] + list(more))
        return status, out.getvalue()

    def test_a_clean_run(self):
        status, output = self.run_main('exit 0')
        self.assertEqual(status, 0, output)
        self.assertTrue('6 case(s), 0 finding(s)' in output, output)
        self.assertFalse(os.path.exists(os.path.join(self.tmp, 'out')))

    def test_the_program_is_given_the_case(self):
        log = os.path.join(self.tmp, 'log')
        status, output = self.run_main('echo "$#: $1 `wc -c < "$2" | tr -d " "`" >> %s' % log,
                                       '--jobs', '1', '--cases', '30')
        self.assertEqual(status, 0, output)
        with open(log) as f:
            lines = f.read().split('\n')[:-1]
        self.assertEqual(30, len(lines))
        for number, line in enumerate(lines):
            case = fuzz_graphics.make_case(fuzz_graphics.fuzz.case_rng('feed', 0, number))
            self.assertEqual('2: %s %d' % (case['mode'], len(case['data'])), line)

    def test_a_check_that_fails_is_a_finding(self):
        status, output = self.run_main(
            'echo "SUMMARY: AddressSanitizer: heap-buffer-overflow x.cpp:1 in f" >&2; exit 1')
        self.assertEqual(status, 1, output)
        self.assertTrue('6 case(s), 6 finding(s)' in output, output)
        self.assertTrue('FOUND  feed-0-0  SUMMARY: AddressSanitizer: heap-buffer-overflow x.cpp:1 in f' in output,
                        output)
        self.assertTrue('--seed feed' in output)
        # the case can be made again from what was kept
        case = fuzz_graphics.make_case(fuzz_graphics.fuzz.case_rng('feed', 1, 2))
        kept = sorted(n for n in os.listdir(os.path.join(self.tmp, 'out')) if n.startswith('feed-1-2.'))
        self.assertEqual(sorted(['feed-1-2.' + case['mode'], 'feed-1-2.report']), kept)
        with open(os.path.join(self.tmp, 'out', 'feed-1-2.' + case['mode']), 'rb') as f:
            self.assertTrue(f.read() == case['data'])
        with open(os.path.join(self.tmp, 'out', 'feed-1-2.report')) as f:
            report = f.read()
        self.assertTrue(case['kind'] in report)
        self.assertTrue('graphics_ops %s feed-1-2.%s' % (case['mode'], case['mode']) in report)

    def test_an_arithmetic_check_is_named(self):
        status, output = self.run_main(
            'echo "context.cpp:9:3: runtime error: signed integer overflow: 1 + 2" >&2; exit 1')
        self.assertEqual(status, 1, output)
        self.assertTrue('runtime error: signed integer overflow: 1 + 2' in output, output)

    def test_a_crash_is_a_finding(self):
        status, output = self.run_main('kill -SEGV $$')
        self.assertEqual(status, 1)
        self.assertTrue('killed by signal 11' in output, output)

    def test_a_hang_is_a_finding(self):
        status, output = self.run_main('exec sleep 30', '--timeout', '0.3', '--jobs', '1', '--cases', '1')
        self.assertEqual(status, 1)
        self.assertTrue('no answer in 0.3 seconds' in output, output)
        self.assertTrue('nor in 1.2' in output, output)

    def late_once(self, then):
        """A stand-in that has no answer the first time it is run, and does
        then the next."""
        mark = os.path.join(self.tmp, 'ran')
        return '%sif [ -e %s ]; then %s; fi; touch %s; exec sleep 30' % ('', mark, then, mark)

    def test_a_case_that_ends_when_given_longer_is_only_slow(self):
        # (it is run again with four times as long, and is named)
        status, output = self.run_main(self.late_once('exit 0'), '--timeout', '0.3', '--jobs', '1', '--cases', '1')
        self.assertEqual(status, 0, output)
        self.assertTrue('1 case(s), 0 finding(s)' in output, output)
        self.assertTrue('slow   feed-0-0  no answer in 0.3 seconds, but ended cleanly given 1.2' in output, output)
        self.assertFalse(os.path.exists(os.path.join(self.tmp, 'out')))

    def test_a_case_that_fails_when_given_longer_is_a_finding(self):
        status, output = self.run_main(self.late_once('kill -SEGV $$'), '--timeout', '0.3', '--jobs', '1',
                                       '--cases', '1')
        self.assertEqual(status, 1, output)
        self.assertTrue('FOUND  feed-0-0  killed by signal 11' in output, output)


class Workflow(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        try:
            import yaml
        except ImportError:
            raise unittest.SkipTest('no PyYAML')
        with open(os.path.join(REPO, '.github', 'workflows', 'fuzz-text.yml'), encoding='utf-8') as f:
            cls.wf = yaml.safe_load(f.read())

    def test_the_job(self):
        job = self.wf['jobs']['graphics']
        self.assertEqual(job['permissions'], {'contents': 'read'})
        steps = dict((s.get('name'), s) for s in job['steps'])
        self.assertTrue('python3 tools/ci/fuzz_graphics.py' in steps['Fuzz']['run'])
        self.assertFalse('warning' in steps['Fuzz']['run'])
        upload = steps['Upload the findings']
        self.assertEqual(upload['if'], '${{ !cancelled() }}')
        self.assertEqual(upload['with']['name'], 'fuzz-graphics-findings')
        self.assertFalse(steps['Check out']['with']['persist-credentials'])

    def test_the_job_runs_the_tests_that_build_skia(self):
        """test_graphics_ops.py's built half skips itself everywhere
        else, so this job is the one place it runs: it must ask for it,
        and before the fuzzing."""
        import test_graphics_ops
        steps = self.wf['jobs']['graphics']['steps']
        names = [s.get('name') for s in steps]
        tests = steps[names.index("The drawing library's tests")]
        self.assertTrue(tests['env']['OXT_GRAPHICS_TESTS'])
        self.assertTrue('tools/ci/tests/test_graphics_ops.py' in tests['run'])
        self.assertFalse('continue-on-error' in tests)
        self.assertTrue(names.index("The drawing library's tests") < names.index('Fuzz'))
        install = steps[names.index('Install the headers Skia is built with')]['run']
        self.assertTrue('tools/ci/apt-install.sh' in install)
        for package in ('libfontconfig1-dev', 'libfreetype-dev', 'libpng-dev', 'libjpeg-dev', 'libexpat1-dev'):
            self.assertTrue(package in install, package)
        self.assertTrue(len(test_graphics_ops.SYSTEM_PACKAGES) <= 6)

    def test_it_runs_when_what_it_fuzzes_changes(self):
        paths = self.wf[True]['pull_request']['paths']
        for path in ('tools/ci/fuzz_graphics.py', 'libgraphics/**', 'thirdparty/libskia/**',
                     'tools/ci/tests/thirdparty/graphics_ops.cpp', 'tools/ci/tests/test_graphics_ops.py',
                     'tools/ci/tests/thirdparty/graphics.expected', 'tools/ci/tests/thirdparty/graphics.fixed'):
            self.assertTrue(path in paths, path)


if __name__ == '__main__':
    unittest.main()
