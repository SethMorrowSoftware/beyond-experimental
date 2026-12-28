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
"""What the engine's files use of each other (tools/ci/engine_links.py): how it
reads objects, finds the knot, and says that a file has been tied to it again.

  python3 -m unittest discover -s tools/ci/tests
"""

import contextlib
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
import unittest.mock

import yaml

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
sys.path.insert(0, HERE)
import engine_links  # noqa: E402
import engine_map  # noqa: E402

# The parts of the engine (as engine-sources.gypi names them) of which every
# file that Linux compiles needs nothing of the knot
FREE_PARTS = ('Sockets', 'System')


def files(**wanted):
    """Files as read_objects gives them: a='b c' is a file that uses what b and
    c have. Each has one function, with its own name."""
    return dict((name, (set([name]), set(uses.split()))) for name, uses in wanted.items())


class Objects(unittest.TestCase):

    def test_what_an_object_has_and_needs(self):
        has, needs = engine_links.symbols('\n'.join([
            '_Z3onev T 0000000000000000 000000000000000b',
            'sSet b 0000000000000000 0000000000000004',
            'MCset B 0000000000000000 0000000000000004',
            'kNames R 0000000000000000 0000000000000004',
            '_ZTV7MCThing V 0000000000000000 0000000000000028',
            '_ZZN7MCThing4sizeEvE4once V 0000000000000000 0000000000000008',
            '_ZN7MCThing4sizeEv W 0000000000000000 0000000000000006',
            '_Z3twov U         ',
            'gdk_perhaps w         ', '']))
        self.assertEqual(has, {'_Z3onev', 'MCset', 'kNames', '_ZTV7MCThing'})
        self.assertEqual(needs, {'_Z3twov', 'gdk_perhaps'})

    def test_what_the_compiler_adds_is_no_link(self):
        has, needs = engine_links.symbols('__stack_chk_fail T 0 1\n')
        self.assertEqual((has, needs), (set(), set()))
        has, needs = engine_links.symbols('__stack_chk_fail U\nmalloc U\n')
        self.assertEqual((has, needs), (set(), {'malloc'}))

    def test_a_build_without_the_engine(self):
        with tempfile.TemporaryDirectory() as build:
            with self.assertRaises(engine_links.LinksError) as caught:
                engine_links.objects(build)
        self.assertIn('has kernel been built?', str(caught.exception))

    def test_objects_have_the_names_of_their_sources(self):
        with tempfile.TemporaryDirectory() as build:
            folder = os.path.join(build, 'out', 'Release', 'obj.target', 'kernel', 'engine', 'src')
            os.makedirs(folder)
            for name in ('chunk.o', 'chunk.d', 'mac-core.o', 'made-by-the-build.o'):
                open(os.path.join(folder, name), 'w').close()
            found = engine_links.objects(build, ['kernel'])
        self.assertEqual(sorted(found), ['src/chunk.cpp', 'src/mac-core.mm', 'src/made-by-the-build'])
        self.assertEqual(found['src/chunk.cpp'], os.path.join(folder, 'chunk.o'))


class TheKnot(unittest.TestCase):

    def test_what_nobody_has_is_no_link(self):
        uses = engine_links.links(files(a='b malloc', b=''))
        self.assertEqual(dict(uses['a']), {'b': {'b'}})
        self.assertEqual(dict(uses['b']), {})

    def test_knots(self):
        uses = engine_links.links(files(a='b', b='c', c='a d', d='', e='f', f='e', g='a e'))
        self.assertEqual(engine_links.knots(uses), [['a', 'b', 'c'], ['e', 'f'], ['d'], ['g']])

    def test_a_long_chain_is_no_deep_recursion(self):
        chain = dict(('f%05d' % n, 'f%05d' % (n + 1)) for n in range(5000))
        chain['f05000'] = 'f00000'
        self.assertEqual(len(engine_links.knots(engine_links.links(files(**chain)))[0]), 5001)

    def test_the_ground(self):
        result = engine_links.make(files(a='b', b='a c', c='d', d='', e='f', f='', g='e a', h='g'))
        self.assertEqual(result['knot'], ['a', 'b'])
        # h needs nothing of the knot itself, but g, which it uses, does
        self.assertEqual(result['ground'], ['c', 'd', 'e', 'f'])

    def test_what_holds_a_file(self):
        result = engine_links.make(files(a='b', b='a c', c='', g='a b c', h='g'))
        self.assertEqual(result['waiting'], [
            (1, 'a', [('b', 'b')]), (1, 'b', [('a', 'a')]), (1, 'h', [('g', 'g')]),
            (2, 'g', [('a', 'a'), ('b', 'b')])])

    def test_without_a_knot_all_stand_on_the_ground(self):
        result = engine_links.make(files(a='b', b=''))
        self.assertEqual((result['knot'], result['ground']), ([], ['a', 'b']))


