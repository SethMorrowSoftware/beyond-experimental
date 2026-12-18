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

"""tools/ci/fuzz_harfbuzz.py, the fuzzer of text shaping, and its job in
.github/workflows/fuzz-text.yml: the cases it makes, what it calls a finding
(with programs that stand in for harfbuzz_shape and fail on purpose), and
a short run of the real thing, built with the compiler's checks."""

import contextlib
import io
import os
import random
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

import fuzz_harfbuzz  # noqa: E402
import test_thirdparty_libraries as libraries  # noqa: E402


def sfnt(tables):
    """A font file's shell: the directory and the tables' bytes."""
    data = b'\x00\x01\x00\x00' + struct.pack('>HHHH', len(tables), 0, 0, 0)
    offset = 12 + 16 * len(tables)
    body = b''
    for tag, content in tables:
        data += struct.pack('>4sIII', tag, 0, offset + len(body), len(content))
        body += content
    return data + body


def stand_in(folder, script):
    """A program in harfbuzz_shape's place."""
    path = os.path.join(folder, 'program')
    with open(path, 'w') as f:
        f.write('#!/bin/sh\n' + script + '\n')
    os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)
    return path


class Cases(unittest.TestCase):

    def test_the_text_is_what_harfbuzz_shape_reads(self):
        lines = fuzz_harfbuzz.text_lines(random.Random(1), 200)
        self.assertEqual(len(lines), 200)
        scripts = set()
        for line in lines:
            size, rtl, characters = line.split(' ')
            self.assertIn(int(size), fuzz_harfbuzz.SIZES)
            self.assertIn(rtl, ('0', '1'))
            for c in characters.split(','):
                self.assertLessEqual(int(c, 16), 0x10FFFF)
                scripts.add(int(c, 16) >> 8)
            # (harfbuzz_shape reads a line of 65536 bytes)
            self.assertLess(len(line), 16000)
        # Latin, Hebrew, Arabic, Devanagari, Thai, Hangul, the invisible
        # ones, halves of surrogate pairs and a plane above the first
        for page in (0x00, 0x05, 0x06, 0x09, 0x0E, 0x11, 0x20, 0xD8, 0x1F6):
            self.assertIn(page, scripts, hex(page))

    def test_the_tables_of_a_font(self):
        data = sfnt([(b'GSUB', b'a' * 10), (b'glyf', b'b' * 20)])
        self.assertEqual(fuzz_harfbuzz.tables(data), [(b'GSUB', 44, 10), (b'glyf', 54, 20)])
        self.assertEqual(fuzz_harfbuzz.tables(data[:60]), [(b'GSUB', 44, 10)])
        self.assertEqual(fuzz_harfbuzz.tables(b'ttcf' + data), [])
        self.assertEqual(fuzz_harfbuzz.tables(b''), [])

    def test_damage_is_in_a_table_and_mostly_one_shaping_reads(self):
        data = sfnt([(b'GSUB', b'\x55' * 400), (b'DSIG', b'\x55' * 400)])
        in_gsub = in_dsig = 0
        for seed in range(300):
            damaged = fuzz_harfbuzz.mutate_font(random.Random(seed), data)
            self.assertTrue(damaged[:44] == data[:44], seed)    # the directory is whole
            self.assertTrue(damaged != data, seed)
            in_gsub += damaged[44:444] != data[44:444]
            in_dsig += damaged[444:844] != data[444:844]
        self.assertGreater(in_gsub, 4 * in_dsig)
        self.assertGreater(in_dsig, 0)

    def test_damage_to_what_is_not_a_font(self):
        self.assertEqual(len(fuzz_harfbuzz.mutate_font(random.Random(3), bytes(50))), 50)

    def test_a_case_comes_from_the_run_seed_alone(self):
        fonts = fuzz_harfbuzz.font_files(REPO)
        self.assertEqual(fonts, libraries.font_files())
        one = fuzz_harfbuzz.make_case(fuzz_harfbuzz.case_rng('ab12', 1, 7), REPO, fonts)
        two = fuzz_harfbuzz.make_case(fuzz_harfbuzz.case_rng('ab12', 1, 7), REPO, fonts)
        other = fuzz_harfbuzz.make_case(fuzz_harfbuzz.case_rng('ab12', 2, 7), REPO, fonts)
        self.assertEqual(one, two)
        self.assertNotEqual(one, other)

    def test_whole_fonts_and_damaged_ones(self):
        fonts = fuzz_harfbuzz.font_files(REPO)
        damaged = [fuzz_harfbuzz.make_case(fuzz_harfbuzz.case_rng('s', 0, n), REPO, fonts)[2] for n in range(60)]
        self.assertGreater(damaged.count(True), 25)
        self.assertGreater(damaged.count(False), 5)


