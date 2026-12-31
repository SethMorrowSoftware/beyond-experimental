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

"""tools/ci/jpeg_colour_check.py: how it reads the script's lines and
judges each JPEG, the verdict of a run, a whole run with a made-up engine,
that the script, the check and the JPEGs agree, and the engine's fix the
check was written for (the forum's report of 2026-11-30, Skids, p=27113):
the colour transforms of macOS and Linux describe the engine's pixels as
they are, RGBA, not BGRA.

  python3 -m unittest discover -s tools/ci/tests
"""

import contextlib
import io
import os
import re
import shutil
import stat
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))

import jpeg_colour_check as jcc  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))


def read(path):
    with open(os.path.join(ROOT, path), encoding='utf-8') as f:
        return f.read()


def pixel_lines(table):
    lines = []
    for name, rgbs in table.items():
        for i, rgb in enumerate(rgbs, 1):
            lines.append(['PIXEL', name, str(i), jcc.fmt(rgb), '64,16'])
    return lines


def nudge(rgbs, by):
    return [tuple(max(0, min(255, c + by)) for c in p) for p in rgbs]


GOOD = {
    'romm-v4.jpg': nudge(jcc.EXPECTED['romm-v4.jpg'], 3),
    'p3.jpg': jcc.EXPECTED['p3.jpg'],
    'srgb.jpg': jcc.WRITTEN,
    'untagged.jpg': jcc.WRITTEN,
}


def quiet(fn, *args, **kw):
    with contextlib.redirect_stdout(io.StringIO()) as out:
        result = fn(*args, **kw)
    return result, out.getvalue()


class TestJudge(unittest.TestCase):
    def states(self, table):
        return {name: state for name, state, _ in jcc.judge(jcc.parse_pixels(pixel_lines(table)))}

    def test_as_the_profiles_say(self):
        self.assertEqual(set(self.states(GOOD).values()), {'ok'})

    def test_the_fault_of_2026_11_30(self):
        table = dict(GOOD, **jcc.SWAPPED)
        results = jcc.judge(jcc.parse_pixels(pixel_lines(table)))
        by_name = {name: (state, detail) for name, state, detail in results}
        self.assertEqual(by_name['romm-v4.jpg'][0], 'fault')
        self.assertIn('red and blue exchanged', by_name['romm-v4.jpg'][1])
        self.assertEqual(by_name['p3.jpg'][0], 'fault')

    def test_the_swap_is_far_from_the_truth(self):
        # the check can tell them apart: the fault is well beyond the
        # tolerance on ROMM's patches
        off = max(jcc.distance(s, e) for s, e in zip(jcc.SWAPPED['romm-v4.jpg'], jcc.EXPECTED['romm-v4.jpg']))
        self.assertGreater(off, 4 * jcc.TOLERANCE)
        off = max(jcc.distance(s, e) for s, e in zip(jcc.SWAPPED['p3.jpg'], jcc.EXPECTED['p3.jpg']))
        self.assertGreater(off, jcc.TOLERANCE)

    def test_not_colour_managed(self):
        table = dict(GOOD, **{'romm-v4.jpg': jcc.WRITTEN, 'p3.jpg': jcc.WRITTEN})
        states = self.states(table)
        self.assertEqual(states['romm-v4.jpg'], 'unmanaged')
        self.assertEqual(states['p3.jpg'], 'unmanaged')

    def test_srgb_must_look_like_untagged(self):
        states = self.states(dict(GOOD, **{'srgb.jpg': nudge(jcc.WRITTEN, 3)}))
        self.assertEqual(states['srgb.jpg'], 'fault')
        states = self.states(dict(GOOD, **{'srgb.jpg': nudge(jcc.WRITTEN, 1)}))
        self.assertEqual(states['srgb.jpg'], 'ok')

    def test_untagged_is_the_control(self):
        states = self.states(dict(GOOD, **{'untagged.jpg': nudge(jcc.WRITTEN, 5)}))
        self.assertEqual(states['untagged.jpg'], 'fault')

    def test_missing(self):
        table = dict(GOOD)
        del table['p3.jpg']
        lines = pixel_lines(table)[:-1]  # and one patch of the last file
        states = {name: state for name, state, _ in jcc.judge(jcc.parse_pixels(lines))}
        self.assertEqual(states['p3.jpg'], 'missing')
        self.assertEqual(states['untagged.jpg'], 'missing')

    def test_parse_ignores_what_it_cannot_read(self):
        pixels = jcc.parse_pixels([['PIXEL', 'a.jpg', '1', '1,2,3'], ['PIXEL', 'a.jpg', 'x', '1,2,3'],
                                   ['PIXEL', 'a.jpg', '9', '1,2,3'], ['PIXEL', 'a.jpg', '2', '1,2'],
                                   ['INFO', 'version', '9'], ['PIXEL']])
        self.assertEqual(pixels, {'a.jpg': [(1, 2, 3), None, None, None]})


