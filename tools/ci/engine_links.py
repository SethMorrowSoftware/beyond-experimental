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
"""Which source files of the engine need which others, from what a build made of
them: each object's list of the functions and variables that it has and of
those that it takes from elsewhere.

  python3 tools/ci/engine_links.py report --build DIR [--out FILE] [--json FILE]
  python3 tools/ci/engine_links.py part NAME --build DIR
  python3 tools/ci/engine_links.py check --build DIR
  python3 tools/ci/engine_links.py update --build DIR

engine_map.py says what a file includes; this says what it uses. Most of the
engine was one knot: files that each need all the others, by way of others, so
that none of them can be built, tested or changed alone. That knot is undone.
There are groups of files that need each other, such as those of the script
language, of fields, and of stacks with their windows, and each group needs
only what is below it. Above all objects are the dispatcher, which passes on to
the stacks what happens to their windows, and the chunks, which find what a
script names. What needs neither of these two stands on the ground.

report    what stands above and on the ground, the groups, what each part of
          the engine uses of the others, and which files are closest to the
          ground, with the links that hold them.
part      what one part (as engine-sources.gypi names it: "System") uses of the
          others, name by name.
check     fails when a file that engine-links-baseline.json has on the ground
          needs the dispatcher or the chunks again. A file that has come to the
          ground since is good news: it is named, and does not fail. It fails
          too when files need each other that did not: when a card needs a
          stack again, say. It names the links that may have done it. The
          Linux, Windows, Mac, Android and web builds of .github/workflows run
          it.
update    writes that list again, and names what has come to it and what has
          left it. A file that leaves it is a decision, so say why in the
          pull request.

The list has the files that stand on the ground on Linux ("ground"), and by the
name of the system those that do so there besides, which are mostly its own.
What stands on the ground on Linux has to do so on Windows, on the Mac, on
Android and in a web page too, as far as it is built there. "linux" has the few that cannot,
because they use something there that Linux has no use for: a movie on the Mac
and on Windows is played by other files than on Linux. "above" has the other
files of the Linux engine, and "groups" those that need each other there, in the
build for GTK 2: a build for GTK 3 has a larger group. "together" has, by the name
of the system, the groups of the others that are no part of one of Linux's: mostly
those of the system's own files.

Files that need each other come to the ground together or not at all, so on the
way there the list of what stands does not change. "next" in the baseline has
such files, and each function and variable that they still use on Linux of what
neither stands nor is one of them. A check of a Linux build fails when they use
another one as well.

--build is the folder that the build ran in: build-linux-x86_64/livecode, or
build-win-x86_64/livecode; on the Mac it is _cache/mac, for the web
build-emscripten/livecode, and for Android build-android-arm64/livecode (these two
with --nm, the llvm-nm of the SDK or the NDK). The objects are the
standalone engine's; another product's are named with --targets. Code that is
written in a header belongs to the files that include it.
"""

import argparse
import collections
import concurrent.futures
import json
import os
import re
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
BASELINE = os.path.join(HERE, 'engine-links-baseline.json')
TARGETS = ('kernel-language', 'kernel', 'kernel-standalone', 'standalone', 'security-community')
# What stands above all objects: the dispatcher and the chunks
TOP = ('src/dispatch.cpp', 'src/chunk.cpp')
# Only a build for GTK 3 has this one. There the system's GTK draws the controls,
# and the code of its dialogs starts it, so that the fonts and what the engine
# has for X11 need each other
GTK3 = 'src/lnxgtk3themedrawing.cpp'
# Android's objects are of the same kind as Linux's. Only its build has this one
ANDROID = 'src/mblandroid.cpp'
# What the compiler takes from the C library, which one of the engine's own
# files has as well (dsklnx.cpp, for old Linux systems)
COMPILER = frozenset(['__stack_chk_fail'])


class LinksError(Exception):
    pass


# Where a build puts the objects of a target: make, msbuild and xcodebuild.
# make has a folder for each folder of the sources. The others put what is
# made from the sources that the build writes itself there too
FOLDERS = (
    (os.path.join('out', 'Release', 'obj.target', '{}', 'engine', 'src'), '.o', False),
    (os.path.join('engine', 'Release', 'obj', '{}'), '.obj', True),
    (os.path.join('Release', '{}.build', 'Objects-normal', 'arm64'), '.o', True),
    (os.path.join('Release', '{}.build', 'Objects-normal', 'x86_64'), '.o', True),
)


