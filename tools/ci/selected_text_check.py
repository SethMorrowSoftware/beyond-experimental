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

"""Check on Linux that selected text is drawn in the selection's colour, also
where it has a backgroundColor of its own.

  python tools/ci/selected_text_check.py --engine FILE [--log FILE]

Text pasted from a web page has a backgroundColor in each of its runs, mostly
white. The selected part of such a run was drawn on that colour, over the
selection's: a selection showed only between the lines and after their ends,
and words that take the selection's white were white on white (micmac on the
forum, 2026-12-29, p28020). It is drawn on the selection's colour now, as that
of a line with a backgroundColor always was (engine/src/block.cpp).

The standalone engine runs tools/ci/selected-text-check.livecodescript on an
Xvfb screen of its own, which writes a PASS or FAIL line for each thing it
checks, then DONE.

Needs Xvfb. Exit status 0 when every check passed, 1 otherwise. Only the
Python 3 standard library is used.
"""

import argparse
import os
import shutil
import sys

import hidden_card_check as hcc
import palette_above_check as pac

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, 'selected-text-check.livecodescript')


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--engine', required=True, help='the standalone engine to run')
    ap.add_argument('--log', help='write the results to this file too')
    args = ap.parse_args(argv)

    if not sys.platform.startswith('linux'):
        pac.log('The selected text check is for Linux only')
        return 0
    if shutil.which('Xvfb') is None:
        pac.log('Missing: Xvfb')
        return 1

    out = hcc.run(os.path.abspath(args.engine), SCRIPT, 'OXT_ST_OUT')
    for line in out:
        pac.log(line)
        if not line.startswith('PASS') and os.environ.get('GITHUB_ACTIONS'):
            pac.log('::error::selected text check: %s' % line[5:])
    if args.log:
        os.makedirs(os.path.dirname(os.path.abspath(args.log)), exist_ok=True)
        with open(args.log, 'w', encoding='utf-8') as f:
            f.write('\n'.join(out) + '\n')
    return 0 if all(line.startswith('PASS') for line in out) else 1


if __name__ == '__main__':
    sys.exit(main())
