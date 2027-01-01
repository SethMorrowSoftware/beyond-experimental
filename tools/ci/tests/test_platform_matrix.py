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

"""The platform matrix (tools/ci/platform-matrix.json) and the package
checks that read it: README.md states every floor in it; check_elf_floor.py
--matrix fails a file over its platform's floor and passes the named
exceptions, but fails an exception that matches nothing;
check_native_deps.py holds each slice of a universal library to its own
architecture's floor; check_macho_floor.py --matrix gives the extensions
their own x86_64 floor. The binaries are made up (the readers are
replaced), so the tests run anywhere.

  python3 -m unittest discover -s tools/ci/tests
"""

import contextlib
import io
import json
import os
import re
import shutil
import sys
import tempfile
import unittest
from unittest import mock

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import check_elf_floor  # noqa: E402
import check_macho_floor  # noqa: E402
import check_native_deps  # noqa: E402
import platform_matrix  # noqa: E402

X86_LIBS = ('sodiumxt.so', 'box2dxt.so', 'torrentxt.so', 'datachannelxt.so', 'curlxt.so', 'box3dxt.so',
            'audioxt.so', 'xlsxt.so', 'gamepadxt.so', 'webpxt.so', 'barcodext.so', 'render3dxt.so',
            'midixt.so', 'duckdbxt.so', 'mssqlxt.so', 'freetds.so', 'ocrxt.so', 'pdfxt.so', 'jsxt.so',
            'gpioxt.so', 'camxt.so', 'serialxt.so', 'spellxt.so')


def needs(**versions):
    """[(library, version name)] needing the given GLIBC etc. versions."""
    return [('libc.so.6' if n == 'GLIBC' else 'libstdc++.so.6', '%s_%s' % (n, v)) for n, v in versions.items()]


class TempTree(object):
    def __init__(self, files):
        self.root = tempfile.mkdtemp()
        for rel in files:
            path = os.path.join(self.root, *rel.split('/'))
            os.makedirs(os.path.dirname(path), exist_ok=True)
            with open(path, 'wb') as f:
                f.write(b'x')

    def close(self):
        shutil.rmtree(self.root)


def run_main(module, argv):
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err), \
            mock.patch.dict(os.environ, {'GITHUB_ACTIONS': ''}):
        code = module.main(argv)
    return code, out.getvalue() + err.getvalue()


class MatrixAndReadme(unittest.TestCase):
    def setUp(self):
        self.matrix = platform_matrix.load()

    def test_readme_states_every_floor(self):
        with open(os.path.join(REPO, 'README.md'), encoding='utf-8') as f:
            readme = re.sub(r'\s+', ' ', f.read())
        for where, phrase in platform_matrix.readme_phrases(self.matrix):
            self.assertIn(re.sub(r'\s+', ' ', phrase), readme,
                          '%s: README.md no longer says %r; change the matrix and README.md together'
                          % (where, phrase))

    def test_floors_are_versions(self):
        for name in ('mac-universal',):
            for arch, v in platform_matrix.macos_limits(self.matrix, name).items():
                self.assertRegex(v, r'^\d+\.\d+$', '%s %s' % (name, arch))
        for name in ('linux-x86_64', 'linux-arm64', 'linux-x86'):
            limits, exceptions = platform_matrix.elf_limits(self.matrix, name)
            self.assertEqual(set(limits), {'GLIBC', 'GLIBCXX', 'CXXABI', 'GCC'}, name)
            for pattern, ex_limits, reason in exceptions:
                self.assertTrue(reason)
                for n, v in ex_limits.items():
                    self.assertGreater(check_elf_floor.version_key(v), check_elf_floor.version_key(limits[n]),
                                       '%s: an exception must be above the floor it excuses' % pattern)

    def test_extension_floor_does_not_lower_arm64(self):
        # The mistake the modernization report warned of: a single 10.15
        # would reject every arm64 slice, which cannot go below 11.0
        ext = platform_matrix.macos_limits(self.matrix, 'mac-universal', 'extensions')
        self.assertEqual(ext['arm64'], '11.0')
        self.assertEqual(ext['x86_64'], '10.15')

    def test_pdfiums_floor_is_its_own(self):
        # above the other extensions' on both architectures, and after them
        # in the file: a library two parts name is held to the later one
        parts = self.matrix['platforms']['mac-universal']['parts']
        self.assertEqual(list(parts), ['extensions', 'pdfium'])
        self.assertEqual(parts['pdfium']['macos'], {'x86_64': '13.0', 'arm64': '13.0'})
        self.assertTrue(check_native_deps.part_matches(parts['pdfium']['files'], parts['extensions']['files']))

    def test_unknown_platform(self):
        with self.assertRaises(platform_matrix.MatrixError):
            platform_matrix.elf_limits(self.matrix, 'linux-sparc')


