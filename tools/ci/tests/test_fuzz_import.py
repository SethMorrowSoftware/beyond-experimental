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

"""tools/ci/fuzz_import.py, the fuzzer of file import, and
.github/workflows/fuzz.yml, which runs it every night: the seed files it
finds, its changes to them, the cases it writes, how it tells a crash and a
hang from a case that ends, and a whole run on a stand-in engine (a small
script that crashes, hangs or ends as a case asks), with what it keeps and
its exit status.

  python3 -m unittest discover -s tools/ci/tests
"""

import contextlib
import io
import os
import random
import shutil
import stat
import struct
import sys
import tempfile
import unittest

import yaml

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import fuzz_import  # noqa: E402

WORKFLOW = os.path.join(ROOT, '.github', 'workflows', 'fuzz.yml')

POSIX = os.name == 'posix'
LINUX = sys.platform.startswith('linux')

# A stand-in for the standalone engine, called as the fuzzer calls it
# (-ui LOADER KIND PATH): it crashes, hangs or ends as the case's file says,
# and crashes when a stack case has a resource fork beside it, which the
# importer would read with the stack (OXTHcstak::readsidecarresources)
FAKE_ENGINE = '''#!/bin/sh
if [ "$3" = stack ] && { [ -e "$4.rsrc" ] || [ -e "$(dirname "$4")/._$(basename "$4")" ]; }; then
  echo "a fork beside the stack: exiting on signal 11"; exit 255
fi
case "$(head -c 5 "$4")" in
  CRASH) echo "standalone-community exiting on signal 11"; exit 255 ;;
  ABORT) kill -SEGV $$ ;;
  SLEEP) sleep 30 ;;
  LIMIT) echo "limit $(ulimit -v)"; exit 0 ;;
  EXITS) echo "Fatal: initialization failed"; exit 1 ;;
esac
echo "result"
exit 0
'''

# Engines that never run the loader: one that cannot start (the dynamic
# loader's words and status for a library that is missing), and one that
# ends as if it had, having done nothing
NO_LIBRARY = '''#!/bin/sh
echo "standalone-community: error while loading shared libraries: libgtk-x11-2.0.so.0" >&2
exit 127
'''
SILENT = '''#!/bin/sh
exit 0
'''


