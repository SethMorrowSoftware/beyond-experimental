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

"""The xTalk extensions' Windows libraries need no DLL that Windows lacks.

Up to 0.2.10 enetxt.dll and box2dxt.dll imported the Visual C++ runtime,
and packaging copied Microsoft's DLLs for it next to them. Those are not a
part of Windows and their source is not to be had, so they cannot go along
with a program that is under the GPL. Now nothing copies a DLL in:
xtalk_extensions.py refuses a library that imports one that is neither
Windows' own nor another library of its member. No network.

  python3 -m unittest discover -s tools/ci/tests
"""

import collections
import copy
import json
import os
import struct
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, 'tools', 'oxt'))

import xtalk_extensions as xe  # noqa: E402

COMMIT = '0123456789abcdef0123456789abcdef01234567'
SHA = 'ab' * 32


def pe_image(imports, delayed=(), wide=True, machine=None):
    """A PE image that holds a header, one section and its import tables:
    imports as [(DLL, [function name or ordinal number])], delayed as [DLL]."""
    base = 0x1000   # the section's address; it is at 0x400 in the file
    body = bytearray()

    def put(data):
        at = base + len(body)
        body.extend(data)
        while len(body) % 8:
            body.append(0)
        return at

    def thunks(names):
        width, ordinal = ('<Q', 1 << 63) if wide else ('<I', 1 << 31)
        rows = [ordinal | n if isinstance(n, int) else put(b'\0\0' + n.encode('ascii') + b'\0') for n in names]
        return put(b''.join(struct.pack(width, r) for r in rows + [0]))

    rows = [(thunks(names), 0, 0, put(dll.encode('ascii') + b'\0'), 0) for dll, names in imports]
    import_rva = put(b''.join(struct.pack('<IIIII', *r) for r in rows + [(0,) * 5])) if imports else 0
    rows = [(1, put(dll.encode('ascii') + b'\0')) + (0,) * 6 for dll in delayed]
    delay_rva = put(b''.join(struct.pack('<8I', *r) for r in rows + [(0,) * 8])) if delayed else 0

    dirs = [(0, 0)] * 16
    dirs[1], dirs[13] = (import_rva, 40), (delay_rva, 64)
    if wide:
        optional = struct.pack('<H', 0x20b) + b'\0' * 22 + struct.pack('<Q', 0x180000000) + b'\0' * 76
    else:
        optional = struct.pack('<H', 0x10b) + b'\0' * 26 + struct.pack('<I', 0x10000000) + b'\0' * 60
    optional += struct.pack('<I', 16) + b''.join(struct.pack('<II', *d) for d in dirs)
    if machine is None:
        machine = 0x8664 if wide else 0x14c
    header = b'MZ' + b'\0' * 58 + struct.pack('<I', 0x40)
    header += b'PE\0\0' + struct.pack('<HHIIIHH', machine, 1, 0, 0, 0, len(optional), 0x2022) + optional
    header += b'.rdata\0\0' + struct.pack('<IIII', len(body), base, len(body), 0x400) + b'\0' * 16
    return header.ljust(0x400, b'\0') + bytes(body)


def manifest(libraries):
    """A manifest with one member that has these libraries, [(platform,
    file name, imports)]."""
    files = [{'path': 'src/alpha.lcb', 'role': 'source', 'sha256': SHA, 'size': 1},
             {'path': 'src/code/MANIFEST.sha256', 'role': 'code-manifest', 'sha256': SHA, 'size': 1},
             {'path': 'LICENSE', 'role': 'licence', 'sha256': SHA, 'size': 1}]
    for platform, name, imports in libraries:
        f = {'path': 'src/code/%s/%s' % (platform, name), 'role': 'library', 'sha256': SHA, 'size': 1}
        if imports is not None:
            f['imports'] = imports
        files.append(f)
    return {'platforms': ['x86_64-win32', 'x86-win32', 'x86_64-linux'],
            'members': [{'name': 'alphaxt', 'repository': 'someone/alphaxt', 'commit': COMMIT, 'version': '1.0.0',
                         'version_from': {'path': 'src/alpha.lcb', 'pattern': 'version is "([^"]*)"'},
                         'files': files,
                         'extensions': [{'kind': 'lcb', 'id': 'org.example.alpha', 'folder': 'org.example.alpha',
                                         'main': 'src/alpha.lcb', 'probe': 'alphaVersion()', 'expect': '^1$'}]}]}


