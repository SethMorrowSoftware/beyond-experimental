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

"""The Linux build's "C++ unit tests" step (build-linux.yml): the build's
"check" target, which builds and runs every C++ test program on googletest
(libcpptest's, libFoundation's and the engine's, linked into each kind of
engine), after the build, on every leg of the main Linux build, with
googletest checked out first and the tests' logs kept when the job fails.
Until 5 December 2026 no workflow ran the engine's (engine/test), and
test_numbertext.cpp, added on 30 November, had never run.

  python3 -m unittest discover -s tools/ci/tests
"""

import ast
import os
import re
import unittest

import yaml

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
WORKFLOW = os.path.join(REPO, '.github', 'workflows', 'build-linux.yml')

# engine/test files that no engine_test_source_files lists, with why
NOT_BUILT = {
    'test_match_name.cpp': 'includes util.cpp itself, so its symbols would be defined twice '
                           'in a kernel test program (LiveCode never listed it either)',
}


def read_gyp(path):
    with open(os.path.join(REPO, path), encoding='utf-8') as f:
        return ast.literal_eval(f.read())


class Step(unittest.TestCase):
    def setUp(self):
        with open(WORKFLOW, encoding='utf-8') as f:
            self.job = yaml.safe_load(f)['jobs']['build']
        self.steps = self.job['steps']
        self.names = [step.get('name') for step in self.steps]

    def step(self, name):
        return self.steps[self.names.index(name)]

    def test_it_runs_the_check_target_after_the_build(self):
        self.assertIn('C++ unit tests', self.names)
        self.assertGreater(self.names.index('C++ unit tests'), self.names.index('Build'))
        run = self.step('C++ unit tests')['run']
        self.assertIn('git submodule update --init libcpptest/googletest', run)
        self.assertRegex(run, r'make -C build-linux-"\$ARCH"/livecode check BUILDTYPE=Release')
        # googletest is there before make needs it
        self.assertLess(run.index('git submodule update'), run.index('make -C'))

    def test_on_every_leg(self):
        # (no "if": x86-64 and arm64 alike)
        self.assertNotIn('if', self.step('C++ unit tests'))
        self.assertEqual(sorted(m['arch'] for m in self.job['strategy']['matrix']['include']),
                         ['arm64', 'x86_64'])

    def test_the_logs_are_kept_when_it_fails(self):
        upload = self.step('Upload build logs')
        self.assertEqual(upload.get('if'), 'failure()')
        self.assertIn('build-linux-*/livecode/out/Release/test-*.log', upload['with']['path'].split())


class CheckTarget(unittest.TestCase):
    def test_check_runs_every_test_program(self):
        targets = {t['target_name']: t for t in read_gyp('livecode.gyp')['targets']}
        self.assertEqual(targets['check']['dependencies'], ['cpptest-run-all'])
        run_all = targets['cpptest-run-all']
        dependencies = list(run_all['dependencies'])
        for condition in run_all.get('conditions', []):
            if condition[0] == 'mobile == 0':
                dependencies += condition[1]['dependencies']
        for program in ('libcpptest/libcpptest.gyp:run-test-libcpptest',
                        'libfoundation/libfoundation.gyp:run-test-libFoundation',
                        'engine/kernel-standalone.gyp:run-test-kernel-standalone',
                        'engine/kernel-server.gyp:run-test-kernel-server',
                        'engine/kernel-development.gyp:run-test-kernel-development',
                        'engine/kernel-installer.gyp:run-test-kernel-installer'):
            self.assertIn(program, dependencies)

    def test_every_engine_test_file_is_built_or_said_not_to_be(self):
        listed = read_gyp('engine/engine-sources.gypi')['variables']['engine_test_source_files']
        files = sorted(f for f in os.listdir(os.path.join(REPO, 'engine', 'test')) if f.endswith('.cpp'))
        for name in files:
            if name in NOT_BUILT:
                self.assertNotIn('test/' + name, listed)
            else:
                self.assertIn('test/' + name, listed, '%s is in engine/test but no kernel test program builds it' % name)
        for name in NOT_BUILT:
            self.assertIn(name, files, 'NOT_BUILT names a file that is gone: %s' % name)

    def test_the_kernel_tests_start_libfoundation_once_per_test(self):
        # The path and number tests finalize libFoundation and initialize it
        # again around each test; test_core.cpp holds that libFoundation can
        # be made again (its empty values were used after they were freed)
        for name in ('test_path.cpp', 'test_numbertext.cpp'):
            with open(os.path.join(REPO, 'engine', 'test', name), encoding='utf-8') as f:
                text = f.read()
            self.assertTrue(re.search(r'MCInitialize\(\)', text) and re.search(r'MCFinalize\(\)', text), name)
        tests = read_gyp('libfoundation/libfoundation.gyp')['variables']['module_test_sources']
        self.assertIn('test/test_core.cpp', tests)


if __name__ == '__main__':
    unittest.main()