class Seeds(unittest.TestCase):
    def test_every_kind_has_seed_files_from_the_repository(self):
        found = fuzz_import.seeds(ROOT)
        names = {kind: [name for name, _ in found[kind]] for kind in fuzz_import.KINDS}
        self.assertIn(fuzz_import.FORK_STACK, names['stack'])
        self.assertIn(fuzz_import.ADDCOLOR_STACK, names['stack'])
        self.assertTrue(any(n.startswith('damaged/') for n in names['stack']), names['stack'])
        self.assertTrue(names['fork'])
        self.assertTrue(all(n.endswith(fuzz_import.FORK_ENDINGS) for n in names['fork']))
        for rel in fuzz_import.IMAGE_FILES:
            self.assertIn(rel, names['image'])
            self.assertTrue(os.path.isfile(os.path.join(ROOT, rel)), rel)
        self.assertIn('made/indexed.bmp', names['image'])
        # the engine's own stack files, of the formats before 7.0 and after,
        # and the damaged ones its tests open
        for rel in fuzz_import.OXT_STACK_FILES:
            self.assertIn(rel, names['oxtstack'])
            self.assertTrue(os.path.isfile(os.path.join(ROOT, rel)), rel)
        self.assertTrue(any(n.endswith('.rev') for n in names['oxtstack']))
        self.assertTrue(any(n.endswith('.livecode') for n in names['oxtstack']))
        damaged = [n for n in names['oxtstack'] if n.startswith('damaged-stacks/')]
        self.assertTrue(any(n.endswith('.livecode') for n in damaged), damaged)
        self.assertTrue(any(n.endswith('.rev') for n in damaged), damaged)
        self.assertNotIn('damaged-stacks/README.md', damaged)

    def test_a_folder_beside_the_stacks_is_not_a_seed(self):
        work = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, work)
        folder = os.path.join(work, fuzz_import.HYPERCARD)
        os.makedirs(os.path.join(folder, 'games', 'Inside.stack'))
        with open(os.path.join(folder, 'One.stack'), 'wb') as f:
            f.write(b'stack')
        with open(os.path.join(folder, 'README.md'), 'w') as f:
            f.write('not a stack')
        found = fuzz_import.seeds(work)
        self.assertEqual(found['stack'], [('One.stack', b'stack')])

    def test_the_made_bitmaps_say_their_own_sizes(self):
        for name, data in fuzz_import.made_images():
            if not name.endswith('.bmp'):
                continue
            size, offset = struct.unpack('<I4xI', data[2:14])
            header, width, height, planes, bits, compression, image_size = struct.unpack('<IiiHHII', data[14:38])
            self.assertEqual(data[:2], b'BM', name)
            self.assertEqual(size, len(data), name)
            self.assertEqual(offset + image_size, len(data), name)
            self.assertEqual((header, planes), (40, 1), name)
            colours = struct.unpack('<I', data[46:50])[0]
            # (compression 3 has the bits of red, of green and of blue after
            # the header)
            self.assertEqual(offset, 54 + 4 * colours + (12 if compression == 3 else 0), name)
            if compression in (0, 3):
                self.assertEqual(image_size, (width * bits + 31) // 32 * 4 * height, name)

    def test_the_made_xwds_say_their_own_sizes(self):
        made = [(name, data) for name, data in fuzz_import.made_images() if name.endswith('.xwd')]
        self.assertTrue(made)
        for name, data in made:
            fields = struct.unpack('>25I', data[:100])
            header, version, width, height, bits, line, colours = (fields[i] for i in (0, 1, 4, 5, 11, 12, 19))
            self.assertEqual(version, 7, name)
            self.assertEqual(data[header - 1:header], b'\0', name)
            self.assertEqual(header + 12 * colours + line * height, len(data), name)
            self.assertGreaterEqual(line * 8, width * bits, name)

    def test_each_format_with_a_reader_of_the_engines_own_has_a_picture(self):
        endings = {os.path.splitext(name)[1] for name, _ in fuzz_import.made_images()}
        self.assertEqual(endings, {'.bmp', '.xbm', '.xpm', '.xwd', '.pbm', '.pgm', '.ppm'})


class Mutate(unittest.TestCase):
    def test_a_run_seed_makes_the_same_cases_again(self):
        data = bytes(range(256)) * 4
        first = [fuzz_import.mutate(random.Random('s:1'), data) for _ in range(3)]
        again = [fuzz_import.mutate(random.Random('s:1'), data) for _ in range(3)]
        self.assertEqual(first, again)

    def test_it_changes_the_file_and_leaves_the_seed_alone(self):
        data = bytes(range(256)) * 4
        rng = random.Random('changes')
        changed = sum(fuzz_import.mutate(rng, data) != data for _ in range(50))
        self.assertGreater(changed, 40)
        self.assertEqual(data, bytes(range(256)) * 4)

    def test_an_empty_file_stays_empty(self):
        self.assertEqual(fuzz_import.mutate(random.Random(1), b''), b'')


class WriteCase(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.folder)
        self.stacks = {fuzz_import.FORK_STACK: b'cards', fuzz_import.ADDCOLOR_STACK: b'buttons'}

    def read(self, name):
        with open(os.path.join(self.folder, name), 'rb') as f:
            return f.read()

    def test_a_stack_keeps_its_ending(self):
        path = fuzz_import.write_case(self.folder, 'stack', 'forks/Test.hqx', b'data', self.stacks)
        self.assertEqual(os.path.basename(path), 'case.hqx')
        self.assertEqual(self.read('case.hqx'), b'data')
        # (the engine's own stack files too: it tells their formats apart by
        # what they hold, but the ending is the seed's)
        path = fuzz_import.write_case(self.folder, 'oxtstack', 'engine/library_test.livecode', b'own',
                                      self.stacks)
        self.assertEqual(os.path.basename(path), 'case.livecode')
        self.assertEqual(os.listdir(self.folder), ['case.livecode'])
        self.assertEqual(self.read('case.livecode'), b'own')

    def test_a_fork_goes_beside_its_stack_and_the_other_kind_goes(self):
        path = fuzz_import.write_case(self.folder, 'fork', 'forks/Names.rsrc', b'fork', self.stacks)
        self.assertEqual(os.path.basename(path), 'case.stack')
        self.assertEqual(self.read('case.stack'), b'cards')
        self.assertEqual(self.read('case.stack.rsrc'), b'fork')
        fuzz_import.write_case(self.folder, 'fork', 'forks/AddColor.appledouble', b'double', self.stacks)
        self.assertEqual(self.read('case.stack'), b'buttons')
        self.assertEqual(self.read('._case.stack'), b'double')
        self.assertFalse(os.path.exists(os.path.join(self.folder, 'case.stack.rsrc')))

    def test_a_stack_after_a_fork_has_no_fork_beside_it(self):
        # The importer reads a bare stack's fork from beside it
        # (OXTHcstak::readsidecarresources), so a fork an earlier case left
        # would be read with this stack, and a crash kept without it
        for fork in ('forks/Names.rsrc', 'forks/AddColor.appledouble'):
            fuzz_import.write_case(self.folder, 'fork', fork, b'fork', self.stacks)
            path = fuzz_import.write_case(self.folder, 'stack', 'TestCards.stack', b'stack', self.stacks)
            self.assertEqual(os.path.basename(path), 'case.stack')
            self.assertEqual(sorted(os.listdir(self.folder)), ['case.stack'], fork)
            self.assertEqual(self.read('case.stack'), b'stack')

    def test_a_case_holds_only_its_own_files(self):
        fuzz_import.write_case(self.folder, 'stack', 'forks/Test.hqx', b'data', self.stacks)
        os.makedirs(os.path.join(self.folder, '__MACOSX'))
        path = fuzz_import.write_case(self.folder, 'image', 'tiny.png', b'picture', self.stacks)
        self.assertEqual(os.listdir(self.folder), ['case.picture'])
        self.assertEqual(path, os.path.join(self.folder, 'case.picture'))
        # (and a folder not there yet is made)
        inside = os.path.join(self.folder, 'w0', 'case')
        fuzz_import.write_case(inside, 'image', 'tiny.png', b'picture', self.stacks)
        self.assertEqual(os.listdir(inside), ['case.picture'])


def fake_engine(folder, script=FAKE_ENGINE):
    path = os.path.join(folder, 'standalone-community')
    with open(path, 'w') as f:
        f.write(script)
    os.chmod(path, os.stat(path).st_mode | stat.S_IEXEC)
    return path


@unittest.skipUnless(POSIX, 'the fuzzer runs the Linux engine')
class RunCase(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.folder)
        self.engine = fake_engine(self.folder)

    def run_with(self, content, timeout=10):
        path = os.path.join(self.folder, 'case.picture')
        with open(path, 'wb') as f:
            f.write(content)
        return fuzz_import.run_case(self.engine, 'loader', 'image', path, timeout, dict(os.environ), self.folder)

    def test_an_engine_that_ends_is_ok(self):
        self.assertEqual(self.run_with(b'fine')[:2], ('ok', 0))

    def test_the_engine_saying_it_ends_on_a_signal_is_a_crash(self):
        result, status, out = self.run_with(b'CRASH')
        self.assertEqual((result, status), ('crash', 255))
        self.assertIn('exiting on signal 11', out)

    def test_an_engine_killed_by_a_signal_is_a_crash(self):
        result, status, _ = self.run_with(b'ABORT')
        self.assertEqual(result, 'crash')
        self.assertLess(status, 0)

    def test_an_engine_past_its_time_is_a_hang(self):
        self.assertEqual(self.run_with(b'SLEEP', timeout=0.5)[:2], ('hang', None))

    def test_an_exit_status_the_loader_never_gives_is_a_bad_exit(self):
        # The loader ends with quit 0 whatever the file: another status is
        # an engine that stopped short of it, never a case that passed
        result, status, out = self.run_with(b'EXITS')
        self.assertEqual((result, status), ('exit', 1))
        self.assertIn('Fatal: initialization failed', out)
        engine = fake_engine(self.folder, NO_LIBRARY)
        path = os.path.join(self.folder, 'case.picture')
        result, status, out = fuzz_import.run_case(engine, 'loader', 'image', path, 10, dict(os.environ),
                                                   self.folder)
        self.assertEqual((result, status), ('exit', 127))
        self.assertIn('error while loading shared libraries', out)

    @unittest.skipUnless(LINUX, 'only Linux limits address space')
    def test_an_engine_gets_the_address_space_it_is_given(self):
        path = os.path.join(self.folder, 'case.picture')
        with open(path, 'wb') as f:
            f.write(b'LIMIT')
        result, status, out = fuzz_import.run_case(self.engine, 'loader', 'image', path, 10, dict(os.environ),
                                                   self.folder, 1.5)
        self.assertEqual((result, status), ('ok', 0))
        self.assertIn('limit %d' % (1536 * 1024), out)
        # (and, with none, the shell is not there at all)
        self.assertEqual(fuzz_import.engine_command('e', 'l', 'image', 'p'), ['e', '-ui', 'l', 'image', 'p'])

    def test_the_limit_is_set_on_linux_only(self):
        # macOS's shell refuses ulimit -v, and so would run no engine at all
        limited = fuzz_import.engine_command('e', 'l', 'image', 'p', 2, 'linux')
        self.assertEqual(limited, ['/bin/sh', '-c', 'ulimit -v 2097152 && exec "$@"', 'engine',
                                   'e', '-ui', 'l', 'image', 'p'])
        self.assertEqual(fuzz_import.engine_command('e', 'l', 'image', 'p', 2, 'darwin'),
                         ['e', '-ui', 'l', 'image', 'p'])
        self.assertEqual(fuzz_import.engine_command('e', 'l', 'image', 'p', 0, 'linux'),
                         ['e', '-ui', 'l', 'image', 'p'])

    def test_a_case_runs_with_a_limit_asked_for_on_any_system(self):
        # (on a Mac without one, rather than the shell refusing to start it)
        path = os.path.join(self.folder, 'case.picture')
        with open(path, 'wb') as f:
            f.write(b'fine')
        result = fuzz_import.run_case(self.engine, 'loader', 'image', path, 10, dict(os.environ), self.folder, 2)
        self.assertEqual(result, ('ok', 0, 'result\n'))

    @unittest.skipUnless(LINUX, 'only Linux limits address space')
    def test_a_crash_through_the_limiting_shell_is_still_a_crash(self):
        path = os.path.join(self.folder, 'case.picture')
        with open(path, 'wb') as f:
            f.write(b'ABORT')
        result, status, _ = fuzz_import.run_case(self.engine, 'loader', 'image', path, 10, dict(os.environ),
                                                 self.folder, 2)
        self.assertEqual(result, 'crash')
        self.assertLess(status, 0)


@unittest.skipUnless(POSIX, 'the fuzzer runs the Linux engine')
class CheckEngine(unittest.TestCase):
    """The run of the engine on a picture before the workers start."""

    def setUp(self):
        self.folder = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.folder)

    def check(self, script, timeout=10):
        engine = fake_engine(self.folder, script)
        return fuzz_import.check_engine(engine, 'loader', os.path.join(self.folder, 'check'), timeout)

    def test_an_engine_that_runs_the_loader_passes(self):
        self.assertIsNone(self.check(FAKE_ENGINE))
        self.assertIn(fuzz_import.CHECK_IMAGE, dict(fuzz_import.made_images()))
        with open(os.path.join(self.folder, 'check', 'case', 'case.picture'), 'rb') as f:
            self.assertEqual(f.read(), dict(fuzz_import.made_images())[fuzz_import.CHECK_IMAGE])

    def test_an_engine_that_cannot_start_fails_with_what_it_printed(self):
        why = self.check(NO_LIBRARY)
        self.assertIn('the engine did not run the loader on made/binary.pbm: it could not start, or stopped '
                      'short (exit status 127)', why)
        self.assertIn('error while loading shared libraries', why)

    def test_an_engine_that_ends_without_the_loader_fails(self):
        why = self.check(SILENT)
        self.assertIn('it ended without running the loader (exit status 0); it printed:\n(nothing)', why)

    def test_an_engine_that_crashes_or_hangs_on_the_picture_fails(self):
        self.assertIn('it crashed', self.check('#!/bin/sh\nkill -SEGV $$\n'))
        self.assertIn('it had not ended after 0.5 s (exit status None)', self.check('#!/bin/sh\nsleep 30\n', 0.5))