class TheRule(unittest.TestCase):

    def test_windows_own_dlls_are_fine(self):
        xe.validate(manifest([('x86_64-win32', 'alpha.dll', ['KERNEL32.dll', 'WS2_32.dll', 'msvcrt.dll',
                                                             'api-ms-win-crt-runtime-l1-1-0.dll']),
                              ('x86_64-linux', 'alpha.so', None)]))

    def test_the_visual_cpp_runtime_is_refused_by_name(self):
        with self.assertRaises(xe.XtalkError) as e:
            xe.validate(manifest([('x86-win32', 'alpha.dll', ['KERNEL32.dll']),
                                  ('x86_64-win32', 'alpha.dll', ['KERNEL32.dll', 'MSVCP140.dll', 'VCRUNTIME140.dll',
                                                                 'VCRUNTIME140_1.dll'])]))
        said = str(e.exception)
        self.assertIn('src/code/x86_64-win32/alpha.dll imports MSVCP140.dll, VCRUNTIME140.dll, VCRUNTIME140_1.dll', said)
        self.assertIn('alphaxt', said)
        self.assertIn('/MT', said)

    def test_a_library_of_the_same_member_and_platform_is_fine(self):
        # mssqlxt's freetds.dll, beside mssqlxt.dll
        xe.validate(manifest([('x86_64-win32', 'alpha.dll', ['KERNEL32.dll', 'Companion.DLL']),
                              ('x86_64-win32', 'companion.dll', ['WS2_32.dll'])]))

    def test_one_of_another_platform_is_not(self):
        with self.assertRaises(xe.XtalkError) as e:
            xe.validate(manifest([('x86_64-win32', 'alpha.dll', ['KERNEL32.dll', 'companion.dll']),
                                  ('x86-win32', 'companion.dll', ['WS2_32.dll'])]))
        self.assertIn('imports companion.dll', str(e.exception))

    def test_pin_and_list_can_read_a_manifest_that_breaks_it(self):
        # "pin" is what moves a manifest past such a library, so it must
        # be able to start on it (load_manifest pinned=False); what it
        # writes is held to the rule
        data = manifest([('x86_64-win32', 'alpha.dll', ['VCRUNTIME140.dll'])])
        xe.validate(data, pinned=False)
        with tempfile.TemporaryDirectory(prefix='oxt-xtalk-dlls-') as tmp:
            path = os.path.join(tmp, 'manifest.json')
            with open(path, 'w', encoding='utf-8') as f:
                json.dump(data, f)
            xe.load_manifest(path, pinned=False)
            with self.assertRaises(xe.XtalkError):
                xe.load_manifest(path)


class PeInfo(unittest.TestCase):

    def test_the_imports_of_both_widths(self):
        for wide, machine in ((True, 0x8664), (False, 0x14c)):
            image = pe_image([('KERNEL32.dll', ['Sleep', 'GetTickCount']), ('WS2_32.dll', [115, 'send']),
                              ('VCRUNTIME140.dll', ['memcpy'])], wide=wide)
            info = xe.pe_info(image)
            self.assertEqual(info.machine, machine)
            self.assertEqual(list(info.imports), ['KERNEL32.dll', 'WS2_32.dll', 'VCRUNTIME140.dll'])

    def test_delayed_imports_count(self):
        # A DLL loaded at its first call is missed later, but missed all the
        # same
        info = xe.pe_info(pe_image([('KERNEL32.dll', ['Sleep'])], delayed=['MSVCP140.dll', 'kernel32.dll']))
        self.assertEqual(list(info.imports), ['KERNEL32.dll', 'MSVCP140.dll'])

    def test_a_library_that_imports_nothing(self):
        self.assertEqual(list(xe.pe_info(pe_image([])).imports), [])

    def test_what_is_no_pe_image_is_refused(self):
        good = pe_image([('KERNEL32.dll', ['Sleep'])])
        for bad in (b'', b'MZ', b'\x7fELF' + good[4:], good[:0x90], good[:0x40] + b'NE\0\0' + good[0x44:]):
            with self.assertRaises(xe.XtalkError):
                xe.pe_info(bad, 'alpha.dll')


class ThePackages(unittest.TestCase):

    def test_the_manifest_keeps_the_rule(self):
        # load_manifest holds every library to it; a manifest whose imports
        # were not recorded would pass, so they must be there
        data = xe.load_manifest()
        seen = collections.Counter()
        for m in data['members']:
            libraries = xe.member_files(m, 'library')
            for f in libraries:
                if xe.library_platform(f) in xe.WINDOWS_PLATFORMS:
                    self.assertTrue(f['imports'], f['path'])
                    self.assertEqual(xe.foreign_dlls(libraries, f), [], f['path'])
                    seen[xe.library_platform(f)] += 1
        self.assertGreater(min(seen[p] for p in xe.WINDOWS_PLATFORMS), 10, seen)

    def test_it_pins_no_dll_to_copy_in(self):
        self.assertNotIn('vc_runtime', xe.load_manifest())

    def test_a_manifest_that_broke_it_would_be_refused(self):
        # (the rule sees the real manifest's entries, not only this file's)
        data = copy.deepcopy(xe.load_manifest())
        enet = next(m for m in data['members'] if m['name'] == 'enetxt')
        f = next(f for f in xe.member_files(enet, 'library') if xe.library_platform(f) == 'x86_64-win32')
        f['imports'].append('VCRUNTIME140.dll')
        with self.assertRaises(xe.XtalkError) as e:
            xe.validate(data)
        self.assertIn('enetxt', str(e.exception))


if __name__ == '__main__':
    unittest.main()
