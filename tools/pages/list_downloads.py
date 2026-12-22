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

"""Every release the site's Downloads section offers, with its files
(.github/workflows/pages.yml):

  python3 tools/pages/list_downloads.py OUT.json

asks GitHub (through gh, which pages.yml gives its token) for the releases
of OXT-Beyond and OXT-Beyond Experimental and writes a table of the
channels that have one:

  stable                the stable release of OXT-Beyond
  preview               its preview of the next version, while it is newer
                        (pick_releases.py chooses these two)
  experimental          OXT-Beyond Experimental's newest release, by version
  nightly               OXT-Beyond's nightly build (the newest published
                        pre-release "nightly-<date>-<time>", or "nightly",
                        the first design's tag)
  experimental-nightly  OXT-Beyond Experimental's, the same

each {"repository", "tag", "published", "files"}, and prints a line
<channel>=<tag> for each. It ends with status 3 when a repository could
not be listed (the table is written all the same, without its channels),
so that a scheduled run does not take GitHub's passing failure for a
channel that went away. build_pages.py --downloads reads the table and
puts it on the site as downloads.json. A channel that has no release, or
whose release cannot be listed, is left out with a warning, so the page
goes up without it rather than not at all. The table is the same for the
same releases (its keys sorted, "published" the time GitHub gives), so
pages.yml's scheduled run compares it with the one on the site and builds
the site only when a release came, went or was replaced.
"""

import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import pick_releases  # noqa: E402

BEYOND = 'SethMorrowSoftware/OpenXTalk-Beyond'
EXPERIMENTAL = 'SethMorrowSoftware/beyond-experimental'
NIGHTLY = 'nightly'
NIGHTLY_PREFIX = 'nightly-'
# Pages of 100 releases asked for: the runtimes-*, web-* and nightly
# pre-releases sit between the versions, and a stable release has never
# been 200 releases behind the newest
PAGES = 3


def gh_api(path):
    """GitHub's answer to path, through gh, or None when it gives none."""
    try:
        out = subprocess.run(['gh', 'api', path], check=True, capture_output=True, text=True).stdout
        return json.loads(out)
    except (OSError, subprocess.CalledProcessError, ValueError) as e:
        print('::warning::gh api %s: %s' % (path, getattr(e, 'stderr', '') or e), file=sys.stderr)
        return None


def releases(api, repo):
    """repo's releases that are not drafts, newest first, or None when
    any page of them cannot be read: a list without its later pages could
    leave out the stable release, behind a hundred pre-releases."""
    found = []
    for page in range(1, PAGES + 1):
        answer = api('repos/%s/releases?per_page=100&page=%d' % (repo, page))
        if not isinstance(answer, list):
            return None
        found.extend(r for r in answer if isinstance(r, dict) and not r.get('draft'))
        if len(answer) < 100:
            break
    return found


def newest_nightly(found):
    """The tag of the newest published nightly among the releases, or ''
    (tools/ci/nightly.py keeps the newest two, so last night's links
    work until the site is built again)."""
    nightlies = [r for r in found if r.get('tag_name') == NIGHTLY
                 or (r.get('tag_name') or '').startswith(NIGHTLY_PREFIX)]
    if not nightlies:
        return ''
    return max(nightlies, key=lambda r: r.get('published_at') or '')['tag_name']


def row(repo, release):
    files = sorted(a.get('name') for a in release.get('assets') or () if isinstance(a.get('name'), str))
    return {'repository': 'https://github.com/' + repo, 'tag': release['tag_name'],
            'published': release.get('published_at') or '', 'files': files}


def listing(api=gh_api, unlisted=None):
    """The table of channels (the module's docstring), from api(path);
    the repositories that could not be listed are added to unlisted."""
    table = {}
    for repo, keys in ((BEYOND, ('stable', 'preview', 'nightly')),
                       (EXPERIMENTAL, ('experimental', 'experimental-nightly'))):
        found = releases(api, repo)
        if found is None:
            print('::warning::could not list the releases of %s; the Downloads leave out %s'
                  % (repo, ', '.join(keys)), file=sys.stderr)
            if unlisted is not None:
                unlisted.append(repo)
            continue
        by_tag = {r.get('tag_name'): r for r in found}
        stable, preview = pick_releases.pick([{'tagName': r.get('tag_name'), 'isPrerelease': r.get('prerelease')}
                                              for r in found])
        if repo == BEYOND:
            picked = {'stable': stable, 'preview': preview}
        else:
            # Experimental's newest version, whichever of the two pick()
            # put it in: its releases were pre-releases up to
            # 0.2.8-experimental.6, and from 0.2.9 its versions are
            # Beyond's, so a release may be either
            newest = max((t for t in (stable, preview) if t), key=pick_releases.order, default='')
            picked = {'experimental': newest}
        picked[keys[-1]] = newest_nightly(found)
        for key in keys:
            if picked[key]:
                table[key] = row(repo, by_tag[picked[key]])
    return table


def main():
    if len(sys.argv) != 2:
        print(__doc__, file=sys.stderr)
        sys.exit(2)
    unlisted = []
    table = listing(unlisted=unlisted)
    with open(sys.argv[1], 'w', encoding='utf-8', newline='\n') as f:
        json.dump(table, f, indent=1, sort_keys=True)
        f.write('\n')
    for key in sorted(table):
        print('%s=%s (%d files)' % (key, table[key]['tag'], len(table[key]['files'])))
    if not table:
        print('::warning::no release to offer; the front page has no Downloads section', file=sys.stderr)
    if unlisted:
        sys.exit(3)


if __name__ == '__main__':
    main()
