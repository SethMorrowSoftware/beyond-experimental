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
"""What the tests run of the engine (tools/ci/engine_coverage.py): that no
count is lost without a word, and what the report says.

  python3 -m unittest discover -s tools/ci/tests
"""

import collections
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
import unittest.mock

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import engine_coverage  # noqa: E402


def document(folder, file, lines, functions):
    """What gcov says of one file: lines is {number: count}, functions a list of
    (first line, last line, signature, calls)."""
    return {
        'current_working_directory': folder,
        'files': [{
            'file': file,
            'lines': [{'line_number': n, 'count': c} for n, c in lines.items()],
            'functions': [{'start_line': s, 'end_line': e, 'start_column': 1, 'demangled_name': name,
                           'execution_count': c} for s, e, name, c in functions]}]}


def put(folder, *path):
    name = os.path.join(folder, *path)
    os.makedirs(os.path.dirname(name), exist_ok=True)
    open(name, 'w').close()
    return name


class CountsOfFiles(unittest.TestCase):

    def setUp(self):
        # (gcov's paths are the compiler's, from the folder that make ran in)
        self.root = os.path.join(os.sep, 'checkout')
        self.make = os.path.join(self.root, 'build', 'livecode')

    def counts(self, *documents):
        counts = engine_coverage.Counts()
        for one in documents:
            counts.add(one, self.root)
        return counts

    def test_the_file_is_named_from_the_checkout(self):
        counts = self.counts(document(self.make, '../../engine/src/field.cpp', {3: 1}, []),
                             document(self.make, '/usr/include/c++/13/vector', {3: 1}, []),
                             document(self.make, '../../libfoundation/src/foundation-string.cpp', {3: 1}, []))
        self.assertEqual(list(counts.lines), ['engine/src/field.cpp'])

    def test_a_header_is_counted_in_all_that_include_it(self):
        one = document(self.make, '../../engine/src/exec.h', {3: 1, 4: 0}, [(3, 4, 'a()', 1)])
        two = document(self.make, '../../engine/src/exec.h', {3: 0, 5: 2}, [(3, 4, 'a()', 2), (5, 5, 'b()', 0)])
        counts = self.counts(one, two)
        self.assertEqual(dict(counts.lines['engine/src/exec.h']), {3: 1, 4: 0, 5: 2})
        both = engine_coverage.Counts()
        both.update(self.counts(one))
        both.update(self.counts(two))
        self.assertEqual(both.lines, counts.lines)
        self.assertEqual(both.functions, counts.functions)

    def test_what_was_not_run(self):
        counts = self.counts(document(self.make, '../../engine/src/field.cpp', {
            10: 4, 11: 4, 20: 0, 21: 0, 30: 0, 31: 7}, [
                (10, 12, 'called()', 4), (20, 22, 'never()', 0),
                # copied into those that call it: its lines were run, its own body was not
                (30, 32, 'copied()', 0)]))
        self.assertEqual(counts.not_run('engine/src/field.cpp'), [(20, 'never()')])


class CountsOfABuild(unittest.TestCase):

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.build = os.path.join(os.path.realpath(folder.name), 'build')
        self.data = os.path.join(os.path.realpath(folder.name), 'data')
        os.makedirs(self.data)
        self.notes = put(self.build, 'out', 'kernel', 'engine', 'src', 'field.gcno')

    def written(self, path):
        """A file of counts, where GCOV_PREFIX puts those of an object."""
        return put(self.data, *os.path.splitdrive(path)[1].strip(os.sep).split(os.sep))

    @unittest.skipIf(os.name == 'nt', 'makes symbolic links')
    def test_the_notes_are_put_beside_the_counts(self):
        counts = self.written(self.notes[:-5] + '.gcda')
        for _ in range(2):  # a second report finds them there
            self.assertEqual(engine_coverage.link_notes(self.data, self.build), {counts: self.notes})
        self.assertEqual(os.path.realpath(counts[:-5] + '.gcno'), self.notes)

    def test_counts_beside_their_object(self):
        counts = put(self.build, 'out', 'kernel', 'engine', 'src', 'field.gcda')
        self.assertEqual(engine_coverage.link_notes(self.build, self.build), {counts: self.notes})

    def test_counts_of_another_build(self):
        self.written(self.notes[:-5].replace('field', 'gone') + '.gcda')
        with self.assertRaises(engine_coverage.CoverageError) as caught:
            engine_coverage.link_notes(self.data, self.build)
        self.assertIn('gone', str(caught.exception))

    def test_no_counts(self):
        with self.assertRaises(engine_coverage.CoverageError) as caught:
            engine_coverage.link_notes(self.data, self.build)
        self.assertIn('GCOV_PREFIX', str(caught.exception))

    def test_an_engine_that_nothing_started(self):
        server = put(self.build, 'out', 'kernel-server', 'engine', 'src', 'srvmain.gcno')
        put(self.build, 'out', 'libFoundation', 'libfoundation', 'src', 'foundation-string.gcno')
        self.assertEqual(engine_coverage.never_started(self.build, [self.notes]), [server])


class Gcov(unittest.TestCase):

    def answer(self, status, out=b'', err=b''):
        done = subprocess.CompletedProcess([], status, out, err)
        with unittest.mock.patch.object(engine_coverage.subprocess, 'run', return_value=done):
            return engine_coverage.run_gcov('gcov', os.path.join('data', 'field.gcda'))

    def test_its_answer(self):
        self.assertEqual(self.answer(0, b'{}', b'field.gcda:cannot open data file, assuming not executed'), '{}')

    def test_it_fails(self):
        with self.assertRaises(engine_coverage.CoverageError):
            self.answer(5, err=b'field.gcno:cannot open notes file')

    def test_counts_that_were_damaged(self):
        with self.assertRaises(engine_coverage.CoverageError) as caught:
            self.answer(0, b'{}', b"field.gcda:profile mismatch for 'OXTField::open()'\n")
        self.assertIn('damaged', str(caught.exception))

    def test_documents_one_after_the_other(self):
        self.assertEqual(list(engine_coverage.documents('{"a": 1}\n{"b": [2]}\n')), [{'a': 1}, {'b': [2]}])
        self.assertEqual(list(engine_coverage.documents(' \n')), [])


