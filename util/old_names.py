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

"""The list of the engine's old names, as a platform's linker takes it.

  old_names.py --program=PROGRAM --system=SYSTEM LIST OUTPUT

LIST is engine/old-names.txt, PROGRAM engine or lc-run, SYSTEM linux,
android, mac or win. The linker gives the program the old name of each
function beside its new one: two names for one address, no second function.
Run by engine/old-names.gyp. (The first two are options because gyp takes
every other word for a path when it writes a project for Visual Studio.)
"""

import argparse
import sys

SYSTEMS = ('android', 'linux', 'mac', 'win')


def new_name(old):
    """MCStringCopy: OXTStringCopy, kMCNull: kOXTNull."""
    return old.replace('MC', 'OXT', 1)


def read_list(text):
    """[(old name, whether lc-run has it, the systems that have it)]"""
    names = []
    for number, line in enumerate(text.splitlines(), 1):
        words = line.split('#')[0].split()
        if not words:
            continue
        name, where = words[0], words[1:]
        unknown = [w for w in where if w != 'engine' and w not in SYSTEMS]
        if unknown or 'MC' not in name:
            raise ValueError('line %d is not understood: %s' % (number, line))
        names.append((name, 'engine' not in where, tuple(w for w in where if w in SYSTEMS) or SYSTEMS))
    return names


def chosen(names, program, system):
    """The old names that the program has on the system."""
    if system not in SYSTEMS or program not in ('engine', 'lc-run'):
        raise ValueError('no such program or system: %s %s' % (program, system))
    return [name for name, everywhere, systems in names if (everywhere or program == 'engine') and system in systems]


def for_linker(old, system):
    """The file for the linker of the system."""
    if system == 'win':
        # A module definition file
        return 'EXPORTS\n' + ''.join('\t%s=%s\n' % (name, new_name(name)) for name in old)
    if system == 'mac':
        # What -alias_list takes: the symbol and its second name, as the
        # linker sees them
        return ''.join('_%s _%s\n' % (new_name(name), name) for name in old)
    # A linker script that is added to the one in use
    return ''.join('%s = %s;\n' % (name, new_name(name)) for name in old)


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    parser.add_argument('--program', required=True)
    parser.add_argument('--system', required=True)
    parser.add_argument('list')
    parser.add_argument('output')
    options = parser.parse_args(argv)
    with open(options.list, encoding='ascii') as f:
        old = chosen(read_list(f.read()), options.program, options.system)
    with open(options.output, 'w', encoding='ascii', newline='\n') as f:
        f.write(for_linker(old, options.system))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