class ElfFloorMatrix(unittest.TestCase):
    def tree(self, extra=()):
        files = ['bin/engine'] + ['Extensions/x/code/x86-linux/%s' % n for n in X86_LIBS] + list(extra)
        t = TempTree(files)
        self.addCleanup(t.close)
        return t

    def run_check(self, root, info):
        def fake(path, via_dynamic=False):
            rel = os.path.relpath(path, root).replace(os.sep, '/')
            return {'machine': 'x86_64', 'type': 'DYN', 'needs': info.get(rel, needs(GLIBC='2.17'))}
        with mock.patch.object(check_elf_floor, 'read_elf', side_effect=fake):
            return run_main(check_elf_floor, [root, '--matrix', 'linux-x86_64'])

    def shipped(self):
        """The 32-bit libraries as rc.6.9 shipped them."""
        return {'Extensions/x/code/x86-linux/sodiumxt.so': needs(GLIBC='2.33'),
                'Extensions/x/code/x86-linux/box2dxt.so': needs(GLIBC='2.34'),
                'Extensions/x/code/x86-linux/torrentxt.so': needs(GLIBC='2.38'),
                'Extensions/x/code/x86-linux/datachannelxt.so': needs(GLIBC='2.38'),
                # curlxt's (0.2.8-dp.2): GLIBCXX too, which its own limit covers
                'Extensions/x/code/x86-linux/curlxt.so': needs(GLIBC='2.34', GLIBCXX='3.4.29'),
                # box3dxt's (#606): built where Box2Dxt's is, so the same glibc
                'Extensions/x/code/x86-linux/box3dxt.so': needs(GLIBC='2.34'),
                # audioxt's (#611): built where Box2Dxt's is, so the same glibc
                # (pthread_* and dl* moved into libc in 2.34)
                'Extensions/x/code/x86-linux/audioxt.so': needs(GLIBC='2.34'),
                # xlsxt's (its first release libraries, 2026-11-21): stat() at 2.33
                'Extensions/x/code/x86-linux/xlsxt.so': needs(GLIBC='2.33'),
                # gamepadxt's: SDL's C23 calls (__isoc23_vsscanf and others),
                # measured on the suite's committed library
                'Extensions/x/code/x86-linux/gamepadxt.so': needs(GLIBC='2.38'),
                # webpxt's is under the floor and needs no row; barcodext's,
                # C++ like TorrentXT's, needs glibc 2.38 (__isoc23_strtol)
                'Extensions/x/code/x86-linux/webpxt.so': needs(GLIBC='2.29'),
                'Extensions/x/code/x86-linux/barcodext.so': needs(GLIBC='2.38'),
                # render3dxt's (#607): the same lane, and pthreads like box3dxt's
                'Extensions/x/code/x86-linux/render3dxt.so': needs(GLIBC='2.34'),
                # midixt's: C++ with its runtime inside it, so glibc 2.38
                # (__isoc23_strtoul), measured on the suite's committed library
                'Extensions/x/code/x86-linux/midixt.so': needs(GLIBC='2.38'),
                # duckdbxt's, mssqlxt's with its FreeTDS, and ocrxt's (their
                # first release libraries, 2026-12-01): C and C++ built where
                # barcodext's are, so glibc 2.38 (__isoc23_strtol and its
                # kin), measured on the suite's committed libraries
                'Extensions/x/code/x86-linux/duckdbxt.so': needs(GLIBC='2.38'),
                'Extensions/x/code/x86-linux/mssqlxt.so': needs(GLIBC='2.38'),
                'Extensions/x/code/x86-linux/freetds.so': needs(GLIBC='2.38'),
                'Extensions/x/code/x86-linux/ocrxt.so': needs(GLIBC='2.38'),
                # the six of the twelve that joined at the end of 2026 that
                # need a row, measured on the suite's committed libraries:
                # pthread_* and dl* in libc (2.34), hypot (2.35), and the
                # C++ ones' __isoc23_strtoul (2.38). PDFium's own needs 2.16
                'Extensions/x/code/x86-linux/pdfxt.so': needs(GLIBC='2.34'),
                'Extensions/x/code/x86-linux/gpioxt.so': needs(GLIBC='2.34'),
                'Extensions/x/code/x86-linux/serialxt.so': needs(GLIBC='2.34'),
                'Extensions/x/code/x86-linux/jsxt.so': needs(GLIBC='2.35'),
                'Extensions/x/code/x86-linux/camxt.so': needs(GLIBC='2.38'),
                'Extensions/x/code/x86-linux/spellxt.so': needs(GLIBC='2.38')}

    def test_shipped_package_passes(self):
        t = self.tree()
        code, out = self.run_check(t.root, self.shipped())
        self.assertEqual(code, 0, out)
        self.assertIn('22 exceptions above', out)

    def test_new_file_over_the_floor_fails_with_path_and_version(self):
        t = self.tree(['Externals/new.so'])
        info = self.shipped()
        info['Externals/new.so'] = needs(GLIBC='2.32')
        code, out = self.run_check(t.root, info)
        self.assertEqual(code, 1)
        self.assertIn('Externals/new.so: needs GLIBC_2.32 (from libc.so.6), newer than GLIBC_2.31', out)

    def test_libstdcxx_over_the_floor_fails(self):
        t = self.tree()
        info = self.shipped()
        info['bin/engine'] = needs(GLIBCXX='3.4.29')
        code, out = self.run_check(t.root, info)
        self.assertEqual(code, 1)
        self.assertIn('needs GLIBCXX_3.4.29', out)

    def test_exception_is_a_ceiling_not_a_pass(self):
        t = self.tree()
        info = self.shipped()
        info['Extensions/x/code/x86-linux/sodiumxt.so'] = needs(GLIBC='2.34')
        code, out = self.run_check(t.root, info)
        self.assertEqual(code, 1)
        self.assertIn('sodiumxt.so: needs GLIBC_2.34 (from libc.so.6), newer than GLIBC_2.33 (its own limit)', out)

    def test_stale_exception_fails(self):
        t = TempTree(['bin/engine'] + ['Extensions/x/code/x86-linux/%s' % n for n in X86_LIBS[:3]])
        self.addCleanup(t.close)
        code, out = self.run_check(t.root, self.shipped())
        self.assertEqual(code, 1)
        self.assertIn('datachannelxt.so=GLIBC:2.38 matches no file', out)

    def test_plain_max_still_works(self):
        t = self.tree()
        fake = lambda path, via_dynamic=False: {'machine': 'x86_64', 'type': 'DYN', 'needs': needs(GLIBC='2.17')}
        with mock.patch.object(check_elf_floor, 'read_elf', side_effect=fake):
            code, out = run_main(check_elf_floor, [t.root, '--max', 'GLIBC=2.31'])
        self.assertEqual(code, 0, out)


