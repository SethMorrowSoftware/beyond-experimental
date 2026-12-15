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

"""Keep Experimental's main up to date with OXT-Beyond's main.

Everything that goes into OXT-Beyond's main is meant to reach Experimental
too. Until December 2026 that was a merge made by hand each time (#94,
#95, #98, #101, #104, ...), and a merge forgotten for a day left
Experimental's builds testing an older engine than Beyond's. This script,
run by .github/workflows/sync-beyond-main.yml, makes that merge:

  1. It fetches OXT-Beyond's main (a public repository: no token needed to
     read it) and stops if Experimental's main already has all of it, or
     if the open sync pull request already does.
  2. It merges OXT-Beyond's main into the branch sync/beyond-main: the open
     sync pull request's branch when there is one (so a fix a person
     pushed there is kept, never pushed over), otherwise a new branch from
     Experimental's main.
  3. A conflict in a test baseline (tools/ci/*baseline*.txt: one entry per
     line, kept sorted) is settled by keeping both sides' entries, sorted,
     when every line of the conflict is an entry and no entry appears on
     both sides with different text. Any other conflict stops the run with
     the files named and the commands to finish the merge by hand: nothing
     is pushed, and the run fails so that it is seen.
  4. It pushes the branch and opens the pull request, or retitles the open
     one, as ready for review, so that the builds run on it. A person
     merges it ("Create a merge commit", as the hand-made syncs were), after
     the checks; nothing here merges into main.

The pull request is opened with the token in BEYOND_SYNC_TOKEN, not the
workflow's own GITHUB_TOKEN, for two reasons: GitHub starts no workflow on
a pull request or a push made with GITHUB_TOKEN, so its builds would never
run, and GITHUB_TOKEN may not push a commit that changes
.github/workflows, which most of Beyond's merges do.

tools/ci/tests/test_sync_beyond_main.py runs the merge on throwaway
repositories.

  python3 tools/ci/sync_beyond_main.py --repo OWNER/NAME [--dry-run]
"""

import argparse
import json
import os
import re
import subprocess
import sys
import urllib.error
import urllib.request

UPSTREAM_URL = 'https://github.com/SethMorrowSoftware/OpenXTalk-Beyond'
UPSTREAM_REF = 'refs/remotes/beyond/main'
SYNC_BRANCH = 'sync/beyond-main'
BASE_BRANCH = 'main'
BASELINE_RE = re.compile(r'^tools/ci/[^/]*baseline[^/]*\.txt$')
CONFLICT_RE = re.compile(r'^<<<<<<< [^\n]*\n(.*?)^=======\n(.*?)^>>>>>>> [^\n]*\n', re.M | re.S)
PR_NUMBER_RE = re.compile(r'\(#(\d+)\)\s*$')


class Unresolved(Exception):
    pass


# --- settling a baseline's conflict -----------------------------------------

def entry_ident(line):
    """The test a baseline line names: without a leading "? " (fails only
    sometimes) and without its comment ("  # ...")."""
    text = line.split('  #', 1)[0].strip()
    if text.startswith('? '):
        text = text[2:].strip()
    return text


def is_entry(line):
    stripped = line.strip()
    return bool(stripped) and not stripped.startswith('#')


def union_hunk(ours, theirs):
    """Both sides' entries of one conflict, sorted, each once. Raises
    Unresolved when a line is not an entry (a comment, a header, a blank
    line) or when one test has a different line on each side, which is a
    choice a person makes."""
    lines = ours.splitlines() + theirs.splitlines()
    for line in lines:
        if not is_entry(line):
            raise Unresolved('a line of the conflict is not a test: %r' % line)
    by_ident = {}
    for line in lines:
        ident = entry_ident(line)
        if ident in by_ident and by_ident[ident] != line:
            raise Unresolved('%s has a different line on each side' % ident)
        by_ident[ident] = line
    return ''.join(line + '\n' for line in sorted(set(lines)))


def settle_baseline(text):
    """The text of a baseline with every conflict settled by union_hunk.
    Raises Unresolved if one cannot be."""
    if '<<<<<<< ' not in text:
        return text
    settled = CONFLICT_RE.sub(lambda m: union_hunk(m.group(1), m.group(2)), text)
    if re.search(r'^(<<<<<<<|=======|>>>>>>>)( |$)', settled, re.M):
        raise Unresolved('a conflict marker is left (a nested or unusual conflict)')
    return settled


# --- git --------------------------------------------------------------------

