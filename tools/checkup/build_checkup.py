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

"""Make "Beyond Checkup.oxtstack" (tools/checkup/README.md).

  python3 tools/checkup/build_checkup.py --engine ENGINE --out FILE
      [--tests-from DIR] [--version VERSION]

ENGINE is a development engine: that of an installed OXT-Beyond, or of a
build. (On Windows an installed OXT-Beyond.exe hands what it is given to an
IDE that is open, and ends. Give a copy of it then.)

The tests in the stack are those that tools/checkup/tests.txt lists, with
what they need to run. They are for one version of OXT-Beyond, whose tests
they are: --tests-from is a checkout, or any folder with that version's
tests/, engine/src/executionerrors.h and tools/ci/, and --version what its
ide/.version says. By default both are this checkout's. A listed file that
version does not have is left out, and named.

Only the Python 3 standard library is used (3.8 or later).
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))

TEST = re.compile(r'^\s*on\s+(Test\w+)', re.IGNORECASE | re.MULTILINE)
NOT_TESTS = ('testsetup', 'testteardown')

# What every test needs: the runner's libraries, and the names of the errors
ALWAYS = ('tests/_testrunnerbehavior.livecodescript', 'tests/_testlib.livecodescript',
          'tests/_inputlib.livecodescript', 'tests/_testerlib.livecodescript',
          'engine/src/executionerrors.h', 'engine/src/parseerrors.h')

# Files of tests that take longer than others, in ms on the computer that the
# benchmarks call 100: the stack shares the files out by this. 150 for the rest.
SLOW = {
    'core/interface/tab-key.livecodescript': 11900,
    'core/interface/menu-keys.livecodescript': 10300,
    'core/files/stack-objects.livecodescript': 8900,
    'core/array/nested-arrays.livecodescript': 7000,
    'core/field/scrollbar-drag.livecodescript': 5400,
    'core/strings/held-in-different-ways.livecodescript': 5200,
    'core/graphics/damaged-images.livecodescript': 4300,
    'core/interface/scrollbar-messages.livecodescript': 4100,
    'core/field/autotab.livecodescript': 3400,
    'core/files/file-paths.livecodescript': 2900,
    'core/interface/field-clicks.livecodescript': 2600,
    'core/field/hilitedlines.livecodescript': 2500,
    'core/interface/pointer-settings.livecodescript': 1500,
    'core/array/split.livecodescript': 1300,
    'core/field/undo-typed-return.livecodescript': 1100,
    'core/engine/pending-messages.livecodescript': 1100,
    'core/strings/regex-patterns.livecodescript': 1000,
    'core/strings/matchtext.livecodescript': 1000,
}


def read(path):
    with open(path, encoding='utf-8-sig', errors='replace') as f:
        return f.read()


def listed(path=os.path.join(HERE, 'tests.txt')):
    """What tests.txt lists: the files of tests, each with the tests of it
    that do not run (after "|-", as runner.livecodescript reads them)."""
    lines = [line.strip() for line in read(path).splitlines() if line.strip() and not line.startswith('#')]
    return [(line.partition('|-')[0], [x for x in line.partition('|-')[2].split(',') if x]) for line in lines]


def tests_in(text):
    """The names of the tests in a file, as TesterParseTestCommandNames finds
    them."""
    return [name for name in TEST.findall(text) if name.lower() not in NOT_TESTS]


def companions(tests_dir, path, text):
    """The other files that a file of tests needs, by their paths below
    tests/: those beside it, and those of tests/lcs-input-files, that it
    names, and what these name in their turn."""
    beside = os.path.dirname('lcs/' + path)
    inputs = 'lcs-input-files'
    there = {}
    for folder in (beside, inputs):
        full = os.path.join(tests_dir, folder)
        for name in sorted(os.listdir(full)) if os.path.isdir(full) else ():
            if not name.endswith('.py'):
                there[folder + '/' + name] = name
    found, texts = [], [text]
    while texts:
        text = texts.pop()
        for name, short in there.items():
            stem = short[:-len('.livecodescript')] if short.endswith('.livecodescript') else short
            if name in found or name == 'lcs/' + path or stem not in text:
                continue
            full = os.path.join(tests_dir, name)
            if os.path.isdir(full):
                # (some have a word for a name: "colour", "components")
                if name.startswith(inputs) and re.search(r'(?<![\w-])%s["/]' % re.escape(short), text):
                    found.append(name)
                continue
            if short.endswith('.livecodescript'):
                script = read(full)
                # (another file of tests, whose name is a word in this one)
                if name.startswith(beside) and tests_in(script):
                    continue
                texts.append(script)
            found.append(name)
    files = []
    for name in found:
        full = os.path.join(tests_dir, name)
        if os.path.isfile(full):
            files.append(name)
        for base, _, names in os.walk(full):
            files += [os.path.relpath(os.path.join(base, f), tests_dir).replace(os.sep, '/')
                      for f in names if not f.endswith('.py')]
    return files


def known_failures(ci_dir):
    """(family, test) of the engine tests' baselines, for the suite lcs. A
    test that fails only sometimes ("? ") is known too."""
    known = []
    for family in ('', 'windows', 'linux', 'mac'):
        path = os.path.join(ci_dir, 'engine-tests-baseline%s.txt' % (family and '-' + family))
        if not os.path.isfile(path):
            continue
        for line in read(path).splitlines():
            line = line.split(' #')[0].strip()
            if line.startswith('#'):
                continue
            if line.startswith('? '):
                line = line[2:].strip()
            if line.startswith('lcs: '):
                known.append((family or 'all', line[len('lcs: '):]))
    return known


def gather(source, version, work):
    """Fill work with what build-checkup.livecodescript puts into the stack.
    Returns (files of tests, tests, listed files that source does not have)."""
    kit = os.path.join(work, 'kit')
    tests_dir = os.path.join(source, 'tests')
    names, rows, missing, count = list(ALWAYS), [], [], 0
    # (the libraries read files of their own: the texts of _inputlib)
    for name in ALWAYS:
        if name.startswith('tests/'):
            names += ['tests/' + c for c in companions(tests_dir, '../' + os.path.basename(name),
                                                       read(os.path.join(source, name))) if c.startswith('lcs-input-files/')]
    for path, without in listed():
        full = os.path.join(tests_dir, 'lcs', path)
        if not os.path.isfile(full):
            missing.append(path)
            continue
        text = read(full)
        tests = [t for t in tests_in(text) if t not in without]
        count += len(tests)
        rows.append('%s\t%d\t%d' % (path + ('|-' + ','.join(without) if without else ''), len(tests), SLOW.get(path, 150)))
        names.append('tests/lcs/' + path)
        names += ['tests/' + c for c in companions(tests_dir, path, text)]
    names = sorted(set(names))
    for name in names:
        target = os.path.join(kit, name)
        os.makedirs(os.path.dirname(target), exist_ok=True)
        shutil.copyfile(os.path.join(source, name), target)
    shutil.copyfile(os.path.join(HERE, 'runner.livecodescript'), os.path.join(kit, 'runner.livecodescript'))
    # (the check's own script, not the version's: the stack reads its log)
    shutil.copyfile(os.path.join(REPO, 'tools', 'ci', 'ide-compile-check.livecodescript'),
                    os.path.join(kit, 'ide-compile-check.livecodescript'))
    names += ['runner.livecodescript', 'ide-compile-check.livecodescript']
    compile_known = os.path.join(source, 'tools', 'ci', 'ide-compile-baseline.txt')
    texts = {
        'files.txt': rows,
        'kit.txt': names,
        'version.txt': [version],
        'known.txt': ['%s\t%s' % k for k in known_failures(os.path.join(source, 'tools', 'ci'))],
        'compile.txt': [x for x in (read(compile_known).splitlines() if os.path.isfile(compile_known) else [])
                        if x.strip() and not x.startswith('#')],
        'benchmarks.txt': [x for x in read(os.path.join(HERE, 'benchmarks.txt')).splitlines()
                           if x.strip() and not x.startswith('#')],
    }
    for name, lines in texts.items():
        with open(os.path.join(work, name), 'w', encoding='utf-8', newline='\n') as f:
            f.write('\n'.join(lines) + '\n')
    return len(rows), count, missing


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    p.add_argument('--engine', required=True)
    p.add_argument('--out', required=True)
    p.add_argument('--tests-from', default=REPO)
    p.add_argument('--version')
    p.add_argument('--timeout', type=float, default=60)
    args = p.parse_args(argv)
    version = args.version or read(os.path.join(args.tests_from, 'ide', '.version')).strip()
    out = os.path.abspath(args.out)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    if os.path.exists(out):
        os.remove(out)
    with tempfile.TemporaryDirectory(prefix='build-checkup-') as work:
        files, count, missing = gather(args.tests_from, version, work)
        for path in missing:
            print('not in %s, left out: %s' % (version, path))
        env = dict(os.environ, CHECKUP_WORK=work.replace('\\', '/'), CHECKUP_OUT=out.replace('\\', '/'))
        script = os.path.join(HERE, 'build-checkup.livecodescript').replace('\\', '/')
        try:
            done = subprocess.run([os.path.abspath(args.engine), '-ui', script], env=env, timeout=args.timeout,
                                  stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        except subprocess.TimeoutExpired as e:
            sys.exit('the engine did not end: %s' % (e.stdout or b'').decode('utf-8', 'replace'))
    said = done.stdout.decode('utf-8', 'replace').strip()
    if done.returncode != 0 or not said.endswith('DONE') or not os.path.isfile(out):
        sys.exit('the stack was not made (status %s): %s' % (done.returncode, said))
    print('%s: %d tests in %d files, for %s, %d KB' % (out, count, files, version, os.path.getsize(out) // 1024))
    return 0


if __name__ == '__main__':
    sys.exit(main())
