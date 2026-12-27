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

"""No package brings a closed DLL of Microsoft's (tools/oxt/package.py,
MICROSOFT_DLLS).

A program under the GPL may use the DLLs that Windows has, but the GPL
does not let them go along with it. Up to 0.2.10 the Windows package held
ten: seven of the Visual C++ runtime beside enetxt's and box2dxt's
libraries (what those may import is test_xtalk_extensions_windows_dlls.py's),
and the d3dcompiler_47.dll of CEF's distribution in the IDE's browser
folder and in both Windows runtimes. Chromium takes Windows' own where the
browser's folder has none; that a page still draws with WebGL then is the
browser check's, on Windows (tools/ci/media_check.py)."""

import os
import re
import sys
import tempfile
import unittest
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
CI = os.path.dirname(HERE)
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, os.path.join(REPO, 'tools', 'oxt'))
sys.path.insert(0, CI)
import media_check  # noqa: E402
import package  # noqa: E402

CEF = 'Externals/CEF/'


class TheNames(unittest.TestCase):
    def test_microsofts(self):
        for name in ('msvcp140.dll', 'MSVCP140_1.dll', 'msvcr120.dll', 'msvcrt.dll', 'vcruntime140.dll',
                     'VCRUNTIME140_1.dll', 'vccorlib140.dll', 'vcomp140.dll', 'vcamp140.dll', 'concrt140.dll',
                     'ucrtbase.dll', 'api-ms-win-crt-runtime-l1-1-0.dll', 'mfc140u.dll', 'atl140.dll',
                     'd3dcompiler_47.dll', 'D3DCompiler_43.dll', 'd3dcsx_47.dll', 'd3dx9_43.dll', 'dxil.dll',
                     'xinput1_3.dll', 'xaudio2_9redist.dll', 'x3daudio1_7.dll'):
            for path in (name, CEF + name, 'OXT-Beyond.app/Contents/Tools/Runtime/Windows/x86-32/' + CEF + name):
                self.assertTrue(package.MICROSOFT_DLLS.search(path), path)

    def test_others(self):
        # the DirectX Shader Compiler is Microsoft's, and open source
        for path in (CEF + 'dxcompiler.dll', CEF + 'libcef.dll', CEF + 'vulkan-1.dll', CEF + 'vk_swiftshader.dll',
                     'Externals/revxml.dll', 'mfcharts.dll', 'atlas.dll', 'xinputs.dll', 'mydxil.dll',
                     'Documentation/d3dcompiler_47.dll.txt', 'msvcp140.dll/readme.txt'):
            self.assertIsNone(package.MICROSOFT_DLLS.search(path), path)


class ThePackages(unittest.TestCase):
    def test_no_windows_package_lists_one(self):
        seen = 0
        for name, p in package.PLATFORMS.items():
            if p.family != 'windows':
                continue
            files = [x[1] for x in p.externals + (p.database,) + p.drivers + p.engine_support]
            files += list(p.toolchain) + list(p.mobile)
            for key in ('helpers_in_cef', 'files'):
                files += list(p.cef[key])
            self.assertIn('libcef.dll', files, name)
            self.assertEqual([x for x in files if package.MICROSOFT_DLLS.search(x)], [], name)
            seen += 1
        self.assertEqual(seen, 2)

    def plan(self, platform, names, exclude=()):
        """The problems of a package whose downloaded part has names."""
        with tempfile.TemporaryDirectory() as tmp:
            archive = os.path.join(tmp, 'part.zip')
            with zipfile.ZipFile(archive, 'w') as z:
                for name in names:
                    z.writestr('part/' + name, b'x')
            build = os.path.join(tmp, 'build')
            os.mkdir(build)
            asset = {'id': 'part', 'kind': 'zip', 'strip': 1, 'dest': ''}
            if exclude:
                asset['exclude'] = {'*': list(exclude)}
            items, _, problems = package.plan(REPO, build, '1', [(asset, archive)],
                                              platform=package.PLATFORMS[platform])
        targets = [i.target for i in items if i.origin == 'asset']
        return targets, [x for x in problems if 'Microsoft' in x]

    def test_a_package_that_would_bring_one_is_refused(self):
        # wherever it comes from: here from a downloaded part, as the
        # runtimes for the other platforms do
        cef = 'Runtime/Windows/x86-32/' + CEF
        names = [cef + n for n in ('d3dcompiler_47.dll', 'dxcompiler.dll', 'libcef.dll')]
        for platform in ('linux-x86_64', 'win-x86_64', 'mac-universal'):
            targets, problems = self.plan(platform, names)
            self.assertEqual(len(targets), 3, platform)
            self.assertEqual(len(problems), 1, problems)
            # (the Mac application's name has a space in it)
            self.assertRegex(problems[0], r'^(?:.*/)?%sd3dcompiler_47\.dll is a DLL of Microsoft\'s, .*\(asset, asset part: '
                             % re.escape(cef))

    def test_a_downloaded_part_can_leave_it_out(self):
        # as the runtimes of 0.2.10 do (tools/oxt/external-assets.json)
        names = ['Runtime/Windows/%s/%s%s' % (arch, CEF, n) for arch in ('x86-32', 'x86-64')
                 for n in ('d3dcompiler_47.dll', 'libcef.dll')]
        targets, problems = self.plan('linux-x86_64', names, ['Runtime/Windows/*/Externals/CEF/d3dcompiler_47.dll'])
        self.assertEqual(sorted(targets), [n for n in names if n.endswith('libcef.dll')])
        self.assertEqual(problems, [])


class TheBrowserCheck(unittest.TestCase):
    """The page that draws with WebGL is asked for where it matters."""

    def setUp(self):
        with open(media_check.SCRIPT, encoding='utf-8') as f:
            self.script = f.read()

    def handler(self, name):
        m = re.search(r'^command %s\b.*?^end %s$' % (name, name), self.script, re.S | re.M)
        self.assertIsNotNone(m, name)
        return m.group(0)

    def test_windows_must_draw(self):
        self.assertIn('checkWebGL', self.handler('checkWidget').split('if the platform is "Win32"', 1)[1])
        body = self.handler('checkWebGL')
        self.assertIn('$OXT_MEDIA_WEBGL_URL', body)
        self.assertRegex(body, r'if the platform is "Win32" then\n +check "[^"]+", tDrawn begins with '
                               r'\$OXT_MEDIA_WEBGL_COLOUR')

    def test_the_colour_is_the_one_the_page_draws(self):
        colour = re.search(r"uniform4f\([^;]*?'c'\), ([0-9., ]+)\);", media_check.WEBGL_PAGE).group(1)
        self.assertEqual(' '.join(str(round(float(x) * 255)) for x in colour.split(',')), media_check.WEBGL_COLOUR)

    def test_the_page_reports_what_the_script_waits_for(self):
        self.assertIn("liveCode.oxtReport('webgl', oxtDrawn)", media_check.WEBGL_PAGE)
        self.assertIn('waitFor("oxtReport: webgl "', self.handler('checkWebGL'))


if __name__ == '__main__':
    unittest.main()