class TheReport(unittest.TestCase):

    def test_names(self):
        for signature, name in (
                ('OXTField::open()', 'OXTField::open'),
                ('OXTFilesExecDelete(OXTExecContext&, __OXTString*)', 'OXTFilesExecDelete'),
                ('void (anonymous namespace)::go(int (*)(int))', 'void (anonymous namespace)::go'),
                ('no_parentheses', 'no_parentheses')):
            self.assertEqual(engine_coverage.short(signature), name)

    def test_what_scripts_reach(self):
        for signature, reached in (
                ('OXTFilesExecDelete(OXTExecContext&, __OXTString*)', True),
                ('OXTDelete::exec_ctxt(OXTExecContext&)', True),
                ('OXTField::GetText(OXTExecContext &, unsigned int) const', True),
                ('OXTOperator<&(OXTMathEvalDiv(OXTExecContext&, double))>::canbeunary() const', False),
                ('helper(int, OXTExecContext&)', False),
                ('no_parentheses', False)):
            self.assertEqual(engine_coverage.from_scripts(signature), reached, signature)

    def report(self):
        total, scripts = engine_coverage.Counts(), engine_coverage.Counts()
        root = os.path.join(os.sep, 'checkout')
        for counts, run in ((total, 1), (scripts, 0)):
            counts.add(document(root, 'engine/src/exec-files.cpp', {1: 1, 2: 0, 3: 0, 9: run}, [
                (1, 1, 'OXTFilesExecDelete(OXTExecContext&, __OXTString*)', 1),
                (2, 2, 'OXTFilesExecRename(OXTExecContext&, __OXTString*)', 0),
                (3, 3, 'helper(int)', 0)]), root)
        listed = {'engine/src/exec-files.cpp': 'Exec', 'engine/src/w32dc.cpp': 'Desktop - Windows',
                  'engine/src/w32dc.h': 'Desktop - Windows'}
        with unittest.mock.patch.object(engine_coverage, 'parts', return_value=(listed, None)):
            return engine_coverage.summary(total, collections.OrderedDict([('scripts', scripts), ('all', total)]))

    def test_the_numbers(self):
        result = self.report()
        part = result['parts']['Exec']
        self.assertEqual((part['lines'], part['run'], part['by']), (4, 2, {'scripts': 1, 'all': 2}))
        self.assertEqual((part['functions'], part['not_run']), (3, 2))
        self.assertEqual((part['script_functions'], part['script_not_run']), (2, 1))
        json.dumps(result)

    def test_the_text(self):
        text = engine_coverage.markdown(self.report())
        self.assertIn('| Exec | 4 | 50% | 25% | 50% | 3 | 2 | 2 | 1 |', text)
        self.assertIn('- `src/exec-files.cpp` (1 of 2): `OXTFilesExecRename`', text)
        self.assertNotIn('helper', text)
        # (a header that nothing counted is no file that this build leaves out)
        self.assertIn('- Desktop - Windows (1): `src/w32dc.cpp`', text)

    def test_the_parts_are_those_of_the_map(self):
        group_of, _ = engine_coverage.parts()
        self.assertEqual(group_of['engine/src/exec-files.cpp'], 'Exec')


@unittest.skipUnless(sys.platform.startswith('linux') and shutil.which('g++') and shutil.which('gcov'),
                     'needs GCC and gcov')
class AnEngine(unittest.TestCase):
    """The whole of it: a program that is built to count, and run."""

    def test_what_a_run_leaves(self):
        with tempfile.TemporaryDirectory() as root:
            root = os.path.realpath(root)
            build, data = os.path.join(root, 'build'), os.path.join(root, 'data')
            source = put(root, 'engine', 'src', 'go.cpp')
            with open(source, 'w') as f:
                f.write('int run() { return 0; }\n'
                        'int not_run() { return 1; }\n'
                        'int main(int n, char **) { return n > 1 ? not_run() : run(); }\n')
            other = put(root, 'engine', 'src', 'server.cpp')
            with open(other, 'w') as f:
                f.write('int serve() { return 0; }\n')
            objects = os.path.join(build, 'out', 'kernel', 'engine', 'src')
            os.makedirs(objects)
            for path in (source, other):
                subprocess.run(['g++', '--coverage', '-O0', '-c', os.path.relpath(path, build), '-o', os.path.join(
                    objects, os.path.basename(path)[:-4] + '.o')], cwd=build, check=True)
            program = os.path.join(build, 'go')
            subprocess.run(['g++', '--coverage', os.path.join(objects, 'go.o'), '-o', program], check=True)
            subprocess.run([program], env=dict(os.environ, GCOV_PREFIX=data), check=True)

            paths = engine_coverage.link_notes(data, build)
            counts = engine_coverage.collect(paths, jobs=1, root=root)
            self.assertEqual(counts.not_run('engine/src/go.cpp'), [(2, 'not_run()')])
            rest = engine_coverage.never_started(build, paths.values())
            self.assertEqual([os.path.basename(n) for n in rest], ['server.gcno'])
            counts.update(engine_coverage.collect(rest, jobs=1, root=root))
            self.assertEqual(counts.not_run('engine/src/server.cpp'), [(1, 'serve()')])


if __name__ == '__main__':
    unittest.main()
