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

"""The Linux package in three stages (build-linux.yml, 2026-12-09): one
job made the package and ran about sixty checks on it one after another
(about 100 minutes on x86_64); now make-package makes it, the package
job's parts check it side by side, and package-done, named
"Package linux-<arch>" as the one job was (the check pull requests
need), fails unless every part passed, and only then uploads the package.

Held here: no check of the one job was lost, each runs in exactly one
part that some job of its architecture runs, the check pull requests
need still fails when a part fails or is skipped, and the package is
uploaded only after every part passed.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import shutil
import subprocess
import tempfile
import unittest

import yaml

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
WORKFLOW = os.path.join(REPO, '.github', 'workflows', 'build-linux.yml')
SHA = '0123456789abcdef0123456789abcdef01234567'

# Every check the one package job ran after extracting the package, as it
# was on 2026-12-09, and Beyond Remote's four (2026-12-11); each must
# still be a step of the package job
CHECKS = (
    'Extract the package to a neutral folder',
    'Smoke test (package, headless)',
    'AppImage check (headless)',
    'Install Apache and Valgrind for the server check',
    'Server check',
    'Beyond Remote check',
    'Beyond Remote kit',
    'Upload the Beyond Remote kit',
    'IDE compile check (package, through the launcher)',
    'Academy check (package)',
    'Standalone check',
    'Browser and player check',
    'Browser check (the session named Wayland)',
    'Browser check (a Wayland session)',
    'Browser check (a desktop named GNOME, then Xfce)',
    'Browser compatibility check (htmlText and url)',
    'Player check (GStreamer)',
    'Browser check (WebKitGTK)',
    'Browser check (a desktop at 200%)',
    'Clipboard check',
    'Desktop appearance check',
    'Font file check',
    "Font file check with Ubuntu 26.04's Pango",
    'TLS write check',
    'TLS host check',
    'Home speed check',
    'HiDPI check',
    'Browser window manager check',
    'Backdrop focus check',
    'Window opacity check',
    'JPEG colour check',
    'Grab from a menu button check',
    'IDE start check',
    'IDE start check (AppImage)',
    'Install Playwright and Chromium',
    'Web standalone check',
    'Web Stack Player',
    'Web engine tests',
    'Beyond Remote in a web standalone',
    'Wobble Forts with Box2Dxt',
    'Render3D Tour with render3dxt',
    'IDE screenshots, light',
    'IDE screenshots, dark',
    'Everyday IDE tasks, light and dark',
    'Beyond Checkup',
    'Upload Beyond Checkup',
    'Standalone build speed',
    'Menu marks, other dark GTK themes',
    'IDE screenshots, review page',
    'Upload the IDE screenshots',
    'IDE screenshots, link in the summary',
    'Check the package against the platform matrix',
    'Release inventory',
    'Upload the release inventory',
    "Check the system libraries (ldd and the launcher's list)",
    'Validate the desktop entry',
    'Test the launcher and the install scripts',
    'Learn Box2D lessons',
    'Learn Box2D clicks',
    'Learn Box2Dxt Kit lessons',
    'SVG Lab',
    "Box2D Learn stacks' cost",
    'Learn stacks',
    'Learn stacks clicks',
    'Lessons check',
    'Examples check',
)

GUARD = re.compile(r"contains\(matrix\.checks, ' ([a-z]+) '\)")


def load():
    with open(WORKFLOW, encoding='utf-8') as f:
        return yaml.safe_load(f)


class TheSplit(unittest.TestCase):
    def setUp(self):
        self.jobs = load()['jobs']
        self.make = self.jobs['make-package']
        self.checks = self.jobs['package']
        self.done = self.jobs['package-done']

    def names(self, job):
        return [s.get('name') for s in job['steps']]

    def step(self, job, name):
        found = [s for s in job['steps'] if s.get('name') == name]
        self.assertEqual(len(found), 1, name)
        return found[0]

    def entries(self, job):
        return job['strategy']['matrix']['include']

    def test_the_required_check_keeps_its_name(self):
        self.assertEqual(self.done['name'], 'Package linux-${{ matrix.arch }}')
        self.assertEqual(self.make['name'], 'Make package linux-${{ matrix.arch }}')
        self.assertTrue(self.checks['name'].startswith('Package checks linux-${{ matrix.arch }}'))
        # No other job takes the required name
        for key, job in self.jobs.items():
            if key != 'package-done':
                self.assertFalse(str(job.get('name', '')).startswith('Package linux-'), key)
        archs = lambda job: sorted(e['arch'] for e in self.entries(job))
        self.assertEqual(archs(self.make), ['arm64', 'x86_64'])
        self.assertEqual(archs(self.done), ['arm64', 'x86_64'])

    def test_no_check_was_lost(self):
        names = self.names(self.checks)
        for name in CHECKS:
            self.assertEqual(names.count(name), 1, name)
        # and none is left in the job that makes the package
        made = self.names(self.make)
        for name in CHECKS:
            self.assertNotIn(name, made)
        for name in ('Package', 'Server zip', 'AppImage', 'Upload the package for its checks'):
            self.assertIn(name, made)

    def test_each_check_runs_in_one_part_that_a_job_runs(self):
        runs = {}
        for e in self.entries(self.checks):
            parts = e['checks'].split()
            self.assertEqual(e['checks'], ' %s ' % ' '.join(parts), e)
            self.assertIn(e['part'], parts)
            runs.setdefault(e['arch'], set()).update(parts)
        names = self.names(self.checks)
        first = names.index('Extract the package to a neutral folder')
        for s in self.checks['steps'][first + 1:]:
            name = s['name']
            if name in CHECKS:
                guards = GUARD.findall(s.get('if', ''))
                self.assertEqual(len(guards), 1, name)
                x86_only = "matrix.arch == 'x86_64'" in s['if'] or "env.ARCH == 'x86_64'" in s['if']
                for arch in (['x86_64'] if x86_only else ['x86_64', 'arm64']):
                    self.assertIn(guards[0], runs[arch], '%s on %s' % (name, arch))
        # Every step after the extraction runs in exactly one part, so a
        # check added later cannot run in every part (a check that main
        # added beside the split did, on 2026-12-10), bar the steps that
        # report on the part itself
        own = ('Record that this part passed', 'Upload that this part passed', 'Upload logs')
        for s in self.checks['steps'][first + 1:]:
            if s['name'] in own or s['name'].startswith('Repeat '):
                continue
            self.assertEqual(len(GUARD.findall(s.get('if', ''))), 1, s['name'])
        # The logs' folder is made before any check writes to it
        self.assertIn('mkdir -p "$RUNNER_TEMP/logs"', self.step(self.checks, "The package's archives")['run'])
        # Every part a job runs has a check
        used = {GUARD.findall(s.get('if', ''))[0] for s in self.checks['steps'] if GUARD.findall(s.get('if', ''))}
        for arch, parts in runs.items():
            self.assertLessEqual(parts, used, arch)

    def test_the_checks_take_the_package_that_was_made(self):
        upload = self.step(self.make, 'Upload the package for its checks')['with']
        self.assertEqual(upload['name'], 'OXT-Beyond-linux-${{ matrix.arch }}-unchecked')
        self.assertEqual(upload['path'], 'dist/*')
        for job in (self.checks, self.done):
            got = self.step(job, 'Download the package')['with']
            self.assertEqual(got['name'], upload['name'])
            self.assertEqual(got['path'], 'dist')
        # A download that stalls is stopped, and tried once more
        first, second = (self.step(self.checks, 'Download the package' + x) for x in ('', ' (second try)'))
        self.assertEqual((first['continue-on-error'], first['timeout-minutes']), (True, 8))
        self.assertEqual((second['if'], second['with']), ("steps.%s.outcome != 'success'" % first['id'], first['with']))
        self.assertIn('make-package', self.checks['needs'])
        self.assertIn("needs.make-package.result == 'success'", self.checks['if'])
        # The outputs the moved checks read, from what was downloaded
        names = self.names(self.checks)
        for name, sid in (("The package's archives", 'archives'), ('The server zip', 'server'),
                          ('The AppImage', 'appimage')):
            self.assertEqual(self.step(self.checks, name)['id'], sid)
            self.assertLess(names.index(name), names.index('Extract the package to a neutral folder'))
        # The whole listing read: head would end tar with SIGPIPE, which
        # pipefail (shell: bash) turns into a failed step (review of #723)
        archives = self.step(self.checks, "The package's archives")['run']
        self.assertIn('| sed -n 1p |', archives)
        self.assertNotIn('| head', archives)
        text = yaml.safe_dump(self.checks)
        self.assertNotIn('steps.package.outputs', text)
        # Only make-package saves apt's cache
        self.assertEqual(self.step(self.checks, 'Install the runtime libraries and desktop tools')['env']['SAVE'],
                         False)

    def test_the_required_check_fails_unless_every_part_passed(self):
        # It must run whatever happened before it: a skipped job is a
        # passed check
        self.assertTrue(self.done['if'].startswith('${{ (!cancelled()'), self.done['if'])
        self.assertLessEqual({'make-package', 'package'}, set(self.done['needs']))
        parts = {e['arch']: set(e['parts'].split()) for e in self.entries(self.done)}
        by_arch = {}
        for e in self.entries(self.checks):
            by_arch.setdefault(e['arch'], set()).add(e['part'])
        self.assertEqual(parts, by_arch)
        names = self.names(self.done)
        self.assertLess(names.index('Check that every part of the checks passed'), names.index('Upload the package'))
        self.assertLess(names.index('Check that the package was made'), names.index('Upload the package'))
        upload = self.step(self.done, 'Upload the package')
        self.assertNotIn('if', upload)
        self.assertEqual(upload['with']['name'], 'OXT-Beyond-linux-${{ matrix.arch }}')
        # A part records that it passed only when it did
        rec = self.step(self.checks, 'Upload that this part passed')
        self.assertEqual(rec['if'], 'success()')
        self.assertEqual(rec['with']['name'], 'package-passed-linux-${{ matrix.arch }}-${{ matrix.part }}')
        self.assertEqual(self.step(self.done, "Download what the checks' parts passed")['with']['pattern'],
                         'package-passed-linux-${{ matrix.arch }}-*')

    def test_only_the_last_job_uploads_the_package(self):
        for key, job in self.jobs.items():
            for s in job.get('steps', []):
                if 'upload-artifact' in str(s.get('uses', '')):
                    if s['with']['name'] == 'OXT-Beyond-linux-${{ matrix.arch }}':
                        self.assertEqual(key, 'package-done')
        # Each part's logs under a name of their own
        logs = self.step(self.checks, 'Upload logs')['with']['name']
        self.assertEqual(logs, 'package-logs-linux-${{ matrix.arch }}-${{ matrix.part }}')


# The step runs in bash on a Linux runner; on Windows, bash on PATH is WSL's
@unittest.skipUnless(os.name == 'posix' and shutil.which('bash'), 'the step runs in bash on Linux')
class TheGate(unittest.TestCase):
    """The step "Check that every part of the checks passed", run."""

    def run_gate(self, arch, parts, passed):
        step = [s for s in load()['jobs']['package-done']['steps']
                if s.get('name') == 'Check that every part of the checks passed'][0]
        with tempfile.TemporaryDirectory() as tmp:
            os.makedirs(os.path.join(tmp, 'passed'))
            for part, sha in passed.items():
                with open(os.path.join(tmp, 'passed', 'passed-%s.txt' % part), 'w') as f:
                    f.write('linux-%s %s %s\n' % (arch, part, sha))
            env = dict(os.environ, RUNNER_TEMP=tmp, GITHUB_SHA=SHA, ARCH=arch, PARTS=parts)
            p = subprocess.run(['bash', '-e', '-c', step['run']], env=env, capture_output=True, text=True)
            return p.returncode, p.stdout

    def test_every_part_passed(self):
        code, out = self.run_gate('x86_64', 'system web ide learn',
                                  {p: SHA for p in ('system', 'web', 'ide', 'learn')})
        self.assertEqual(code, 0, out)

    def test_a_part_that_did_not_pass(self):
        code, out = self.run_gate('x86_64', 'system web ide learn', {p: SHA for p in ('system', 'web', 'ide')})
        self.assertNotEqual(code, 0)
        self.assertIn('did not pass: learn', out)

    def test_a_part_of_another_commit(self):
        code, out = self.run_gate('arm64', 'system ide', {'system': SHA, 'ide': 'f' * 40})
        self.assertNotEqual(code, 0)
        self.assertIn('did not pass: ide', out)


if __name__ == '__main__':
    unittest.main()
