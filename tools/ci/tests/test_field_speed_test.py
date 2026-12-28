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

"""tools/ci/field_speed_test.py with a made-up engine, a shell script that
writes the markers and speed.txt as field-speed-test.livecodescript does:
which profiles it takes (as if on macOS, with `sample` replaced), and how it
checks the limits.

  python3 -m unittest discover -s tools/ci/tests
"""

import contextlib
import io
import os
import shutil
import stat
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))

import field_speed_test  # noqa: E402

# %s: the seconds the fill takes
ENGINE = '''#!/bin/sh
out="$OXT_SPEED_OUT"
: > "$out/filling"
sleep %s
printf 'RESULT\\tfill-and-prune\\t107\\t1\\t107\\n' > "$out/speed.txt"
printf 'RESULT\\ttry-digit-unlocked\\t90\\t30\\t3\\n' >> "$out/speed.txt"
: > "$out/solving"
sleep 3
printf 'INFO\\tdone\\ttrue\\n' >> "$out/speed.txt"
'''


# (the stand-in engine is a shell script, which Windows cannot run)
@unittest.skipIf(os.name == 'nt', 'the stand-in engine is a shell script')
class FieldSpeedTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp()

    def tearDown(self):
        shutil.rmtree(self.tmp)

    def run_engine(self, fill_seconds, *limits):
        engine = os.path.join(self.tmp, 'engine.sh')
        with open(engine, 'w') as f:
            f.write(ENGINE % fill_seconds)
        os.chmod(engine, os.stat(engine).st_mode | stat.S_IXUSR)
        samples = []

        def sample(pid, seconds, path):
            samples.append(os.path.basename(path))
            return True
        argv = ['--engine', engine, '--out', os.path.join(self.tmp, 'out'), '--timeout', '30']
        for limit in limits:
            argv += ['--limit', limit]
        with mock.patch.object(field_speed_test.sys, 'platform', 'darwin'), \
                mock.patch.object(field_speed_test, 'defaults', return_value=(1, '')), \
                mock.patch.object(field_speed_test, 'screenshot', return_value=False), \
                mock.patch.object(field_speed_test, 'sample', side_effect=sample), \
                contextlib.redirect_stdout(io.StringIO()) as log:
            code = field_speed_test.main(argv)
        return code, samples, log.getvalue()

    def test_fast_fill_is_not_sampled(self):
        # the steps timed after it run without the profiler
        code, samples, log = self.run_engine('0.1')
        self.assertEqual(code, 0, log)
        self.assertEqual(samples, ['sample-solving.txt'])
        self.assertIn('(fill-and-prune took less than 1 s: not sampled)', log)

    def test_slow_fill_is_sampled(self):
        code, samples, log = self.run_engine('2')
        self.assertEqual(code, 0, log)
        self.assertEqual(samples, ['sample-filling.txt', 'sample-solving.txt'])

    def test_limits(self):
        code, _, log = self.run_engine('0.1', 'try-digit-unlocked=25', 'fill-and-prune=100')
        self.assertEqual(code, 1, log)
        self.assertIn('try-digit-unlocked: 3.000 ms per count (at most 25)', log)
        self.assertIn('::error::fill-and-prune took 107.000 ms per count, more than 100', log)

    def test_a_step_over_its_limit_is_measured_again(self):
        # a machine that was busy for a moment: the second run is quick
        count = os.path.join(self.tmp, 'count')
        slow_once = ENGINE.replace('t107\\n', "t'\"$(if [ -e '%s' ]; then echo 90; else echo 107; fi; : > '%s')\"'\\n" % (count, count))
        self.assertNotEqual(slow_once, ENGINE)
        with mock.patch.object(sys.modules[__name__], 'ENGINE', slow_once):
            code, _, log = self.run_engine('0.1', 'fill-and-prune=100')
        self.assertEqual(code, 0, log)
        self.assertIn('Too slow in run 1 of at most 3: fill-and-prune, 107.000 ms per count. Measured again.', log)
        self.assertIn('fill-and-prune: 90.000 ms per count (at most 100)', log)
        self.assertNotIn('Too slow in run 2', log)

    def test_a_step_that_is_always_slow_fails(self):
        code, samples, log = self.run_engine('0.1', 'fill-and-prune=100')
        self.assertEqual(code, 1, log)
        self.assertEqual(len(samples), 3)
        self.assertIn('Too slow in run 2 of at most 3', log)
        self.assertIn('::error::fill-and-prune took 107.000 ms per count, more than 100', log)

    def test_line_cut_short(self):
        # read while the script rewrites the file
        text = 'RESULT\tfill-and-prune\t107\t1\t107\nRESULT\twrite-unlocked\t10\t60\t'
        self.assertEqual(field_speed_test.per_count(text), {'fill-and-prune': 107.0})


if __name__ == '__main__':
    unittest.main()