@unittest.skipUnless(os.name == 'posix', 'the stand-ins are shell scripts')
class Findings(unittest.TestCase):

    def setUp(self):
        self.tmp = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.tmp)

    def run_main(self, script, *more):
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            status = fuzz_harfbuzz.main(['--program', stand_in(self.tmp, script), '--cases', '3', '--jobs', '2',
                                         '--seed', 'feed', '--out', os.path.join(self.tmp, 'out')] + list(more))
        return status, out.getvalue()

    def test_a_clean_run(self):
        status, output = self.run_main('cat > /dev/null')
        self.assertEqual(status, 0, output)
        self.assertIn('6 case(s), 0 finding(s)', output)
        self.assertFalse(os.path.exists(os.path.join(self.tmp, 'out')))

    def test_a_check_that_fails_is_a_finding(self):
        status, output = self.run_main(
            'cat > /dev/null; echo "SUMMARY: AddressSanitizer: heap-buffer-overflow x.cc:1 in f" >&2; exit 1')
        self.assertEqual(status, 1, output)
        self.assertIn('6 case(s), 6 finding(s)', output)
        self.assertIn('FOUND  feed-0-0  SUMMARY: AddressSanitizer: heap-buffer-overflow x.cc:1 in f', output)
        self.assertIn('--seed feed', output)
        names = sorted(os.listdir(os.path.join(self.tmp, 'out')))
        self.assertEqual(len(names), 18)
        self.assertEqual([n for n in names if n.startswith('feed-1-2.')][:1] + [n for n in names if n.startswith('feed-1-2.')][-1:],
                         ['feed-1-2.report', 'feed-1-2.txt'])
        # the case can be made again from what was kept: the text is the
        # case's, and the font is the bytes the program was given
        font, data, _, lines = fuzz_harfbuzz.make_case(fuzz_harfbuzz.case_rng('feed', 1, 2), REPO,
                                                       fuzz_harfbuzz.font_files(REPO))
        with open(os.path.join(self.tmp, 'out', 'feed-1-2.txt')) as f:
            self.assertEqual(f.read(), '\n'.join(lines) + '\n')
        with open(os.path.join(self.tmp, 'out', 'feed-1-2' + os.path.splitext(font)[1]), 'rb') as f:
            self.assertEqual(f.read(), data)
        with open(os.path.join(self.tmp, 'out', 'feed-1-2.report')) as f:
            self.assertIn('font: ' + font, f.read())

    def test_undefined_behaviour_is_a_finding(self):
        status, output = self.run_main('cat > /dev/null; echo "x.hh:9:3: runtime error: signed integer overflow" >&2; '
                                       'exit 1')
        self.assertEqual(status, 1)
        self.assertIn('x.hh:9:3: runtime error: signed integer overflow', output)

    def test_a_crash_is_a_finding(self):
        status, output = self.run_main('cat > /dev/null; kill -SEGV $$')
        self.assertEqual(status, 1)
        self.assertIn('killed by signal 11', output)

    def test_a_hang_is_a_finding(self):
        status, output = self.run_main('exec sleep 30', '--timeout', '0.3', '--jobs', '1', '--cases', '1')
        self.assertEqual(status, 1)
        self.assertIn('no answer in 0.3 seconds', output)
        self.assertIn('nor in 1.2', output)

    def late_once(self, then):
        """A stand-in that has no answer the first time it is run, and does
        then the next."""
        mark = os.path.join(self.tmp, 'ran')
        return '%sif [ -e %s ]; then %s; fi; touch %s; exec sleep 30' % ('cat > /dev/null; ', mark, then, mark)

    def test_a_case_that_ends_when_given_longer_is_only_slow(self):
        # (it is run again with four times as long, and is named)
        status, output = self.run_main(self.late_once('exit 0'), '--timeout', '0.3', '--jobs', '1', '--cases', '1')
        self.assertEqual(status, 0, output)
        self.assertIn('1 case(s), 0 finding(s)', output)
        self.assertIn('slow   feed-0-0  no answer in 0.3 seconds, but ended cleanly given 1.2', output)
        self.assertFalse(os.path.exists(os.path.join(self.tmp, 'out')))

    def test_a_case_that_fails_when_given_longer_is_a_finding(self):
        status, output = self.run_main(self.late_once('kill -SEGV $$'), '--timeout', '0.3', '--jobs', '1',
                                       '--cases', '1')
        self.assertEqual(status, 1, output)
        self.assertIn('FOUND  feed-0-0  killed by signal 11', output)

    def test_no_fonts(self):
        empty = os.path.join(self.tmp, 'empty')
        os.makedirs(empty)
        status, _ = self.run_main('cat > /dev/null', '--repo', empty)
        self.assertEqual(status, 2)


