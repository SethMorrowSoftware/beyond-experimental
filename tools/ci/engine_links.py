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
"""Which source files of the engine need which others, from what a Linux build
made of them: each object's list of the functions and variables that it has and
of those that it takes from elsewhere.

  python3 tools/ci/engine_links.py report --build DIR [--out FILE] [--json FILE]
  python3 tools/ci/engine_links.py part NAME --build DIR
  python3 tools/ci/engine_links.py check --build DIR
  python3 tools/ci/engine_links.py update --build DIR

engine_map.py says what a file includes; this says what it uses. Most of the
engine is one knot: files that each need all the others, by way of others, so
that none of them can be built, tested or changed alone. The rest stands on the
ground: it needs nothing of the knot.

report    the knot, what stands on the ground, what each part of the engine
          uses of the others, and which files are closest to the ground, with
          the links that hold them.
part      what one part (as engine-sources.gypi names it: "System") uses of the
          others, name by name.
check     fails when a file that engine-links-baseline.json has on the ground
          needs something of the knot again. A file that has come to the
          ground since is good news: it is named, and does not fail. The
          Linux builds of .github/workflows run it.
update    writes that list again, and names what has come to it and what has
          left it. A file that leaves it is a decision, so say why in the
          pull request.

--build is the folder that make ran in (build-linux-x86_64/livecode). The
objects are the standalone engine's; another product's are named with --targets.
Code that is written in a header belongs to the files that include it.
"""

import argparse
import collections
import concurrent.futures
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
BASELINE = os.path.join(HERE, 'engine-links-baseline.json')
TARGETS = ('kernel', 'kernel-standalone', 'standalone')
# What the compiler takes from the C library, which one of the engine's own
# files has as well (dsklnx.cpp, for old Linux systems)
COMPILER = frozenset(['__stack_chk_fail'])


class LinksError(Exception):
    pass


def objects(build, targets=TARGETS):
    """{source file, as src/text.cpp: its object}"""
    found = {}
    for target in targets:
        folder = os.path.join(build, 'out', 'Release', 'obj.target', target, 'engine', 'src')
        if not os.path.isdir(folder):
            raise LinksError('%s is not there: has %s been built?' % (folder, target))
        for name in sorted(os.listdir(folder)):
            if name.endswith('.o'):
                found[source_of(name[:-2])] = os.path.join(folder, name)
    return found


def source_of(stem, root=REPO):
    for ending in ('.cpp', '.c', '.mm'):
        if os.path.exists(os.path.join(root, 'engine', 'src', stem + ending)):
            return 'src/' + stem + ending
    return 'src/' + stem


def symbols(text):
    """What an object has and what it needs, from nm -P's output. A function
    that a header writes out (W, V, u) is in every object that uses it, so it
    is nobody's. The table of a class's virtual functions (_ZTV) is one too,
    unless the class has such a function in a source file: then the table is
    in that file alone, and the others need it from there."""
    has, needs = set(), set()
    for line in text.splitlines():
        fields = line.split()
        if len(fields) < 2 or fields[0] in COMPILER:
            continue
        if fields[1] in ('U', 'w', 'v'):
            needs.add(fields[0])
        elif fields[1] in 'ABDRTGS' or (fields[1] == 'V' and fields[0].startswith('_ZT')):
            has.add(fields[0])
    return has, needs