class Keep(unittest.TestCase):
    """What the report of a finding says about its second run."""

    def setUp(self):
        self.out = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.out)
        self.fuzzer = fuzz_import.Fuzzer('engine', 'loader', {'stack': []}, ('image',), self.out, 'test', 2.0,
                                         0, None, self.out)

    def report(self, result, status, again):
        self.fuzzer.keep(0, 1, 'image', 'tiny.png', b'data', result, status, 'printed', again)
        name = '%s-image-w0-1' % result
        with open(os.path.join(self.out, name + '.txt')) as f:
            text = f.read()
        with open(os.path.join(self.out, name + '.png'), 'rb') as f:
            self.assertEqual(f.read(), b'data')
        return text, self.fuzzer.report()[-1]

    def test_a_crash(self):
        text, line = self.report('crash', -11, 'crash')
        self.assertIn('the engine ended on a signal (exit status -11); run again: the same\n', text)
        self.assertEqual(line, 'FOUND crash-image-w0-1: crash from tiny.png (exit status -11, repeats)')
        text, line = self.report('crash', 255, 'ok')
        self.assertIn('(exit status 255); run again: it did not crash\n', text)
        self.assertTrue(line.endswith('(exit status 255, did not repeat)'), line)

    def test_a_bad_exit(self):
        text, line = self.report('exit', 127, 'exit')
        self.assertIn('the engine ended with exit status 127, which the loader never gives; run again: the same\n',
                      text)
        self.assertEqual(line, 'FOUND exit-image-w0-1: bad exit from tiny.png (exit status 127, repeats)')
        text, line = self.report('exit', 1, 'ok')
        self.assertIn('exit status 1, which the loader never gives; run again: it did not end so\n', text)

    def test_a_crash_after_a_run_with_no_end(self):
        text, line = self.report('crash', -6, 'hang')
        self.assertIn('(exit status -6); that was the second run: the first had not ended after 2 s\n', text)
        self.assertTrue(line.endswith('(exit status -6, after a run with no end)'), line)

    def test_a_hang(self):
        text, line = self.report('hang', None, None)
        self.assertIn('the engine had not ended after 2 s, nor after 8 s\n', text)
        self.assertEqual(line, 'FOUND hang-image-w0-1: hang from tiny.png (no end)')


