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

"""The IDE's own tests (ide/tests, and tests/ide-support, which the same
runner runs) run in CI: tools/ci/run_engine_tests.py's "ide" suite starts
ide/tests/_testrunner.livecodescript with the development engine and -ui,
and build-linux.yml runs it after the engine tests, with its own baseline
(tools/ci/ide-tests-baseline.txt). Until then no workflow ran them, and
they were run by hand.

The IDE has to start for these tests to mean anything: with -ui "the
effective backgroundColor" is a colour name ("white"), and the Tools
palette and the menubar added up its items as numbers, which stopped the
home stack's startup (the runner's "Home stack opens without error"). Every
script of the IDE that adds up the items of a colour so checks first that
they are numbers, as the Dictionary, Learn and Web Home palettes did.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import sys
import unittest
from unittest import mock

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import run_engine_tests  # noqa: E402

BASELINE = os.path.join(CI, 'ide-tests-baseline.txt')
WORKFLOW = os.path.join(REPO, '.github', 'workflows', 'build-linux.yml')
IDE_RUNNER = os.path.join(REPO, 'ide', 'tests', '_testrunner.livecodescript')


def read(path):
    with open(path, encoding='utf-8-sig') as f:
        return f.read()


def runner_output(lines, summary='1 OF 9 TESTS FAILED'):
    """What the runner prints: lines, then TesterRunPrintSummary's summary
    (tests/_testerlib.livecodescript) unless summary is None."""
    text = '\n'.join(lines) + '\n'
    if summary:
        text += '\n' + '=' * 64 + '\n' + summary + '\n' + '=' * 64 + '\n'
    return text


class Args:
    timeout = 300
    filter = None


class IdeSuite(unittest.TestCase):
    def setUp(self):
        # a checkout as the runner names it, on Windows too ("C:/r")
        self.repo = os.path.abspath('/r')
        self.r = run_engine_tests.lc_path(self.repo)
        self.tools = {'engine': self.r + '/linux-x86_64-bin/standalone-community',
                      'development': self.r + '/linux-x86_64-bin/LiveCode-Community'}

    def lines(self, *lines):
        return [x.replace('/r/', self.r + '/') for x in lines]

    def run_suite(self, out, status=0, exists=True):
        calls = []

        def fake_run(cmd, cwd, env, timeout):
            calls.append((cmd, cwd, timeout))
            return status, out, ''
        with mock.patch.object(run_engine_tests, 'run_process', fake_run), \
                mock.patch.object(run_engine_tests.os.path, 'exists', lambda p: exists), \
                mock.patch.object(run_engine_tests, 'log', lambda *a: None):
            results = run_engine_tests.run_runner_suite('ide', self.tools, self.repo, Args())
        return results, calls

    def test_not_run_unless_asked(self):
        self.assertIn('ide', run_engine_tests.SUITES)
        self.assertNotIn('ide', run_engine_tests.DEFAULT_SUITES)
        # (exec, the legacy engine tests, has its own step and baseline too)
        self.assertEqual(set(run_engine_tests.SUITES) - {'ide', 'exec'}, set(run_engine_tests.DEFAULT_SUITES))

    def test_the_development_engine_runs_the_ide_runner_in_ide_tests(self):
        out = runner_output(self.lines('PASS:  /r/ide/tests/core/ownwindows: TestOwnWindows [2/2]'))
        results, calls = self.run_suite(out)
        cmd, cwd, timeout = calls[0]
        self.assertEqual(cmd, self.lines('/r/linux-x86_64-bin/LiveCode-Community', '-ui',
                                         '/r/ide/tests/_testrunner.livecodescript'))
        self.assertEqual(os.path.normpath(cwd), os.path.normpath(os.path.join(self.repo, 'ide', 'tests')))
        self.assertGreaterEqual(timeout, 900, 'the standalone builder tests build standalones')
        self.assertEqual([(r.ident, r.outcome) for r in results],
                         [('ide: ide/tests/core/ownwindows: TestOwnWindows', 'pass')])

    def test_names_are_paths_in_the_checkout(self):
        out = runner_output(self.lines(
            'PASS:  /r/ide/tests/projectbrowser/hilite: TestHilite [5/5]',
            'FAIL:  /r/tests/ide-support/standalonebuilder/java: TestStandaloneInclusions [1/4]',
            'not ok - setup test',
        ))
        results, _ = self.run_suite(out)
        self.assertEqual([r.ident for r in results],
                         ['ide: ide/tests/projectbrowser/hilite: TestHilite',
                          'ide: tests/ide-support/standalonebuilder/java: TestStandaloneInclusions'])
        self.assertEqual(results[1].outcome, 'fail')
        self.assertEqual(results[1].failures, ['not ok - setup test'])

    def test_a_run_that_never_finished_fails(self):
        # The runner quits with 0 whatever its tests did: only its summary
        # shows that it got to the end
        out = runner_output(self.lines('PASS:  /r/ide/tests/core/ownwindows: TestOwnWindows [2/2]'), summary=None)
        results, _ = self.run_suite(out)
        self.assertEqual(results[-1].ident, 'ide: (the test runner)')
        self.assertEqual(results[-1].outcome, 'fail')

    def test_every_summary_the_runner_prints_ends_a_run(self):
        # TesterRunPrintSummary's three forms
        for summary in ('All 9 tests passed', 'All 9 tests behaved as expected', '1 OF 9 TESTS FAILED'):
            out = runner_output(self.lines('PASS:  /r/ide/tests/core/ownwindows: TestOwnWindows [2/2]'), summary=summary)
            results, _ = self.run_suite(out)
            self.assertEqual([r.ident for r in results], ['ide: ide/tests/core/ownwindows: TestOwnWindows'],
                             summary)
        lib = read(os.path.join(REPO, 'tests', '_testerlib.livecodescript'))
        for form in ('"tests passed"', '"tests behaved as expected"', '"TESTS FAILED"'):
            self.assertIn(form, lib)

    def test_a_run_that_ran_out_of_time_fails(self):
        out = runner_output(self.lines('PASS:  /r/ide/tests/core/ownwindows: TestOwnWindows [2/2]'))
        results, _ = self.run_suite(out, status=None)
        self.assertEqual(results[-1].ident, 'ide: (the test runner)')

    def test_no_development_engine_is_an_error(self):
        with self.assertRaises(run_engine_tests.SuiteError):
            self.run_suite('', exists=False)

    def test_the_development_engine_of_each_platform(self):
        with mock.patch.object(run_engine_tests.os.path, 'exists', lambda p: True):
            self.assertTrue(run_engine_tests.tools_in('b', 'linux')['development'].endswith(
                os.path.join('b', 'LiveCode-Community')))
            self.assertTrue(run_engine_tests.tools_in('b', 'windows')['development'].endswith(
                'LiveCode-Community.exe'))
            self.assertTrue(run_engine_tests.tools_in('b', 'mac')['development'].endswith(
                os.path.join('LiveCode-Community.app', 'Contents', 'MacOS', 'LiveCode-Community')))

    def test_the_runner_still_runs_ide_support_too(self):
        text = read(IDE_RUNNER)
        self.assertIn('"/tests/ide-support"', text)
        self.assertIn('TestLoadIDE', text)


class TestExtensions(unittest.TestCase):
    """The standalone builder's tests in tests/ide-support load the test
    extensions of tests/lcs/extensions from _tests/_build/packaged_extensions,
    which tests/Makefile's extensions_compile makes before LiveCode's runs;
    until the ide suite packaged them too, five of those tests failed with
    "No extension name found"."""

    def setUp(self):
        import tempfile
        self.tmp = tempfile.TemporaryDirectory()
        self.repo = self.tmp.name
        ext = os.path.join(self.repo, 'tests', 'lcs', 'extensions', 'libraries')
        for folder, name, text in (('one', 'one.lcb', 'library com.example.one\n'),
                                   ('two', 'two.lcb', 'library com.example.two\n'),
                                   ('two', 'two-support.lcb', 'module com.example.two.support\n')):
            os.makedirs(os.path.join(ext, folder), exist_ok=True)
            with open(os.path.join(ext, folder, name), 'w') as f:
                f.write('/* a test extension */\n\n' + text)
        bin_dir = os.path.join(self.repo, 'bin')
        os.makedirs(os.path.join(bin_dir, 'modules', 'lci'))
        with open(os.path.join(bin_dir, 'modules', 'lci', 'com.livecode.foreign.lci'), 'w') as f:
            f.write('interface')
        self.tools = {'server': os.path.join(bin_dir, 'server-community'),
                      'lc-compile': os.path.join(bin_dir, 'lc-compile'),
                      'modules': os.path.join(bin_dir, 'modules', 'lci')}
        open(self.tools['server'], 'w').close()

    def tearDown(self):
        self.tmp.cleanup()

    def package(self, made=('com.example.one', 'com.example.two'), status=0):
        calls = []
        packaged = os.path.join(self.repo, '_tests', '_build', 'packaged_extensions')

        def fake_run(cmd, cwd, env, timeout):
            calls.append((cmd, cwd))
            for name in made:
                os.makedirs(os.path.join(packaged, name))
                open(os.path.join(packaged, name, 'module.lcm'), 'w').close()
            return status, '', 'error: Required documentation not found'
        log_lines = []
        with mock.patch.object(run_engine_tests, 'run_process', fake_run):
            failed = run_engine_tests.package_test_extensions(self.tools, self.repo, log_lines)
        return failed, calls, log_lines

    def test_the_server_engine_packages_them_as_the_makefile_does(self):
        failed, calls, log_lines = self.package()
        self.assertEqual(failed, [])
        self.assertEqual(log_lines, [])
        cmd, cwd = calls[0]
        self.assertEqual(cwd, os.path.join(self.repo, 'tests'))
        self.assertEqual(cmd[0], self.tools['server'])
        self.assertTrue(cmd[1].endswith(os.path.join('extension-utils', 'resources', 'extension-utils.lc')))
        self.assertEqual(cmd[2], 'buildlcbextensions')
        self.assertEqual(cmd[4], os.path.join(self.repo, '_tests', '_build', 'packaged_extensions'))
        self.assertEqual(cmd[9:], ['lcs/extensions/libraries/one/one.lcb',
                                   'lcs/extensions/libraries/two/two-support.lcb',
                                   'lcs/extensions/libraries/two/two.lcb'])

    def test_the_module_interfaces_are_beside_them(self):
        self.package()
        self.assertTrue(os.path.isfile(os.path.join(self.repo, '_tests', '_build', 'com.livecode.foreign.lci')))

    def test_one_not_packaged_is_named_with_the_output(self):
        failed, calls, log_lines = self.package(made=('com.example.one',))
        self.assertEqual(failed, ['lcs/extensions/libraries/two/two.lcb'])
        self.assertTrue(any('not packaged' in x for x in log_lines))
        self.assertTrue(any('Required documentation' in x for x in log_lines))

    def test_no_server_engine_packages_nothing(self):
        os.remove(self.tools['server'])
        failed, calls, log_lines = self.package()
        self.assertEqual(calls, [])
        self.assertEqual(len(failed), 3)

    def test_the_ide_suite_packages_them(self):
        main = read(os.path.join(CI, 'run_engine_tests.py'))
        self.assertRegex(main, r"if 'ide' in suites:\n\s+failed = package_test_extensions\(")

    def test_the_real_test_extensions_are_libraries_it_can_name(self):
        folder = os.path.join(REPO, 'tests', 'lcs', 'extensions')
        names = []
        for root, dirs, files in os.walk(folder):
            for f in files:
                if f.endswith('.lcb'):
                    m = re.search(r'^\s*(?:library|widget|module)\s+([\w.]+)', read(os.path.join(root, f)), re.M)
                    self.assertIsNotNone(m, f)
                    names.append(m.group(1))
        self.assertIn('com.livecode.library.assemblytest', names)
        self.assertIn('com.livecode.library.resourcestest', names)


class Baseline(unittest.TestCase):
    def test_every_entry_is_a_test_that_exists(self):
        entries = run_engine_tests.read_baseline(BASELINE)
        self.assertTrue(entries)
        for ident in entries:
            m = re.match(r'^ide: ((?:ide/tests|tests/ide-support)/[^:]+): (Test\w+)$', ident)
            self.assertTrue(m, ident)
            path = os.path.join(REPO, m.group(1) + '.livecodescript')
            self.assertTrue(os.path.isfile(path), ident)
            self.assertRegex(read(path), r'(?mi)^\s*on\s+%s\b' % m.group(2), ident)

    def test_every_group_says_why(self):
        # each run of entries comes after a comment that gives its cause
        previous = None
        for line in read(BASELINE).splitlines():
            if line.startswith('ide: ') or line.startswith('? ide: '):
                self.assertIn(previous, ('comment', 'entry'), line)
                previous = 'entry'
            elif line.startswith('#'):
                previous = 'comment'
            elif not line.strip():
                previous = 'blank' if previous == 'entry' else previous


class Workflow(unittest.TestCase):
    def test_build_linux_runs_the_ide_tests(self):
        text = read(WORKFLOW)
        m = re.search(r'- name: IDE tests\n(.*?)\n\n', text, re.S)
        self.assertTrue(m, 'build-linux.yml has an "IDE tests" step')
        step = m.group(1)
        self.assertIn("matrix.arch == 'x86_64'", step)
        self.assertIn('timeout-minutes:', step)
        self.assertRegex(step, r'run_engine_tests\.py --bin "linux-\$ARCH-bin" --suite ide\s+'
                               r'--baseline tools/ci/ide-tests-baseline\.txt')
        # after the engine tests, whose step compiles the test modules too
        self.assertLess(text.index('- name: Engine tests'), text.index('- name: IDE tests'))

    def test_its_log_is_kept_when_the_build_fails(self):
        text = read(WORKFLOW)
        upload = text[text.index('name: build-logs-linux-${{ matrix.arch }}'):]
        upload = upload[:upload.index('retention-days')]
        self.assertIn('ide-tests.log', upload)


def unreachable(lines, i):
    """Whether line i comes after an "exit" of its handler at the handler's
    own level (the Message Box's tUpdMBTheme starts with one: "don't use
    this now"), so that it never runs."""
    for j in range(i - 1, -1, -1):
        if re.match(r'(?i)\s*(private\s+)?(on|command|function|getprop|setprop)\s', lines[j]):
            return False
        if re.match(r'(?i)   exit \w+\s*(--.*)?$', lines[j]):
            return True
    return False


class ColourSums(unittest.TestCase):
    def test_no_ide_script_adds_up_a_colour_name(self):
        """Every sum of the three items of "the effective backgroundColor"
        in the IDE's scripts (how a palette decides between its light and
        dark look on Linux) comes after a check that the first item is a
        number, within the four lines before it. The object scripts of the
        binary stacks are read from stack-scripts/ide, their text copies:
        the Project Browser's was such a sum until it was patched."""
        sum_line = re.compile(r'item 1 of (\w+) \+ item 2 of \1 \+ item 3 of \1', re.I)
        checked = 0
        walks = [os.walk(os.path.join(REPO, 'ide')), os.walk(os.path.join(REPO, 'stack-scripts', 'ide'))]
        for folder, dirs, files in (x for walk in walks for x in walk):
            # (not the tests, which add up colours they have made)
            dirs[:] = [d for d in dirs if not d.startswith('.') and
                       os.path.join(folder, d) != os.path.join(REPO, 'ide', 'tests')]
            for f in files:
                if not f.endswith('.livecodescript'):
                    continue
                path = os.path.join(folder, f)
                lines = read(path).splitlines()
                for i, line in enumerate(lines):
                    m = sum_line.search(line)
                    if not m:
                        continue
                    var = m.group(1)
                    if not re.search(r'(?i)put the effective backgroundColor of .* into %s\b' % var,
                                     '\n'.join(lines[max(0, i - 8):i])):
                        continue
                    if unreachable(lines, i):
                        continue
                    before = '\n'.join(lines[max(0, i - 4):i])
                    self.assertRegex(before, r'item 1 of %s is an? (number|integer)' % var,
                                     '%s:%d' % (os.path.relpath(path, REPO), i + 1))
                    checked += 1
        # the Tools palette (two), the menubar, the Dictionary, Learn, Web
        # Home, the IDE library, the xTalk Assistant, and in binary stacks
        # the Project Browser, the Quick Dictionary and the Report Builder
        self.assertGreaterEqual(checked, 11)

if __name__ == '__main__':
    unittest.main()