class NativeDepsPerSlice(unittest.TestCase):
    def setUp(self):
        t = TempTree(['Extensions/x/code/universal-mac/lib.dylib'])
        self.addCleanup(t.close)
        self.root = t.root

    def run_deps(self, slices, argv):
        checker = lambda path, folder, here: (['arm64', 'x86_64'], [], [], [], {'macOS': max(slices.values())})
        with mock.patch.dict(check_native_deps.CHECKERS, {'mac': checker}), \
                mock.patch.object(check_native_deps, '_slice_floors', return_value=slices):
            return run_main(check_native_deps, ['--root', self.root, '--platform', 'mac'] + argv)

    def test_extensions_as_shipped_pass(self):
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (10, 15)}, ['--matrix', 'mac-universal/extensions'])
        self.assertEqual(code, 0, out)

    def test_x86_64_slice_over_its_floor_fails(self):
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (11, 0)}, ['--matrix', 'mac-universal/extensions'])
        self.assertEqual(code, 1)
        self.assertIn('lib.dylib: [x86_64] needs macOS 11.0, newer than 10.15', out)

    def test_arm64_slice_over_its_floor_fails(self):
        code, out = self.run_deps({'arm64': (12, 0), 'x86_64': (10, 15)}, ['--matrix', 'mac-universal/extensions'])
        self.assertEqual(code, 1)
        self.assertIn('[arm64] needs macOS 12.0, newer than 11.0', out)

    def test_arch_without_floor_fails(self):
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (10, 15)}, ['--max-macos', 'arm64=11.0'])
        self.assertEqual(code, 1)
        self.assertIn('has a x86_64 slice, for which no macOS floor is given', out)

    def test_single_floor_unchanged(self):
        # The old form holds every slice to one version, as before
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (10, 15)}, ['--max-macos', '15.0'])
        self.assertEqual(code, 0, out)
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (10, 15)}, ['--max-macos', '10.15'])
        self.assertEqual(code, 1)