@unittest.skipUnless(POSIX, 'the fuzzer runs the Linux engine')
class Run(unittest.TestCase):
    """Whole runs on the stand-in engine, from a repository of two seeds."""

    def setUp(self):
        self.work = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.work)
        self.bin = os.path.join(self.work, 'bin')
        os.makedirs(self.bin)
        fake_engine(self.bin)
        self.repo = os.path.join(self.work, 'repo')
        self.out = os.path.join(self.work, 'out')

    def picture(self, content):
        path = os.path.join(self.repo, fuzz_import.IMAGE_FILES[0])
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'wb') as f:
            f.write(content)

    def run_fuzzer(self, *extra):
        args = ['--bin', self.bin, '--repo', self.repo, '--out', self.out, '--kinds', 'image', '--jobs', '2',
                '--cases', '6', '--minutes', '5', '--seed', 'test', '--timeout', '5'] + list(extra)
        stdout, stderr = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(stdout), contextlib.redirect_stderr(stderr):
            status = fuzz_import.main(args)
        return status, stdout.getvalue(), stderr.getvalue()

    def test_a_crash_is_kept_and_fails_the_run(self):
        # The seed's first bytes survive most changes: a large file, changed
        # in a few places only, mostly after them
        self.picture(b'CRASH' + b'.' * 20000)
        status, out, _ = self.run_fuzzer()
        self.assertEqual(status, 1, out)
        self.assertIn('run seed test, 2 workers', out)
        self.assertRegex(out, r'FOUND crash-image-w\d-\d+: crash from ')
        kept = sorted(os.listdir(self.out))
        reports = [n for n in kept if n.endswith('.txt')]
        self.assertTrue(reports)
        for report in reports:
            with open(os.path.join(self.out, report)) as f:
                text = f.read()
            self.assertIn('kind: image\n', text)
            self.assertIn('run seed: test, worker ', text)
            self.assertIn('(exit status 255); run again: the same', text)
            self.assertIn(report[:-4] + '.png', kept)

    def test_a_bad_exit_is_kept_and_fails_the_run(self):
        self.picture(b'EXITS' + b'.' * 20000)
        status, out, _ = self.run_fuzzer()
        self.assertEqual(status, 1, out)
        self.assertRegex(out, r'image +12 cases, 0 crashes, [1-9]\d* bad exits, 0 hangs, 0 slow')
        self.assertRegex(out, r'FOUND exit-image-w\d-\d+: bad exit from .* \(exit status 1, repeats\)')
        reports = [n for n in os.listdir(self.out) if n.endswith('.txt')]
        self.assertTrue(reports)
        with open(os.path.join(self.out, reports[0])) as f:
            self.assertIn('exit status 1, which the loader never gives; run again: the same', f.read())

    def test_a_run_with_nothing_found_passes(self):
        self.picture(b'fine' + b'.' * 100)
        status, out, _ = self.run_fuzzer()
        self.assertEqual(status, 0, out)
        self.assertIn('image     12 cases, 0 crashes, 0 bad exits, 0 hangs, 0 slow', out)
        self.assertEqual(os.listdir(self.out), [])

    def test_a_stack_case_never_reads_the_fork_of_an_earlier_case(self):
        # The stand-in crashes when a stack case has a fork beside it: so a
        # stack case did that came after a fork case, before each case was
        # written into a folder of its own, emptied first
        folder = os.path.join(self.repo, fuzz_import.HYPERCARD)
        os.makedirs(os.path.join(folder, 'forks'))
        for name in (fuzz_import.FORK_STACK, fuzz_import.ADDCOLOR_STACK, 'forks/Names.rsrc',
                     'forks/Names.appledouble'):
            with open(os.path.join(folder, name), 'wb') as f:
                f.write(b'fine' + b'.' * 100)
        status, out, _ = self.run_fuzzer('--kinds', 'stack,fork', '--cases', '30', '--jobs', '1')
        self.assertEqual(status, 0, out)
        self.assertRegex(out, r'stack +[1-9]\d* cases, 0 crashes')
        self.assertRegex(out, r'fork +[1-9]\d* cases, 0 crashes')

    def test_an_engine_that_cannot_start_cannot_run(self):
        # Every case would otherwise end with exit status 127 and pass
        self.picture(b'fine' + b'.' * 100)
        fake_engine(self.bin, NO_LIBRARY)
        status, out, err = self.run_fuzzer()
        self.assertEqual(status, 2, out)
        self.assertIn('fuzz_import: the engine did not run the loader on made/binary.pbm: it could not start, or '
                      'stopped short (exit status 127); it printed:\nstandalone-community: error while loading '
                      'shared libraries', err)
        self.assertNotIn('cases', out)
        self.assertEqual(os.listdir(self.out), [])

    def test_no_engine_or_no_seeds_cannot_run(self):
        # (the pictures made byte by byte are image seeds in any checkout)
        os.remove(os.path.join(self.bin, 'standalone-community'))
        status, _, err = self.run_fuzzer('--kinds', 'stack')
        self.assertEqual(status, 2)
        self.assertIn('no standalone engine at', err)
        self.assertIn('no seed files for stack cases', err)


