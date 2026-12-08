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

"""The Linux package's jobs (.github/workflows/build-linux.yml): one job
makes the package, four check it beside each other, and the last uploads
it under its own name only when every one of them passed.

Until 0.2.8-experimental.5 the job "Package linux-<arch>" did all of it,
one check after the other, for an hour and forty minutes. These tests
hold what that one job gave: no check lost in the move, every check
still run when one before it failed, and no package uploaded as
OXT-Beyond-linux-<arch> that a check failed."""

import os
import shutil
import subprocess
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
WORKFLOW = os.path.join(REPO, '.github', 'workflows', 'build-linux.yml')

# Every step of the one job as it was (main at 1a7e5296), in its order
BEFORE = (
    'Check the documentation job',
    'Check the web runtime job',
    'Check out',
    'Download the build',
    'Download the debug symbols',
    'Download the documentation',
    'Download the web runtime',
    'Compute the runtime libraries cache key',
    "Restore the runtime libraries' packages",
    'Install the runtime libraries and desktop tools',
    "Save the runtime libraries' packages to the cache",
    'Restore cached external assets',
    'Restore cached xTalk extension files',
    'Package',
    'Server zip',
    'Core package',
    'AppImage',
    'Look for fetched files to cache',
    'Save external assets to the cache',
    'Save xTalk extension files to the cache',
    'Extract the package to a neutral folder',
    'Smoke test (package, headless)',
    'Smoke test (Core package, headless)',
    'AppImage check (headless)',
    'Install Apache and Valgrind for the server check',
    'Server check',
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
    'Drawing diff with the newest release',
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
    'Drawing diff of the web engine with the newest release',
    'Wobble Forts with Box2Dxt',
    'Render3D Tour with render3dxt',
    'IDE screenshots, light',
    'IDE screenshots, dark',
    'Everyday IDE tasks, light and dark',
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
    'Upload the package',
    "Repeat the Stack Player's failed checks",
    "Repeat the browser checks' output",
    "Repeat the grab check's output",
    'Upload logs',
)

CHECKS = ('desktop', 'screenshots', 'webchecks', 'learn')
# Where the steps that left "package" went
MOVED = {
    'desktop': ('IDE compile check (package, through the launcher)', 'Browser and player check',
                'Drawing diff with the newest release', 'IDE start check', 'IDE start check (AppImage)',
                'Web standalone check', 'Test the launcher and the install scripts'),
    'screenshots': ('IDE screenshots, light', 'IDE screenshots, dark', 'Everyday IDE tasks, light and dark',
                    'Standalone build speed', 'Upload the IDE screenshots'),
    'webchecks': ('Web Stack Player', 'Web engine tests', 'Drawing diff of the web engine with the newest release',
                  'Wobble Forts with Box2Dxt', 'Render3D Tour with render3dxt'),
    'learn': ('Learn Box2D lessons', 'Learn stacks clicks', 'Lessons check', 'Examples check'),
}
ARCHS = {'package': ['x86_64', 'arm64'], 'desktop': ['x86_64', 'arm64'], 'screenshots': ['x86_64', 'arm64'],
         'webchecks': ['x86_64'], 'learn': ['x86_64']}
# The steps a job has to set itself up, which more than one job has
SETUP = ('Check out', 'Compute the runtime libraries cache key', "Restore the runtime libraries' packages",
         'Install the runtime libraries and desktop tools', 'Download the build', 'Download the web runtime',
         'Install Playwright and Chromium', 'Upload logs', "Repeat the browser checks' output")


def load():
    try:
        import yaml
    except ImportError:
        raise unittest.SkipTest('no PyYAML')
    with open(WORKFLOW, encoding='utf-8') as f:
        return yaml.safe_load(f.read())


def names(job):
    return [s.get('name') for s in job['steps']]


