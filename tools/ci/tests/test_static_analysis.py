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
"""tools/ci/static_analysis.py: it finds how the build compiled each file, takes
along what the build made, and runs Clang's analyzer over it. And "Build (Linux)"
uses it.

  python3 -m unittest discover -s tools/ci/tests
"""

import contextlib
import io
import json
import os
import re
import shutil
import stat
import sys
import tarfile
import tempfile
import unittest
import unittest.mock

import yaml

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import compiler_warnings  # noqa: E402
import static_analysis  # noqa: E402

BUILD = 'build-linux-x86_64/livecode'
DEPS = BUILD + '/out/Release/.deps/out/Release/obj.target/'
OBJECT = 'cmd_out/Release/obj.target/%s.o := %s\n'
ARGUMENTS = ("'-D_LINUX' '-DTEXT=\"a b\"' -Iout/Release/obj/gen/include -I../../engine/src -I../../prebuilt/include "
             '-I../../prebuilt/include/unicode -isystem /usr/include/gtk-2.0 -fPIC -Wall -O3 -g3 -std=c++17 '
             '-fno-gnu-unique -fno-rtti -MMD -MF out/Release/.deps/x.o.d.raw  -c -o out/Release/obj.target/x.o ')
MEANING = ['-D_LINUX', '-DTEXT="a b"', '-Iout/Release/obj/gen/include', '-I../../engine/src', '-I../../prebuilt/include',
           '-I../../prebuilt/include/unicode', '-isystem', '/usr/include/gtk-2.0', '-fPIC', '-std=c++17', '-fno-rtti']
FAULT = '''\
#include "made.h"
int second(int *p_number) { return *p_number; }
int first(bool p_nothing)
{
	int t_number = MADE;
	return second(p_nothing ? nullptr : &t_number);
}
'''

THROWS = '''\
#include "error.h"
static bool find(bool p_there, int*& r_number)
{
	static int s_number;
	if (!p_there)
		return OXTErrorThrowGone();
	r_number = &s_number;
	return true;
}
int first(bool p_there)
{
	int *t_number = nullptr;
	return find(p_there, t_number) ? *t_number : 0;
}
'''


class WithATree(unittest.TestCase):

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = os.path.join(folder.name, 'tree')
        self.elsewhere = os.path.join(folder.name, 'elsewhere')
        self.log = os.path.join(folder.name, 'analysis.txt')
        self.packed = os.path.join(folder.name, 'build.tar.gz')
        self.write('engine/src/field.cpp', FAULT)
        self.write('engine/src/c.c', 'int c;\n')
        for name in ('engine/test/test_field.cpp', 'thirdparty/libpng/png.c'):
            self.write(name, '')
        self.write(BUILD + '/out/Release/obj/gen/include/made.h', '#define MADE 1\n')
        self.write(BUILD + '/out/Release/obj/gen/include/made.o', 'an object')
        self.write('prebuilt/include/unicode/u.h', '')
        for name, command in (
                ('kernel/engine/src/field', '/usr/bin/ccache /tree/tools/cxx_by_std.sh ' + ARGUMENTS + '../../engine/src/field.cpp'),
                ('kernel-server/engine/src/field', 'g++ -DMODE_SERVER -c -o x.o ../../engine/src/field.cpp'),
                ('kernel/engine/src/c', 'gcc-10 -I. -c -o x.o ../../engine/src/c.c'),
                ('kernel/engine/src/gone', 'g++ -c -o x.o ../../engine/src/gone.cpp'),
                ('test-kernel/engine/test/test_field', 'g++ -c -o x.o ../../engine/test/test_field.cpp'),
                ('png/png', 'cc -c -o x.o ../../thirdparty/libpng/png.c'),
                ('made/made', 'g++ -c -o x.o out/Release/obj/gen/made.cpp')):
            self.write(DEPS + name + '.o.d', OBJECT % (name, command) + 'x.o: x.cpp\n')
        self.write(DEPS + 'kernel.a.d', 'cmd_out/Release/obj.target/kernel.a := ar crs x\n')

    def write(self, name, text, root=None):
        path = os.path.join(root or self.root, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'w') as f:
            f.write(text)
        return path

    def build(self, root=None):
        return os.path.join(root or self.root, BUILD)

    def main(self, *args):
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out), \
                unittest.mock.patch.object(static_analysis, 'REPO', self.root):
            status = static_analysis.main(list(args))
        return status, out.getvalue()

    def fake_clang(self, script):
        for name in ('clang-18', 'clang++-18'):
            path = self.write('bin/' + name, '#!/bin/sh\n' + script, os.path.dirname(self.root))
            os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)
        return os.path.join(os.path.dirname(self.root), 'bin', 'clang-18')


