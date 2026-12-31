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

"""Make Beyond Checkup (tools/checkup) with an installed OXT-Beyond, run it
there from beginning to end, and read its report.

  python3 tools/ci/checkup_check.py --root DIR --engine ENGINE
      --standalone ENGINE --out DIR [--stack FILE] [--timeout SECONDS]

--root is the folder with the Toolset, --engine the development engine and
--standalone an engine to open the stack in: it needs a screen (on Linux run
this under xvfb-run). The stack finds the engine for its tests in the
installation by itself, as it does for a user. --stack takes a stack that is
made already.

The check fails when the stack does not come to its end, when a part of the
report is missing or says "bad", when fewer than 95 of 100 tests were run,
when a benchmark could not be timed (SQLite's can not: no IDE has loaded
revDB here), or when the report has this user's name, home folder or
computer's name in it. What it writes stays in --out: the stack, report.txt,
summary.txt, text.png and progress.txt.

Exit status 0 when all is well, 1 otherwise. Under GitHub Actions a failure
is an annotation too.
"""

import argparse
import getpass
import os
import re
import socket
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
PARTS = ('install', 'engine', 'text', 'response', 'speed')
NEED_THE_IDE = ('databaseWrite', 'databaseRead')


def parse(text):
    """The report's sections: {name: (state, [(key, value)])}, in which the
    lines before the first are those of ''."""
    sections, name = {'': ('', [])}, ''
    for line in text.replace('\r', '').split('\n'):
        head = re.match(r'^\[(\w+)\] ?(\w*)$', line)
        if head:
            name = head.group(1)
            sections[name] = (head.group(2), [])
        elif line.strip():
            key, _, value = line.partition('\t')
            sections[name][1].append((key.strip(), value))
    return sections


def names_here():
    """What of this computer may not be in a report."""
    home = os.path.expanduser('~')
    found = {home, home.replace('\\', '/')}
    host = socket.gethostname().split('.')[0]
    if len(host) > 3:
        found.add(host)
    user = getpass.getuser()
    found |= {'/%s/' % user, '\\%s\\' % user}
    return sorted(x for x in found if len(x) > 3)


def judge(text, private):
    """What is wrong with a report, a line each."""
    wrong, sections = [], parse(text)
    for part in ('computer',) + PARTS:
        if part not in sections:
            wrong.append('the report has no [%s]' % part)
    for part in PARTS:
        state, lines = sections.get(part, ('', []))
        values = dict(lines)
        if state in ('bad', 'skipped') or (part in sections and not state):
            wrong.append('[%s] is %s: %s' % (part, state or 'without a result', values.get('summary', '')))
    done = re.match(r'(\d+) of (\d+)', dict(sections.get('engine', ('', []))[1]).get('tests run', ''))
    if not done:
        wrong.append('the report does not say how many tests ran')
    elif int(done.group(1)) < 0.95 * int(done.group(2)):
        wrong.append('only %s of %s tests ran' % done.groups())
    for key, value in sections.get('speed', ('', []))[1]:
        if 'could not be timed' in value and key not in NEED_THE_IDE:
            wrong.append('the benchmark %s could not be timed' % key)
    for name in private:
        if name.lower() in text.lower():
            wrong.append('the report has a name of this computer or its user in it')
            break
    return wrong


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    p.add_argument('--root', required=True)
    p.add_argument('--engine', required=True)
    p.add_argument('--standalone', required=True)
    p.add_argument('--out', required=True)
    p.add_argument('--stack')
    p.add_argument('--timeout', type=float, default=600)
    args = p.parse_args(argv)
    if hasattr(sys.stdout, 'reconfigure'):
        sys.stdout.reconfigure(errors='replace')
    out = os.path.abspath(args.out)
    os.makedirs(out, exist_ok=True)
    stack = args.stack and os.path.abspath(args.stack)
    if not stack:
        stack = os.path.join(out, 'Beyond Checkup.oxtstack')
        made = subprocess.run([sys.executable, os.path.join(REPO, 'tools', 'checkup', 'build_checkup.py'),
                               '--engine', args.engine, '--out', stack])
        if made.returncode != 0:
            return 1
    for name in ('report.txt', 'summary.txt', 'text.png', 'progress.txt'):
        if os.path.exists(os.path.join(out, name)):
            os.remove(os.path.join(out, name))
    env = dict(os.environ, OXT_CHECKUP_OUT=out.replace('\\', '/'),
               OXT_CHECKUP_ROOT=os.path.abspath(args.root).replace('\\', '/'),
               OXT_CHECKUP_IDE_ENGINE=os.path.abspath(args.engine).replace('\\', '/'))
    began = time.time()
    log = os.path.join(out, 'engine.log')
    with open(log, 'wb') as f:
        try:
            status = subprocess.run([os.path.abspath(args.standalone), stack.replace('\\', '/')], env=env,
                                    timeout=args.timeout, stdin=subprocess.DEVNULL, stdout=f,
                                    stderr=subprocess.STDOUT).returncode
        except subprocess.TimeoutExpired:
            status = 'none: it did not end in %d seconds' % args.timeout
    took = time.time() - began
    with open(log, encoding='utf-8', errors='replace') as f:
        said = f.read().strip()
    if said:
        print('The engine said:\n' + said)
    progress = os.path.join(out, 'progress.txt')
    if os.path.isfile(progress):
        with open(progress, encoding='utf-8', errors='replace') as f:
            print(f.read())
    wrong = []
    if status != 0:
        wrong.append('the engine ended with status %s' % status)
    report = os.path.join(out, 'report.txt')
    if os.path.isfile(report):
        with open(report, encoding='utf-8') as f:
            text = f.read()
        print(text)
        wrong += judge(text, names_here())
    else:
        wrong.append('there is no report')
    for line in wrong:
        print(('::error title=Beyond Checkup::' if os.environ.get('GITHUB_ACTIONS') else 'FAILED: ') + line)
    print('Beyond Checkup: %s in %d seconds' % ('%d things wrong' % len(wrong) if wrong else 'all is well', took))
    return 1 if wrong else 0


if __name__ == '__main__':
    sys.exit(main())