class Workflow(unittest.TestCase):
    def setUp(self):
        with open(WORKFLOW) as f:
            self.text = f.read()
        self.workflow = yaml.safe_load(self.text)
        # PyYAML reads the key "on" as True
        self.on = self.workflow.get('on', self.workflow.get(True))

    def test_it_runs_every_night_by_hand_and_on_a_change_to_the_fuzzer(self):
        self.assertTrue(self.on['schedule'][0]['cron'])
        self.assertIn('workflow_dispatch', self.on)
        self.assertEqual(sorted(self.on['pull_request']['paths']),
                         ['.github/workflows/fuzz.yml', 'tools/ci/fuzz_import.py',
                          'tools/ci/fuzz_import_loader.livecodescript'])

    def test_it_fuzzes_the_engine_of_a_linux_build(self):
        steps = self.workflow['jobs']['fuzz']['steps']
        download = [s for s in steps if s.get('uses', '').startswith('actions/download-artifact')][0]
        self.assertEqual(download['with']['name'], 'OXT-Beyond-linux-x86_64-bin')
        fuzz = [s for s in steps if s.get('name') == 'Fuzz'][0]
        self.assertIn('tools/ci/fuzz_import.py', fuzz['run'])
        self.assertIn('--bin linux-x86_64-bin', fuzz['run'])
        self.assertEqual(self.workflow['permissions'], {'contents': 'read'})
        self.assertEqual(self.workflow['jobs']['fuzz']['permissions'], {'actions': 'read'})


if __name__ == '__main__':
    unittest.main()
