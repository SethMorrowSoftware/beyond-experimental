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

"""The smoke test's check of a file that is not a stack
(tools/ci/run_livecode_check.py), on what engines printed and with a
made-up engine, and the compile check's strict-compilation ratchet: the
records and their comparison with a made-up engine, and the counting itself
with the real development engine when OXT_DEV_ENGINE names one
(LiveCode-Community, or the OXT-Beyond executable of a build).

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import shutil
import stat
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))

import run_livecode_check  # noqa: E402

# What the Linux engine of 0.2.7-rc.6.4 printed on such a file, and what the
# fixed engine prints
CRASH = ['/opt/OXT-Beyond-0.2.7-rc.6.4/OXT-Beyond exiting on signal 11']
STARTUP_ERROR = ['Startup error - file is not a stack (a script-only stack\'s first line is script "name")']

# The made-up engine, run as <engine> -ui <file>: it ends as the fixed engine
# does when the file's first line is not script "name", and as the file's
# script would if it ran when it is
ENGINE = r'''#!/usr/bin/env python3
import sys
if sys.argv[1] != '-ui':
    sys.exit(3)
with open(sys.argv[2], encoding='utf-8') as f:
    first = f.readline()
if first.startswith('script "'):
    print('ran the file as a script')
    sys.exit(0)
sys.stderr.write('Startup error - file is not a stack (a script-only stack\'s first line is script "name")\n')
sys.exit(255)
'''


class NotAStackProblemTest(unittest.TestCase):

    def test_the_startup_error(self):
        self.assertIsNone(run_livecode_check.not_a_stack_problem(255, [], STARTUP_ERROR))

    def test_a_crash_on_linux(self):
        # The engine's signal handler prints its line and exits with -1
        self.assertEqual(run_livecode_check.not_a_stack_problem(255, [], CRASH),
                         'the engine crashed (%s)' % CRASH[0])

    def test_a_crash_on_macos(self):
        # The handler prints its line and returns, and the system ends the
        # process with the signal
        self.assertEqual(run_livecode_check.not_a_stack_problem(-11, [], CRASH),
                         'the engine crashed (%s)' % CRASH[0])
        self.assertEqual(run_livecode_check.not_a_stack_problem(-11, [], []),
                         'the engine was ended by signal 11')

    def test_no_end(self):
        self.assertEqual(run_livecode_check.not_a_stack_problem(None, [], []), 'the engine did not finish')

    def test_a_run(self):
        self.assertEqual(run_livecode_check.not_a_stack_problem(0, ['ran the file as a script'], []),
                         'the engine exited with 0, as if the file were a stack or had run')

    def test_another_error(self):
        self.assertEqual(run_livecode_check.not_a_stack_problem(255, [], ['Startup error - failed to read stackfile']),
                         'exit code 255, without the startup error "file is not a stack"')


@unittest.skipIf(os.name == 'nt', 'a POSIX script as the engine')
class CheckNotAStackTest(unittest.TestCase):

    def setUp(self):
        self.folder = tempfile.mkdtemp(prefix='oxt-test-not-a-stack-')
        self.engine = os.path.join(self.folder, 'OXT-Beyond')
        with open(self.engine, 'w', encoding='utf-8', newline='\n') as f:
            f.write(ENGINE)
        os.chmod(self.engine, os.stat(self.engine).st_mode | stat.S_IXUSR)

    def tearDown(self):
        shutil.rmtree(self.folder, ignore_errors=True)

    def test_the_file_has_no_first_line(self):
        problem, code, out, err = run_livecode_check.check_not_a_stack(self.engine, {}, self.folder, 60)
        self.assertIsNone(problem, (code, out, err))
        self.assertEqual((code, out, err), (255, [], STARTUP_ERROR))

    def test_the_file_is_removed(self):
        # the folders this call makes, by name: the tests run beside each
        # other, and another test's folder of the same prefix, there for a
        # moment, was once counted as left behind by this one
        made = []
        mkdtemp = tempfile.mkdtemp

        def recording(*args, **kwargs):
            made.append(mkdtemp(*args, **kwargs))
            return made[-1]
        with mock.patch.object(run_livecode_check.tempfile, 'mkdtemp', recording):
            run_livecode_check.check_not_a_stack(self.engine, {}, self.folder, 60)
        ours = [x for x in made if os.path.basename(x).startswith('oxt-not-a-stack-')]
        self.assertEqual(1, len(ours), made)
        self.assertEqual([], [x for x in made if os.path.exists(x)])


class LinuxBrowserOffTest(unittest.TestCase):
    """linux_browser_off: whether a check turns the browser widget off
    (LIVECODE_USE_CEF=0) as the Linux launcher does: only with no CEF and no
    WebKitGTK helper whose --probe succeeds."""

    def setUp(self):
        self.dir = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.dir)
        self.engine = os.path.join(self.dir, 'OXT-Beyond')
        open(self.engine, 'w').close()
        self.externals = os.path.join(self.dir, 'Externals')
        os.makedirs(self.externals)

    def helper(self, status):
        path = os.path.join(self.dir, run_livecode_check.WEBKIT_HELPER)
        with open(path, 'w') as f:
            f.write('#!/bin/sh\n[ "$1" = --probe ] || exit 9\nexit %d\n' % status)
        os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)

    def off(self):
        return run_livecode_check.linux_browser_off(self.engine, self.externals)

    def test_cef_keeps_it_on(self):
        os.makedirs(os.path.join(self.externals, 'CEF'))
        open(os.path.join(self.externals, 'CEF', 'libcef.so'), 'w').close()
        self.assertFalse(self.off())

    def test_no_cef_and_no_helper_turns_it_off(self):
        self.assertTrue(self.off())

    @unittest.skipIf(os.name == 'nt', 'a shell script helper')
    def test_no_cef_and_webkitgtk_keeps_it_on(self):
        self.helper(0)
        self.assertFalse(self.off())

    @unittest.skipIf(os.name == 'nt', 'a shell script helper')
    def test_no_cef_and_a_failing_probe_turns_it_off(self):
        self.helper(1)
        self.assertTrue(self.off())

    def test_a_helper_that_cannot_run_turns_it_off(self):
        path = os.path.join(self.dir, run_livecode_check.WEBKIT_HELPER)
        open(path, 'w').close()
        os.chmod(path, 0o644)
        self.assertTrue(self.off())


# The made-up engine of the compile check, run as <engine> -ui <checker>: it
# writes no compile errors and, when the check asks for them, the strict
# records of $FAKE_STRICT (a file), and notes whether it was asked
COMPILE_ENGINE = r"""#!/usr/bin/env python3
import os, sys
open(os.environ['OXT_CHECK_OUT'], 'w').close()
asked = os.environ.get('OXT_CHECK_STRICT_OUT')
with open(os.environ['FAKE_ASKED'], 'w') as f:
    f.write('yes' if asked else 'no')
