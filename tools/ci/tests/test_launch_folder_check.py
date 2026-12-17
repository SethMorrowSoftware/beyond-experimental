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

"""How tools/ci/launch_folder_check.sh is run: in the Linux package checks
and in the Raspberry Pi OS check, where a pull request's run only warns
(its package is main's, built before the change) and the QEMU jobs leave
it out."""

import os
import shutil
import subprocess
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
WF = os.path.join(REPO, '.github', 'workflows')


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


class Wiring(unittest.TestCase):
    def test_the_package_checks_run_it_in_the_system_part(self):
        text = read(os.path.join(WF, 'build-linux.yml'))
        self.assertIn('bash tools/ci/launch_folder_check.sh "$OXT_ROOT"', text)
        step = text[text.index('name: Launch check (folders in the file manager)'):]
        step = step[:step.index('run:')]
        self.assertIn("contains(matrix.checks, ' system ')", step)
        install = text[text.index('name: Install a file manager for the launch check'):]
        install = install[:install.index('- name: Launch check')]
        for package in ('pcmanfm', 'xdg-utils', 'dbus-x11'):
            self.assertIn(package, install)

    def test_the_pi_check_warns_on_a_pull_request_and_skips_under_qemu(self):
        wf = read(os.path.join(WF, 'pi-os-check.yml'))
        self.assertIn("OXT_LAUNCH_CHECK: ${{ github.event_name == 'pull_request' && 'warn' || '' }}", wf)
        self.assertIn('-e OXT_LAUNCH_CHECK=skip', wf)
        for name in ('tools/ci/launch_folder_check.sh', 'tools/ci/launch-folder-check.livecodescript'):
            self.assertIn('- ' + name, wf)
        pi = read(os.path.join(CI, 'pi_os_check.sh'))
        self.assertIn('bash "$here/launch_folder_check.sh" "$root" "$out/launch-folder"', pi)
        self.assertIn('"${OXT_LAUNCH_CHECK:-}" = skip', pi)
        self.assertIn('"${OXT_LAUNCH_CHECK:-}" = warn', pi)
        self.assertIn('install pcmanfm xdg-utils dbus-x11', pi)

    def test_its_script_is_beside_it(self):
        sh = read(os.path.join(CI, 'launch_folder_check.sh'))
        self.assertIn('"$here/launch-folder-check.livecodescript"', sh)
        self.assertTrue(os.path.isfile(os.path.join(CI, 'launch-folder-check.livecodescript')))
        lcs = read(os.path.join(CI, 'launch-folder-check.livecodescript'))
        for name in ('OXT_LAUNCH_LOG', 'OXT_LAUNCH_HOW', 'OXT_LAUNCH_TARGET', 'OXT_LAUNCH_WAIT'):
            self.assertIn('$' + name, lcs)
            self.assertIn(name + '=', sh)


@unittest.skipIf(os.name == 'nt' or shutil.which('bash') is None, 'a Linux script: needs bash, not Windows')
class Script(unittest.TestCase):
    def test_bash_reads_it(self):
        for name in ('launch_folder_check.sh', 'pi_os_check.sh'):
            subprocess.run(['bash', '-n', os.path.join(CI, name)], check=True)

    def test_usage(self):
        r = subprocess.run(['bash', os.path.join(CI, 'launch_folder_check.sh')],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        self.assertEqual(r.returncode, 2)
        self.assertIn('usage:', r.stderr)

    def test_no_engine_is_an_error(self):
        r = subprocess.run(['bash', os.path.join(CI, 'launch_folder_check.sh'), REPO,
                            os.path.join(REPO, 'nowhere-launch-test-out')],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        shutil.rmtree(os.path.join(REPO, 'nowhere-launch-test-out'), ignore_errors=True)
        self.assertEqual(r.returncode, 1)
        self.assertIn('no standalone engine', r.stdout)


if __name__ == '__main__':
    unittest.main()
