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

"""The oldest macOS of a local build: OXT_MAC_DEPLOYMENT_TARGET.

Xcode 27 makes a deployment target below macOS 12 a build error, so a
local build with it has to raise config/mac.gypi's 11.0. These tests hold
the three places that take the setting (config.py, config/mac.gypi,
prebuilt/scripts/platform.inc) to it, and hold the default, which CI and
releases build with, to what it was: unset, config.py passes nothing and
every binary records macOS 11.0 and SDK 11.0, as build-macos.yml's
Verify step checks.

Runs on any host with Python 3 (config.py is imported, not run: gyp needs
Python 2); the platform.inc test needs bash, and is skipped on
Windows.
"""

import importlib.util
import io
import os
import re
import shutil
import subprocess
import unittest
import warnings
from contextlib import redirect_stdout

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))


def read(*path):
    with open(os.path.join(REPO, *path), encoding='utf-8') as f:
        return f.read()


def load_config():
    spec = importlib.util.spec_from_file_location('oxt_config_mac', os.path.join(REPO, 'config.py'))
    module = importlib.util.module_from_spec(spec)
    with warnings.catch_warnings():
        warnings.simplefilter('ignore')
        spec.loader.exec_module(module)
    return module


CONFIG = load_config()


class ConfigPy(unittest.TestCase):

    def args(self, target):
        out = io.StringIO()
        with redirect_stdout(out):
            return CONFIG.mac_deployment_args({'OXT_MAC_DEPLOYMENT_TARGET': target})

    def refused(self, target):
        out = io.StringIO()
        with redirect_stdout(out), self.assertRaises(SystemExit) as cm:
            CONFIG.mac_deployment_args({'OXT_MAC_DEPLOYMENT_TARGET': target})
        self.assertEqual(cm.exception.code, 1)
        return out.getvalue()

    def test_unset_passes_nothing(self):
        # CI and releases: config/mac.gypi's defaults stand, as before
        self.assertEqual(self.args(None), [])
        self.assertEqual(self.args(''), [])

    def test_a_newer_macos_sets_the_minimum_and_the_sdk(self):
        self.assertEqual(self.args('12.0'),
                         ['-Dmac_deployment_target=12.0', '-Dmac_sdk_version=12.0'])
        self.assertEqual(self.args('12'),
                         ['-Dmac_deployment_target=12.0', '-Dmac_sdk_version=12.0'])
        self.assertEqual(self.args('13.5.1'),
                         ['-Dmac_deployment_target=13.5.1', '-Dmac_sdk_version=13.5.1'])

    def test_older_than_the_release_floor_is_refused(self):
        self.assertIn('older than macOS 11.0', self.refused('10.15'))
        self.assertIn('older than macOS 11.0', self.refused('10.13'))

    def test_not_a_version_is_refused(self):
        for bad in ('twelve', '12.0.0.0', '12.', ' 12.0', '12.0;rm'):
            self.assertIn('must be a macOS version', self.refused(bad), bad)

    def test_the_floor_is_mac_gypis_default(self):
        gypi = read('config', 'mac.gypi')
        default = re.search(r"'mac_deployment_target%': '([^']+)'", gypi).group(1)
        self.assertEqual(CONFIG.MAC_DEFAULT_DEPLOYMENT_TARGET, default)
        self.assertEqual(default, '11.0')

    def test_the_environment_is_read(self):
        self.assertIn("'OXT_MAC_DEPLOYMENT_TARGET',", read('config.py'))
        old = os.environ.get('OXT_MAC_DEPLOYMENT_TARGET')
        os.environ['OXT_MAC_DEPLOYMENT_TARGET'] = '12.0'
        try:
            opts = {}
            CONFIG.process_env_options(opts)
        finally:
            if old is None:
                del os.environ['OXT_MAC_DEPLOYMENT_TARGET']
            else:
                os.environ['OXT_MAC_DEPLOYMENT_TARGET'] = old
        self.assertEqual(opts['OXT_MAC_DEPLOYMENT_TARGET'], '12.0')

    def test_the_gyp_option_is_the_same_setting(self):
        opts = {'OXT_MAC_DEPLOYMENT_TARGET': None, 'FORMATS': []}
        CONFIG.process_arg_options(opts, ['--platform', 'mac',
                                          '-Dmac_deployment_target=12.0', '-Dother=1'])
        self.assertEqual(opts['OXT_MAC_DEPLOYMENT_TARGET'], '12.0')
        # taken out of the options passed straight to gyp, so that the
        # SDK version follows it
        self.assertEqual(opts['GYP_OPTIONS'], ['-Dother=1'])


class MacGypi(unittest.TestCase):

    def test_defaults_can_be_overridden(self):
        # gyp lets a -D option win only over a variable defined with %
        gypi = read('config', 'mac.gypi')
        self.assertIn("'mac_deployment_target%': '11.0',", gypi)
        self.assertIn("'mac_sdk_version%': '11.0',", gypi)
        self.assertNotIn("'mac_deployment_target':", gypi)

    def test_the_linker_records_both(self):
        gypi = read('config', 'mac.gypi')
        self.assertIn("'MACOSX_DEPLOYMENT_TARGET': '<(mac_deployment_target)',", gypi)
        flags = re.search(r"'-Wl,-platform_version',\s*'-Wl,macos',\s*'-Wl,([^']+)',\s*'-Wl,([^']+)',",
                          gypi)
        self.assertIsNotNone(flags)
        self.assertEqual(flags.groups(), ('<(mac_deployment_target)', '<(mac_sdk_version)'))


# Not on Windows, as in test_android_engine.py: the bash there may be
# WSL's, which runs in another system with another environment
BASH = shutil.which('bash') if os.name != 'nt' else None


@unittest.skipIf(BASH is None, 'needs bash (not on Windows)')
class PlatformInc(unittest.TestCase):

    def osxmin(self, arch, target):
        # Only the mac case's choice of OSXMIN, cut out of the file: the
        # rest calls xcrun
        inc = read('prebuilt', 'scripts', 'platform.inc')
        start = inc.index('if [ "${ARCH}" == "arm64" ] ; then\n\t\t\t\tOSXMIN')
        end = inc.index('CC_BASE="$(xcrun')
        env = {'PATH': os.environ.get('PATH', ''), 'ARCH': arch}
        if target is not None:
            env['OXT_MAC_DEPLOYMENT_TARGET'] = target
        out = subprocess.run([BASH, '-c', inc[start:end] + '\necho "$OSXMIN"'],
                             env=env, capture_output=True, text=True, check=True)
        return out.stdout.strip()

    def test_unset_keeps_each_architectures_minimum(self):
        self.assertEqual(self.osxmin('arm64', None), '11.0')
        self.assertEqual(self.osxmin('x86_64', None), '10.13')
        self.assertEqual(self.osxmin('arm64', ''), '11.0')

    def test_set_raises_it(self):
        self.assertEqual(self.osxmin('arm64', '12.0'), '12.0')
        self.assertEqual(self.osxmin('x86_64', '12.0'), '12.0')


if __name__ == '__main__':
    unittest.main()
