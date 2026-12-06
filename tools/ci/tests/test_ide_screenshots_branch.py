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

"""Which builds of main the branch ide-screenshots takes its snapshots from
(tools/ci/ide_screenshots_branch.py download).

Since December 2026 a push to main starts no macOS build: main's are runs
by hand, every night (mac-nightly.yml). So the newest snapshots of each
platform are looked for among main's runs started by a push or by hand,
newest first whichever started them, with GitHub faked below.

  python3 -m unittest discover -s tools/ci/tests
"""

import json
import os
import shutil
import sys
import tempfile
import unittest
import urllib.parse
from unittest import mock

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
sys.path.insert(0, os.path.join(REPO, 'tools', 'ci'))

import ide_screenshots_branch as isb  # noqa: E402


def run(rid, created, event, sha='a' * 40):
    return {'id': rid, 'created_at': created, 'event': event, 'head_sha': sha, 'name': 'Build',
            'html_url': 'https://github.com/o/r/actions/runs/%d' % rid, 'run_number': rid,
            'conclusion': 'success', 'head_branch': 'main'}


class FakeGitHub(object):
    """Runs by workflow and event, and artifacts by run id; each question
    noted."""

    def __init__(self, runs, artifacts):
        self.runs, self.artifacts, self.asked = runs, artifacts, []

    def __call__(self, path):
        self.asked.append(path)
        base, _, query = path.partition('?')
        if base.endswith('/runs'):
            workflow = base.split('/')[-2]
            args = dict(urllib.parse.parse_qsl(query))
            # GitHub filters by one event, finished runs, the newest first
            assert args['status'] == 'completed' and args['branch'] == 'main', args
            found = [r for r in self.runs.get(workflow, []) if r['event'] == args['event']]
            found.sort(key=lambda r: r['created_at'], reverse=True)
            return {'workflow_runs': found[:int(args['per_page'])]}
        if base.endswith('/artifacts'):
            rid = int(base.split('/')[-2])
            return {'artifacts': [{'name': n, 'expired': False} for n in self.artifacts.get(rid, [])]}
        raise AssertionError(path)


class NewestRuns(unittest.TestCase):

    def test_runs_by_push_and_by_hand_newest_first(self):
        api = FakeGitHub({'build-macos.yml': [run(1, '2026-12-01T10:00:00Z', 'push'),
                                              run(3, '2026-12-03T06:23:00Z', 'workflow_dispatch'),
                                              run(2, '2026-12-02T06:23:00Z', 'workflow_dispatch'),
                                              run(4, '2026-12-03T09:00:00Z', 'pull_request')]}, {})
        with mock.patch.object(isb, 'gh_api', api):
            runs = isb.finished_runs('o/r', 'build-macos.yml', 'main', 'push,workflow_dispatch')
        # a pull request's run is not main's build
        self.assertEqual([r['id'] for r in runs], [3, 2, 1])
        self.assertEqual(len(api.asked), 2)

    def test_one_event(self):
        api = FakeGitHub({'build-linux.yml': [run(1, '2026-12-01T10:00:00Z', 'push'),
                                              run(2, '2026-12-02T10:00:00Z', 'workflow_dispatch')]}, {})
        with mock.patch.object(isb, 'gh_api', api):
            self.assertEqual([r['id'] for r in isb.finished_runs('o/r', 'build-linux.yml', 'main', 'push')], [1])

    def test_at_most_the_newest_runs(self):
        many = [run(i, '2026-12-%02dT00:00:00Z' % (i + 1), 'push' if i % 2 else 'workflow_dispatch')
                for i in range(25)]
        api = FakeGitHub({'build-macos.yml': many}, {})
        with mock.patch.object(isb, 'gh_api', api):
            runs = isb.finished_runs('o/r', 'build-macos.yml', 'main', 'push,workflow_dispatch')
        self.assertEqual([r['id'] for r in runs], list(range(24, 24 - isb.RUNS, -1)))

    def test_the_default_is_main_s_builds_by_push_and_by_hand(self):
        seen = {}

        def download(folder, repo, branch, event):
            seen.update(folder=folder, repo=repo, branch=branch, event=event)
            return 0

        with mock.patch.object(isb, 'download', download):
            self.assertEqual(isb.main(['download', '/tmp/x', '--repo', 'o/r']), 0)
        self.assertEqual((seen['branch'], seen['event']), ('main', 'push,workflow_dispatch'))


class Download(unittest.TestCase):

    def test_the_mac_snapshots_come_from_the_nightly_build(self):
        # Windows and Linux built the last push; the Macs, last night's run
        # by hand, which is newer than main's last macOS push build
        runs = {
            'build-windows.yml': [run(10, '2026-12-03T12:00:00Z', 'push')],
            'build-linux.yml': [run(20, '2026-12-03T12:00:00Z', 'push')],
            'build-macos.yml': [run(30, '2026-12-01T12:00:00Z', 'push'),
                                run(31, '2026-12-03T06:23:00Z', 'workflow_dispatch')],
        }
        artifacts = {10: ['ide-screenshots-win-x86_64'], 20: ['ide-screenshots-linux-x86_64'],
                     30: ['ide-screenshots-mac-universal-arm64', 'ide-screenshots-mac-universal-x86_64'],
                     31: ['ide-screenshots-mac-universal-arm64', 'ide-screenshots-mac-universal-x86_64']}
        api = FakeGitHub(runs, artifacts)
        folder = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, folder)
        fetched = []

        def gh(args, binary=False):
            # gh run download <id> --repo o/r --name <artifact> --dir <dest>
            fetched.append((int(args[2]), args[6]))
            os.makedirs(args[8], exist_ok=True)
            return ''

        with mock.patch.object(isb, 'gh_api', api), mock.patch.object(isb, 'gh', gh), \
                mock.patch('builtins.print'):
            self.assertEqual(isb.download(folder, 'o/r', 'main', 'push,workflow_dispatch'), 0)
        self.assertEqual(sorted(fetched), [(10, 'ide-screenshots-win-x86_64'), (20, 'ide-screenshots-linux-x86_64'),
                                           (31, 'ide-screenshots-mac-universal-arm64'),
                                           (31, 'ide-screenshots-mac-universal-x86_64')])
        with open(os.path.join(folder, 'mac-universal-arm64', 'run.json'), encoding='utf-8') as f:
            info = json.load(f)
        self.assertEqual(info['event'], 'workflow_dispatch')
        self.assertEqual(info['run_url'], 'https://github.com/o/r/actions/runs/31')


if __name__ == '__main__':
    unittest.main()
