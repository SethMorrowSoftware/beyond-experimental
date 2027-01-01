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
"""No new compiler warnings, from what the compilers print during a build.

  python3 tools/ci/compiler_warnings.py check --system NAME --log FILE...
  python3 tools/ci/compiler_warnings.py update --system NAME --log FILE...
  python3 tools/ci/compiler_warnings.py shrinks --base REF

The engine is old, and its build prints many warnings. Each has been read: those
that hid a fault are repaired, and the others are harmless. New ones would drown
among them, so tools/ci/compiler-warnings-baseline.json has how many warnings of
which kind each file has on each system, and

check     fails when a file has more of a kind than the list says, and prints
          every warning of that kind in that file, as one of them is the new one.
          Fewer are good news: it says so, and does not fail. The Linux, Windows,
          Mac, Android and web builds of .github/workflows run it.
update    writes the list of one system anew, and only makes it shorter: what is
          new is named, and not written. Code that moves to another file takes
          its warnings along: a file may get more of a kind when others have
          lost as many.
          The log of a job on GitHub does, but for the Mac's: that one leaves
          the warnings out, and the whole log is xcodebuild.log in the artifact
          build-logs-mac-arm64 or build-logs-mac-x86_64.
shrinks   fails when the list allows more of a kind on a system than the list of
          REF does. CI runs it on every pull request, with the main it finds.

What to do about a new warning: read it, as it may be right. If it is, repair the
code. If it is not, say in the code what is meant (a cast, brackets, a first
value, "[[maybe_unused]]"), which also tells the next reader. When neither will
do (a new compiler with new warnings, say), "accepted" in the list is for it:

  "accepted": [{"system": "linux", "file": "engine/src/x.cpp",
                "kind": "-Wsomething", "count": 1, "why": "..."}]

What Clang's static analyzer finds (tools/ci/static_analysis.py) is held to the
list in the same way, as the system "analyzer".

Only the repository's own files count: not thirdparty/ and prebuilt/, not the
headers of the compiler, and not what the build writes. A warning in a header
counts once, however many files include it, and a line with two warnings of a
kind counts once as well. Lines are not in the list, so that code can move.
"""

import argparse
import collections
import json
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BASELINE = os.path.join(REPO, 'tools', 'ci', 'compiler-warnings-baseline.json')
# (analyzer is no system: what tools/ci/static_analysis.py finds is held to the list as well)
SYSTEMS = ('linux', 'mac', 'windows', 'android', 'web', 'analyzer')
# Code of others, which is not for us to change
NOT_OURS = ('thirdparty/', 'prebuilt/', 'libcpptest/googletest/')
# "../../engine/src/x.cpp:12:3: warning: text [-Wkind]", of GCC and clang, and
# "[core.NullDereference]" and the like, of clang's static analyzer
UNIX = re.compile(r'(?:^|[\s\'"])([^\s:\'"]+\.\w+):(\d+)(?::\d+)?: warning: (.*?)\s*\[(-W[^\]\s]+|[a-z]\w*(?:\.\w+)+(?=\]$))\]')
# "../../engine/src/x.cpp:12:3: warning: text": GCC has a few without a name.
# (javac writes its own like this, and the "Android Java layer" workflow is for those)
UNNAMED = re.compile(r'(?:^|[\s\'"])([^\s:\'"]+\.(?!java:)\w+):(\d+)(?::\d+)?: warning: (.*)$')
# "12>D:\a\...\engine\src\x.cpp(12,3): warning C1234: text [project]", of MSVC
MSVC = re.compile(r'(?:\d+>)?\s*([^\s(][^(]*?\.\w+)\((\d+)(?:,\d+)?\)\s*: warning (C\d+): (.*?)(?:\s*\[[^\]]*\.vcxproj\])?$')
# What a log that GitHub gives has before each line, and what colours it
TIME = re.compile(r'^\ufeff?\d{4}-\d\d-\d\dT[\d:.]+Z ')
COLOUR = re.compile(r'\x1b\[[0-9;]*[mK]')


class WarningsError(Exception):
    pass


def own_files(root=REPO):
    """The files of the repository, by their names in small letters: Windows
    writes them as the project files or the #include lines do."""
    r = subprocess.run(['git', '-C', root, '-c', 'core.quotePath=false', 'ls-files'],
                       stdout=subprocess.PIPE, check=True, encoding='utf-8')
    return dict((name.lower(), name) for name in r.stdout.splitlines())


