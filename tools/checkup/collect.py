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

"""Make one table of many reports of Beyond Checkup (tools/checkup/README.md).

  python3 tools/checkup/collect.py REPORT-OR-FOLDER... [--github REPO]
      [--csv FILE]

Prints a table in Markdown, a line for each report, and below it every test
that failed for somebody, with how many it failed for and on which systems.
--csv writes a line for each report with every value in it, for a
spreadsheet. A file that is no report is named, and left out.

--github reads the issues of a repository too, those that the checkup's button
"Report on GitHub..." made (their titles begin with "Checkup:"), with the
GitHub command line, gh. An issue without its report pasted in is named.

Reports come from people: this reads them as text, and runs nothing.
"""

import argparse
import collections
import csv
import json
import os
import re
import subprocess
import sys

PARTS = ('install', 'engine', 'text', 'response', 'speed')
WORDS = {'good': 'good', 'look': 'look', 'bad': 'PROBLEM', 'skipped': 'skipped', '': '-'}


def parse(text):
    """A report as {(section, name): value}, with (section, 'state') too, and
    the failed tests under 'tests'. None when the text is no report."""
    lines = text.replace('\r', '').lstrip('\ufeff').split('\n')
    if lines[0].strip() != 'Beyond Checkup report':
        return None
    values, tests, section = {}, [], ''
    for line in lines[1:]:
        head = re.match(r'^\[(\w+)\] ?(\w*)$', line)
        if head:
            section = head.group(1)
            values[section, 'state'] = head.group(2)
        elif section == 'words':
            values['words', 'text'] = (values.get(('words', 'text'), '') + '\n' + line).strip()
        elif '\t' in line:
            name, _, value = line.partition('\t')
            if section == 'engine' and name.startswith('   ') and '.livecodescript ' in name:
                tests.append((name.strip(), value))
            else:
                values.setdefault((section, name.strip()), value.strip())
    values['engine', 'tests'] = tests
    return values


def gather(paths):
    """(reports, files that are none), a report as (file, parsed)."""
    files, reports, others = [], [], []
    for path in paths:
        if os.path.isdir(path):
            files += [os.path.join(base, f) for base, _, names in os.walk(path) for f in names if f.lower().endswith('.txt')]
        else:
            files.append(path)
    for path in sorted(files):
        with open(path, encoding='utf-8', errors='replace') as f:
            report = parse(f.read())
        if report is None:
            others.append(path)
        else:
            reports.append((path, report))
    return reports, others


def in_issue(body):
    """The report that a user pasted into an issue, or None: from its first
    line to the end of the block it is in, or of the issue."""
    body = (body or '').replace('\r', '')
    begins = re.search(r'(?m)^Beyond Checkup report\s*$', body)
    if not begins:
        return None
    return re.split(r'(?m)^```', body[begins.start():])[0]


def from_github(repo):
    """The reports in a repository's issues, as gather gives them."""
    listed = subprocess.run(['gh', 'issue', 'list', '--repo', repo, '--state', 'all', '--limit', '1000', '--search',
                             'Checkup in:title', '--json', 'title,body,url'], stdout=subprocess.PIPE, check=True)
    reports, others = [], []
    for issue in json.loads(listed.stdout.decode('utf-8')):
        if not issue['title'].startswith('Checkup:'):
            continue
        text = in_issue(issue['body'])
        report = parse(text) if text else None
        if report is None:
            others.append(issue['url'])
        else:
            reports.append((issue['url'], report))
    return reports, others


def cell(text):
    return re.sub(r'\s+', ' ', text).replace('|', '\\|').replace('<', '&lt;').strip() or '-'


def failed(report):
    """The tests that failed for good: not those that pass by themselves."""
    return [name for name, said in report['engine', 'tests'] if not said.startswith('passes by itself')]


def markdown(reports):
    out = ['| Program (build) | System | Processor | Installation | Engine tests | Text | Responsiveness | Speed |',
           '| --- | --- | --- | --- | --- | --- | --- | --- |']
    order = sorted(reports, key=lambda r: (r[1].get(('computer', 'version'), ''), r[1].get(('computer', 'system'), '')))
    broken = collections.defaultdict(list)
    for _, r in order:
        def get(section, name):
            return cell(r.get((section, name), ''))
        states = [WORDS.get(r.get((p, 'state'), ''), r.get((p, 'state'), '')) for p in PARTS]
        if failed(r):
            states[1] += ', %d failed' % len(failed(r))
        states[4] = get('speed', 'index')
        out.append('| %s %s (%s) | %s | %s | %s |' % (get('computer', 'program'), get('computer', 'version'),
                                                     get('computer', 'build'), get('computer', 'system'),
                                                     get('computer', 'processor'), ' | '.join(states)))
        for name in failed(r):
            broken[name].append(get('computer', 'system'))
    if broken:
        out += ['', '| Test that failed | Reports | On |', '| --- | --- | --- |']
        for name, systems in sorted(broken.items(), key=lambda x: (-len(x[1]), x[0])):
            out.append('| %s | %d | %s |' % (cell(name), len(systems), '; '.join(sorted(set(systems)))))
    return '\n'.join(out)


def write_csv(reports, path):
    columns = []
    for _, r in reports:
        columns += [k for k in r if k != ('engine', 'tests') and k not in columns]
    with open(path, 'w', encoding='utf-8', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(['file'] + [(' '.join(k)).strip() for k in columns] + ['failed tests'])
        for name, r in reports:
            row = [r.get(k, '') for k in columns] + ['; '.join(failed(r))]
            # (a spreadsheet takes a text that begins so for a formula)
            writer.writerow([name if '://' in name else os.path.basename(name)] + ["'" + x if x[:1] in ('=', '+', '-', '@') else x for x in row])


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    p.add_argument('paths', nargs='*', metavar='REPORT-OR-FOLDER')
    p.add_argument('--github', metavar='REPO', action='append', default=[])
    p.add_argument('--csv')
    args = p.parse_args(argv)
    if not args.paths and not args.github:
        p.error('name a report, a folder or a repository')
    reports, others = gather(args.paths)
    for repo in args.github:
        more, without = from_github(repo)
        reports += more
        others += without
    for path in others:
        print('no report, left out: %s' % path, file=sys.stderr)
    if not reports:
        print('no reports', file=sys.stderr)
        return 1
    print(markdown(reports))
    if args.csv:
        write_csv(reports, args.csv)
    return 0


if __name__ == '__main__':
    sys.exit(main())
