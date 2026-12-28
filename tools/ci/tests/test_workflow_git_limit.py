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

"""Every workflow that checks out gives git a limit for downloads that stand
still.

  python3 -m unittest discover -s tools/ci/tests -p test_workflow_git_limit.py
"""

import glob
import os
import unittest

import yaml

HERE = os.path.dirname(os.path.abspath(__file__))
WORKFLOWS = os.path.join(HERE, '..', '..', '..', '.github', 'workflows')


class GitLimit(unittest.TestCase):
    def test_every_workflow_that_checks_out_has_it(self):
        # git waits without an end for a server that sends nothing: a job was
        # cancelled after half an hour, and the packages that needed it failed.
        # An env of a workflow does not reach the ones that it calls, so each
        # has its own.
        seen = 0
        for path in sorted(glob.glob(os.path.join(WORKFLOWS, '*.yml'))):
            with open(path, encoding='utf-8') as f:
                doc = yaml.safe_load(f)
            steps = [s for job in doc['jobs'].values() for s in job.get('steps') or []]
            if not any(str(s.get('uses') or '').startswith('actions/checkout@') for s in steps):
                continue
            seen += 1
            env = doc.get('env') or {}
            with self.subTest(os.path.basename(path)):
                self.assertEqual(env.get('GIT_HTTP_LOW_SPEED_LIMIT'), 1000)
                self.assertEqual(env.get('GIT_HTTP_LOW_SPEED_TIME'), 60)
        self.assertGreater(seen, 30)


if __name__ == '__main__':
    unittest.main()
