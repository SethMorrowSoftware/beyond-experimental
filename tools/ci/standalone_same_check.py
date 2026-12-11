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

"""Does a changed Standalone Builder script build what the one before it
built? The same stacks built by the same IDE with each, compared file by
file (CONTRIBUTING.md, "Keeping old stacks working").

  python3 tools/ci/standalone_same_check.py --install DIR --before FILE
      --after FILE --out DIR [--platform P] [--timeout SECONDS]

--install is an installed IDE (Linux or Windows layout: the builder's
script is Toolset/libraries/revsaveasstandalone.livecodescript). It is
not changed: a copy of it is made in --out for each run, with the
builder's script replaced by --before or --after (script-only stack
files, as ide-support/ has them). Each copy starts with
tools/ci/standalone-same-check.livecodescript (through
tools/ci/ui_tour.py --script), which builds two stacks for every desktop
target the IDE has an engine for: a stack alone, and one with a
substack, a stack file and Copy Files. None is marked to stay on a
server.

Three runs: before, before again, after. A file that differs between the
two runs with the same script is one the builder does not write the
same way twice (a date in it, say): it is named and left out. Every
other file must be the same, to the byte, with --after as with --before,
and the same files must be there. The programs themselves are such
files (the stack a standalone carries is not written the same way
twice), so on Linux each Linux program built is also started, and what
it finds of itself (its scripts, substacks, properties, stack files,
the files beside it) must be the same with both. Exit status 0 when they are. Only the
Python 3 standard library is used (3.8 or later).
"""

import argparse
import hashlib
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import ui_tour  # noqa: E402

SCRIPT = os.path.join(HERE, 'standalone-same-check.livecodescript')
BUILDER = os.path.join('Toolset', 'libraries', 'revsaveasstandalone.livecodescript')
CASES = ('plain', 'files')


def log(msg=''):
    print(msg)
    sys.stdout.flush()


def tree(root):
    """{relative path: (bytes, sha256)} of the files under root; a
    symbolic link by where it points."""
    found = {}
    for folder, dirs, files in os.walk(root):
        for name in files + [d for d in dirs if os.path.islink(os.path.join(folder, d))]:
            path = os.path.join(folder, name)
            rel = os.path.relpath(path, root).replace(os.sep, '/')
            if os.path.islink(path):
                found[rel] = (0, 'link to ' + os.readlink(path))
                continue
            h = hashlib.sha256()
            with open(path, 'rb') as f:
                for block in iter(lambda: f.read(1 << 20), b''):
                    h.update(block)
            found[rel] = (os.path.getsize(path), h.hexdigest())
    return found


def compare(before, again, after):
    """(report lines, problems) for three trees of tree()."""
    report, problems = [], []
    unstable = sorted(p for p in before if p in again and before[p] != again[p])
    for p in sorted(set(before) ^ set(again)):
        problems.append('the same script did not build the same files twice: %s is in one run only' % p)
    for p in unstable:
        report.append('not the same twice with the script before, left out: %s' % p)
    for p in sorted(set(before) - set(after)):
        problems.append('built before, not after: %s' % p)
    for p in sorted(set(after) - set(before)):
        problems.append('built after, not before: %s' % p)
    same = 0
    for p in sorted(set(before) & set(after)):
        if p in unstable:
            continue
        if before[p] != after[p]:
            problems.append('%s differs: %d bytes %s before, %d bytes %s after'
                            % (p, before[p][0], before[p][1][:12], after[p][0], after[p][1][:12]))
        else:
            same += 1
    report.append('%d files built before, %d after; %d the same to the byte, %d left out'
                  % (len(before), len(after), same, len(unstable)))
    if not before:
        problems.append('nothing was built')
    ran = [p for p in before if p.startswith('ran ')]
    for p in ran:
        if before[p][0] == 0 or after.get(p, (0,))[0] == 0:
            problems.append('%s: the program wrote no report of itself' % p)
    report.append('%d programs started, each with the same report of itself before and after' % len(ran)
                  if ran and not [p for p in ran if p in unstable or before[p] != after.get(p)]
                  else '%d programs started' % len(ran))
    return report, problems