class NativeDepsMatrixPart(unittest.TestCase):
    """--matrix PLATFORM/PART holds the libraries the part names (its
    "files") to the part's floors and every other library to the
    platform's: the extensions part is the xTalk Suite's libraries
    (code/universal-mac), while the libraries OXT-Beyond builds itself, the
    timezone and INI libraries (code/universal-mac-<sdk>), are built with
    the app and hold its floor. With the app at macOS 11 on Intel
    (0.2.7-rc.6.19), the timezone library's x86_64 slice records 11.0, and
    the extensions' 10.15 failed it (#420's Mac test jobs)."""

    SUITE = 'Extensions/org.openxtalk.library.sodium/code/universal-mac/sodiumxt.dylib'
    TZ = 'Extensions/com.livecode.library.timezone/code/universal-mac-macosx10.8/tz.dylib'

    def setUp(self):
        t = TempTree([self.SUITE, self.TZ])
        self.addCleanup(t.close)
        self.root = t.root

    def run_deps(self, suite, tz, argv=('--matrix', 'mac-universal/extensions')):
        by_name = {'sodiumxt.dylib': suite, 'tz.dylib': tz}

        def slices(path):
            return by_name[os.path.basename(path)]

        def checker(path, folder, here):
            s = slices(path)
            return ['arm64', 'x86_64'], [], [], [], {'macOS': max(s.values())}
        with mock.patch.dict(check_native_deps.CHECKERS, {'mac': checker}), \
                mock.patch.object(check_native_deps, '_slice_floors', side_effect=slices):
            return run_main(check_native_deps, ['--root', self.root, '--platform', 'mac'] + list(argv))

    def test_as_shipped_from_rc_6_19_pass(self):
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (10, 15)}, {'arm64': (11, 0), 'x86_64': (11, 0)})
        self.assertEqual(code, 0, out)

    def test_as_shipped_up_to_rc_6_18_pass(self):
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (10, 15)}, {'arm64': (11, 0), 'x86_64': (10, 13)})
        self.assertEqual(code, 0, out)

    def test_a_suite_library_is_still_held_to_the_parts_floor(self):
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (11, 0)}, {'arm64': (11, 0), 'x86_64': (11, 0)})
        self.assertEqual(code, 1, out)
        self.assertIn('sodiumxt.dylib: [x86_64] needs macOS 11.0, newer than 10.15', out)
        self.assertNotIn('tz.dylib:', out)

    def test_a_library_of_the_app_is_held_to_the_platforms_floor(self):
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (10, 15)}, {'arm64': (11, 0), 'x86_64': (12, 0)})
        self.assertEqual(code, 1, out)
        self.assertIn('tz.dylib: [x86_64] needs macOS 12.0, newer than 11.0', out)
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (10, 15)}, {'arm64': (12, 0), 'x86_64': (11, 0)})
        self.assertEqual(code, 1, out)
        self.assertIn('tz.dylib: [arm64] needs macOS 12.0, newer than 11.0', out)

    def test_one_library_with_a_floor_of_its_own(self):
        # pdfium.dylib of pdfxt may need macOS 13, and only it: not the
        # library beside it, and not a pdfium.dylib of another extension
        folder = 'Extensions/org.openxtalk.library.pdfxt/code/universal-mac/'
        old, new = {'arm64': (11, 0), 'x86_64': (10, 15)}, {'arm64': (13, 0), 'x86_64': (13, 0)}

        def check(slices_of):
            t = TempTree(sorted(slices_of))
            self.addCleanup(t.close)

            def slices(path):
                return slices_of[os.path.relpath(path, t.root).replace(os.sep, '/')]

            def checker(path, where, here):
                return ['arm64', 'x86_64'], [], [], [], {'macOS': max(slices(path).values())}
            with mock.patch.dict(check_native_deps.CHECKERS, {'mac': checker}), \
                    mock.patch.object(check_native_deps, '_slice_floors', side_effect=slices):
                return run_main(check_native_deps, ['--root', t.root, '--platform', 'mac',
                                                    '--matrix', 'mac-universal/extensions'])

        code, out = check({folder + 'pdfium.dylib': new, folder + 'pdfxt.dylib': old})
        self.assertEqual(code, 0, out)
        self.assertIn('org.openxtalk.library.pdfxt/code/universal-mac/pdfium.dylib (pdfium): '
                      'arm64 13.0, x86_64 13.0', out)
        code, out = check({folder + 'pdfium.dylib': new, folder + 'pdfxt.dylib': new})
        self.assertEqual(code, 1)
        self.assertIn('pdfxt.dylib: [arm64] needs macOS 13.0, newer than 11.0', out)
        code, out = check({folder + 'pdfium.dylib': {'arm64': (14, 0), 'x86_64': (13, 0)}, folder + 'pdfxt.dylib': old})
        self.assertEqual(code, 1)
        self.assertIn('pdfium.dylib: [arm64] needs macOS 14.0, newer than 13.0', out)
        code, out = check({'Extensions/org.x.other/code/universal-mac/pdfium.dylib': new})
        self.assertEqual(code, 1)

    def test_both_floors_are_printed(self):
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (10, 15)}, {'arm64': (11, 0), 'x86_64': (11, 0)})
        self.assertIn('macOS floors: arm64 11.0, x86_64 11.0', out)
        self.assertIn('macOS floors of Contents/Tools/Extensions/*/code/universal-mac/* (extensions): '
                      'arm64 11.0, x86_64 10.15', out)

    def test_the_part_is_matched_by_its_folder_not_a_prefix_of_it(self):
        # universal-mac-macosx10.8 is not universal-mac
        self.assertTrue(check_native_deps.part_matches(
            'Extensions/x/code/universal-mac/lib.dylib', 'Contents/Tools/Extensions/*/code/universal-mac/*'))
        self.assertFalse(check_native_deps.part_matches(
            self.TZ, 'Contents/Tools/Extensions/*/code/universal-mac/*'))
        # a bundle in the part's folder is the part's, by its folder's name
        self.assertTrue(check_native_deps.part_matches(
            'Extensions/x/code/universal-mac/x.bundle', 'Contents/Tools/Extensions/*/code/universal-mac/*'))
        # a deeper path is not
        self.assertFalse(check_native_deps.part_matches(
            'Extensions/x/code/universal-mac/a/lib.dylib', 'Contents/Tools/Extensions/*/code/universal-mac/*'))

    def test_a_part_naming_no_files_holds_every_library(self):
        matrix = platform_matrix.load()
        del matrix['platforms']['mac-universal']['parts']['extensions']['files']
        fd, path = tempfile.mkstemp(suffix='.json')
        os.close(fd)
        self.addCleanup(os.remove, path)
        with open(path, 'w', encoding='utf-8') as f:
            json.dump(matrix, f)
        code, out = self.run_deps({'arm64': (11, 0), 'x86_64': (10, 15)}, {'arm64': (11, 0), 'x86_64': (11, 0)},
                                  ['--matrix', 'mac-universal/extensions', '--matrix-file', path])
        self.assertEqual(code, 1, out)
        self.assertIn('tz.dylib: [x86_64] needs macOS 11.0, newer than 10.15', out)