class TheBaseline(unittest.TestCase):

    def compare(self, ground, **wanted):
        return engine_links.compare(engine_links.make(files(**wanted)), {'ground': ground})

    def test_as_it_was(self):
        self.assertEqual(self.compare(['c'], a='b', b='a c', c=''), ([], []))

    def test_a_file_that_is_tied_again(self):
        self.assertEqual(self.compare(['c'], a='b', b='a c', c='a'), ([('c', 'a', 'a')], []))

    def test_only_the_file_that_was_changed_is_named(self):
        # d and e use c, and c is what was tied
        self.assertEqual(self.compare(['c', 'd', 'e'], a='b c', b='a', c='a', d='c', e='d'),
                         ([('c', 'a', 'a')], []))

    def test_a_new_file_between(self):
        # c uses n, which is new and uses the knot
        self.assertEqual(self.compare(['c'], a='b', b='a', c='n', n='a'), ([('c', 'n', 'n')], []))

    def test_a_file_that_is_gone(self):
        self.assertEqual(self.compare(['c', 'gone'], a='b', b='a c', c=''), ([], []))

    def test_a_file_that_has_come_to_the_ground(self):
        self.assertEqual(self.compare([], a='b', b='a', c=''), ([], ['c']))

    def test_the_baseline_has_files_of_the_engine(self):
        with open(engine_links.BASELINE) as f:
            ground = json.load(f)['ground']
        self.assertGreater(len(ground), 40)
        self.assertEqual(ground, sorted(ground))
        for name in ground:
            self.assertTrue(os.path.exists(os.path.join(engine_links.REPO, 'engine', name)),
                            '%s is gone: take it from engine-links-baseline.json' % name)

    def test_whole_parts_stand_on_the_ground(self):
        # When the list is written again, a file of these parts must not
        # leave it unnoticed, and one that is new in them must be on it
        with open(engine_links.BASELINE) as f:
            ground = json.load(f)['ground']
        for part in FREE_PARTS:
            sources = [name for name, its in engine_links.parts().items()
                       if its == part and not name.endswith('.h') and engine_map.platform_of(name) in (None, 'linux')]
            self.assertGreater(len(sources), 5, part)
            self.assertEqual(sorted(set(sources) - set(ground)), [],
                             'these files of "%s" need something of the knot, or are not on the list yet '
                             '(engine_links.py check, and then update)' % part)

    def test_the_script_language_stands_on_the_ground(self):
        # What it asks the rest of the engine goes through interfaces
        # (docs/development/script-pipeline.md, "What its files may include")
        with open(engine_links.BASELINE) as f:
            ground = json.load(f)['ground']
        # (rgb.cpp is no file by itself: colornames.cpp includes it)
        sources = [name for name in engine_links.parts()
                   if name.endswith('.cpp') and name != 'src/rgb.cpp'
                   and engine_map.LANGUAGE.match(os.path.basename(name))]
        self.assertGreater(len(sources), 30)
        self.assertEqual(sorted(set(sources) - set(ground)), [],
                         'these files of the script language need something of the knot, or are not on the list yet '
                         '(engine_links.py check, and then update)')

    def test_the_linux_builds_check_it(self):
        for workflow in ('build-linux.yml', 'linux-gtk3.yml'):
            with open(os.path.join(engine_links.REPO, '.github', 'workflows', workflow), encoding='utf-8') as f:
                steps = yaml.safe_load(f)['jobs']['build']['steps']
            order = [step['name'] for step in steps]
            checks = [step['name'] for step in steps if 'engine_links.py check --build ' in step.get('run', '')]
            self.assertEqual(len(checks), 1, workflow)
            self.assertGreater(order.index(checks[0]), order.index('Build'), workflow)


class TheReport(unittest.TestCase):

    def test_parts(self):
        result = engine_links.make(files(a='b', b='a c', c=''))
        part_of = {'a': 'Objects', 'b': 'Objects', 'c': 'System'}
        found = engine_links.between_parts(result, part_of)
        self.assertEqual(dict((k, dict(v)) for k, v in found.items()), {'Objects': {'System': {'c'}}})
        with unittest.mock.patch.object(engine_links, 'readable', lambda names: dict((n, n + '()') for n in names)):
            text = engine_links.markdown(result, part_of)
            self.assertIn('3 source files. 2 of them are one knot', text)
            self.assertIn('- **Objects**: System 1', text)
            self.assertIn('- `a` (1): `b()` of `b`', text)
            self.assertEqual(engine_links.part_report(result, part_of, 'Objects'),
                             'System: c\n    c() (b)\n')

    def test_a_part_that_there_is_not(self):
        with self.assertRaises(engine_links.LinksError) as caught:
            engine_links.part_report(engine_links.make(files(a='')), {'a': 'System'}, 'Sytem')
        self.assertIn('the parts are System', str(caught.exception))

    def test_names_as_they_are_where_nothing_can_read_them(self):
        self.assertEqual(engine_links.readable(['_Z3onev'], 'no-such-program'), {'_Z3onev': '_Z3onev'})