def own_name(path, files):
    """The repository's name for a path that a compiler wrote, or None. The path
    is from the folder of the build, or whole, so its start is not known."""
    parts = [part for part in path.replace('\\', '/').lower().split('/') if part not in ('', '.')]
    while '..' in parts:
        at = parts.index('..')
        del parts[max(0, at - 1):at + 1]
    for start in range(len(parts)):
        name = files.get('/'.join(parts[start:]))
        # (a bare "main.cpp" could be anyone's)
        if name and '/' in name:
            return None if name.startswith(NOT_OURS) else name
    return None


def read(lines, files):
    """The warnings in the repository's files: (file, kind) -> line -> text."""
    found = collections.defaultdict(dict)
    names = {}
    for line in lines:
        if 'warning' not in line:
            continue
        line = COLOUR.sub('', TIME.sub('', line)).rstrip()
        m = UNIX.search(line)
        if m:
            path, number, text, kind = m.groups()
        elif MSVC.search(line):
            path, number, kind, text = MSVC.search(line).groups()
        elif UNNAMED.search(line):
            path, number, text = UNNAMED.search(line).groups()
            kind = 'without a name'
        else:
            continue
        if path not in names:
            names[path] = own_name(path, files)
        if names[path]:
            found[names[path], kind].setdefault(int(number), text)
    return found


def read_logs(paths, files):
    found = collections.defaultdict(dict)
    size = 0
    for path in paths:
        with open(path, 'rb') as f:
            data = f.read()
        size += len(data)
        # (what PowerShell redirects is UTF-16)
        text = data.decode('utf-16' if data[:2] in (b'\xff\xfe', b'\xfe\xff') else 'utf-8', 'replace')
        for key, at in read(text.splitlines(), files).items():
            for number, warning in at.items():
                found[key].setdefault(number, warning)
    if not size:
        raise WarningsError('nothing in %s' % ', '.join(paths))
    return found


def load(text):
    """The list, checked for its form."""
    baseline = json.loads(text)
    for system in baseline.get('systems', {}):
        if system not in SYSTEMS:
            raise WarningsError('the list has a system "%s"; there are %s' % (system, ', '.join(SYSTEMS)))
    for entry in baseline.get('accepted', []):
        if sorted(entry) != ['count', 'file', 'kind', 'system', 'why'] or entry['system'] not in SYSTEMS \
                or not entry['why'].strip() or not isinstance(entry['count'], int):
            raise WarningsError('"accepted" needs system, file, kind, count and why: %s' % json.dumps(entry))
    return baseline


def listed(baseline, system):
    """(file, kind) -> how many the list has for a system."""
    return dict(((name, kind), count) for name, kinds in baseline.get('systems', {}).get(system, {}).items()
                for kind, count in kinds.items())


def accepted(baseline, system):
    counts = collections.Counter()
    for entry in baseline.get('accepted', []):
        if entry['system'] == system:
            counts[entry['file'], entry['kind']] += entry['count']
    return counts


def compare(found, baseline, system):
    """What is new, and what is gone: [(file, kind, how many, how many may be)]"""
    before, extra = listed(baseline, system), accepted(baseline, system)
    new, gone = [], []
    for key in sorted(set(found) | set(before)):
        now, allowed = len(found.get(key, ())), before.get(key, 0) + extra[key]
        if now > allowed:
            new.append(key + (now, allowed))
        elif now < before.get(key, 0):
            gone.append(key + (now, before.get(key, 0)))
    return new, gone


def updated(found, baseline, system):
    """The list with what is gone taken out of it, and what has moved to another
    file moved."""
    before = listed(baseline, system)
    first = system not in baseline.get('systems', {})
    room = collections.Counter()
    for (name, kind), count in before.items():
        room[kind] += count - min(count, len(found.get((name, kind), ())))
    counts = collections.defaultdict(dict)
    for (name, kind), at in sorted(found.items()):
        count = len(at) if first else min(len(at), before.get((name, kind), 0) + room[kind])
        room[kind] -= max(0, count - before.get((name, kind), 0))
        if count:
            counts[name][kind] = count
    result = dict(baseline, systems=dict(baseline.get('systems', {})))
    result['systems'][system] = counts
    return result