n = 0
if asked:
    with open(os.environ['FAKE_STRICT'], encoding='utf-8') as f:
        data = f.read()
    with open(asked, 'w', encoding='utf-8') as f:
        f.write(data)
    n = len([x for x in data.splitlines() if x.strip()])
print('INFO version=9.7.1-BeyondEngine build=25923')
print('SUMMARY files=1 objects=1 scripts=2 errors=0 strict=%d seconds=0' % n)
"""

A = 'Toolset/a.livecodescript | stack "a"'
B = 'Toolset/b.rev | stack "b" > card (id 1002) > button "Go" (id 1003)'


class ReadStrictTest(unittest.TestCase):

    def test_records(self):
        self.assertEqual(run_livecode_check.read_strict(['# made by', '', A + ' | 3', B + ' | 12+']),
                         {A: 3, B: 12})

    def test_one_script_twice_adds_up(self):
        self.assertEqual(run_livecode_check.read_strict([A + ' | 3', A + ' | 2']), {A: 5})

    def test_a_bar_in_the_object_path(self):
        key = 'Toolset/c.rev | stack "c" > button "a | b" (id 1004)'
        self.assertEqual(run_livecode_check.read_strict([key + ' | 1']), {key: 1})

    def test_not_a_record(self):
        for line in (A, A + ' | many', 'just words'):
            with self.assertRaises(run_livecode_check.CheckError, msg=line):
                run_livecode_check.read_strict([line])


class CompareStrictTest(unittest.TestCase):

    def test_the_same(self):
        self.assertEqual(run_livecode_check.compare_strict({A: 3, B: 1}, {A: 3, B: 1}), ([], []))

    def test_more_and_a_new_script(self):
        more, fewer = run_livecode_check.compare_strict({A: 4, B: 1}, {A: 3})
        self.assertEqual(more, [(A, 3, 4), (B, 0, 1)])
        self.assertEqual(fewer, [])

    def test_fewer_and_a_clean_script(self):
        more, fewer = run_livecode_check.compare_strict({A: 2}, {A: 3, B: 1})
        self.assertEqual(more, [])
        self.assertEqual(fewer, [(A, 3, 2), (B, 1, 0)])


@unittest.skipIf(os.name == 'nt', 'a POSIX script as the engine')
class StrictRatchetTest(unittest.TestCase):
    """cmd_compile with the made-up engine: what passes and fails"""

    def setUp(self):
        self.dir = tempfile.mkdtemp(prefix='oxt-test-strict-')
        self.addCleanup(shutil.rmtree, self.dir, ignore_errors=True)
        self.root = os.path.join(self.dir, 'layout')
        os.makedirs(os.path.join(self.root, 'Toolset'))
        self.engine = os.path.join(self.dir, 'OXT-Beyond')
        with open(self.engine, 'w', encoding='utf-8', newline='\n') as f:
            f.write(COMPILE_ENGINE)
        os.chmod(self.engine, os.stat(self.engine).st_mode | stat.S_IXUSR)
        self.baseline = self.write('baseline.txt', '# no errors\n')
        self.strict_baseline = self.write('strict-baseline.txt', '# made by hand\n%s | 3\n%s | 1\n' % (A, B))
        self.asked = os.path.join(self.dir, 'asked')
        saved = {k: os.environ.get(k) for k in ('FAKE_STRICT', 'FAKE_ASKED', 'GITHUB_ACTIONS',
                                                'GITHUB_OUTPUT', 'GITHUB_STEP_SUMMARY')}
        self.addCleanup(self.restore, saved)
        for k in ('GITHUB_ACTIONS', 'GITHUB_OUTPUT', 'GITHUB_STEP_SUMMARY'):
            os.environ.pop(k, None)
        os.environ['FAKE_ASKED'] = self.asked

    @staticmethod
    def restore(saved):
        for k, v in saved.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v

    def write(self, name, text):
        path = os.path.join(self.dir, name)
        with open(path, 'w', encoding='utf-8', newline='\n') as f:
            f.write(text)
        return path

    def check(self, records, *more):
        os.environ['FAKE_STRICT'] = self.write('records.txt', records)
        argv = ['compile', '--root', self.root, '--engine', self.engine, '--baseline', self.baseline,
                '--strict-baseline', self.strict_baseline, '--timeout', '60'] + list(more)
        with open(os.devnull, 'w') as null:
            old = sys.stdout
            sys.stdout = null
            try:
                return run_livecode_check.main(argv)
            finally:
                sys.stdout = old

    def asked_for_strict(self):
        with open(self.asked) as f:
            return f.read() == 'yes'

    def test_as_many_as_the_baseline_passes(self):
        self.assertEqual(self.check('%s | 3\n%s | 1\n' % (A, B), '--strict'), 0)
        self.assertTrue(self.asked_for_strict())

    def test_fewer_passes(self):
        self.assertEqual(self.check('%s | 2\n' % A, '--strict'), 0)

    def test_more_fails(self):
        self.assertEqual(self.check('%s | 4\n%s | 1\n' % (A, B), '--strict'), 1)

    def test_a_new_script_fails(self):
        self.assertEqual(self.check('%s | 3\nToolset/new.livecodescript | stack "new" | 1\n' % A, '--strict'), 1)

    def test_a_stopped_count_is_its_number(self):
        self.assertEqual(self.check('%s | 3+\n' % A, '--strict'), 0)
        self.assertEqual(self.check('%s | 4+\n' % A, '--strict'), 1)

    def test_another_layout_is_not_counted_unless_asked(self):
        self.assertEqual(self.check('%s | 40\n' % A), 0)
        self.assertFalse(self.asked_for_strict())

    def test_no_strict(self):
        self.assertEqual(self.check('%s | 40\n' % A, '--strict', '--no-strict'), 0)
        self.assertFalse(self.asked_for_strict())

    def test_update_baseline_writes_the_records(self):
        self.assertEqual(self.check('%s | 2\n%s | 5+\n' % (A, B), '--strict', '--update-baseline'), 0)
        with open(self.strict_baseline, encoding='utf-8') as f:
            lines = f.read().splitlines()
        self.assertEqual([x for x in lines if not x.startswith('#')], [A + ' | 2', B + ' | 5+'])
        self.assertIn('# 2 script(s), 7 problem(s).', lines)
        self.assertEqual(self.check('%s | 2\n%s | 5\n' % (A, B), '--strict'), 0)


# A script-only stack whose problems the checker must count: tA and tB in
# mouseUp, the unquoted plain, tA again in other (once in each handler) and
# the unquoted doIt
FIXTURE = """script "strictfixture"
local sKnown

