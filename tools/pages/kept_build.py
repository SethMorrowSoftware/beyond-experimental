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

"""Keeps a test build on the site until the next release
(.github/workflows/pages.yml).

A build that is not released yet goes on the site by hand (the input
build-run). The site is built again whenever its downloads change, which
the nightlies make happen every night, and that took the newest release's
web IDE and Stack Player and so took the test build off after a few hours.
Now the site carries the test build's two zips itself, in test-build/ with
a record of them, so that the scheduled run can put the same build up
again, for as long as no newer release is there. (The builds' own
artifacts would not do: GitHub deletes them after two weeks.)

  python3 tools/pages/kept_build.py save --site DIR --release TAG --name TEXT ZIP...

puts the zips and the record in the built site DIR. TAG is the newest
release now, TEXT says which build it is.

  python3 tools/pages/kept_build.py fetch --url URL --release TAG --to DIR

reads the live site at URL. When it has a test build that was put there
while TAG was the newest release, its zips are downloaded to DIR, checked,
and its name is printed. When it has none, or a release came since, nothing
is printed. A site that cannot be read, or a zip that is not the one the
record names, is an error: the run then fails and the site stays as it is,
rather than losing the test build.
"""

import argparse
import hashlib
import json
import os
import re
import shutil
import sys
import time
import urllib.error
import urllib.request

FOLDER = 'test-build'
RECORD = 'test-build.json'
ZIP_NAME = re.compile(r'OXT-Beyond-[0-9A-Za-z.+-]+-(web-ide|web-player)\.zip')
TRIES = 4


def sha256(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            digest.update(block)
    return digest.hexdigest()


def save(site, release, name, zips):
    folder = os.path.join(site, FOLDER)
    os.makedirs(folder)
    files = {}
    for path in zips:
        base = os.path.basename(path)
        if not ZIP_NAME.fullmatch(base):
            raise SystemExit('not a web zip of OXT-Beyond: ' + base)
        shutil.copyfile(path, os.path.join(folder, base))
        files[base] = sha256(path)
    with open(os.path.join(folder, RECORD), 'w', encoding='utf-8', newline='\n') as f:
        json.dump({'name': name, 'release': release, 'files': files}, f, indent=1, sort_keys=True)
        f.write('\n')


def read(url, wait=3):
    """What is at url, or None when the site says that it has no such file."""
    for attempt in range(1, TRIES + 1):
        try:
            with urllib.request.urlopen(url, timeout=60) as answer:
                return answer.read()
        except urllib.error.HTTPError as e:
            if e.code == 404:
                return None
            error = e
        except OSError as e:
            error = e
        if attempt < TRIES:
            time.sleep(wait * attempt)
    raise SystemExit('::error::%s cannot be read (%s); the site stays as it is' % (url, error))


def fetch(url, release, to, wait=3):
    """The name of the test build to keep, its zips now in to, or ''."""
    base = url.rstrip('/') + '/' + FOLDER + '/'
    text = read(base + RECORD, wait)
    if text is None:
        return ''
    record = json.loads(text)
    if record['release'] != release:
        print('The test build %s was put up before %s: the release takes its place'
              % (record['name'], release), file=sys.stderr)
        return ''
    os.makedirs(to, exist_ok=True)
    for name, digest in sorted(record['files'].items()):
        if not ZIP_NAME.fullmatch(name):
            raise SystemExit('::error::the test build\'s record names ' + repr(name))
        data = read(base + name, wait)
        if data is None or hashlib.sha256(data).hexdigest() != digest:
            raise SystemExit('::error::%s on the site is not the test build\'s; the site stays as it is' % name)
        with open(os.path.join(to, name), 'wb') as f:
            f.write(data)
    return record['name']


def main():
    parser = argparse.ArgumentParser(description='Keeps a test build on the site until the next release.')
    commands = parser.add_subparsers(dest='command', required=True)
    one = commands.add_parser('save')
    one.add_argument('--site', required=True)
    one.add_argument('--release', required=True)
    one.add_argument('--name', required=True)
    one.add_argument('zips', nargs='+')
    one = commands.add_parser('fetch')
    one.add_argument('--url', required=True)
    one.add_argument('--release', required=True)
    one.add_argument('--to', required=True)
    args = parser.parse_args()
    if args.command == 'save':
        save(args.site, args.release, args.name, args.zips)
    else:
        print(fetch(args.url, args.release, args.to))


if __name__ == '__main__':
    main()
