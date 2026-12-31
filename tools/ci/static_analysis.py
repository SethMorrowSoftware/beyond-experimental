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
"""Clang's static analyzer over the engine, its libraries and its externals.

  python3 tools/ci/static_analysis.py pack --build DIR --output FILE.tar.gz
  python3 tools/ci/static_analysis.py run [--input FILE.tar.gz | --build DIR] --log FILE [PART OF A NAME...]

A compiler looks at a line; the analyzer follows a function along each way that
leads through it, into the functions that it calls, and says where such a way
uses what is freed, reads what was never set, or goes to an object that is nil.
It runs nothing, so it also sees what no test reaches. It can be wrong, as it
reads one file at a time and does not know what the rest of the engine promises.
Two of these promises it is told: what OXTAssert says is so, and a function whose
name has "Throw" in it answers false.

pack    puts what the analyzer needs of a build into one file: how each source
        file is compiled, which make writes into out/Release/.deps, and the
        headers and sources that the build made. "Build (Linux)" does this, and
        its job "Static analysis" has the rest from the checkout.
run     analyzes every source file of ours that the build compiled (or those
        whose names have one of the parts), and writes what is found into --log,
        with the way that leads to it. It fails when a file cannot be analyzed.

What was found is held to a list as the compilers' warnings are:

  python3 tools/ci/compiler_warnings.py check --system analyzer --log FILE

So a new finding fails, and the list only gets shorter. To try it here, after a
build for Linux:

  python3 tools/ci/static_analysis.py run --build build-linux-x86_64/livecode --log analysis.txt engine/src/field
"""

import argparse
import concurrent.futures
import json
import os
import re
import shlex
import subprocess
import sys
import tarfile
import tempfile
import time

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SOURCE = re.compile(r'\.(?:c|cc|cpp)$')
# Code of others, which is not for us to change, and the tests
NOT_THESE = re.compile(r'^(?:thirdparty|prebuilt|libcpptest|build-[^/]*|mergjson/jansson|toolchain/gentle|util/perfect|'
                       r'extensions/libraries/timezone/tz)/|(?:^|/)tests?/')
# (before it, there may be ccache)
COMPILER = re.compile(r'(?:^|/)(?:[\w.-]*(?:cc|[gc]\+\+)(?:-\d+)?|cxx_by_std\.sh)$')
# What is about the output, the processor or GCC alone, and says nothing about the code
WITH_VALUE = ('-o', '-MF', '-MT', '-MQ')
WITHOUT = re.compile(r'-(?:c|MMD|MD|MP|pipe|fno-gnu-unique|g.*|W.*|O.*|fdiagnostics.*|f(?:no-)?lto.*)$')
WORD_FOLLOWS = ('-I', '-isystem', '-include', '-D', '-x')
COMMANDS = 'commands.json'
THROWS = re.compile(r'\bbool\s+(_*(?:OXT|[a-z])\w*Throw\w*)\s*\(')


class AnalysisError(Exception):
    pass


def compiler_arguments(command, source):
    """What tells the compiler what the code means: the names that are defined,
    where headers are, and which C++ it is."""
    arguments, skip = [], False
    for word in command[1:]:
        if skip:
            skip = False
        elif word in WITH_VALUE:
            skip = True
        elif word != source and not WITHOUT.match(word) and word.startswith('-'):
            arguments.append(word)
        elif arguments and arguments[-1] in WORD_FOLLOWS:
            arguments.append(word)
    return arguments


def commands(build, root=None):
    """Each source file of ours that make compiled for the target, by its name in
    the repository, with its arguments. A file that several kinds of the engine
    have is analyzed as the first of them has it."""
    root = root or REPO
    found = {}
    deps = os.path.join(build, 'out', 'Release', '.deps', 'out', 'Release', 'obj.target')
    for folder, folders, names in os.walk(deps):
        folders.sort()
        for name in sorted(names):
            if not name.endswith('.o.d'):
                continue
            with open(os.path.join(folder, name), encoding='utf-8', errors='replace') as f:
                m = re.match(r'cmd_\S+ := (.*)', f.readline())
            if not m:
                continue
            words = shlex.split(m.group(1).replace('$(srcdir)', '.'))
            while words and not COMPILER.search(words[0]):
                words.pop(0)
            sources = [word for word in words if SOURCE.search(word) and not word.startswith('-')]
            if not sources:
                continue
            name = os.path.relpath(os.path.normpath(os.path.join(build, sources[-1])), root).replace(os.sep, '/')
            if name.startswith('../') or NOT_THESE.search(name) or not os.path.exists(os.path.join(root, name)):
                continue
            found.setdefault(name, compiler_arguments(words, sources[-1]))
    if not found:
        raise AnalysisError('no compiled files in %s' % deps)
    return found


def made_folders(build, found, root=None):
    """The folders with headers that are not in the repository: what the build
    wrote, and the libraries that it brought. By their names in the repository."""
    root = root or REPO
    folders = set()
    for arguments in found.values():
        for before, word in zip([''] + arguments, arguments):
            if before in ('-I', '-isystem'):
                path = word
            elif word.startswith('-I'):
                path = word[2:] or build
            else:
                continue
            name = os.path.relpath(os.path.normpath(os.path.join(build, path)), root).replace(os.sep, '/')
            if not name.startswith('..') and re.match(r'(?:build-[^/]*|prebuilt)/', name) and os.path.isdir(os.path.join(root, name)):
                folders.add(name)
    return sorted(name for name in folders if not any(name.startswith(other + '/') for other in folders))


