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
"""What of the engine the tests run, and what none of them does.

  python3 tools/ci/engine_coverage.py report --build DIR --data [NAME=]DIR...
      [--out FILE] [--json FILE] [--gcov GCOV] [--jobs N]

An engine that is built with GCC's --coverage counts how often each of its
lines is run, and adds that to a file for each of its source files when it
ends. This reads those files and says, for each part of the engine (those of
engine_map.py), how much of it was run and which functions were not run at
all. Those that take an OXTExecContext, which is how a command, a function or a
property of a script comes to the engine's own code, are named first: they are
what a script can see change without any test that notices.

A part that no test runs is one to write tests for before it is changed
(docs/development/engine-modernization-plan.md, section 1). The numbers are for that,
not a score: a line that was run has not been checked by anyone.

--build is the folder that make ran in (build-linux-x86_64/livecode), with the
.gcno files that the compiler wrote beside the objects. --data is a folder that
the engines were told to write to (GCOV_PREFIX), given once for each kind of
test; NAME is what the report calls it. BUILDING.md, "What the tests run", has
the commands.

An object that no engine wrote counts for, because nothing started the engine
it is in, counts as not run. The code of the other systems is not in a Linux
build: the report ends with the names of those files.
"""

import argparse
import collections
import concurrent.futures
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))

# A function that a script's words come to: the context of what runs is the
# first thing it is given (what comes before its own parentheses may name
# others: an operator is a template over the functions that do the work)
SCRIPT = re.compile(r'\(OXTExecContext\s*&')

COMPILED = ('.cpp', '.c', '.mm', '.m')


class CoverageError(Exception):
    pass


def link_notes(data, build):
    """Put each .gcno file of the build beside its .gcda file in data, where
    gcov looks for it, and return {.gcda file: .gcno file of the build}. One
    whose source the build does not have (of another checkout, say) is an
    error: its numbers would be left out without a word."""
    found, lost = {}, []
    prefix, inside = os.path.abspath(data), os.path.abspath(build) + os.sep
    for folder, _, names in os.walk(prefix):
        for name in names:
            if not name.endswith('.gcda'):
                continue
            path = os.path.join(folder, name)
            beside = path[:-5] + '.gcno'
            if path.startswith(inside) and os.path.exists(beside):
                found[path] = beside  # what an engine wrote without GCOV_PREFIX
                continue
            # (GCOV_PREFIX puts the object's whole path below the folder)
            original = os.sep + os.path.relpath(path, prefix)
            notes = original[:-5] + '.gcno'
            if not original.startswith(inside) or not os.path.exists(notes):
                lost.append(original)
                continue
            if not os.path.lexists(beside):
                os.symlink(notes, beside)
            found[path] = notes
    if lost:
        raise CoverageError('%d counts are of objects that are not in %s, %s the first' % (
            len(lost), build, sorted(lost)[0]))
    if not found:
        raise CoverageError('%s has no .gcda files: was the engine built with --coverage, and '
                            'was GCOV_PREFIX set to it?' % data)
    return found


