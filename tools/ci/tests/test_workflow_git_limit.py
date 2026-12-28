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

"""Every workflow that checks out gives git limits for downloads that stand
still.

  python3 -m unittest discover -s tools/ci/tests -p test_workflow_git_limit.py
"""

import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

import yaml

HERE = os.path.dirname(os.path.abspath(__file__))
WORKFLOWS = os.path.join(HERE, '..', '..', '..', '.github', 'workflows')
STEP = "Limit git's fetches"


def workflows():
    """The name and the content of each workflow."""
    for path in sorted(glob.glob(os.path.join(WORKFLOWS, '*.yml'))):
        with open(path, encoding='utf-8') as f:
            yield os.path.basename(path), yaml.safe_load(f)


def checks_out(step):
    return str(step.get('uses') or '').startswith('actions/checkout@')


class GitLimit(unittest.TestCase):
    def test_every_workflow_that_checks_out_has_it(self):
        # git waits without an end for a server that sends nothing: a job was
        # cancelled after half an hour, and the packages that needed it failed.
        # An env of a workflow does not reach the ones that it calls, so each
        # has its own.
        seen = 0
        for name, doc in workflows():
            if not any(checks_out(s) for job in doc['jobs'].values() for s in job.get('steps') or []):
                continue
            seen += 1
            env = doc.get('env') or {}
            with self.subTest(name):
                self.assertEqual(env.get('GIT_HTTP_LOW_SPEED_LIMIT'), 1000)
                self.assertEqual(env.get('GIT_HTTP_LOW_SPEED_TIME'), 60)
        self.assertGreater(seen, 30)


class FetchLimit(unittest.TestCase):
    """The step in front of a check-out on Linux: a git that ends a fetch
    after three minutes, whatever it waits for."""

    def steps(self):
        return [s for _, doc in workflows() for job in doc['jobs'].values()
                for s in job.get('steps') or [] if s.get('name') == STEP]

    def test_every_job_on_linux_that_checks_out_has_it_first(self):
        for name, doc in workflows():
            for job, body in doc['jobs'].items():
                steps = body.get('steps') or []
                first = next((n for n, s in enumerate(steps) if checks_out(s)), None)
                if first is None or not re.search('ubuntu|linux', '%s %s' % (body.get('runs-on'), body.get('strategy')), re.I):
                    continue
                if 'timeout-minutes' in steps[first]:
                    continue  # ends by itself (the first job of a build)
                with self.subTest('%s, job %s' % (name, job)):
                    self.assertEqual(steps[first - 1].get('name') if first else None, STEP)

    def test_it_is_the_same_everywhere(self):
        steps = self.steps()
        self.assertGreater(len(steps), 50)
        for step in steps:
            self.assertEqual(step, steps[0])

    @unittest.skipUnless(sys.platform.startswith('linux'), 'for Linux machines')
    def test_what_it_does(self):
        run = self.steps()[0]['run']
        self.assertEqual(run.count(' 180 '), 1)
        for shell in (['bash', '-e'], ['sh', '-e']):
            with self.subTest(shell[0]), tempfile.TemporaryDirectory() as tmp:
                # the real one says what it is given, and stands still when told
                real, temp, path = (os.path.join(tmp, n) for n in ('real', 'the temp', 'path'))
                os.mkdir(real)
                os.mkdir(temp)
                with open(os.path.join(real, 'git'), 'w', encoding='utf-8') as f:
                    f.write('#!/bin/sh\nfor a; do echo "[$a]"; done\n'
                            'case " $* " in *" still "*) sleep 60;; esac\nexit 3\n')
                os.chmod(os.path.join(real, 'git'), 0o755)
                env = dict(os.environ, RUNNER_TEMP=temp, GITHUB_PATH=path,
                           PATH=real + os.pathsep + os.environ['PATH'])
                subprocess.run(shell, input=run.replace(' 180 ', ' 1 '), env=env, check=True, text=True)
                with open(path, encoding='utf-8') as f:
                    env['PATH'] = f.read().strip() + os.pathsep + env['PATH']

                def git(*args):
                    done = subprocess.run(['git', *args], env=env, stdout=subprocess.PIPE, text=True, timeout=30)
                    return done.returncode, done.stdout.split('\n')[:-1]
                self.assertEqual(git('-c', 'a.b=c d', 'fetch', 'origin'), (3, ['[-c]', '[a.b=c d]', '[fetch]', '[origin]']))
                self.assertEqual(git('log', '%s "$x"'), (3, ['[log]', '[%s "$x"]']))
                self.assertEqual(git('fetch', 'still')[0], 124)

    @unittest.skipUnless(sys.platform.startswith('linux'), 'for Linux machines')
    def test_without_git_it_does_nothing(self):
        # as in Debian's container of the Raspberry Pi OS check
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, 'path')
            env = dict(RUNNER_TEMP=tmp, GITHUB_PATH=path, PATH=os.path.join(tmp, 'none'))
            subprocess.run([shutil.which('bash'), '--noprofile', '--norc', '-e', '-o', 'pipefail'],
                           input=self.steps()[0]['run'], env=env, check=True, text=True)
            self.assertEqual(os.listdir(tmp), [])


if __name__ == '__main__':
    unittest.main()