def read_objects(paths, nm='nm'):
    """{file: (what it has, what it needs)}"""
    def one(item):
        name, path = item
        done = subprocess.run([nm, '-P', path], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        if done.returncode:
            raise LinksError('nm failed for %s: %s' % (path, done.stderr.decode('utf-8', 'replace').strip()))
        return name, symbols(done.stdout.decode('utf-8', 'replace'))
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        return dict(pool.map(one, sorted(paths.items())))


def links(files):
    """{file: {other file: {what it uses of it}}}"""
    owner = {}
    for name in sorted(files):
        for symbol in files[name][0]:
            owner.setdefault(symbol, name)
    found = dict((name, collections.defaultdict(set)) for name in files)
    for name, (_, needs) in files.items():
        for symbol in needs:
            other = owner.get(symbol)
            if other is not None and other != name:
                found[name][other].add(symbol)
    return found


def knots(uses):
    """The groups of files that each need all the others of their group, the
    largest first (Tarjan's strongly connected components)."""
    number, low, stack, on_stack, found = {}, {}, [], set(), []
    for start in sorted(uses):
        if start in number:
            continue
        work = [(start, iter(sorted(uses[start])))]
        number[start] = low[start] = len(number)
        stack.append(start)
        on_stack.add(start)
        while work:
            node, rest = work[-1]
            for other in rest:
                if other not in number:
                    number[other] = low[other] = len(number)
                    stack.append(other)
                    on_stack.add(other)
                    work.append((other, iter(sorted(uses[other]))))
                    break
                if other in on_stack:
                    low[node] = min(low[node], number[other])
            else:
                work.pop()
                if work:
                    low[work[-1][0]] = min(low[work[-1][0]], low[node])
                if low[node] == number[node]:
                    group = []
                    while True:
                        other = stack.pop()
                        on_stack.discard(other)
                        group.append(other)
                        if other == node:
                            break
                    found.append(sorted(group))
    return sorted(found, key=lambda g: (-len(g), g))


def on_the_ground(uses, knot):
    """The files that need nothing of the knot, directly or by way of others."""
    users = collections.defaultdict(set)
    for name, others in uses.items():
        for other in others:
            users[other].add(name)
    held, todo = set(knot), list(knot)
    while todo:
        for name in users[todo.pop()]:
            if name not in held:
                held.add(name)
                todo.append(name)
    return sorted(set(uses) - held)


def make(files):
    """All of it, as plain data."""
    uses = links(files)
    groups = knots(uses)
    knot = groups[0] if groups and len(groups[0]) > 1 else []
    ground = on_the_ground(uses, knot)
    standing = set(ground)
    waiting = []
    for name in sorted(set(uses) - standing):
        held_by = sorted((symbol, other) for other, names in uses[name].items()
                         if other not in standing for symbol in names)
        waiting.append((len(held_by), name, held_by))
    return {'uses': uses, 'knot': knot, 'ground': ground, 'waiting': sorted(waiting)}


def compare(result, baseline):
    """(the links that a file which stood on the ground has to what does not,
    the files that have come to the ground)"""
    ground = set(result['ground'])
    before = set(baseline['ground'])
    new = []
    for name in sorted(before - ground):
        if name not in result['uses']:
            continue  # the file is gone
        for other, names in sorted(result['uses'][name].items()):
            # by way of a file that has left the ground too, the fault is there
            if other not in ground and other not in before:
                new += [(name, other, symbol) for symbol in sorted(names)]
    return new, sorted(ground - before)


def parts(root=REPO):
    sys.path.insert(0, os.path.join(root, 'tools', 'ci', 'tests'))
    try:
        import engine_map
    finally:
        sys.path.pop(0)
    return engine_map.groups(engine_map.read(os.path.join(root, 'engine', 'engine-sources.gypi')))


def readable(names, cxxfilt='c++filt'):
    """{symbol: how the source writes it}"""
    names = sorted(names)
    try:
        done = subprocess.run([cxxfilt], input='\n'.join(names).encode(), stdout=subprocess.PIPE, check=True)
        return dict(zip(names, done.stdout.decode('utf-8', 'replace').splitlines()))
    except (OSError, subprocess.CalledProcessError):
        return dict((n, n) for n in names)


def between_parts(result, part_of):
    """{part: {other part: {symbol}}}"""
    found = collections.defaultdict(lambda: collections.defaultdict(set))
    for name, others in result['uses'].items():
        for other, names in others.items():
            here, there = part_of.get(name, 'in no part'), part_of.get(other, 'in no part')
            if here != there:
                found[here][there] |= names
    return found


def markdown(result, part_of, closest=40):
    total = len(result['uses'])
    out = ['# What the engine\'s files need of each other', '',
           '%d source files. %d of them are one knot, in which each needs all the others by way of others. '
           '%d stand on the ground: they need nothing of the knot.' % (
               total, len(result['knot']), len(result['ground'])), '',
           '## On the ground', '', ', '.join('`%s`' % os.path.basename(n) for n in result['ground']), '',
           '## Closest to the ground', '',
           'What each file uses that does not stand on the ground, those with the fewest links first.', '']
    waiting = result['waiting'][:closest]
    names = readable(set(symbol for _, _, held in waiting for symbol, _ in held[:6]))
    for count, name, held in waiting:
        out.append('- `%s` (%d): %s%s' % (
            os.path.basename(name), count,
            ', '.join('`%s` of `%s`' % (names[s], os.path.basename(o)) for s, o in held[:6]),
            ', ...' if count > 6 else ''))
    out += ['', '## What each part uses of the others', '',
            'How many functions and variables.', '']
    found = between_parts(result, part_of)
    for part in sorted(found):
        others = sorted(found[part].items(), key=lambda o: (-len(o[1]), o[0]))
        out.append('- **%s**: %s' % (part, ', '.join('%s %d' % (o, len(s)) for o, s in others)))
    return '\n'.join(out) + '\n'


def part_report(result, part_of, wanted):
    if wanted not in part_of.values():
        raise LinksError('there is no part %r; the parts are %s' % (
            wanted, ', '.join(sorted(set(part_of.values())))))
    found = collections.defaultdict(lambda: collections.defaultdict(set))
    for name, others in result['uses'].items():
        if part_of.get(name) != wanted:
            continue
        for other, names in others.items():
            if part_of.get(other) != wanted:
                for symbol in names:
                    found[(part_of.get(other, 'in no part'), other)][symbol].add(os.path.basename(name))
    names = readable(set(s for used in found.values() for s in used))
    out = []
    for (part, other), used in sorted(found.items()):
        out.append('%s: %s' % (part, os.path.basename(other)))
        for symbol in sorted(used, key=lambda s: names[s]):
            out.append('    %s (%s)' % (names[symbol], ', '.join(sorted(used[symbol]))))
    return '\n'.join(out) + '\n'


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    sub = parser.add_subparsers(dest='command', required=True)
    commands = dict((name, sub.add_parser(name)) for name in ('report', 'part', 'check', 'update'))
    for command in commands.values():
        command.add_argument('--build', required=True)
        command.add_argument('--targets', nargs='+', default=TARGETS)
        command.add_argument('--nm', default='nm')
    commands['report'].add_argument('--out')
    commands['report'].add_argument('--json')
    commands['part'].add_argument('name')
    args = parser.parse_args(argv)
    try:
        result = make(read_objects(objects(args.build, args.targets), args.nm))
        if args.command == 'part':
            sys.stdout.write(part_report(result, parts(), args.name))
            return 0
        if args.command == 'report':
            if args.json:
                with open(args.json, 'w') as f:
                    json.dump(dict(result, uses=dict(
                        (n, dict((o, sorted(s)) for o, s in others.items()))
                        for n, others in result['uses'].items())), f, indent=1, sort_keys=True)
            text = markdown(result, parts())
            if args.out:
                with open(args.out, 'w') as f:
                    f.write(text)
            else:
                sys.stdout.write(text)
            return 0
        updates = args.command == 'update'
        baseline = {'ground': []}
        if not updates or os.path.exists(BASELINE):
            with open(BASELINE) as f:
                baseline = json.load(f)
        new, come = compare(result, baseline)
        if updates:
            with open(BASELINE, 'w') as f:
                json.dump({'ground': result['ground']}, f, indent=1)
                f.write('\n')
    except (LinksError, OSError) as e:
        print('error: %s' % e, file=sys.stderr)
        return 2
    print('%d of %d files stand on the ground; the knot has %d' % (
        len(result['ground']), len(result['uses']), len(result['knot'])))
    for name in come:
        print(('on the ground now: ' if updates else 'on the ground now, and may go in the baseline (update): ') + name)
    names = readable(set(symbol for _, _, symbol in new))
    for name, other, symbol in new:
        print('NEW %s stood on the ground, and uses %s of %s' % (name, names[symbol], other))
    return 1 if new and not updates else 0


if __name__ == '__main__':
    sys.exit(main())
