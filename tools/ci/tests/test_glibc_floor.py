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

"""The files of the server zip start on glibc 2.28.

config/linux-glibc-floor.c sends exp, exp2, log, log2 and pow to the
versions every glibc has (glibc 2.29 added a second version of each, which
a link takes by default), the targets of the server zip that call them
include config/linux-glibc-floor.gypi, and the Linux build holds every
server-* file to glibc 2.28 with check_elf_floor.py. These tests hold the
three together, and where there is a C compiler and a glibc of 2.29 or
newer they link a program both ways and read what each asks for.

    python3 -m unittest tools/ci/tests/test_glibc_floor.py
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, os.path.join(REPO, 'tools', 'ci'))
import check_elf_floor  # noqa: E402

NAMES = ('exp', 'exp2', 'log', 'log2', 'pow')
# the targets whose released files asked for a GLIBC_2.29 version
TARGETS = (('engine/engine.gyp', 'server-community'), ('revxml/revxml.gyp', 'server-revxml'),
           ('revdb/revdb.gyp', 'server-dbpostgresql'), ('revdb/revdb.gyp', 'server-dbsqlite'))


def read(*parts):
    with open(os.path.join(REPO, *parts), encoding='utf-8') as f:
        return f.read()


class Wiring(unittest.TestCase):
    def test_the_five_names_are_wrapped_and_defined(self):
        gypi = read('config', 'linux-glibc-floor.gypi')
        self.assertEqual(tuple(re.findall(r"'-Wl,--wrap=(\w+)'", gypi)), NAMES)
        self.assertIn("'OS == \"linux\"'", gypi)
        self.assertIn("'../config/linux-glibc-floor.c'", gypi)
        source = read('config', 'linux-glibc-floor.c')
        self.assertEqual(tuple(re.findall(r'^OXT_FIRST_1\((\w+), OXT_GLIBC_FIRST(?:_2)?\)$', source, re.M)) + ('pow',), NAMES)
        # exp2 and log2 are younger than the others on 32-bit x86 (glibc 2.1): a version a name
        # never had does not link ("no symbol version section for versioned symbol")
        self.assertIn('OXT_FIRST_1(exp2, OXT_GLIBC_FIRST_2)\n', source)
        self.assertIn('OXT_FIRST_1(log2, OXT_GLIBC_FIRST_2)\n', source)
        self.assertRegex(source, r'defined\(__i386__\)\n#define OXT_GLIBC_FIRST "GLIBC_2\.0"\n#define OXT_GLIBC_FIRST_2 "GLIBC_2\.1"\n')
        self.assertIn('double __wrap_pow(double x, double y) { return oxt_glibc_first_pow(x, y); }', source)
        # each architecture's first version, which every glibc for it has
        for arch, version in (('__x86_64__', 'GLIBC_2.2.5'), ('__aarch64__', 'GLIBC_2.17'), ('__i386__', 'GLIBC_2.0')):
            self.assertRegex(source, r'defined\(%s\)\n#define OXT_GLIBC_FIRST "%s"\n' % (arch, re.escape(version)))

    def test_the_targets_of_the_server_zip_include_it(self):
        for path, product in TARGETS:
            text = read(*path.split('/'))
            at = text.index("'product_name': '%s'," % product)
            end = text.index("'target_name'", at) if "'target_name'" in text[at:] else len(text)
            self.assertIn("'../config/linux-glibc-floor.gypi',", text[at:end], product)
            # the path of the source in the .gypi is right from a folder one below the top only
            self.assertEqual(path.count('/'), 1)

    def test_the_build_holds_the_server_files_to_glibc_2_28(self):
        workflow = read('.github', 'workflows', 'build-linux.yml')
        calls = re.findall(r'check_elf_floor\.py "\$B"[^\n]*\\\n[^\n]*--max GLIBC=2\.31[^\n]*\\\n\s*--file-max (\S+)', workflow)
        self.assertEqual([c.strip('\'"') for c in calls], ['server-*=GLIBC:2.28', 'server-*=GLIBC:2.28'])
        # and every file the server zip is made of has such a name
        package = read('tools', 'oxt', 'package_server.py')
        self.assertIn("['server-community' + exe]", package)
        self.assertIn("sources = ['server-%s%s' % (name, lib)]", package)


@unittest.skipUnless(sys.platform.startswith('linux') and shutil.which('cc'), 'needs Linux and a C compiler')
class Linked(unittest.TestCase):
    def setUp(self):
        self.work = tempfile.mkdtemp(prefix='glibc-floor-test-')
        self.addCleanup(shutil.rmtree, self.work, True)
        with open(os.path.join(self.work, 'calls.c'), 'w') as f:
            f.write('#include <math.h>\n#include <stdio.h>\n#include <stdlib.h>\n'
                    'int main(int c, char **v) { double x = atof(v[c - 1]);\n'
                    '  printf("%.17g %.17g %.17g %.17g %.17g\\n", exp(x), exp2(x), log(x), log2(x), pow(x, x));\n'
                    '  return 0; }\n')

    def link(self, name, pinned):
        out = os.path.join(self.work, name)
        cmd = ['cc', '-O1', '-fno-builtin', os.path.join(self.work, 'calls.c')]
        if pinned:
            cmd += [os.path.join(REPO, 'config', 'linux-glibc-floor.c')] + ['-Wl,--wrap=' + n for n in NAMES]
        p = subprocess.run(cmd + ['-o', out, '-lm'], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        self.assertEqual(p.returncode, 0, p.stdout.decode('utf-8', 'replace'))
        return out

    def versions(self, path):
        """{name: version asked for} of the five, from the file's dynamic symbols."""
        p = subprocess.run(['readelf', '--dyn-syms', '-W', path], stdout=subprocess.PIPE, check=True)
        found = {}
        for name, version in re.findall(r'\s(\w+)@(GLIBC_[0-9.]+)', p.stdout.decode('utf-8', 'replace')):
            if name in NAMES:
                found[name] = version
        return found

    @unittest.skipUnless(shutil.which('readelf'), 'needs readelf')
    def test_a_program_linked_with_it_asks_for_no_version_glibc_2_28_lacks(self):
        plain = self.versions(self.link('plain', False))
        if set(plain.values()) != {'GLIBC_2.29'}:
            self.skipTest('this glibc gives the five no GLIBC_2.29 version: %r' % plain)
        pinned = self.versions(self.link('pinned', True))
        self.assertEqual(sorted(pinned), sorted(NAMES))
        for name, version in pinned.items():
            self.assertLess(check_elf_floor.version_key(version.split('_', 1)[1]), check_elf_floor.version_key('2.28'),
                            (name, version))

    def test_the_answers_are_the_same(self):
        plain, pinned = self.link('plain', False), self.link('pinned', True)
        for x in ('2.5', '0.1', '0.3', '700', '709.8', '1e-300', '3.3e-5', '37.5', '1000', '0'):
            a = subprocess.run([plain, x], stdout=subprocess.PIPE, check=True).stdout
            b = subprocess.run([pinned, x], stdout=subprocess.PIPE, check=True).stdout
            self.assertEqual(a, b, x)


if __name__ == '__main__':
    unittest.main()