class Commands(WithATree):

    def test_our_own_files_with_what_gives_them_their_meaning(self):
        found = static_analysis.commands(self.build(), self.root)
        # (as the first kind of the engine compiles it)
        self.assertEqual(found, {'engine/src/field.cpp': MEANING, 'engine/src/c.c': ['-I.']})

    def test_no_build(self):
        with self.assertRaises(static_analysis.AnalysisError):
            static_analysis.commands(self.root, self.root)
        self.assertEqual(self.main('run', '--build', self.root, '--log', self.log)[0], 2)

    def test_what_the_build_made(self):
        found = static_analysis.commands(self.build(), self.root)
        # (prebuilt/include has the other one in it)
        self.assertEqual(static_analysis.made_folders(self.build(), found, self.root), ['build-linux-x86_64/livecode', 'prebuilt/include'])
        del found['engine/src/c.c']
        self.assertEqual(static_analysis.made_folders(self.build(), found, self.root),
                         [BUILD + '/out/Release/obj/gen/include', 'prebuilt/include'])


class Pack(WithATree):

    def test_to_another_checkout(self):
        os.remove(os.path.join(self.root, DEPS, 'kernel/engine/src/c.o.d'))
        status, out = self.main('pack', '--build', self.build(), '--output', self.packed)
        self.assertEqual(status, 0, out)
        self.assertIn('1 files, and what the build made for them', out)
        os.makedirs(self.elsewhere)
        build, found = static_analysis.unpack(self.packed, self.elsewhere)
        self.assertEqual((build, found), (self.build(self.elsewhere), {'engine/src/field.cpp': MEANING}))
        self.assertEqual(os.listdir(os.path.join(build, 'out/Release/obj/gen/include')), ['made.h'])
        self.assertTrue(os.path.exists(os.path.join(self.elsewhere, 'prebuilt/include/unicode/u.h')))

    def test_what_does_not_belong_there(self):
        for name in ('engine/src/field.cpp', 'prebuilt/../engine/src/field.cpp', '/tmp/x', '../x'):
            with tarfile.open(self.packed, 'w:gz') as tar:
                for arcname, text in ((static_analysis.COMMANDS, json.dumps({'build': BUILD, 'files': {}})), (name, 'x')):
                    info = tarfile.TarInfo(arcname)
                    info.size = len(text)
                    tar.addfile(info, io.BytesIO(text.encode()))
            with self.assertRaises(static_analysis.AnalysisError):
                static_analysis.unpack(self.packed, self.elsewhere)