def programs(kept, found, label):
    """What each program built for this machine finds of itself when it
    runs (the report of ssAppScript in the stack script), as entries
    'ran <file>' beside the files': the stack a standalone carries is
    not written the same way twice, so the two builds' programs are
    compared by what they are when they run. Linux only: a Linux build
    is the one a Linux runner can start."""
    said = {}
    if not sys.platform.startswith('linux'):
        return said
    for rel in sorted(found):
        path = os.path.join(kept, rel)
        try:
            with open(path, 'rb') as f:
                elf = f.read(4) == b'\x7fELF'
        except OSError:
            continue
        if not elf or rel.endswith('.so') or not os.access(path, os.X_OK):
            continue
        report = path + '.report'
        env = dict(os.environ, OXT_SAME_REPORT=report)
        try:
            proc = subprocess.run([path], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                                  timeout=120, cwd=os.path.dirname(path))
            status = 'exit %d' % proc.returncode
        except subprocess.TimeoutExpired:
            status = 'did not end in 120 s'
        except OSError as e:
            status = str(e)
        try:
            with open(report, 'rb') as f:
                text = f.read()
            os.remove(report)
        except OSError:
            text = b''
        if not text:
            log('problem: %s: %s wrote no report (%s)' % (label, rel, status))
        said['ran ' + rel] = (len(text), hashlib.sha256(text + status.encode()).hexdigest())
        log('%s: ran %s: %s, a report of %d bytes' % (label, rel, status, len(text)))
    return said


def copy_install(install, dest, builder):
    """A copy of install at dest with the builder's script replaced by
    builder. Hard links where the file system has them (the copy is
    read, never written, bar the one file that is replaced)."""
    if os.path.exists(dest):
        shutil.rmtree(dest)
    try:
        shutil.copytree(install, dest, symlinks=True, copy_function=os.link)
    except OSError:
        if os.path.exists(dest):
            shutil.rmtree(dest)
        shutil.copytree(install, dest, symlinks=True)
    target = os.path.join(dest, BUILDER)
    if not os.path.isfile(target):
        raise SystemExit('no %s in %s' % (BUILDER, install))
    os.remove(target)
    shutil.copyfile(builder, target)


def run(label, install, builder, out, args):
    """One run: the trees of what was built, by case, or None."""
    copy = os.path.join(out, 'install-' + label)
    copy_install(install, copy, builder)
    work = os.path.join(out, 'work')
    if os.path.exists(work):
        shutil.rmtree(work)
    os.makedirs(work)
    tour_out = os.path.join(out, 'ide-' + label)
    os.environ['OXT_SAME_WORK'] = work.replace(os.sep, '/')
    tour_args = ['--script', SCRIPT, '--out', tour_out, '--timeout', str(args.timeout), '--install', copy]
    if args.platform:
        tour_args += ['--platform', args.platform]
    status = ui_tour.main(tour_args)
    lines = ui_tour.read_lines(os.path.join(tour_out, 'tour.txt'))
    for line in lines:
        if line.startswith(('STEP', 'FILES', 'TARGETS', 'INFO')):
            log('%s: %s' % (label, line))
    ok = status == 0 and 'DONE' in lines and all('STEP %s ok' % c in lines for c in CASES)
    kept = os.path.join(out, 'built-' + label)
    if os.path.exists(kept):
        shutil.rmtree(kept)
    built = os.path.join(work, 'built')
    if os.path.isdir(built):
        shutil.move(built, kept)
    shutil.rmtree(copy, ignore_errors=True)
    if not ok:
        log('problem: the run "%s" did not build every stack' % label)
        return None
    found = tree(kept)
    found.update(programs(kept, found, label))
    return found


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--install', required=True, help='an installed IDE (not changed)')
    ap.add_argument('--before', required=True, help='the builder\'s script before the change')
    ap.add_argument('--after', required=True, help='the builder\'s script after it')
    ap.add_argument('--platform', help='the layout (default: this machine\'s)')
    ap.add_argument('--out', required=True, help='a folder for the runs')
    ap.add_argument('--timeout', type=int, default=900, help='seconds for each run')
    args = ap.parse_args(argv)
    out = os.path.abspath(args.out)
    os.makedirs(out, exist_ok=True)

    trees = {}
    for label, builder in (('before', args.before), ('before-again', args.before), ('after', args.after)):
        trees[label] = run(label, os.path.abspath(args.install), os.path.abspath(builder), out, args)
        if trees[label] is None:
            return 1
    report, problems = compare(trees['before'], trees['before-again'], trees['after'])
    log('')
    for line in report:
        log(line)
    for msg in problems:
        log('::error title=Standalone Builder, before and after::%s' % msg if os.environ.get('GITHUB_ACTIONS')
            else 'problem: %s' % msg)
    log('Standalone Builder, before and after: %s' % ('the same' if not problems else '%d problems' % len(problems)))
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