class TestVerdict(unittest.TestCase):
    def verdict(self, table, done=True, errors=(), **kw):
        results = jcc.judge(jcc.parse_pixels(pixel_lines(table)))
        return quiet(jcc.verdict, results, done, list(errors), **kw)

    def test_good(self):
        self.assertEqual(self.verdict(GOOD)[0], 0)

    def test_fault(self):
        status, out = self.verdict(dict(GOOD, **jcc.SWAPPED))
        self.assertEqual(status, 1)
        self.assertIn('::error::', out)

    def test_report_only(self):
        status, out = self.verdict(dict(GOOD, **jcc.SWAPPED), report_only=True)
        self.assertEqual(status, 0)
        self.assertIn('::warning::', out)

    def test_unmanaged(self):
        table = dict(GOOD, **{'romm-v4.jpg': jcc.WRITTEN, 'p3.jpg': jcc.WRITTEN})
        if sys.platform == 'darwin':
            self.assertEqual(self.verdict(table)[0], 1)
        else:
            status, out = self.verdict(table)
            self.assertEqual(status, 0)
            self.assertIn('::notice::', out)
        self.assertEqual(self.verdict(table, require_cms=True)[0], 1)

    def test_could_not_run(self):
        self.assertEqual(self.verdict(GOOD, errors=['script boom'])[0], 2)
        self.assertEqual(self.verdict(GOOD, done=False)[0], 2)
        table = dict(GOOD)
        del table['srgb.jpg']
        self.assertEqual(self.verdict(table)[0], 2)


@unittest.skipUnless(sys.platform.startswith('linux'), 'the made-up engine is a shell script')
class TestRun(unittest.TestCase):
    """A whole run, with a made-up engine that writes what the script would"""

    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix='jcc-test-')
        self.addCleanup(shutil.rmtree, self.tmp)

    def engine(self, table, done=True):
        lines = ['INFO\tversion\t9.7.1'] + ['\t'.join(f) for f in pixel_lines(table)]
        if done:
            lines.append('DONE')
        path = os.path.join(self.tmp, 'engine')
        with open(path, 'w') as f:
            f.write('#!/bin/sh\n')
            f.write('test -f "$OXT_JC_INPUT/romm-v4.jpg" || exit 4\n')
            for line in lines:
                f.write("printf '%%s\\n' '%s' >> \"$OXT_JC_DIR/log.txt\"\n" % line.replace('\t', "'\"\t\"'"))
        os.chmod(path, os.stat(path).st_mode | stat.S_IEXEC)
        return path

    def run_check(self, engine, *extra):
        old = os.environ.get('OXT_JC_NO_XVFB')
        os.environ['OXT_JC_NO_XVFB'] = '1'
        try:
            with contextlib.redirect_stdout(io.StringIO()) as out:
                # main() wants Xvfb on Linux; run() is the part to test
                ap_args = jcc.argparse.Namespace(app=None, engine=engine, out=os.path.join(self.tmp, 'out'),
                                                 input=jcc.INPUT, timeout=20, report_only='--report-only' in extra,
                                                 require_cms=False)
                status = jcc.run(ap_args)
            return status, out.getvalue()
        finally:
            if old is None:
                del os.environ['OXT_JC_NO_XVFB']
            else:
                os.environ['OXT_JC_NO_XVFB'] = old

    def test_good_run(self):
        status, out = self.run_check(self.engine(GOOD))
        self.assertEqual(status, 0, out)
        self.assertIn('Every JPEG was shown as its profile says.', out)

    def test_faulty_run(self):
        status, out = self.run_check(self.engine(dict(GOOD, **jcc.SWAPPED)))
        self.assertEqual(status, 1, out)
        status, out = self.run_check(self.engine(dict(GOOD, **jcc.SWAPPED)), '--report-only')
        self.assertEqual(status, 0, out)

    def test_unfinished_run(self):
        status, out = self.run_check(self.engine(GOOD, done=False))
        self.assertEqual(status, 2, out)