def git(*args, check=True, cwd=None):
    result = subprocess.run(['git'] + list(args), cwd=cwd, text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if check and result.returncode != 0:
        raise RuntimeError('git %s failed:\n%s%s' % (' '.join(args), result.stdout, result.stderr))
    return result


def is_ancestor(a, b, cwd=None):
    return git('merge-base', '--is-ancestor', a, b, check=False, cwd=cwd).returncode == 0


def upstream_commits(head, cwd=None):
    """(sha, subject) of the commits of Beyond's main that head lacks, along
    Beyond's first-parent line, oldest first."""
    out = git('log', '--first-parent', '--reverse', '--format=%H%x09%s',
              '%s..%s' % (head, UPSTREAM_REF), cwd=cwd).stdout
    return [tuple(line.split('\t', 1)) for line in out.splitlines() if line]


def through_label(commits):
    """'#749' from the newest commit's "(#749)", or its short sha."""
    sha, subject = commits[-1]
    m = PR_NUMBER_RE.search(subject)
    return '#' + m.group(1) if m else sha[:8]


def merge_message(commits):
    lines = ['Merge OXT-Beyond main through %s into Experimental' % through_label(commits), '',
             'Brings from OXT-Beyond main:', '']
    lines += ['- %s' % subject for _, subject in commits]
    return '\n'.join(lines) + '\n'


def merge_upstream(commits, cwd=None):
    """Merge Beyond's main into the checked-out branch. Returns the list of
    baselines whose conflicts were settled; raises Unresolved, with the
    merge aborted, when a conflict is left for a person."""
    result = git('merge', '--no-ff', '--no-edit', '-m', merge_message(commits).rstrip('\n'),
                 UPSTREAM_REF, check=False, cwd=cwd)
    if result.returncode == 0:
        return []
    conflicted = git('diff', '--name-only', '--diff-filter=U', cwd=cwd).stdout.split()
    if not conflicted:
        git('merge', '--abort', check=False, cwd=cwd)
        raise RuntimeError('git merge failed with no conflicted file:\n%s%s' % (result.stdout, result.stderr))
    left = [f for f in conflicted if not BASELINE_RE.match(f)]
    reasons = []
    settled = []
    for path in conflicted:
        if path in left:
            continue
        full = os.path.join(cwd or '.', path)
        try:
            with open(full, encoding='utf-8', newline='') as f:
                text = settle_baseline(f.read())
        except (Unresolved, OSError, UnicodeDecodeError) as e:
            left.append(path)
            reasons.append('%s: %s' % (path, e))
            continue
        with open(full, 'w', encoding='utf-8', newline='') as f:
            f.write(text)
        git('add', '--', path, cwd=cwd)
        settled.append(path)
    if left:
        git('merge', '--abort', check=False, cwd=cwd)
        raise Unresolved('\n'.join(['conflicts a person must settle:'] + ['  ' + f for f in sorted(left)] +
                                   (['', 'why the baselines among them were not settled:'] +
                                    ['  ' + r for r in reasons] if reasons else [])))
    message = merge_message(commits)
    message += '\nBaselines whose conflicts were settled by keeping both sides\' entries, sorted:\n\n'
    message += ''.join('- %s\n' % p for p in settled)
    git('commit', '--no-edit', '-m', message.rstrip('\n'), cwd=cwd)
    return settled


# --- GitHub -----------------------------------------------------------------

def api(method, path, token, body=None):
    request = urllib.request.Request(
        'https://api.github.com' + path, method=method,
        data=json.dumps(body).encode() if body is not None else None,
        headers={'Authorization': 'Bearer ' + token,
                 'Accept': 'application/vnd.github+json',
                 'X-GitHub-Api-Version': '2022-11-28',
                 'User-Agent': 'beyond-experimental-sync'})
    try:
        with urllib.request.urlopen(request, timeout=60) as response:
            data = response.read()
    except urllib.error.HTTPError as e:
        raise RuntimeError('%s %s: HTTP %d %s' % (method, path, e.code, e.read().decode('utf-8', 'replace')))
    return json.loads(data) if data else None


def open_sync_pull(repo, token):
    owner = repo.split('/')[0]
    pulls = api('GET', '/repos/%s/pulls?state=open&base=%s&head=%s:%s'
                % (repo, BASE_BRANCH, owner, SYNC_BRANCH), token)
    return pulls[0] if pulls else None


def pull_body(commits, settled):
    lines = ['Everything merged into OXT-Beyond\'s main since Experimental last took it, '
             'merged by `.github/workflows/sync-beyond-main.yml` '
             '(`tools/ci/sync_beyond_main.py`).', '',
             'From OXT-Beyond main:', '']
    for sha, subject in commits:
        lines.append('- %s (%s/commit/%s)' % (subject, UPSTREAM_URL, sha))
    if settled:
        lines += ['', 'Test baselines whose conflicts were settled by keeping both sides\' '
                  'entries, sorted:', '']
        lines += ['- `%s`' % p for p in settled]
    lines += ['', 'Merge it with **Create a merge commit**, after the checks, as the hand-made '
              'syncs were. A push to this branch is kept: the next run merges onto it.']
    return '\n'.join(lines) + '\n'


def summary(text):
    print(text)
    path = os.environ.get('GITHUB_STEP_SUMMARY')
    if path:
        with open(path, 'a', encoding='utf-8') as f:
            f.write(text + '\n')


# --- the run ----------------------------------------------------------------

def run(repo, token, dry_run=False):
    git('fetch', '--no-tags', UPSTREAM_URL, '+refs/heads/main:' + UPSTREAM_REF)
    git('fetch', '--no-tags', 'origin', '+refs/heads/%s:refs/remotes/origin/%s' % (BASE_BRANCH, BASE_BRANCH))
    base = 'origin/' + BASE_BRANCH
    if is_ancestor(UPSTREAM_REF, base):
        summary('Experimental\'s main has all of OXT-Beyond\'s main: nothing to do.')
        return 0

    pull = open_sync_pull(repo, token) if token else None
    if pull:
        git('fetch', '--no-tags', 'origin', '+refs/heads/%s:refs/remotes/origin/%s' % (SYNC_BRANCH, SYNC_BRANCH))
        start = 'origin/' + SYNC_BRANCH
        if is_ancestor(UPSTREAM_REF, start):
            summary('The open sync pull request #%d already has all of OXT-Beyond\'s main: '
                    'nothing to do.' % pull['number'])
            return 0
    else:
        start = base
    git('checkout', '-q', '-B', SYNC_BRANCH, start)

    commits = upstream_commits(base)
    new_commits = upstream_commits('HEAD')
    try:
        settled = merge_upstream(new_commits)
    except Unresolved as e:
        summary('OXT-Beyond\'s main does not merge into Experimental by itself; nothing was pushed.\n\n'
                '```\n%s\n```\n\nTo finish it by hand:\n\n```\n'
                'git fetch %s main\ngit checkout -B %s origin/%s\ngit merge FETCH_HEAD\n'
                '# settle the conflicts, commit, then:\ngit push -u origin %s\n```\n'
                'and open a pull request from it; the next run of this workflow carries on from '
                'that branch while its pull request is open.'
                % (e, UPSTREAM_URL, SYNC_BRANCH, SYNC_BRANCH if pull else BASE_BRANCH, SYNC_BRANCH))
        return 1

    title = 'Merge OXT-Beyond main through %s into Experimental' % through_label(commits)
    if dry_run:
        summary('Dry run: merged %d commit(s) of OXT-Beyond\'s main onto %s; not pushed.\n%s'
                % (len(new_commits), start, title))
        return 0
    if pull:
        git('push', 'origin', 'HEAD:refs/heads/' + SYNC_BRANCH)
    else:
        # No open pull request: the branch, if it is there, is a merged or
        # abandoned sync's, and this one starts again from main.
        git('push', '--force', 'origin', 'HEAD:refs/heads/' + SYNC_BRANCH)
    body = pull_body(commits, settled)
    if pull:
        api('PATCH', '/repos/%s/pulls/%d' % (repo, pull['number']), token, {'title': title, 'body': body})
        summary('Merged %d more commit(s) of OXT-Beyond\'s main into #%d: %s'
                % (len(new_commits), pull['number'], pull['html_url']))
    else:
        made = api('POST', '/repos/%s/pulls' % repo, token,
                   {'title': title, 'body': body, 'head': SYNC_BRANCH, 'base': BASE_BRANCH,
                    'draft': False, 'maintainer_can_modify': True})
        summary('Opened %s: %s' % (made['html_url'], title))
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    parser.add_argument('--repo', required=True, help='OWNER/NAME of Experimental')
    parser.add_argument('--dry-run', action='store_true',
                        help='merge locally, push nothing and open nothing')
    args = parser.parse_args(argv)
    token = os.environ.get('GH_TOKEN', '')
    if not token and not args.dry_run:
        print('::error::GH_TOKEN is empty: set the repository secret BEYOND_SYNC_TOKEN '
              '(see .github/workflows/sync-beyond-main.yml)')
        return 1
    return run(args.repo, token, args.dry_run)


if __name__ == '__main__':
    sys.exit(main())