@unittest.skipUnless(sys.platform.startswith('linux') and shutil.which('c++') and shutil.which('nm'),
                     'reads the objects of a Linux compiler')
class ABuild(unittest.TestCase):
    """The whole of it, on an engine of four files."""

    SOURCES = {
        'chunk.cpp': 'extern int MCset; int two(); int one() { return two() + MCset; }',
        'field.cpp': 'int one(); int ground(); int two() { return ground() ? one() : 0; }',
        'path.cpp': 'namespace { int own() { return 1; } } int ground() { return own(); }',
        'globals.cpp': 'int MCset = 1;',
    }

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.build = folder.name
        self.baseline = os.path.join(self.build, 'baseline.json')
        patch = unittest.mock.patch.object(engine_links, 'BASELINE', self.baseline)
        patch.start()
        self.addCleanup(patch.stop)
        self.compile(self.SOURCES)

    def compile(self, sources):
        folder = os.path.join(self.build, 'out', 'Release', 'obj.target', 'kernel', 'engine', 'src')
        os.makedirs(folder, exist_ok=True)
        for name, text in sources.items():
            subprocess.run(['c++', '-c', '-x', 'c++', '-', '-o', os.path.join(folder, name[:-4] + '.o')],
                           input=text.encode(), check=True)

    def run_it(self, command, *more):
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            status = engine_links.main([command] + list(more) + ['--build', self.build, '--targets', 'kernel'])
        return status, out.getvalue() + err.getvalue()

    def test_a_file_is_tied_and_freed(self):
        self.assertEqual(self.run_it('update')[0], 0)
        with open(self.baseline) as f:
            self.assertEqual(json.load(f), {'ground': ['src/globals.cpp', 'src/path.cpp']})
        self.assertEqual(self.run_it('check')[0], 0)
        self.compile({'path.cpp': 'int one(); int ground() { return one(); }'})
        status, said = self.run_it('check')
        self.assertEqual(status, 1, said)
        self.assertIn('path.cpp', said)
        self.assertIn('one()', said)
        # It leaves the list when that is written again, and not in silence
        status, said = self.run_it('update')
        self.assertEqual(status, 0, said)
        self.assertIn('NEW src/path.cpp stood on the ground, and uses one() of src/chunk.cpp', said)
        with open(self.baseline) as f:
            self.assertEqual(json.load(f), {'ground': ['src/globals.cpp']})
        self.compile({'path.cpp': self.SOURCES['path.cpp'], 'field.cpp': 'int two() { return 2; }'})
        status, said = self.run_it('check')
        self.assertEqual(status, 0, said)
        self.assertIn('chunk.cpp', said)

    def test_a_class_with_virtual_functions(self):
        # Who makes an object needs the table of its functions, which is in
        # the file that has the first of them. A class that has none in any
        # file has its table wherever it is made: that is no link
        thing = 'struct Thing { %s; virtual int size(); }; '
        inline = 'struct Other { virtual int size() { return 1; } }; '
        self.compile({'path.cpp': thing % 'virtual int one()' + 'int one(); int Thing::one() { return ::one(); }'
                                  ' int Thing::size() { return 2; } int ground() { return 0; }',
                      'globals.cpp': thing % 'virtual int one()' + 'Thing thing; int MCset = 1;',
                      'field.cpp': inline + 'Other mine; int one(); int two() { return one(); }',
                      'chunk.cpp': inline + 'Other its; int two(); int one() { return two(); }'})
        data = os.path.join(self.build, 'links.json')
        self.assertEqual(self.run_it('report', '--json', data)[0], 0)
        with open(data) as f:
            found = json.load(f)
        self.assertEqual(found['uses']['src/globals.cpp'], {'src/path.cpp': ['_ZTV5Thing']})
        self.assertEqual(found['uses']['src/field.cpp'], {'src/chunk.cpp': ['_Z3onev']})
        self.assertEqual(found['ground'], [])

    def test_the_report(self):
        data = os.path.join(self.build, 'links.json')
        status, said = self.run_it('report', '--json', data)
        self.assertEqual(status, 0, said)
        self.assertIn('4 source files. 2 of them are one knot', said)
        with open(data) as f:
            found = json.load(f)
        self.assertEqual(found['knot'], ['src/chunk.cpp', 'src/field.cpp'])
        self.assertEqual(found['uses']['src/chunk.cpp']['src/globals.cpp'], ['MCset'])

    def test_no_build(self):
        status, said = self.run_it('check', '--nm', 'no-such-program')
        self.assertEqual(status, 2, said)


if __name__ == '__main__':
    unittest.main()
