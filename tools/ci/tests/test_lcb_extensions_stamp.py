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

"""The build step that compiles the xTalk Builder extensions
(extensions/extensions.gyp, build_extensions) names as its output a file it
really writes: extension-utils.lc's "buildlcbextensionsstamped <stamp> ..."
writes <stamp> once every extension has built. It named only
notarealfile.txt, which nothing writes; Xcode, which records an action's
outputs in _cache/mac, saw it missing as it was the last time and skipped
the step, so a build into a wiped _build had no widgets (bwmilby,
openxtalk.org p=27422). notarealfile.txt stays beside the stamp, so that
Make and Visual Studio still run the step on every build (it reads more
files than its inputs name).

The step is RUN when OXT_BUILD_BIN names a build's folder (with
server-community, lc-compile and modules/lci): a good extension builds and
writes the stamp, a broken one fails and writes none, and plain
"buildlcbextensions" (tests/Makefile's) writes none, as before.

  python3 -m unittest discover -s tools/ci/tests -p test_lcb_extensions_stamp.py
"""

import ast
import os
import re
import subprocess
import tempfile
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
GYP = os.path.join(REPO, 'extensions', 'extensions.gyp')
UTILS = os.path.join(REPO, 'extensions', 'script-libraries', 'extension-utils', 'resources',
                     'extension-utils.lc')
STAMP = '<(SHARED_INTERMEDIATE_DIR)/lcb-extensions.stamp'


def build_action():
    with open(GYP, encoding='utf-8') as f:
        text = f.read()
    # gyp files are Python literals with comments
    text = re.sub(r'#.*', '', text)
    data = ast.literal_eval(text)
    for target in data['targets']:
        for action in target.get('actions', []):
            if action['action_name'] == 'build_extensions':
                return action
    raise AssertionError('build_extensions not found')


class TheGypStep(unittest.TestCase):
    def test_its_output_is_the_stamp_it_writes(self):
        action = build_action()
        # the stamp, and the file nobody writes, which keeps Make and
        # Visual Studio running the step on every build as before
        self.assertEqual(action['outputs'], [STAMP, 'notarealfile.txt'])
        args = action['action']
        mode = args.index('$(not_a_real_variable)buildlcbextensionsstamped')
        self.assertEqual(args[mode + 1], STAMP)
        # the rest is what "buildlcbextensions" was given before
        self.assertEqual(args[mode + 2], '../ide-support/revdocsparser.livecodescript')
        self.assertEqual(args[-1], '<@(_sources)')

    def test_the_makefile_mode_is_still_there(self):
        with open(UTILS, encoding='utf-8') as f:
            text = f.read()
        self.assertIn('case "buildlcbextensions"', text)
        self.assertIn('if tArgs[2] is "buildlcbextensionsstamped" then', text)


@unittest.skipUnless(os.environ.get('OXT_BUILD_BIN'), 'OXT_BUILD_BIN names a build folder')
class TheStepRun(unittest.TestCase):
    def run_step(self, mode, sources, tmp):
        b = os.environ['OXT_BUILD_BIN']
        out = os.path.join(tmp, 'out')
        os.makedirs(out, exist_ok=True)
        stamp = os.path.join(tmp, 'gen', 'deeper', 'lcb-extensions.stamp')
        args = [os.path.join(b, 'server-community'), UTILS, mode]
        if mode == 'buildlcbextensionsstamped':
            args.append(stamp)
        args += ['../ide-support/revdocsparser.livecodescript', out, 'false',
                 os.path.join(b, 'lc-compile'), os.path.join(b, 'modules', 'lci'), ''] + sources
        run = subprocess.run(args, cwd=os.path.join(REPO, 'extensions'), stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE, timeout=300)
        return run, out, stamp

    def test_a_good_build_writes_the_stamp(self):
        with tempfile.TemporaryDirectory() as tmp:
            run, out, stamp = self.run_step('buildlcbextensionsstamped', ['libraries/ini/ini.lcb'], tmp)
            self.assertEqual(run.returncode, 0, run.stderr)
            self.assertTrue(os.path.isdir(os.path.join(out, 'com.livecode.library.ini')))
            with open(stamp) as f:
                self.assertEqual(f.read().strip(), 'built')

    def test_a_failed_build_writes_none(self):
        with tempfile.TemporaryDirectory() as tmp:
            bad = os.path.join(tmp, 'bad.lcb')
            with open(bad, 'w') as f:
                f.write('library org.example.bad\n\nhandler broken(\nend library\n')
            run, out, stamp = self.run_step('buildlcbextensionsstamped', [bad], tmp)
            self.assertNotEqual(run.returncode, 0)
            self.assertFalse(os.path.exists(stamp))

    def test_the_plain_mode_writes_none(self):
        with tempfile.TemporaryDirectory() as tmp:
            run, out, stamp = self.run_step('buildlcbextensions', ['libraries/ini/ini.lcb'], tmp)
            self.assertEqual(run.returncode, 0, run.stderr)
            self.assertTrue(os.path.isdir(os.path.join(out, 'com.livecode.library.ini')))
            self.assertFalse(os.path.exists(os.path.join(tmp, 'gen')))


if __name__ == '__main__':
    unittest.main()
