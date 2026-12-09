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

"""The Mac app's document types (tools/oxt/package.py, mac_info_plist), made
from the build's own Info.plist (engine/rsrc/LiveCode-Info.plist).

LiveCode's .rev, .livecode and .livecodescript files, and stacks with no
extension but the classic type code RSTK, kept opening in another xTalk
(OpenXTalkPaul, openxtalk.org p=27445): OXT-Beyond named them only in the
build's extension list, at rank Alternate, and three of LiveCode's four type
declarations spelt the type code's tag com.apple.macos.ostype, which macOS
does not know (the tag class is com.apple.ostype, kUTTagClassOSType). Now
the app claims LiveCode's stack types by UTI at rank Default, as LiveCode
and HyperXTalk do, and every declaration names RSTK with the right tag.

beyond-experimental declares the same types by UTI, with RSTK spelt as
macOS spells it, but at rank Alternate, as it declares OXT-Beyond's own
types (MAC_DOCUMENT_TYPES), so that an installed OXT-Beyond or LiveCode
stays the app that opens them (test_experimental_identity.py).

  python3 -m unittest discover -s tools/ci/tests -p test_mac_document_types.py
"""

import os
import plistlib
import sys
import unittest

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
sys.path.insert(0, os.path.join(REPO, 'tools', 'oxt'))

import package  # noqa: E402

BUILD_PLIST = os.path.join(REPO, 'engine', 'rsrc', 'LiveCode-Info.plist')


def build_plist():
    with open(BUILD_PLIST, 'rb') as f:
        return plistlib.load(f)


def app_plist(plist=None):
    return package.mac_info_plist(plist or build_plist(), '0.2.9', '202612091200',
                                  ['arm64', 'x86_64'], 'OXT-Beyond', '10.15')


class DocumentTypes(unittest.TestCase):
    def test_the_oxt_types_come_first_and_are_not_taken_over(self):
        # beyond-experimental: OXT-Beyond's types, at rank Alternate
        types = app_plist()['CFBundleDocumentTypes']
        self.assertEqual([(t['LSHandlerRank'], t['LSItemContentTypes']) for t in types[:2]], [
            ('Alternate', [package.OXT_BEYOND_BUNDLE_ID + '.stack']),
            ('Alternate', [package.OXT_BEYOND_BUNDLE_ID + '.script'])])

    def test_livecodes_stack_types_are_named_by_uti_at_rank_alternate(self):
        types = app_plist()['CFBundleDocumentTypes']
        livecode = [t for t in types if t.get('LSItemContentTypes') == list(package.MAC_LIVECODE_TYPES)]
        self.assertEqual(len(livecode), 1)
        # beyond-experimental: Alternate, where OXT-Beyond takes Default
        self.assertEqual(livecode[0]['LSHandlerRank'], 'Alternate')
        self.assertEqual(livecode[0]['CFBundleTypeRole'], 'Editor')
        # nothing is taken over from an installed OXT-Beyond or LiveCode
        self.assertEqual({t['LSHandlerRank'] for t in types}, {'Alternate'})

    def test_the_build_list_stays_alternate(self):
        types = app_plist()['CFBundleDocumentTypes']
        legacy = [t for t in types if 'CFBundleTypeExtensions' in t]
        self.assertEqual(len(legacy), 1)
        self.assertEqual(legacy[0]['LSHandlerRank'], 'Alternate')
        self.assertIn('hyperxtalk', legacy[0]['CFBundleTypeExtensions'])
        self.assertEqual(legacy[0]['CFBundleTypeOSTypes'], ['RSTK'])

    def test_every_claimed_livecode_type_is_declared_with_its_extensions_and_rstk(self):
        imported = {d['UTTypeIdentifier']: d['UTTypeTagSpecification']
                    for d in app_plist()['UTImportedTypeDeclarations']}
        for uti in package.MAC_LIVECODE_TYPES:
            self.assertIn(uti, imported)
            self.assertEqual(imported[uti].get('com.apple.ostype'), 'RSTK', uti)
        self.assertEqual(imported['com.runrev.revolution.stack']['public.filename-extension'], ['rev'])
        self.assertEqual(imported['com.runrev.livecode.stack']['public.filename-extension'],
                         ['livecode', 'livecodescript'])

    def test_no_declaration_uses_the_tag_macos_does_not_know(self):
        plist = app_plist()
        # beyond-experimental exports no types (test_experimental_identity.py)
        for d in plist['UTImportedTypeDeclarations'] + plist.get('UTExportedTypeDeclarations', []):
            self.assertNotIn(package.MAC_OSTYPE_TAG_MISSPELT, d.get('UTTypeTagSpecification', {}))

    def test_a_build_plist_with_the_old_spelling_is_mended(self):
        # a build made before engine/rsrc was corrected
        plist = build_plist()
        for d in plist['UTExportedTypeDeclarations']:
            spec = d.get('UTTypeTagSpecification', {})
            if 'com.apple.ostype' in spec and 'public.filename-extension' in spec:
                spec['com.apple.macos.ostype'] = spec.pop('com.apple.ostype')
        imported = {d['UTTypeIdentifier']: d['UTTypeTagSpecification']
                    for d in app_plist(plist)['UTImportedTypeDeclarations']}
        self.assertEqual(imported['com.runrev.revolution.stack'].get('com.apple.ostype'), 'RSTK')
        self.assertNotIn('com.apple.macos.ostype', imported['com.runrev.revolution.stack'])

    def test_the_plist_still_writes(self):
        data = plistlib.dumps(app_plist(), fmt=plistlib.FMT_XML)
        self.assertEqual(plistlib.loads(data)['CFBundleShortVersionString'], '0.2.9')


class TheBuildPlist(unittest.TestCase):
    def test_its_declarations_spell_the_type_code_tag_as_macos_does(self):
        with open(BUILD_PLIST, encoding='utf-8') as f:
            self.assertNotIn('com.apple.macos.ostype', f.read())


if __name__ == '__main__':
    unittest.main()
