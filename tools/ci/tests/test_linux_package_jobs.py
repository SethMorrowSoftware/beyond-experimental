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

"""beyond-experimental's own steps in the Linux package's jobs
(.github/workflows/build-linux.yml).

From 0.2.8-experimental.5 to .6 Experimental split the one job "Package
linux-<arch>" into jobs of its own (#56). OXT-Beyond's main then made
the same split its own way (#723: make-package, the package job's parts,
package-done), which test_linux_package_split.py holds; Experimental
took main's, so that the workflow stays easy to bring back. These tests
hold what Experimental adds to it: the Core package, made beside the
full one and smoke-tested, and the drawing diffs of the desktop and the
web engine, each check in exactly one part that runs on x86_64."""

import os
import re
import shutil
import subprocess
import tempfile
import unittest

import yaml

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
WORKFLOW = os.path.join(REPO, '.github', 'workflows', 'build-linux.yml')

GUARD = re.compile(r"contains\(matrix\.checks, ' ([a-z]+) '\)")

# Experimental's checks of the package, and the part each runs in
CHECKS = {
    'Smoke test (Core package, headless)': 'system',
    'Drawing diff with the newest release': 'system',
    'Drawing diff of the web engine with the newest release': 'web',
}


def load():
    with open(WORKFLOW, encoding='utf-8') as f:
        return yaml.safe_load(f)


def names(job):
    return [s.get('name') for s in job['steps']]


def step(job, name):
    found = [s for s in job['steps'] if s.get('name') == name]
    assert len(found) == 1, name
    return found[0]


class TheSteps(unittest.TestCase):
    def setUp(self):
        jobs = load()['jobs']
        self.make = jobs['make-package']
        self.checks = jobs['package']

    def test_the_core_is_made_with_the_package_and_goes_to_the_checks(self):
        made = names(self.make)
        self.assertLess(made.index('Package'), made.index('Core package'))
        self.assertLess(made.index('Core package'), made.index('Upload the package for its checks'))
        self.assertEqual(step(self.make, 'Core package')['id'], 'core')
        # its archive is in dist, which the checks are given whole
        self.assertIn('--flavor core --out dist', step(self.make, 'Core package')['run'])
        self.assertEqual(step(self.make, 'Upload the package for its checks')['with']['path'], 'dist/*')
        self.assertNotIn('Core package', names(self.checks))

    def test_the_checks_find_the_core_that_was_made(self):
        checks = names(self.checks)
        found = step(self.checks, 'The Core package')
        self.assertEqual(found['id'], 'core')
        self.assertEqual([s for s in self.checks['steps'] if s.get('id') == 'core'], [found])
        self.assertLess(checks.index('Download the package'), checks.index('The Core package'))
        self.assertLess(checks.index('The Core package'), checks.index('Extract the package to a neutral folder'))
        smoke = step(self.checks, 'Smoke test (Core package, headless)')
        self.assertIn("steps.core.outputs.made == 'true'", smoke['if'])
        self.assertEqual(smoke['env']['PACKAGE'], '${{ steps.core.outputs.package }}')
        self.assertNotIn('Smoke test (Core package, headless)', names(self.make))

    def test_each_check_runs_in_its_one_part_on_x86_64(self):
        runs = {}
        for e in self.checks['strategy']['matrix']['include']:
            runs.setdefault(e['arch'], set()).update(e['checks'].split())
        checks = names(self.checks)
        first = checks.index('Extract the package to a neutral folder')
        for name, part in CHECKS.items():
            self.assertEqual(checks.count(name), 1, name)
            self.assertGreater(checks.index(name), first, name)
            self.assertEqual(GUARD.findall(step(self.checks, name)['if']), [part], name)
            self.assertIn(part, runs['x86_64'], name)
        for name in ('Drawing diff with the newest release', 'Drawing diff of the web engine with the newest release'):
            self.assertIn("matrix.arch == 'x86_64'", step(self.checks, name)['if'])

    def test_the_web_diff_has_what_it_runs_with_in_its_part(self):
        checks = names(self.checks)
        web = checks.index('Drawing diff of the web engine with the newest release')
        # Playwright's Python and the build's archive, both only in the web part
        for name in ('Install Playwright and Chromium', 'Download the build'):
            self.assertLess(checks.index(name), web, name)
            self.assertEqual(GUARD.findall(step(self.checks, name)['if']), ['web'], name)
        diff = step(self.checks, 'Drawing diff of the web engine with the newest release')
        self.assertEqual(diff['env']['BIN_TAR'],
                         step(self.checks, 'Web engine tests')['env']['BIN_TAR'])


@unittest.skipUnless(os.name == 'posix' and shutil.which('bash'), 'the step runs in bash on Linux')
class TheCoreStep(unittest.TestCase):
    """The checks job's step "The Core package", run."""

    def run_step(self, arch, files):
        run = step(load()['jobs']['package'], 'The Core package')['run']
        with tempfile.TemporaryDirectory() as tmp:
            os.makedirs(os.path.join(tmp, 'dist'))
            for name in files:
                open(os.path.join(tmp, 'dist', name), 'w').close()
            out = os.path.join(tmp, 'output')
            open(out, 'w').close()
            env = dict(os.environ, ARCH=arch, GITHUB_OUTPUT=out)
            p = subprocess.run(['bash', '-e', '-c', run], cwd=tmp, env=env, capture_output=True, text=True)
            self.assertEqual(p.returncode, 0, p.stderr)
            with open(out) as f:
                return dict(line.split('=', 1) for line in f.read().splitlines())

    def test_the_core_that_was_made(self):
        got = self.run_step('x86_64', ['OXT-Beyond-1-linux-x86_64.tar.xz', 'OXT-Beyond-1-linux-x86_64-core.tar.xz',
                                       'SHA256SUMS'])
        self.assertEqual(got, {'package': 'dist/OXT-Beyond-1-linux-x86_64-core.tar.xz', 'made': 'true'})

    def test_no_core_when_none_was_made(self):
        got = self.run_step('x86_64', ['OXT-Beyond-1-linux-x86_64.tar.xz', 'SHA256SUMS'])
        self.assertEqual(got, {'made': 'false'})

    def test_not_the_core_of_the_other_architecture(self):
        got = self.run_step('x86_64', ['OXT-Beyond-1-linux-arm64-core.tar.xz'])
        self.assertEqual(got, {'made': 'false'})


if __name__ == '__main__':
    unittest.main()
