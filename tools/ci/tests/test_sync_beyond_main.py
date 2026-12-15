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

"""tools/ci/sync_beyond_main.py: the merge of OXT-Beyond's main into
Experimental, run on throwaway repositories, and the workflow that runs it.

The baseline conflict below is the one the hand-made sync of 15 December
2026 met in tools/ci/android-tests-baseline-9.6.3.txt: Experimental's
constant-expression entries and Beyond's repeat-sequence entries at the
same place.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import shutil
import stat
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
REPO = os.path.dirname(REPO)
sys.path.insert(0, os.path.join(REPO, 'tools', 'ci'))

import sync_beyond_main as sync  # noqa: E402

BASELINE = 'tools/ci/android-tests-baseline-9.6.3.txt'
HEADER = '# Android test suite: tests known to fail.\n\n'
COMMON_A = 'lcs: core/chunks/cut: TestCutVar\n'
COMMON_Z = 'lcs: core/control/repeat: TestRepeatForEachChar\n'
OURS = ('lcs: core/constants/expressions: TestArrays  # new in beyond-experimental (#10)\n'
        'lcs: core/control/compiled-constants: TestCompiled  # new in beyond-experimental (#10)\n')
THEIRS = 'lcs: core/control/repeat-sequence: TestALongSequence  # anomaly 16449\n'


def git(cwd, *args):
    return subprocess.run(['git'] + list(args), cwd=cwd, check=True, text=True,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout


def write(root, path, text):
    full = os.path.join(root, path)
    os.makedirs(os.path.dirname(full) or root, exist_ok=True)
    with open(full, 'w', encoding='utf-8', newline='') as f:
        f.write(text)


def remove_tree(path):
    # git makes its object files read-only, and Windows will not delete a
    # read-only file: make every file writable first
    for root, dirs, files in os.walk(path):
        for name in files:
            os.chmod(os.path.join(root, name), stat.S_IWRITE | stat.S_IREAD)
    shutil.rmtree(path)


def read(path):
    with open(path, encoding='utf-8', newline='') as f:
        return f.read()


def commit(root, message, files):
    for path, text in files.items():
        write(root, path, text)
    git(root, 'add', '-A')
    git(root, 'commit', '-q', '-m', message)


class SettleBaseline(unittest.TestCase):

    def conflict(self, ours, theirs):
        return (HEADER + COMMON_A + '<<<<<<< HEAD\n' + ours + '=======\n' + theirs +
                '>>>>>>> beyond/main\n' + COMMON_Z)

    def test_both_sides_kept_sorted(self):
        got = sync.settle_baseline(self.conflict(THEIRS, OURS))
        self.assertEqual(got, HEADER + COMMON_A + OURS + THEIRS + COMMON_Z)

    def test_same_line_on_both_sides_once(self):
        got = sync.settle_baseline(self.conflict(OURS, OURS + THEIRS))
        self.assertEqual(got, HEADER + COMMON_A + OURS + THEIRS + COMMON_Z)

    def test_one_side_empty(self):
        got = sync.settle_baseline(self.conflict('', THEIRS))
        self.assertEqual(got, HEADER + COMMON_A + THEIRS + COMMON_Z)

    def test_no_conflict_unchanged(self):
        text = HEADER + COMMON_A + COMMON_Z
        self.assertEqual(sync.settle_baseline(text), text)

    def test_different_comment_on_each_side_is_a_persons_choice(self):
        with self.assertRaises(sync.Unresolved):
            sync.settle_baseline(self.conflict(
                'lcs: a: T  # one reason\n', 'lcs: a: T  # another reason\n'))

    def test_sometimes_mark_on_one_side_is_a_persons_choice(self):
        with self.assertRaises(sync.Unresolved):
            sync.settle_baseline(self.conflict('lcs: a: T\n', '? lcs: a: T\n'))

    def test_a_comment_line_is_a_persons_choice(self):
        with self.assertRaises(sync.Unresolved):
            sync.settle_baseline(self.conflict('# a new header\n', THEIRS))

    def test_a_blank_line_is_a_persons_choice(self):
        with self.assertRaises(sync.Unresolved):
            sync.settle_baseline(self.conflict('\n', THEIRS))


class Labels(unittest.TestCase):

    def test_through_the_newest_pull_request(self):
        commits = [('a' * 40, 'Engine: one (#753)'), ('b' * 40, 'Faster workers (#749)')]
        self.assertEqual(sync.through_label(commits), '#749')
        self.assertIn('through #749 into Experimental', sync.merge_message(commits))

    def test_a_commit_without_a_number_is_named_by_its_sha(self):
        self.assertEqual(sync.through_label([('0123456789' + 'a' * 30, 'Hand-made fix')]), '01234567')


class Merge(unittest.TestCase):
    """The merge on throwaway repositories: Beyond's main, and Experimental's
    main that has diverged from it."""

    def setUp(self):
        if not shutil.which('git'):
            self.skipTest('git is not installed')
        self.tmp = tempfile.mkdtemp()
        self.addCleanup(remove_tree, self.tmp)
        self.up = os.path.join(self.tmp, 'beyond')
        self.exp = os.path.join(self.tmp, 'experimental')
        for root in (self.up,):
            os.makedirs(root)
            git(root, 'init', '-q', '-b', 'main')
            self.identity(root)
        commit(self.up, 'Start (#1)', {BASELINE: HEADER + COMMON_A + COMMON_Z,
                                      'engine/a.cpp': 'one\n', 'engine/b.cpp': 'one\n'})
        git(self.tmp, 'clone', '-q', self.up, self.exp)
        self.identity(self.exp)
        self.cwd = os.getcwd()
        os.chdir(self.exp)
        self.addCleanup(os.chdir, self.cwd)

    def identity(self, root):
        git(root, 'config', 'user.name', 'Test')
        git(root, 'config', 'user.email', 'test@example.invalid')
        git(root, 'config', 'commit.gpgsign', 'false')

    def fetch_upstream(self):
        git(self.exp, 'fetch', '-q', self.up, '+refs/heads/main:' + sync.UPSTREAM_REF)
        return sync.upstream_commits('HEAD')

    def test_a_clean_merge(self):
        commit(self.exp, 'Experimental only (#10)', {'engine/a.cpp': 'two\n'})
        commit(self.up, 'Beyond fix (#753)', {'engine/b.cpp': 'two\n'})
        commit(self.up, 'Beyond faster (#749)', {'engine/c.cpp': 'new\n'})
        commits = self.fetch_upstream()
        self.assertEqual([s for _, s in commits], ['Beyond fix (#753)', 'Beyond faster (#749)'])
        self.assertEqual(sync.merge_upstream(commits), [])
        self.assertTrue(sync.is_ancestor(sync.UPSTREAM_REF, 'HEAD'))
        self.assertEqual(git(self.exp, 'log', '-1', '--format=%s'),
                         'Merge OXT-Beyond main through #749 into Experimental\n')
        self.assertEqual(read('engine/a.cpp'), 'two\n')
        self.assertEqual(read('engine/c.cpp'), 'new\n')

    def test_a_baseline_conflict_is_settled(self):
        commit(self.exp, 'Constant expressions (#10)', {BASELINE: HEADER + COMMON_A + OURS + COMMON_Z})
        commit(self.up, 'Repeat in key order (#748)', {BASELINE: HEADER + COMMON_A + THEIRS + COMMON_Z})
        commits = self.fetch_upstream()
        self.assertEqual(sync.merge_upstream(commits), [BASELINE])
        self.assertEqual(read(BASELINE), HEADER + COMMON_A + OURS + THEIRS + COMMON_Z)
        self.assertEqual(git(self.exp, 'status', '--porcelain'), '')
        self.assertIn(BASELINE, git(self.exp, 'log', '-1', '--format=%B'))
        self.assertTrue(sync.is_ancestor(sync.UPSTREAM_REF, 'HEAD'))

    def test_any_other_conflict_stops_with_nothing_changed(self):
        commit(self.exp, 'Experimental (#10)', {'engine/a.cpp': 'ours\n',
                                                BASELINE: HEADER + COMMON_A + OURS + COMMON_Z})
        commit(self.up, 'Beyond (#753)', {'engine/a.cpp': 'theirs\n',
                                          BASELINE: HEADER + COMMON_A + THEIRS + COMMON_Z})
        before = git(self.exp, 'rev-parse', 'HEAD')
        commits = self.fetch_upstream()
        with self.assertRaises(sync.Unresolved) as caught:
            sync.merge_upstream(commits)
        self.assertIn('engine/a.cpp', str(caught.exception))
        self.assertNotIn(BASELINE, str(caught.exception))
        self.assertEqual(git(self.exp, 'rev-parse', 'HEAD'), before)
        self.assertEqual(git(self.exp, 'status', '--porcelain'), '')

    def test_an_unsettleable_baseline_stops(self):
        commit(self.exp, 'Experimental (#10)', {BASELINE: HEADER + COMMON_A + 'lcs: a: T  # one\n' + COMMON_Z})
        commit(self.up, 'Beyond (#753)', {BASELINE: HEADER + COMMON_A + 'lcs: a: T  # two\n' + COMMON_Z})
        commits = self.fetch_upstream()
        with self.assertRaises(sync.Unresolved) as caught:
            sync.merge_upstream(commits)
        self.assertIn(BASELINE, str(caught.exception))
        self.assertIn('different line on each side', str(caught.exception))
        self.assertEqual(git(self.exp, 'status', '--porcelain'), '')


class Workflow(unittest.TestCase):

    def setUp(self):
        try:
            import yaml
        except ImportError:
            self.skipTest('PyYAML is not installed')
        with open(os.path.join(REPO, '.github', 'workflows', 'sync-beyond-main.yml'), encoding='utf-8') as f:
            self.flow = yaml.safe_load(f)
        self.job = self.flow['jobs']['sync']

    def test_runs_only_in_experimental(self):
        # Beyond's own main never gets this file, but a copy that reached
        # it, or a fork, must do nothing.
        self.assertEqual(self.job['if'], "github.repository == 'SethMorrowSoftware/beyond-experimental'")

    def test_its_own_token_is_read_only(self):
        self.assertEqual(self.flow['permissions'], {'contents': 'read'})
        self.assertNotIn('permissions', self.job)

    def test_runs_on_a_schedule_and_by_hand_only(self):
        triggers = self.flow[True] if True in self.flow else self.flow['on']
        self.assertEqual(set(triggers), {'schedule', 'workflow_dispatch'})

    def test_one_run_at_a_time_never_cancelled(self):
        self.assertFalse(self.flow['concurrency']['cancel-in-progress'])

    def test_pushes_and_opens_with_the_sync_token(self):
        text = repr(self.job['steps'])
        self.assertIn('secrets.BEYOND_SYNC_TOKEN', text)
        self.assertNotIn('secrets.GITHUB_TOKEN', text)
        self.assertNotIn('github.token', text)

    def test_no_build_waits_for_it(self):
        # it builds nothing: a change to it or its script starts no build
        for wf in ('build-windows.yml', 'build-linux.yml', 'build-macos.yml'):
            text = read(os.path.join(REPO, '.github', 'workflows', wf))
            self.assertIn("- '.github/workflows/sync-beyond-main.yml'", text, wf)
            self.assertIn("- 'tools/ci/sync_beyond_main.py'", text, wf)


if __name__ == '__main__':
    unittest.main()