class Jobs(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.wf = load()
        cls.jobs = cls.wf['jobs']

    def test_no_step_was_lost(self):
        """Every step the one job had is in one of the jobs now (the
        final upload in the last), and a check is in one job only."""
        everywhere = []
        for ident in ('package',) + CHECKS + ('checked',):
            everywhere += names(self.jobs[ident])
        for name in BEFORE:
            self.assertIn(name, everywhere, name)
            if name not in SETUP:
                self.assertEqual(1, everywhere.count(name), name)

    def test_where_the_checks_went(self):
        for ident, moved in MOVED.items():
            listed = names(self.jobs[ident])
            for name in moved:
                self.assertIn(name, listed, (ident, name))
                self.assertNotIn(name, names(self.jobs['package']), name)
            # in the order they had
            order = [BEFORE.index(n) for n in listed if n in BEFORE and n not in SETUP]
            self.assertEqual(sorted(order), order, ident)

    def test_a_check_keeps_its_conditions(self):
        """Each check still runs when one before it failed, and none is
        let fail quietly."""
        for ident in CHECKS:
            for step in self.jobs[ident]['steps']:
                self.assertFalse(step.get('continue-on-error'), step.get('name'))
                if any(step.get('name') in m for m in MOVED.values()):
                    self.assertIn("!cancelled() && env.OXT_ROOT != ''", step.get('if', ''), step['name'])

    def test_the_jobs_and_their_architectures(self):
        for ident, archs in ARCHS.items():
            job = self.jobs[ident]
            rows = job['strategy']['matrix']['include']
            self.assertEqual(archs, [r['arch'] for r in rows], ident)
            for row in rows:
                self.assertEqual({'x86_64': 'ubuntu-24.04', 'arm64': 'ubuntu-24.04-arm'}[row['arch']], row['runner'])
            self.assertFalse(job['strategy']['fail-fast'])
            self.assertEqual(ident, job['env']['PASSED'])
            self.assertEqual('${{ matrix.arch }}', job['env']['ARCH'])
        for ident in CHECKS:
            job = self.jobs[ident]
            self.assertEqual(['gate', 'package'], job['needs'])
            # also when a check of "package" failed: one run reports
            # every problem
            self.assertIn('!cancelled()', job['if'])
            self.assertNotIn("needs.package.result == 'success'", job['if'])
            self.assertIn("needs.gate.outputs.build != 'false'", job['if'])

    def test_a_check_job_sets_itself_up_as_the_package_job_does(self):
        package = dict((s.get('name'), s) for s in self.jobs['package']['steps'])
        for ident in CHECKS:
            listed = names(self.jobs[ident])
            self.assertEqual(['Check out', 'Compute the runtime libraries cache key',
                              "Restore the runtime libraries' packages",
                              'Install the runtime libraries and desktop tools'], listed[:4], ident)
            for step in self.jobs[ident]['steps'][:4]:
                self.assertEqual(package[step['name']], step, step['name'])
            at = listed.index('Download the package')
            self.assertEqual('Extract the downloaded package', listed[at + 1])
            for name in MOVED[ident]:
                self.assertLess(at + 1, listed.index(name), name)
            download = self.jobs[ident]['steps'][at]
            self.assertEqual({'name': 'package-candidate-linux-${{ matrix.arch }}', 'path': 'dist'}, download['with'])
            extract = self.jobs[ident]['steps'][at + 1]['run']
            self.assertIn('(cd dist && sha256sum -c SHA256SUMS)', extract)
            self.assertIn('echo "OXT_ROOT=$root" >> "$GITHUB_ENV"', extract)
            # never under a folder named _build or *-bin (repository mode)
            self.assertIn('test_dir="$RUNNER_TEMP/oxt-test"', extract)
        web = names(self.jobs['webchecks'])
        for name in ('Download the build', 'Download the web runtime', 'Install Playwright and Chromium'):
            self.assertLess(web.index(name), web.index('Web Stack Player'), name)
        desktop = names(self.jobs['desktop'])
        self.assertLess(desktop.index('Install Playwright and Chromium'), desktop.index('Web standalone check'))

    def test_the_package_goes_to_the_checks_whatever_its_own_said(self):
        steps = self.jobs['package']['steps']
        listed = names(self.jobs['package'])
        upload = steps[listed.index('Upload the package for the checks')]
        self.assertEqual("${{ !cancelled() && env.OXT_ROOT != '' }}", upload['if'])
        self.assertEqual('package-candidate-linux-${{ matrix.arch }}', upload['with']['name'])
        self.assertEqual('dist/*', upload['with']['path'])
        self.assertEqual('error', upload['with']['if-no-files-found'])
        for name in ('Package', 'Server zip', 'Core package', 'AppImage', 'Extract the package to a neutral folder',
                     'Smoke test (package, headless)', 'Server check', 'Validate the desktop entry'):
            self.assertLess(listed.index(name), listed.index('Upload the package for the checks'), name)
        # and never under the name a release takes
        for ident in ('package',) + CHECKS:
            for step in self.jobs[ident]['steps']:
                if 'upload-artifact' in step.get('uses', ''):
                    self.assertFalse(step['with']['name'].startswith('OXT-Beyond-linux-${{ matrix.arch }}'), ident)

    def test_a_job_leaves_its_note_only_when_every_step_passed(self):
        for ident in ('package',) + CHECKS:
            steps = self.jobs[ident]['steps']
            listed = names(self.jobs[ident])
            at = listed.index("Note that this job's checks passed")
            self.assertEqual('Upload the note', listed[at + 1])
            for step in steps[at:at + 2]:
                # no "if": a step runs only when all before it passed
                self.assertNotIn('if', step, ident)
                self.assertNotIn('continue-on-error', step, ident)
            self.assertIn('echo "$GITHUB_SHA" > "$RUNNER_TEMP/passed/$PASSED-linux-$ARCH"', steps[at]['run'])
            self.assertEqual('package-passed-linux-${{ matrix.arch }}-${{ env.PASSED }}', steps[at + 1]['with']['name'])
            self.assertEqual('error', steps[at + 1]['with']['if-no-files-found'])
            # after every check: only what a failure prints again and the
            # logs come later
            for step in steps[at + 2:]:
                self.assertTrue('failure()' in step.get('if', '') or step.get('if') == 'always()', step.get('name'))
            for step in steps[:at]:
                self.assertNotIn('failure()', str(step.get('if', '')), step.get('name'))

    def test_the_last_job_wants_every_note_of_its_architecture(self):
        job = self.jobs['checked']
        self.assertEqual(sorted(['gate', 'package'] + list(CHECKS)), sorted(job['needs']))
        self.assertIn('!cancelled()', job['if'])
        rows = dict((r['arch'], r['jobs'].split()) for r in job['strategy']['matrix']['include'])
        for arch in ('x86_64', 'arm64'):
            self.assertEqual(sorted(i for i, archs in ARCHS.items() if arch in archs), sorted(rows[arch]), arch)
        listed = names(job)
        self.assertEqual(["Download the jobs' notes", 'Check that every job passed', 'Download the package',
                          'Download the Stack Player', "Add the Stack Player to the package's files",
                          'Check the files', 'Upload the package'], listed)
        for step in job['steps']:
            self.assertNotIn('continue-on-error', step)
            self.assertNotIn('always()', str(step.get('if', '')))
            self.assertNotIn('cancelled()', str(step.get('if', '')))
        notes = job['steps'][0]['with']
        self.assertEqual('package-passed-linux-${{ matrix.arch }}-*', notes['pattern'])
        self.assertTrue(notes['merge-multiple'])
        upload = job['steps'][-1]
        self.assertNotIn('if', upload)
        self.assertEqual({'name': 'OXT-Beyond-linux-${{ matrix.arch }}', 'path': 'dist/*', 'if-no-files-found': 'error',
                          'retention-days': 30, 'compression-level': 0}, upload['with'])

    def test_the_stack_player_reaches_the_x86_64_files(self):
        web = self.jobs['webchecks']['steps']
        listed = names(self.jobs['webchecks'])
        player = web[listed.index('Web Stack Player')]
        self.assertEqual('${{ env.OXT_PACKAGE_ROOT }}', player['env']['PACKAGE_ROOT'])
        self.assertIn('zip="$PACKAGE_ROOT-web-player.zip"', player['run'])
        upload = web[listed.index('Upload the Stack Player')]
        self.assertNotIn('if', upload)
        self.assertEqual('dist/*-web-player.zip', upload['with']['path'])
        self.assertEqual('error', upload['with']['if-no-files-found'])
        self.assertLess(listed.index('Upload the Stack Player'), listed.index("Note that this job's checks passed"))
        last = dict((s['name'], s) for s in self.jobs['checked']['steps'])
        self.assertEqual(upload['with']['name'], last['Download the Stack Player']['with']['name'])
        for name in ('Download the Stack Player', "Add the Stack Player to the package's files"):
            self.assertEqual("${{ matrix.arch == 'x86_64' }}", last[name]['if'])
        self.assertIn('(cd dist && sha256sum "$zip" >> SHA256SUMS)',
                      last["Add the Stack Player to the package's files"]['run'])
        self.assertIn('(cd dist && sha256sum -c SHA256SUMS)', last['Check the files']['run'])


@unittest.skipUnless(os.name == 'posix' and shutil.which('bash'), 'the steps are bash')
class Scripts(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.jobs = load()['jobs']

    def setUp(self):
        self.tmp = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.tmp)

    def run_step(self, job, name, cwd=None, **env):
        step = [s for s in self.jobs[job]['steps'] if s.get('name') == name][0]
        full = dict(os.environ, RUNNER_TEMP=self.tmp, GITHUB_SHA='a' * 40,
                    GITHUB_ENV=os.path.join(self.tmp, 'env'), GITHUB_WORKSPACE=cwd or self.tmp)
        full.update(env)
        return subprocess.run(['bash', '-e', '-o', 'pipefail', '-c', step['run']], cwd=cwd or self.tmp, env=full,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True)

    def note(self, job, arch, sha='a' * 40):
        os.makedirs(os.path.join(self.tmp, 'passed'), exist_ok=True)
        with open(os.path.join(self.tmp, 'passed', '%s-linux-%s' % (job, arch)), 'w') as f:
            f.write(sha + '\n')

    def test_the_note_is_what_the_last_job_reads(self):
        done = self.run_step('learn', "Note that this job's checks passed", ARCH='x86_64', PASSED='learn')
        self.assertEqual(0, done.returncode, done.stdout)
        for job in ('package', 'desktop', 'screenshots', 'webchecks'):
            self.note(job, 'x86_64')
        done = self.run_step('checked', 'Check that every job passed', ARCH='x86_64',
                             JOBS='package desktop screenshots webchecks learn')
        self.assertEqual(0, done.returncode, done.stdout)

    def test_a_job_that_did_not_pass_stops_the_upload(self):
        for job in ('package', 'desktop', 'webchecks', 'learn'):
            self.note(job, 'x86_64')
        self.note('screenshots', 'arm64')       # the other architecture's is not this one's
        done = self.run_step('checked', 'Check that every job passed', ARCH='x86_64',
                             JOBS='package desktop screenshots webchecks learn')
        self.assertEqual(1, done.returncode, done.stdout)
        self.assertIn('these jobs did not pass for it: screenshots', done.stdout)

    def test_no_notes_at_all(self):
        done = self.run_step('checked', 'Check that every job passed', ARCH='arm64', JOBS='package desktop screenshots')
        self.assertEqual(1, done.returncode, done.stdout)
        self.assertIn('package desktop screenshots', done.stdout)

    def test_a_note_of_another_commit_does_not_count(self):
        for job in ('package', 'desktop'):
            self.note(job, 'arm64')
        self.note('screenshots', 'arm64', sha='b' * 40)
        done = self.run_step('checked', 'Check that every job passed', ARCH='arm64', JOBS='package desktop screenshots')
        self.assertEqual(1, done.returncode, done.stdout)

    def dist(self, files):
        dist = os.path.join(self.tmp, 'work', 'dist')
        os.makedirs(dist)
        for name, data in files.items():
            with open(os.path.join(dist, name), 'wb') as f:
                f.write(data)
        subprocess.run('sha256sum %s > SHA256SUMS' % ' '.join(sorted(files)), shell=True, cwd=dist, check=True)
        return os.path.dirname(dist)

    def test_the_stack_player_is_added_with_its_checksum(self):
        work = self.dist({'OXT-Beyond-1-linux-x86_64.tar.xz': b'package', 'OXT-Beyond-1-linux-x86_64.AppImage': b'image'})
        os.makedirs(os.path.join(self.tmp, 'web-player'))
        with open(os.path.join(self.tmp, 'web-player', 'OXT-Beyond-1-web-player.zip'), 'wb') as f:
            f.write(b'player')
        with open(os.path.join(work, 'dist', 'SHA256SUMS')) as f:
            before = f.read()
        done = self.run_step('checked', "Add the Stack Player to the package's files", cwd=work, ARCH='x86_64')
        self.assertEqual(0, done.returncode, done.stdout)
        with open(os.path.join(work, 'dist', 'SHA256SUMS')) as f:
            after = f.read()
        # the lines before as they were, and the zip's last, as when the
        # package's job made it last
        self.assertTrue(after.startswith(before))
        self.assertTrue(after[len(before):].endswith('  OXT-Beyond-1-web-player.zip\n'))
        self.assertEqual(1, after[len(before):].count('\n'))
        done = self.run_step('checked', 'Check the files', cwd=work, ARCH='x86_64')
        self.assertEqual(0, done.returncode, done.stdout)
        # a second time is refused: the files must be the ones that were made
        done = self.run_step('checked', "Add the Stack Player to the package's files", cwd=work, ARCH='x86_64')
        self.assertEqual(1, done.returncode, done.stdout)

    def test_a_changed_file_is_not_uploaded(self):
        work = self.dist({'OXT-Beyond-1-linux-arm64.tar.xz': b'package'})
        with open(os.path.join(work, 'dist', 'OXT-Beyond-1-linux-arm64.tar.xz'), 'wb') as f:
            f.write(b'another')
        done = self.run_step('checked', 'Check the files', cwd=work, ARCH='arm64')
        self.assertEqual(1, done.returncode, done.stdout)

    def package(self, arch, appimage=True, without=None):
        """A dist as the job "Package" uploads it, with a small package."""
        root = os.path.join(self.tmp, 'make', 'OXT-Beyond-1')
        os.makedirs(root)
        for name in ('OXT-Beyond', 'oxt-beyond', 'install.sh', 'uninstall.sh'):
            if name == without:
                continue
            with open(os.path.join(root, name), 'w') as f:
                f.write('#!/bin/sh\n')
            os.chmod(os.path.join(root, name), 0o755)
        dist = os.path.join(self.tmp, 'work', 'dist')
        os.makedirs(dist)
        subprocess.run(['tar', '-cJf', os.path.join(dist, 'OXT-Beyond-1-linux-%s.tar.xz' % arch), '-C',
                        os.path.dirname(root), 'OXT-Beyond-1'], check=True)
        # the Core package's name ends otherwise, and is not taken for it
        with open(os.path.join(dist, 'OXT-Beyond-1-linux-%s-core.tar.xz' % arch), 'wb') as f:
            f.write(b'core')
        if appimage:
            with open(os.path.join(dist, 'OXT-Beyond-1-linux-%s.AppImage' % arch), 'wb') as f:
                f.write(b'image')
        subprocess.run('sha256sum * > SHA256SUMS', shell=True, cwd=dist, check=True)
        return os.path.dirname(dist)

    def env_written(self):
        with open(os.path.join(self.tmp, 'env')) as f:
            return dict(line.rstrip('\n').split('=', 1) for line in f)

    def test_the_downloaded_package_is_extracted_for_the_checks(self):
        work = self.package('x86_64')
        done = self.run_step('desktop', 'Extract the downloaded package', cwd=work, ARCH='x86_64')
        self.assertEqual(0, done.returncode, done.stdout)
        env = self.env_written()
        self.assertEqual(os.path.join(self.tmp, 'oxt-test', 'OXT-Beyond-1'), env['OXT_ROOT'])
        self.assertEqual('OXT-Beyond-1', env['OXT_PACKAGE_ROOT'])
        self.assertTrue(os.access(os.path.join(env['OXT_ROOT'], 'oxt-beyond'), os.X_OK))
        self.assertEqual(os.path.join(work, 'dist', 'OXT-Beyond-1-linux-x86_64.AppImage'), env['OXT_APPIMAGE'])
        self.assertTrue(os.access(env['OXT_APPIMAGE'], os.X_OK))
        self.assertTrue(os.path.isdir(os.path.join(self.tmp, 'logs')))

    def test_without_an_appimage_its_check_is_left_out(self):
        work = self.package('arm64', appimage=False)
        done = self.run_step('screenshots', 'Extract the downloaded package', cwd=work, ARCH='arm64')
        self.assertEqual(0, done.returncode, done.stdout)
        self.assertNotIn('OXT_APPIMAGE', self.env_written())

    def test_a_package_without_its_launcher_is_refused(self):
        # where a folder holds "OXT-Beyond" and "oxt-beyond" as one name (a
        # Mac's, where these tests run too) no package can lack the launcher
        # alone, and the step's refusal is shown with another of its four
        probe = os.path.join(self.tmp, 'Probe')
        open(probe, 'w').close()
        one_name = os.path.exists(os.path.join(self.tmp, 'probe'))
        os.remove(probe)
        work = self.package('x86_64', without='install.sh' if one_name else 'oxt-beyond')
        done = self.run_step('learn', 'Extract the downloaded package', cwd=work, ARCH='x86_64')
        self.assertEqual(1, done.returncode, done.stdout)
        self.assertFalse(os.path.exists(os.path.join(self.tmp, 'env')))

    def test_a_package_of_the_other_architecture_is_refused(self):
        work = self.package('arm64')
        done = self.run_step('desktop', 'Extract the downloaded package', cwd=work, ARCH='x86_64')
        self.assertNotEqual(0, done.returncode, done.stdout)


if __name__ == '__main__':
    unittest.main()