class Run(WithATree):

    @unittest.skipIf(os.name == 'nt', 'a shell script stands in for clang')
    def test_the_log(self):
        clang = self.fake_clang('for last; do :; done; echo "$last:1:2: warning: found [core.Fake]"; echo "$0 $*" >> "%s/said"\n' % self.root)
        status, out = self.main('run', '--build', self.build(), '--log', self.log, '--clang', clang)
        self.assertEqual(status, 0, out)
        self.assertIn('2 files analyzed in', out)
        with open(self.log) as f:
            self.assertEqual(f.read(), '== engine/src/c.c\n../../engine/src/c.c:1:2: warning: found [core.Fake]\n'
                                       '== engine/src/field.cpp\n../../engine/src/field.cpp:1:2: warning: found [core.Fake]\n')
        with open(os.path.join(self.root, 'said')) as f:
            said = sorted(f.read().splitlines())
        # C with the one compiler and C++ with the other
        self.assertTrue(said[1].startswith(clang + ' --analyze '), said[1])
        self.assertTrue(said[0].startswith(clang.replace('clang-18', 'clang++-18') + ' --analyze '), said[0])
        self.assertTrue(said[0].endswith(' -std=c++17 -fno-rtti ../../engine/src/field.cpp'), said[0])
        # only a part of them
        status, out = self.main('run', '--build', self.build(), '--log', self.log, '--clang', clang, 'field')
        self.assertIn('1 files analyzed in', out)
        self.assertEqual(self.main('run', '--build', self.build(), '--log', self.log, '--clang', clang, 'button')[0], 2)

    @unittest.skipIf(os.name == 'nt', 'a shell script stands in for clang')
    def test_a_file_that_cannot_be_analyzed(self):
        clang = self.fake_clang('for last; do :; done; case "$last" in *field*) echo "x.h:1:2: error: no header"; exit 1;; esac\n')
        status, out = self.main('run', '--build', self.build(), '--log', self.log, '--clang', clang)
        self.assertEqual(status, 1)
        self.assertIn('FAIL engine/src/field.cpp: clang ended with 1\n    x.h:1:2: error: no header\n', out)
        self.assertIn('1 of them not', out)

    @unittest.skipUnless(os.name != 'nt' and shutil.which('clang++'), 'it reads a build for Linux, and there is clang for that')
    def test_clang_finds_a_fault(self):
        self.write('engine/src/field.cpp', FAULT)
        status, out = self.main('run', '--build', self.build(), '--log', self.log, 'field')
        self.assertEqual(status, 0, out)
        with open(self.log) as f:
            found = compiler_warnings.read(f, {'engine/src/field.cpp': 'engine/src/field.cpp'})
        self.assertEqual(dict((key, list(at)) for key, at in found.items()), {('engine/src/field.cpp', 'core.NullDereference'): [2]})

    @unittest.skipUnless(os.name != 'nt' and shutil.which('clang++'), 'it reads a build for Linux, and there is clang for that')
    def test_a_throw_answers_false(self):
        self.write('engine/src/error.h', 'bool OXTErrorThrowGone(void);\nvoid OXTRethrow(void);\n')
        self.write('engine/src/field.cpp', THROWS)
        for own, expected in (('', []), ('bool OXTErrorThrowGone(void) { return true; }\n', ['core.NullDereference'])):
            # (a file that has the throw itself is taken by its word)
            self.write('engine/src/field.cpp', THROWS + own)
            status, out = self.main('run', '--build', self.build(), '--log', self.log, 'field')
            self.assertEqual(status, 0, out)
            with open(self.log) as f:
                found = compiler_warnings.read(f, {'engine/src/field.cpp': 'engine/src/field.cpp'})
            self.assertEqual([kind for name, kind in found], expected)

    def test_the_throws(self):
        self.write('engine/src/error.h', 'extern bool OXTErrorThrowGone(void);\nbool __OXTThrow(int);\nvoid throwing(void);\n')
        self.write('thirdparty/libpng/png.h', 'bool png_Throw(void);\n')
        self.assertEqual(static_analysis.throws(self.root), {'OXTErrorThrowGone', '__OXTThrow'})


class InUse(unittest.TestCase):

    def test_the_build_and_the_job_after_it(self):
        with open(os.path.join(static_analysis.REPO, '.github', 'workflows', 'build-linux.yml')) as f:
            jobs = yaml.safe_load(f)['jobs']
        packs = [step for step in jobs['build']['steps'] if 'static_analysis.py pack' in step.get('run', '')]
        self.assertEqual(len(packs), 1)
        output = re.search(r'--output (\S+)', packs[0]['run']).group(1)
        uploads = [step for step in jobs['build']['steps'] if step.get('with', {}).get('path') == output]
        self.assertEqual(len(uploads), 1)
        job = jobs['static-analysis']
        self.assertIn('build', job['needs'])
        downloads = [step for step in job['steps'] if step.get('with', {}).get('name') == uploads[0]['with']['name']]
        self.assertEqual(len(downloads), 1)
        self.assertTrue(any(re.search(r'static_analysis\.py run --input \S*' + re.escape(output), step.get('run', ''))
                            for step in job['steps']))


if __name__ == '__main__':
    unittest.main()