@unittest.skipUnless(libraries.CAN_COMPILE, libraries.WHY_NOT)
class Checked(unittest.TestCase):

    def test_a_short_run_of_the_real_thing_finds_nothing(self):
        """harfbuzz_shape with the checks built in shapes a hundred cases,
        whole fonts and damaged ones, cleanly; and the checks are in
        it."""
        why = libraries.can_shape()
        if why:
            if libraries.IN_CI:
                self.fail(why)
            self.skipTest(why)
        tmp = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, tmp)
        program = fuzz_harfbuzz.build(tmp)
        with open(program, 'rb') as f:
            self.assertIn(b'__asan_init', f.read())
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            status = fuzz_harfbuzz.main(['--program', program, '--cases', '25', '--jobs', '4', '--seed', 'c0de',
                                         '--minutes', '10', '--out', os.path.join(tmp, 'out')])
        self.assertEqual(status, 0, out.getvalue())
        self.assertIn('100 case(s), 0 finding(s)', out.getvalue())


class Workflow(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        try:
            import yaml
        except ImportError:
            raise unittest.SkipTest('no PyYAML')
        with open(os.path.join(REPO, '.github', 'workflows', 'fuzz-text.yml'), encoding='utf-8') as f:
            cls.text = f.read()
        cls.wf = yaml.safe_load(cls.text)

    def test_the_job(self):
        job = self.wf['jobs']['harfbuzz']
        self.assertEqual(job['permissions'], {'contents': 'read'})
        steps = dict((s.get('name'), s) for s in job['steps'])
        self.assertIn('libicu-dev', steps["Install ICU's headers"]['run'])
        self.assertIn('python3 tools/ci/fuzz_harfbuzz.py', steps['Fuzz']['run'])
        # a finding fails the run, on a pull request too: the library is
        # this checkout's, not main's
        self.assertNotIn('warning', steps['Fuzz']['run'])
        upload = steps['Upload the findings']
        self.assertEqual(upload['if'], '${{ !cancelled() }}')
        self.assertEqual(upload['with']['name'], 'fuzz-harfbuzz-findings')

    def test_it_runs_when_what_it_fuzzes_changes(self):
        paths = self.wf[True]['pull_request']['paths']
        for path in ('tools/ci/fuzz_harfbuzz.py', 'thirdparty/libharfbuzz/**', 'thirdparty/libfreetype/**',
                     'libgraphics/src/harfbuzz-compat.h', 'tools/ci/tests/thirdparty/harfbuzz_shape.cpp'):
            self.assertIn(path, paths)


if __name__ == '__main__':
    unittest.main()