on mouseUp pButton
   local tDeclared
   put 1 into tA
   put tA + pButton into tB
   put sKnown into tDeclared
   put tA into tDeclared
   set the textStyle of me to plain
end mouseUp

command other
   put 2 into tA
   if tA is 2 then send doIt to me
end other
"""


@unittest.skipUnless(os.environ.get('OXT_DEV_ENGINE'), 'OXT_DEV_ENGINE names a development engine')
class StrictCountTest(unittest.TestCase):
    """tools/ci/ide-compile-check.livecodescript counts with the real engine"""

    def test_the_count(self):
        folder = tempfile.mkdtemp(prefix='oxt-test-strict-count-')
        self.addCleanup(shutil.rmtree, folder, ignore_errors=True)
        toolset = os.path.join(folder, 'Toolset')
        os.makedirs(toolset)
        files = {
            'fixture.livecodescript': FIXTURE,
            # declared: no record
            'clean.livecodescript': 'script "strictclean"\non mouseUp\n   local tA\n   put 1 into tA\n'
                                    'end mouseUp\n',
            # a compile error is the compile check's, with no strict record
            'broken.livecodescript': 'script "strictbroken"\non mouseUp\n   put 1 into\nend mouseUp\n',
            # a global that shadows the message box: put out of the way, and
            # the count goes on
            'msg.livecodescript': 'script "strictmsg"\non mouseUp\n   global msg\n   put 1 into tA\n'
                                  'end mouseUp\n',
            # an if whose then starts the next line, and a loop over a
            # variable that was never declared, both put out of the way, and
            # tB after them
            'then.livecodescript': 'script "strictthen"\non mouseUp\n   local tList\n   if tList is empty\n'
                                   '   then send go to me\n   repeat for each element tE in tUnknown["key"]\n'
                                   '      put 1 into tB\n   end repeat\nend mouseUp\n',
        }
        for name, text in files.items():
            with open(os.path.join(toolset, name), 'w', encoding='utf-8', newline='\n') as f:
                f.write(text)
        out = os.path.join(folder, 'strict.txt')
        env = dict(OXT_CHECK_ROOT=folder, OXT_CHECK_OUT=os.path.join(folder, 'errors.txt'),
                   OXT_CHECK_STRICT_OUT=out)
        code, lines, err = run_livecode_check.run_engine(os.environ['OXT_DEV_ENGINE'],
                                                          run_livecode_check.COMPILE_SCRIPT, env, folder, 120)
        self.assertEqual(code, 0, (lines, err))
        with open(out, encoding='utf-8') as f:
            records = run_livecode_check.read_strict(f.read().splitlines())
        self.assertEqual(records, {
            'Toolset/fixture.livecodescript | stack "strictfixture"': 5,
            'Toolset/msg.livecodescript | stack "strictmsg"': 2,
            'Toolset/then.livecodescript | stack "strictthen"': 3,
        })
        with open(out, encoding='utf-8') as f:
            self.assertNotIn('+', f.read())


if __name__ == '__main__':
    unittest.main()