def written(baseline):
    """The list as text, a line for each file."""
    systems = []
    for system, names in sorted(baseline.get('systems', {}).items()):
        lines = ['   %s: %s' % (json.dumps(name), json.dumps(kinds, sort_keys=True))
                 for name, kinds in sorted(names.items())]
        systems.append('  %s: {\n%s\n  }' % (json.dumps(system), ',\n'.join(lines)))
    accepts = ['  ' + json.dumps(entry, sort_keys=True) for entry in baseline.get('accepted', [])]
    return '{\n "accepted": [%s],\n "systems": {\n%s\n }\n}\n' % (
        '\n%s\n ' % ',\n'.join(accepts) if accepts else '', ',\n'.join(systems))


def grown(baseline, base):
    """What the list allows more of than that of the base: [(system, kind, how
    many, how many before)]"""
    more = []
    for system in SYSTEMS:
        if system not in base.get('systems', {}):
            continue
        now, before = collections.Counter(), collections.Counter()
        for counts, which in ((now, baseline), (before, base)):
            for (_, kind), count in listed(which, system).items():
                counts[kind] += count
        more += [(system, kind, count, before[kind]) for kind, count in sorted(now.items()) if count > before[kind]]
    return more


def annotate(text, name=None, line=None):
    if os.environ.get('GITHUB_ACTIONS') == 'true':
        where = ' file=%s,line=%d' % (name, line) if name else ''
        print('::error%s::%s' % (where, text.replace('%', '%25').replace('\r', '').replace('\n', '%0A')))


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    sub = parser.add_subparsers(dest='command', required=True)
    for name in ('check', 'update'):
        command = sub.add_parser(name)
        command.add_argument('--system', required=True, choices=SYSTEMS)
        command.add_argument('--log', required=True, nargs='+')
    sub.add_parser('shrinks').add_argument('--base', required=True)
    args = parser.parse_args(argv)
    try:
        baseline = {}
        if os.path.exists(BASELINE):
            with open(BASELINE) as f:
                baseline = load(f.read())
        if args.command == 'shrinks':
            r = subprocess.run(['git', '-C', REPO, 'show', '%s:%s' % (
                args.base, os.path.relpath(BASELINE, REPO).replace(os.sep, '/'))],
                stdout=subprocess.PIPE, stderr=subprocess.PIPE, universal_newlines=True)
            if r.returncode:
                print('%s has no list yet' % args.base)
                return 0
            more = grown(baseline, load(r.stdout))
            for system, kind, count, before in more:
                text = 'the list allows %d of %s on %s, and allowed %d' % (count, kind, system, before)
                print('MORE ' + text)
                annotate(text)
            if more:
                print('The list only gets shorter: see the top of tools/ci/compiler_warnings.py for a warning that stays.')
            return 1 if more else 0
        found = read_logs(args.log, own_files())
    except (WarningsError, OSError, ValueError) as e:
        print('error: %s' % e, file=sys.stderr)
        return 2
    new, gone = compare(found, baseline, args.system)
    print('%d warnings in %d files of ours on %s; the list has %d' % (
        sum(len(at) for at in found.values()), len(set(name for name, _ in found)), args.system,
        sum(listed(baseline, args.system).values())))
    if args.command == 'update':
        baseline = updated(found, baseline, args.system)
        with open(BASELINE, 'w') as f:
            f.write(written(baseline))
        new = compare(found, baseline, args.system)[0]
    if gone:
        print('%d fewer than the list has: %s' % (sum(before - now for _, _, now, before in gone), (
            'taken out of it' if args.command == 'update' else 'it may be made shorter (update)')))
    for name, kind, now, before in new:
        print('NEW %s: %d of %s, and the list has %d. One of these:' % (name, now, kind, before))
        for number, text in sorted(found[name, kind].items()):
            print('    %s:%d: %s' % (name, number, text))
        number, text = sorted(found[name, kind].items())[-1 if before else 0]
        annotate('a new compiler warning (%s) in this file: %d, and there were %d. %s' % (kind, now, before, text),
                 name, number)
    if new:
        print('What to do about a new warning is at the top of tools/ci/compiler_warnings.py. (When code has moved here')
        print('from another file with its warnings, "update" moves them in the list.)')
    return 1 if new else 0


if __name__ == '__main__':
    sys.exit(main())