def run_gcov(gcov, path):
    done = subprocess.run([gcov, '--json-format', '--stdout', '--demangled-names', path],
                          cwd=os.path.dirname(path), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    said = done.stderr.decode('utf-8', 'replace').strip()
    if done.returncode:
        raise CoverageError('gcov failed for %s: %s' % (path, said))
    if 'mismatch' in said:
        # An engine that ends while the size of its files is limited (a test
        # of a full disk does that) writes half of its counts over the old
        # ones. What engines count after it is thrown away
        raise CoverageError('%s was damaged (%s): remove it, and run the tests again without those '
                            'that limit the size of files' % (path, said.splitlines()[0]))
    return done.stdout.decode('utf-8', 'replace')


def documents(text):
    """The JSON documents of gcov's output, one after the other."""
    decoder, at = json.JSONDecoder(), 0
    while True:
        while at < len(text) and text[at].isspace():
            at += 1
        if at == len(text):
            return
        document, at = decoder.raw_decode(text, at)
        yield document


class Counts:
    """How often the lines and functions of each source file were run."""

    def __init__(self):
        self.lines = collections.defaultdict(lambda: collections.defaultdict(int))
        self.functions = collections.defaultdict(dict)

    def add(self, document, root=REPO, wanted=('engine/src/', 'engine/include/')):
        base = document.get('current_working_directory', '')
        for entry in document['files']:
            name = os.path.relpath(os.path.normpath(os.path.join(base, entry['file'])), root)
            name = name.replace(os.sep, '/')
            if not name.startswith(wanted):
                continue
            lines = self.lines[name]
            for line in entry['lines']:
                lines[line['line_number']] += line['count']
            functions = self.functions[name]
            for function in entry['functions']:
                key = (function['start_line'], function['start_column'], function['demangled_name'])
                known = functions.setdefault(key, {'end': function['end_line'], 'count': 0})
                known['count'] += function['execution_count']

    def update(self, other):
        for name, lines in other.lines.items():
            for line, count in lines.items():
                self.lines[name][line] += count
        for name, functions in other.functions.items():
            for key, value in functions.items():
                known = self.functions[name].setdefault(key, {'end': value['end'], 'count': 0})
                known['count'] += value['count']

    def not_run(self, name):
        """The functions of a file that were not run, as (line, signature).
        A small function is copied into those that call it before GCC counts
        its calls, but the counts of its lines come with it: it was run when
        one of them was."""
        lines = self.lines[name]
        found = []
        for (start, _, signature), value in sorted(self.functions[name].items()):
            if value['count'] or any(lines.get(line, 0) for line in range(start, value['end'] + 1)):
                continue
            found.append((start, signature))
        return found


def _collect_one(job):
    gcov, path, root = job
    counts = Counts()
    for document in documents(run_gcov(gcov, path)):
        counts.add(document, root)
    return (dict((n, dict(l)) for n, l in counts.lines.items()), dict(counts.functions))


def collect(paths, gcov='gcov', jobs=None, root=REPO):
    """The counts of some .gcda files, or of .gcno files that have none."""
    total = Counts()
    with concurrent.futures.ProcessPoolExecutor(jobs or os.cpu_count()) as pool:
        for lines, functions in pool.map(_collect_one, [(gcov, path, root) for path in paths], chunksize=4):
            part = Counts()
            part.lines.update(lines)
            part.functions.update(functions)
            total.update(part)
    return total


def never_started(build, seen):
    """The .gcno files of the engine's objects that no data has counts for."""
    found = []
    for folder, _, names in os.walk(os.path.abspath(build)):
        if 'engine' not in os.path.relpath(folder, build).split(os.sep):
            continue
        found += [os.path.join(folder, n) for n in names if n.endswith('.gcno')]
    return sorted(set(found) - set(seen))


def parts(root=REPO):
    """{file of engine/: the part of the engine it belongs to}, and the
    systems that a file is of, where it is not of all."""
    sys.path.insert(0, os.path.join(root, 'tools', 'ci', 'tests'))
    try:
        import engine_map
    finally:
        sys.path.pop(0)
    listed = engine_map.groups(engine_map.read(os.path.join(root, 'engine', 'engine-sources.gypi')))
    return (dict(('engine/' + name, group) for name, group in listed.items()),
            engine_map.platform_of)


def summary(counts, by_name, root=REPO):
    """What the report says, as plain data: {'parts': {part: {...}}, 'absent':
    {part: [files that this build does not compile]}}."""
    group_of, _ = parts(root)
    found = collections.OrderedDict()
    for name in sorted(counts.lines, key=lambda n: (group_of.get(n, ''), n)):
        lines = counts.lines[name]
        part = found.setdefault(group_of.get(name) or 'in no part', {
            'lines': 0, 'run': 0, 'functions': 0, 'not_run': 0, 'script_functions': 0,
            'script_not_run': 0, 'by': dict((n, 0) for n in by_name), 'files': collections.OrderedDict()})
        missing = counts.not_run(name)
        scripts = [f for f in counts.functions[name] if from_scripts(f[2])]
        entry = {
            'lines': len(lines), 'run': sum(1 for c in lines.values() if c),
            'functions': len(counts.functions[name]), 'script_functions': len(scripts),
            'not_run': [{'line': line, 'function': signature, 'script': from_scripts(signature)}
                        for line, signature in missing],
        }
        part['files'][name] = entry
        for key in ('lines', 'run', 'functions', 'script_functions'):
            part[key] += entry[key]
        part['not_run'] += len(missing)
        part['script_not_run'] += sum(1 for f in entry['not_run'] if f['script'])
        for kind, other in by_name.items():
            part['by'][kind] += sum(1 for line in lines if other.lines.get(name, {}).get(line, 0))
    absent = {}
    for name, group in sorted(group_of.items()):
        if name.endswith(COMPILED) and name not in counts.lines:
            absent.setdefault(group, []).append(name)
    return {'parts': found, 'absent': absent}


def percent(part, whole):
    return '%d%%' % (100.0 * part / whole) if whole else '-'


def short(signature):
    """A signature without its parameters' types, for a list to read."""
    depth, end = 0, len(signature)
    for at in range(len(signature) - 1, -1, -1):
        if signature[at] == ')':
            depth += 1
        elif signature[at] == '(':
            depth -= 1
            if depth == 0:
                end = at
                break
    return signature[:end]


def from_scripts(signature):
    return bool(SCRIPT.match(signature, len(short(signature))))


def markdown(result):
    kinds = []
    for part in result['parts'].values():
        kinds = list(part['by'])
        break
    out = ['# What the tests run of the engine', '',
           '| Part | Lines | Run |%s Functions | Not run | What scripts reach | Not run |' % (
               ''.join(' %s |' % k for k in kinds) if len(kinds) > 1 else ''),
           '| --- | ---: | ---: |%s ---: | ---: | ---: | ---: |' % (
               ' ---: |' * len(kinds) if len(kinds) > 1 else '')]
    total = collections.Counter()
    for name, part in result['parts'].items():
        for key in ('lines', 'run', 'functions', 'not_run', 'script_functions', 'script_not_run'):
            total[key] += part[key]
        for kind in kinds:
            total['by ' + kind] += part['by'][kind]
        out.append('| %s | %d | %s |%s %d | %d | %d | %d |' % (
            name, part['lines'], percent(part['run'], part['lines']),
            ''.join(' %s |' % percent(part['by'][k], part['lines']) for k in kinds) if len(kinds) > 1 else '',
            part['functions'], part['not_run'], part['script_functions'], part['script_not_run']))
    out.append('| **All** | %d | %s |%s %d | %d | %d | %d |' % (
        total['lines'], percent(total['run'], total['lines']),
        ''.join(' %s |' % percent(total['by ' + k], total['lines']) for k in kinds) if len(kinds) > 1 else '',
        total['functions'], total['not_run'], total['script_functions'], total['script_not_run']))
    out += ['', '## What scripts reach, and no test runs', '']
    for name, part in result['parts'].items():
        if not part['script_not_run']:
            continue
        out += ['### %s' % name, '']
        for path, entry in part['files'].items():
            names = [short(f['function']) for f in entry['not_run'] if f['script']]
            if names:
                out.append('- `%s` (%d of %d): %s' % (
                    path[len('engine/'):], len(names), entry['script_functions'],
                    ', '.join('`%s`' % n for n in names)))
        out.append('')
    if result.get('absent'):
        out += ['## Not in this build', '',
                'Files of the other systems, and those that no product of this build has:', '']
        for name, files in sorted(result['absent'].items()):
            out.append('- %s (%d): %s' % (name, len(files), ', '.join(
                '`%s`' % f[len('engine/'):] for f in files)))
        out.append('')
    return '\n'.join(out) + '\n'


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    commands = parser.add_subparsers(dest='command', required=True)
    report = commands.add_parser('report')
    report.add_argument('--build', required=True)
    report.add_argument('--data', required=True, action='append')
    report.add_argument('--out')
    report.add_argument('--json')
    report.add_argument('--gcov', default='gcov')
    report.add_argument('--jobs', type=int)
    args = parser.parse_args(argv)
    try:
        by_name, total, seen = collections.OrderedDict(), Counts(), set()
        for data in args.data:
            name, _, folder = data.rpartition('=')
            paths = link_notes(folder, args.build)
            counts = collect(paths, args.gcov, args.jobs)
            by_name[name or os.path.basename(os.path.normpath(folder))] = counts
            total.update(counts)
            seen.update(paths.values())
        total.update(collect(never_started(args.build, seen), args.gcov, args.jobs))
        result = summary(total, by_name)
    except (CoverageError, OSError) as e:
        print('error: %s' % e, file=sys.stderr)
        return 2
    if args.json:
        with open(args.json, 'w') as f:
            json.dump(result, f, indent=1)
    text = markdown(result)
    if args.out:
        with open(args.out, 'w') as f:
            f.write(text)
    else:
        print(text)
    return 0


if __name__ == '__main__':
    sys.exit(main())