def pack(build, output, root=None):
    root = root or REPO
    build = os.path.abspath(build)
    found = commands(build, root)
    folders = made_folders(build, found, root)
    with tempfile.TemporaryDirectory() as work, tarfile.open(output, 'w:gz', compresslevel=6) as tar:
        path = os.path.join(work, COMMANDS)
        with open(path, 'w') as f:
            json.dump({'build': os.path.relpath(build, root).replace(os.sep, '/'), 'files': found}, f, indent=0, sort_keys=True)
        tar.add(path, COMMANDS)
        for name in folders:
            tar.add(os.path.join(root, name), name, filter=lambda info: None if re.search(r'\.(?:o|a|so|pak|dat)$', info.name) else info)
    print('%d files, and what the build made for them (%s), in %s: %.1f MB' % (
        len(found), ', '.join(folders), output, os.path.getsize(output) / 1e6))


def unpack(path, root=None):
    """The folder of the build and the files, with what the build made put where
    it was."""
    root = root or REPO
    with tarfile.open(path) as tar:
        packed = json.load(tar.extractfile(COMMANDS))
        for member in tar.getmembers():
            if member.name == COMMANDS:
                continue
            if member.name.startswith('/') or '..' in member.name.split('/') or not re.match(r'(?:build-|prebuilt/)', member.name):
                raise AnalysisError('%s has a file that does not belong there: %s' % (path, member.name))
            tar.extract(member, root)
    return os.path.join(root, packed['build']), packed['files']


def throws(root=None):
    """The names of all throws that a header has"""
    root = root or REPO
    names = set()
    for top, folders, files in os.walk(root):
        folders[:] = [name for name in folders if not NOT_THESE.search(name + '/') and not name.startswith('.')]
        for name in files:
            if name.endswith('.h'):
                with open(os.path.join(top, name), encoding='utf-8', errors='replace') as f:
                    names.update(THROWS.findall(f.read()))
    return names


def write_models(folder, names):
    """What the analyzer takes for the body of a function that is in another
    file: a throw answers false."""
    for name in names:
        with open(os.path.join(folder, name + '.model'), 'w') as f:
            f.write('bool %s(void) { return false; }\n' % name)


def analyze(clang, build, name, arguments, names, root=None, limit=900):
    """What clang says of one file: (how it ended, its words, how long it took)"""
    root = root or REPO
    with open(os.path.join(root, name), encoding='utf-8', errors='replace') as f:
        own = THROWS.findall(f.read())
    # (what the file has itself needs no model)
    with tempfile.TemporaryDirectory() as models:
        write_models(models, names - set(own))
        command = [clang if name.endswith('.c') else re.sub(r'clang(?=(?:-\d+)?$)', 'clang++', clang), '--analyze', '--analyzer-output', 'text',
                   '-Xclang', '-analyzer-config', '-Xclang', 'model-path=' + models,
                   # (GTK's headers have "register"; and clang 18 can end itself over a line of the source that it shows)
                   '-w', '-Wno-register', '-fno-caret-diagnostics', '-Qunused-arguments'] + arguments + [os.path.relpath(os.path.join(root, name), build)]
        start = time.time()
        try:
            r = subprocess.run(command, cwd=build, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=limit)
        except subprocess.TimeoutExpired:
            return 'not done after %d s' % limit, '', time.time() - start
    text = r.stdout.decode('utf-8', 'replace')
    return ('' if r.returncode == 0 else 'clang ended with %d' % r.returncode), text, time.time() - start


def run(build, found, log, clang='clang', parts=(), jobs=None, root=None):
    root = root or REPO
    names = [name for name in sorted(found) if not parts or any(part in name for part in parts)]
    if not names:
        raise AnalysisError('no file has %s in its name' % ' or '.join(parts))
    os.makedirs(build, exist_ok=True)
    start, times, failed = time.time(), {}, []
    known = throws(root)
    with concurrent.futures.ThreadPoolExecutor(jobs or os.cpu_count()) as pool, open(log, 'w', encoding='utf-8') as out:
        # (in the order of the names, so that two logs can be compared)
        for name, (wrong, text, seconds) in zip(names, pool.map(
                lambda name: analyze(clang, build, name, found[name], known, root), names)):
            times[name] = seconds
            out.write('== %s\n%s' % (name, text))
            if wrong:
                failed.append(name)
                print('FAIL %s: %s' % (name, wrong))
                print('\n'.join('    ' + line for line in text.splitlines() if ' error: ' in line)[:2000])
    slowest = sorted(names, key=lambda name: -times[name])[:5]
    print('%d files analyzed in %d s, %d of them not; the slowest: %s' % (len(names), time.time() - start, len(failed), ', '.join(
        '%s (%d s)' % (name, times[name]) for name in slowest)))
    return 1 if failed else 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    sub = parser.add_subparsers(dest='command', required=True)
    command = sub.add_parser('pack')
    command.add_argument('--build', required=True)
    command.add_argument('--output', required=True)
    command = sub.add_parser('run')
    where = command.add_mutually_exclusive_group(required=True)
    where.add_argument('--input')
    where.add_argument('--build')
    command.add_argument('--log', required=True)
    command.add_argument('--clang', default='clang')
    command.add_argument('--jobs', type=int)
    command.add_argument('parts', nargs='*')
    args = parser.parse_args(argv)
    try:
        if args.command == 'pack':
            pack(args.build, args.output)
            return 0
        if args.input:
            build, found = unpack(args.input)
        else:
            build = os.path.abspath(args.build)
            found = commands(build)
        return run(build, found, args.log, args.clang, args.parts, args.jobs)
    except (AnalysisError, OSError, ValueError, tarfile.TarError) as e:
        print('error: %s' % e, file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