class TestAgreement(unittest.TestCase):
    def test_the_jpegs_are_there(self):
        for name in jcc.FILES:
            path = os.path.join(jcc.INPUT, name)
            self.assertTrue(os.path.isfile(path), path)
            with open(path, 'rb') as f:
                data = f.read()
            self.assertTrue(data.startswith(b'\xff\xd8'), name)
            self.assertEqual(b'ICC_PROFILE\0' in data, name != 'untagged.jpg', name)

    def test_the_script_reads_the_same_files(self):
        script = read('tools/ci/jpeg-colour-check.livecodescript')
        m = re.search(r'constant kFiles = "([^"]*)"', script)
        self.assertIsNotNone(m)
        self.assertEqual(m.group(1).split(','), jcc.FILES)
        self.assertIn('constant kPatches = %d' % len(jcc.WRITTEN), script)
        for var in ('OXT_JC_DIR', 'OXT_JC_INPUT'):
            self.assertIn('$' + var, script)

    def test_the_generator_agrees(self):
        gen = read('tests/lcs-input-files/colour/make-jpegs.py')
        for name in jcc.FILES:
            self.assertIn("'%s'" % name, gen)
        try:
            from PIL import Image, ImageCms  # noqa: F401
        except ImportError:
            self.skipTest('Pillow is not installed')
        import subprocess
        scratch = tempfile.mkdtemp(prefix='jcc-gen-')
        self.addCleanup(shutil.rmtree, scratch)
        out = subprocess.run([sys.executable, os.path.join(ROOT, 'tests/lcs-input-files/colour/make-jpegs.py'), scratch],
                             capture_output=True, text=True, check=True).stdout
        # name, then '  decoded  ', '  in sRGB  ' and '  swapped  ' lines
        current = None
        table = {}
        for line in out.splitlines():
            if not line.startswith(' '):
                current = line.strip()
                continue
            label, values = line[:12].strip(), line[12:].split()
            table[(current, label)] = [tuple(int(c) for c in v.split(',')) for v in values]
        for name in ('romm-v4.jpg', 'p3.jpg'):
            self.assertEqual(table[(name, 'in sRGB')], jcc.EXPECTED[name], name)
            self.assertEqual(table[(name, 'swapped')], jcc.SWAPPED[name], name)
        self.assertEqual(table[('untagged.jpg', 'decoded')], jcc.WRITTEN)


class TestTheFix(unittest.TestCase):
    """The engine's pixels are RGBA on macOS and Linux, and the colour
    transforms there now say so"""

    def test_native_pixels_are_rgba_on_mac_and_linux(self):
        h = read('libgraphics/include/graphics.h')
        m = re.search(r'#if defined\(ANDROID\)([^\n]*)\n#\s*define kOXTGPixelFormatNative kOXTGPixelFormatRGBA', h)
        self.assertIsNotNone(m)
        self.assertIn('_LINUX', m.group(1))
        self.assertIn('__MAC__', m.group(1))

    def test_mac_describes_the_native_layout(self):
        src = read('engine/src/mac-color.mm')
        self.assertIn('t_dst_bm_info = OXTGPixelFormatToCGBitmapInfo(kOXTGPixelFormatNative, false);', src)
        code = '\n'.join(l for l in src.splitlines() if not l.strip().startswith('//'))
        self.assertNotIn('kCGBitmapByteOrder32Host', code)

    def test_mac_cmyk_input_is_unchanged(self):
        # a CMYK JPEG's pixels are packed C, M, Y, K in memory (ijpg.cpp)
        src = read('engine/src/mac-color.mm')
        self.assertIn('t_bm_info = kCGBitmapByteOrder32Big;', src)

    def test_linux_describes_the_native_layout(self):
        src = read('engine/src/lnxcolor.cpp')
        code = '\n'.join(l for l in src.splitlines() if not l.strip().startswith('//'))
        self.assertNotIn('TYPE_BGRA_8', code)
        self.assertIn('t_input_type = TYPE_RGBA_8;', code)
        self.assertIn('t_out_profile, TYPE_RGBA_8, INTENT_PERCEPTUAL', code)
        self.assertIn('t_input_type = TYPE_CMYK_8;', code)


class TestWorkflows(unittest.TestCase):
    def test_mac_build_runs_it(self):
        wf = read('.github/workflows/build-macos.yml')
        self.assertIn('python3 tools/ci/jpeg_colour_check.py --app "$APP"', wf)
        # the test job checks out only what its steps read: the JPEGs too
        job = wf[wf.index('\n  test:\n'):]
        job = job[:job.index('JPEG colour check')]
        self.assertIn('tests/lcs-input-files/colour\n', job.split('sparse-checkout: |', 1)[1].split('\n\n', 1)[0])

    def test_linux_build_runs_it(self):
        wf = read('.github/workflows/build-linux.yml')
        self.assertIn('python3 tools/ci/jpeg_colour_check.py --engine', wf)


if __name__ == '__main__':
    unittest.main()