class MachoFloorMatrix(unittest.TestCase):
    def test_matrix_gives_minos_and_the_extensions_part(self):
        t = TempTree(['a'])
        self.addCleanup(t.close)
        seen = {}

        def fake(root, minos, sdk=None, arch=None, allow=None, exclude=(), only_arch=None, file_minos=()):
            seen.update(minos=minos, file_minos=list(file_minos))
            return [('a', 'arm64', 'DYLIB', 'macOS', '11.0', '11.0', '')], [], [], {}
        with mock.patch.object(check_macho_floor, 'check', side_effect=fake):
            code, out = run_main(check_macho_floor, [t.root, '--matrix', 'mac-universal'])
        self.assertEqual(code, 0, out)
        v = check_macho_floor.parse_version
        self.assertEqual(seen['minos'], {'arm64': v('11.0'), 'x86_64': v('11.0')})
        # the parts in the matrix's order: the last that names a file counts
        pdfium = 'Contents/Tools/Extensions/org.openxtalk.library.pdfxt/code/universal-mac/pdfium.dylib'
        self.assertEqual(seen['file_minos'], [('Contents/Tools/Extensions/*/code/universal-mac/*', 'x86_64', v('10.15')),
                                              (pdfium, 'arm64', v('13.0')), (pdfium, 'x86_64', v('13.0'))])


if __name__ == '__main__':
    unittest.main()