def objects(build, targets=TARGETS):
    """{source file, as src/text.cpp: its object}. A file that moved from one
    target to another leaves its old object in the folder of an earlier build:
    the newer one is its object."""
    found = {}
    for target in targets:
        folders = [(os.path.join(build, folder.format(target)), ending, mixed) for folder, ending, mixed in FOLDERS]
        there = [folder for folder in folders if os.path.isdir(folder[0])]
        if not there:
            raise LinksError('has %s been built? None of these is there: %s' % (
                target, ', '.join(folder[0] for folder in folders)))
        folder, ending, mixed = there[0]
        for name in sorted(os.listdir(folder)):
            source = source_of(name[:-len(ending)])
            path = os.path.join(folder, name)
            if name.endswith(ending) and not (mixed and '.' not in source):
                if source not in found or os.path.getmtime(path) >= os.path.getmtime(found[source]):
                    found[source] = path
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


def coff_symbols(data):
    """The same of an object of Windows' compilers. There every function has a
    section of its own, and the section says what the linker does when another
    object has it too: one that a header writes out is there to be thrown away."""
    first, second = struct.unpack_from('<HH', data)
    if (first, second) == (0, 0xffff):
        # /bigobj, for more sections than the other kind can count
        if struct.unpack_from('<H', data, 4)[0] < 2:
            raise LinksError('it has no code yet (/GL): only the linker makes it')
        sections, at, count = struct.unpack_from('<III', data, 44)
        table, size, form = 56, 20, '<8sIiHBB'
    else:
        sections, _, at, count, more = struct.unpack_from('<HIIIH', data, 2)
        table, size, form = 20 + more, 18, '<8sIhHBB'
    names = at + size * count
    comdat = [struct.unpack_from('<I', data, table + 40 * n + 36)[0] & 0x1000 for n in range(sections)]
    has, needs, weak, n = set(), set(), {}, 0
    while n < count:
        name, value, section, _, kind, others = struct.unpack_from(form, data, at + size * n)
        if name[:4] == b'\0\0\0\0':
            start = names + struct.unpack_from('<I', name, 4)[0]
            name = data[start:data.index(b'\0', start)]
        name = name.rstrip(b'\0').decode('utf-8', 'replace')
        if kind == 3 and section > 0 and others and section not in weak and comdat[section - 1]:
            # The section itself. 1: there can be only one like it
            weak[section] = data[at + size * (n + 1) + 14] != 1
        elif kind == 105 or (kind == 2 and section == 0 and value == 0):
            needs.add(name)
        elif kind == 2 and (not weak.get(section) or name.startswith('_ZT')):
            has.add(name)
        n += 1 + others
    return has - COMPILER, needs - has - COMPILER


def macho_symbols(data):
    """The same of an object of the Mac's compiler, whose names begin with a
    line more than the others' do."""
    commands, at = struct.unpack_from('<I', data, 16)[0], 32
    for _ in range(commands):
        command, size = struct.unpack_from('<II', data, at)
        if command == 2:  # LC_SYMTAB
            break
        at += size
    else:
        return set(), set()
    at, count, names = struct.unpack_from('<III', data, at + 8)
    has, needs = set(), set()
    for n in range(count):
        start, kind, _, more, value = struct.unpack_from('<IBBHQ', data, at + 16 * n)
        if kind & 0xe0 or not kind & 1:
            continue  # for the debugger, or this file's own
        name = data[names + start:data.index(b'\0', names + start)].decode('utf-8', 'replace')
        name = name[1:] if name.startswith('_') else name
        if kind & 0x0e == 0 and value == 0:
            needs.add(name)
        elif not more & 0x80 or name.startswith('_ZT'):
            has.add(name)
    return has - COMPILER, needs - has - COMPILER


# How an object begins, the system it is for, and who can read it
KINDS = (
    (b'\x7fELF', 'linux', None),
    (b'\0asm', 'web', None),
    (b'\xcf\xfa\xed\xfe', 'mac', macho_symbols),
    (b'\x64\x86', 'windows', coff_symbols),
    (b'\x4c\x01', 'windows', coff_symbols),
    (b'\x64\xaa', 'windows', coff_symbols),
    (b'\0\0\xff\xff', 'windows', coff_symbols),
)


def kind_of(path):
    """(the system, who reads it) of an object"""
    with open(path, 'rb') as f:
        begins = f.read(4)
    for how, system, reader in KINDS:
        if begins.startswith(how):
            return system, reader
    raise LinksError('%s is no object that can be read' % path)


def system_of(paths):
    """The system that the objects are for"""
    systems = set(kind_of(path)[0] for path in paths.values())
    if len(systems) != 1:
        raise LinksError('there are objects for %s' % (' and '.join(sorted(systems)) or 'no system'))
    return 'android' if ANDROID in paths and systems == {'linux'} else systems.pop()


def read_objects(paths, nm='nm'):
    """{file: (what it has, what it needs)}"""
    def one(item):
        name, path = item
        reader = kind_of(path)[1]
        if reader is not None:
            with open(path, 'rb') as f:
                data = f.read()
            try:
                return name, reader(data)
            except (struct.error, IndexError, ValueError, LinksError) as e:
                raise LinksError('%s cannot be read: %s' % (path, e))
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


def on_the_ground(uses, top):
    """The files that need nothing of the top, directly or by way of others."""
    users = collections.defaultdict(set)
    for name, others in uses.items():
        for other in others:
            users[other].add(name)
    held, todo = set(top), list(top)
    while todo:
        for name in users[todo.pop()]:
            if name not in held:
                held.add(name)
                todo.append(name)
    return sorted(set(uses) - held)


def the_top(groups):
    """The dispatcher and the chunks, with the files that need each other with
    one of them. The largest group, of files that neither is among."""
    top = [name for group in groups if set(group) & set(TOP) for name in group]
    return sorted(top) or next((group for group in groups if len(group) > 1), [])


def make(files):
    """All of it, as plain data."""
    uses = links(files)
    groups = knots(uses)
    top = the_top(groups)
    ground = on_the_ground(uses, top)
    standing = set(ground)
    waiting = []
    for name in sorted(set(uses) - standing):
        held_by = sorted((symbol, other) for other, names in uses[name].items()
                         if other not in standing for symbol in names)
        waiting.append((len(held_by), name, held_by))
    return {'uses': uses, 'top': top, 'ground': ground, 'waiting': sorted(waiting),
            'groups': [group for group in groups if len(group) > 1]}


def listed(baseline, system='linux'):
    """What the list has for a system"""
    return set(baseline['ground']) | set(baseline.get(system, ()))


def within(group, groups):
    """Whether a group is one of the given, or a part of one"""
    return any(set(group) <= set(other) for other in groups)


def updated(baseline, system, result):
    """The list with what stands on the ground now. Only Linux's build says
    what does so on every system, and which files need each other there"""
    ground = set(result['ground'])
    if system == 'linux':
        alone = set(baseline.get('linux', ()))
        lists = {'linux': sorted(ground & alone)} if alone else {}
        return dict(baseline, ground=sorted(ground - alone), above=sorted(set(result['uses']) - ground),
                    groups=result['groups'], **lists)
    written = dict(baseline, **{system: sorted(ground - set(baseline['ground']))})
    own = [group for group in result['groups'] if not within(group, baseline.get('groups', ()))]
    if own or 'together' in baseline:
        written['together'] = dict(baseline.get('together', {}), **{system: own})
    return written


def compare(result, baseline, system='linux'):
    """(the links that a file which stood on the ground has to what does not,
    the files that have come to the ground)"""
    ground = set(result['ground'])
    before = listed(baseline, system)
    new = []
    for name in sorted(before - ground):
        if name not in result['uses']:
            continue  # the file is gone
        for other, names in sorted(result['uses'][name].items()):
            # by way of a file that has left the ground too, the fault is there
            if other not in ground and other not in before:
                new += [(name, other, symbol) for symbol in sorted(names)]
    return new, sorted(ground - before)


def joined(result, baseline, system='linux'):
    """[(files that need each other and did not, the links that may have done
    it: any one of them, taken away, undoes it)]. A file that is new may need
    those of a group, and they it."""
    if 'groups' not in baseline or GTK3 in result['uses']:
        return []
    before = [set(group) for group in baseline['groups'] + baseline.get('together', {}).get(system, [])]
    known = listed(baseline, system) | set(baseline.get('above', ())) | set().union(*before)
    uses = result['uses']

    def new(groups):
        return [group for group in groups
                if len(known & set(group)) > 1 and not any(known & set(group) <= g for g in before)]

    found = []
    for group in new(result['groups']):
        inside = dict((name, set(uses[name]) & set(group)) for name in group)
        done_it = []
        for name in group:
            for other in sorted(inside[name]):
                if any(name in g and other in g for g in before):
                    continue  # these two needed each other all along
                without = dict(inside, **{name: inside[name] - {other}})
                if not new(knots(without)):
                    done_it.append((name, other, sorted(uses[name][other])))
        found.append((group, done_it))
    return found


def still_used(result, files):
    """{file: what the given files use of it}, for the files that neither stand
    on the ground nor are among the given ones. A function goes by its name
    alone: what it is given is written another way on another processor."""
    known = set(result['ground']) | set(files)
    found = collections.defaultdict(set)
    for name in files:
        for other, names in result['uses'].get(name, {}).items():
            if other not in known:
                found[other] |= names
    names = readable(set(symbol for used in found.values() for symbol in used))
    return dict((other, sorted(set(names[symbol].split('(')[0] for symbol in used)))
                for other, used in sorted(found.items()))


def compare_next(uses, before):
    """The (file, name) that the files which are next to stand use, and did not"""
    return sorted((other, name) for other, names in uses.items()
                  for name in names if name not in before.get(other, []))


def parts(root=REPO):
    sys.path.insert(0, os.path.join(root, 'tools', 'ci', 'tests'))
    try:
        import engine_map
    finally:
        sys.path.pop(0)
    return engine_map.groups(engine_map.read(os.path.join(root, 'engine', 'engine-sources.gypi')))


def readable(names, cxxfilt='c++filt'):
    """{symbol: how the source writes it}"""
    # What Microsoft's compiler makes of a name: ?close@OXTStack@@UEAAXXZ
    theirs = dict((n, re.match(r'\?([A-Za-z_]\w*)@((?:\w+@)*)@', n)) for n in names)
    theirs = dict((n, '::'.join((found.group(1) + '@' + found.group(2)).strip('@').split('@')[::-1]))
                  for n, found in theirs.items() if found)
    if theirs:
        return dict(((n, n) for n in names), **theirs)
    names = sorted(names)
    try:
        # -n: the names have lost the underscore that the Mac's begin with, and
        # its c++filt would take another away
        done = subprocess.run([cxxfilt, '-n'], input='\n'.join(names).encode(), stdout=subprocess.PIPE, check=True)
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
           '%d source files. %d stand on the ground: they need neither the dispatcher nor the chunks (%s).' % (
               total, len(result['ground']), ', '.join('`%s`' % os.path.basename(n) for n in result['top'])), '',
           '## On the ground', '', ', '.join('`%s`' % os.path.basename(n) for n in result['ground']), '',
           '## Files that need each other', '',
           'The groups in which each file needs all the others, by way of others.', '']
    out += ['- %d: %s' % (len(group), ', '.join('`%s`' % os.path.basename(n) for n in group))
            for group in result['groups']]
    out += ['',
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
        paths = objects(args.build, args.targets)
        system = system_of(paths)
        result = make(read_objects(paths, args.nm))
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
        new, come = compare(result, baseline, system)
        coming = {'files': [], 'uses': {}}
        if system == 'linux':
            coming = baseline.get('next', coming)
        together = joined(result, baseline, system)
        uses = still_used(result, coming['files'])
        more = compare_next(uses, coming['uses'])
        if updates:
            written = updated(baseline, system, result)
            waiting = [name for name in coming['files'] if name not in result['ground']]
            if waiting:
                written['next'] = {'files': waiting, 'uses': uses}
            elif system == 'linux':
                written.pop('next', None)
            with open(BASELINE, 'w') as f:
                json.dump(written, f, indent=1)
                f.write('\n')
    except (LinksError, OSError) as e:
        print('error: %s' % e, file=sys.stderr)
        return 2
    print('%d of %d files stand on the ground, and %s above it' % (
        len(result['ground']), len(result['uses']), ', '.join(os.path.basename(name) for name in result['top'])))
    print('groups of files that need each other: %s' % ', '.join(str(len(group)) for group in result['groups']))
    for name in come:
        print(('on the ground now: ' if updates else 'on the ground now, and may go in the baseline (update): ') + name)
    names = readable(set(symbol for _, _, symbol in new))
    for name, other, symbol in new:
        print('NEW %s stood on the ground, and uses %s of %s' % (name, names[symbol], other))
    for group, links_of_it in together:
        print('NEW these files need each other, and did not: ' + ', '.join(group))
        if not links_of_it:
            print('    by more than one new link')
        for name, other, used in links_of_it:
            print('    perhaps because %s uses %s of %s' % (name, ', '.join(readable(used).values()), other))
    if coming['files']:
        print('%d files are next to stand, and still use %d functions and variables of %d others: %s' % (
            len(coming['files']), sum(len(names) for names in uses.values()), len(uses), ', '.join(coming['files'])))
    for other, name in more:
        print('NEW they use %s of %s as well' % (name, other))
    return 1 if (new or more or together) and not updates else 0


if __name__ == '__main__':
    sys.exit(main())
