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

"""tools/ci/card_redraw_check.py: the areas of the window it takes from the
screen, how it judges one, the verdict of a run (the window as it opened,
which it needs to judge at all, and the card changes it checks), a whole
run with a made-up engine, and that the script and the check agree. Also
the engine's fix the check was written for (the forum's report of
2026-11-28, neville, p=27062): on a Mac with the menu bar hack, a card
change dirties the whole visible window, its bottom strip included.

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
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import card_redraw_check as crc  # noqa: E402
from test_visual_effect_check import png  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
BLACK, WHITE, GREY = (0, 0, 0), (255, 255, 255), (128, 128, 128)
NAMES = ['opened', 'go', 'go-to-cd', 'locked', 'back']


def rows(colour, width=40, height=30):
    return [[colour] * width for _ in range(height)]


class Areas(unittest.TestCase):
    def test_a_window_with_the_menu_bar_scroll(self):
        # kRect less the 22 points of the menu bar the engine scrolls away
        above, bottom = crc.areas((200, 200, 600, 478), 22)
        # the strip: the bottom 22 points, 3 in from its top and bottom
        self.assertEqual(bottom, (216, 459, 368, 16))
        # the rest: from 16 points in to 3 points above the strip
        self.assertEqual(above, (216, 216, 368, 237))
        self.assertLessEqual(above[1] + above[3], bottom[1])

    def test_no_scroll_to_look_at(self):
        above, bottom = crc.areas((200, 200, 600, 500), 0)
        self.assertIsNone(bottom)
        self.assertEqual(above[1], 216)
        self.assertIsNone(crc.areas((200, 200, 600, 500), crc.MIN_SCROLL - 1)[1])


class Pictures(unittest.TestCase):
    def judge(self, picture, colour):
        return crc.judge_area(len(picture[0]), len(picture), picture, colour)

    def test_the_card_and_the_card_before(self):
        self.assertEqual(self.judge(rows(WHITE), 'white'), crc.OK)
        self.assertEqual(self.judge(rows(BLACK), 'white'), crc.OLD)
        self.assertEqual(self.judge(rows(BLACK), 'black'), crc.OK)
        self.assertEqual(self.judge(rows(GREY), 'black'), crc.MIXED)

    def test_half_redrawn(self):
        picture = [[WHITE] * 20 + [BLACK] * 20 for _ in range(30)]
        self.assertEqual(self.judge(picture, 'white'), crc.MIXED)

    def test_a_picture_read_from_a_png_file(self):
        w, h, r = crc.vec.read_png(png(rows(WHITE)))
        self.assertEqual(crc.judge_area(w, h, r, 'white'), crc.OK)


def shot(name, colour, above=crc.OK, bottom=crc.OK):
    return (name, colour, above, bottom, 'made up')


ALL_OK = [shot('opened', 'black'), shot('go', 'white'), shot('go-to-cd', 'black'),
          shot('locked', 'white'), shot('back', 'black')]


class Verdict(unittest.TestCase):
    def verdict(self, shots, done=True, errors=(), report_only=False):
        with contextlib.redirect_stdout(io.StringIO()) as said:
            code = crc.verdict(shots, done, list(errors), report_only)
        return code, said.getvalue()

    def test_every_change_redrawn(self):
        code, said = self.verdict(ALL_OK)
        self.assertEqual(code, 0, said)
        self.assertIn('Every card change was redrawn in the whole window.', said)

    def test_the_bottom_strip_left_as_the_card_before(self):
        # the report: the card above it changed, its bottom 22 points not
        shots = [ALL_OK[0]] + [shot(n, c, crc.OK, crc.OLD) for n, c, _, _, _ in ALL_OK[1:]]
        code, said = self.verdict(shots)
        self.assertEqual(code, 1, said)
        self.assertIn('::error::card changes not redrawn in the whole window: go (the bottom strip old), '
                      'go-to-cd (the bottom strip old)', said)

    def test_report_only(self):
        shots = ALL_OK[:1] + [shot('go', 'white', bottom=crc.OLD)] + ALL_OK[2:]
        code, said = self.verdict(shots, report_only=True)
        self.assertEqual(code, 0, said)
        self.assertIn('::warning::card changes not redrawn in the whole window: go (the bottom strip old)', said)

    def test_a_window_never_seen(self):
        code, said = self.verdict([shot('opened', 'black', crc.MIXED)] + ALL_OK[1:])
        self.assertEqual(code, 2, said)
        self.assertIn('never saw the window', said)

    def test_no_menu_bar_scroll(self):
        # a window without the hack cannot show the fault: every change
        # would pass
        code, said = self.verdict([shot('opened', 'black', bottom=crc.UNKNOWN)] + ALL_OK[1:])
        self.assertEqual(code, 2, said)
        self.assertIn('cannot see the bottom of the window', said)

    def test_not_finished_and_script_errors(self):
        code, said = self.verdict(ALL_OK[:3], done=False)
        self.assertEqual(code, 1, said)
        self.assertIn('(the script did not finish)', said)
        code, said = self.verdict(ALL_OK, errors=['script line 3: no such object'])
        self.assertEqual(code, 2, said)
        self.assertIn('::error::the script: script line 3: no such object', said)


# A stand-in engine: the lines card-redraw-check.livecodescript writes,
# each SHOT waiting for its go- file, as the script does
ENGINE = '''#!/bin/sh
l="$OXT_CR_DIR/log.txt"
printf 'INFO\\tversion\\tmade up\\n' >> "$l"
for s in opened:black go:white go-to-cd:black locked:white back:black; do
  name=${s%%:*}
  printf 'SHOT\\t%s\\t%s\\t200,200,600,478\\t22\\n' "$name" "${s#*:}" >> "$l"
  n=0
  while [ ! -e "$OXT_CR_DIR/go-$name" ]; do
    n=$((n + 1)); [ $n -gt 100 ] && { printf 'ERROR\\t%s\\tno go\\n' "$name" >> "$l"; exit 0; }
    sleep 0.1
  done
done
printf 'DONE\\n' >> "$l"
'''


@unittest.skipIf(os.name == 'nt', 'the stand-in engine is a shell script')
class Run(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp()
        self.engine = os.path.join(self.tmp, 'engine')
        with open(self.engine, 'w') as f:
            f.write(ENGINE)
        os.chmod(self.engine, os.stat(self.engine).st_mode | stat.S_IXUSR)
        self.out = os.path.join(self.tmp, 'out')

    def tearDown(self):
        shutil.rmtree(self.tmp)

    def run_check(self, bottoms, report_only=False):
        looked = []

        def look(name, colour, rect, scroll):
            looked.append((name, colour, rect, scroll))
            return crc.OK, bottoms.get(name, crc.OK), 'made up', []
        args = crc.argparse.Namespace(app=None, engine=self.engine, out=self.out, timeout=60,
                                      report_only=report_only)
        with contextlib.redirect_stdout(io.StringIO()) as said:
            code = crc.run(args, look=look, env=dict(os.environ))
        return code, said.getvalue(), looked

    def test_every_change_redrawn(self):
        code, said, looked = self.run_check({})
        self.assertEqual(code, 0, said)
        self.assertEqual([n for n, _, _, _ in looked], NAMES)
        self.assertEqual(looked[1][1:], ('white', (200, 200, 600, 478), 22))
        for name in NAMES:
            self.assertTrue(os.path.isfile(os.path.join(self.out, 'work', 'go-' + name)))
        # run as the development engine's home stack
        self.assertTrue(os.path.isfile(os.path.join(self.out, 'tools', 'Startup.rev')))

    def test_the_bottom_left_behind(self):
        code, said, _ = self.run_check({'go': crc.OLD, 'locked': crc.OLD})
        self.assertEqual(code, 1, said)
        self.assertIn('go (the bottom strip old), locked (the bottom strip old)', said)

    def test_report_only(self):
        code, said, _ = self.run_check({'go': crc.OLD}, report_only=True)
        self.assertEqual(code, 0, said)
        self.assertIn('::warning::', said)


class Script(unittest.TestCase):
    """The script and the check agree on the card changes and the colours,
    and the script's stack has the menu bar hack."""

    def setUp(self):
        with open(crc.SCRIPT, encoding='utf-8') as f:
            self.text = f.read()

    def test_the_shots(self):
        shots = re.findall(r'^\s*shot "([^"]+)", "([^"]+)"', self.text, re.M)
        self.assertEqual(shots, [('opened', 'black'), ('go', 'white'), ('go-to-cd', 'black'),
                                 ('locked', 'white'), ('back', 'black')])
        self.assertEqual(shots[0][0], crc.CONTROL)
        for _, colour in shots:
            self.assertIn(colour, crc.OTHER)

    def test_the_menu_bar_hack(self):
        for line in ('set the backgroundBehavior of group kMenu to true',
                     'set the menubar of stack kStack to kMenu',
                     'set the editMenus of stack kStack to false',
                     'set the rect of group kMenu to 0,0,400,22'):
            self.assertIn(line, self.text)
        # and says how far it scrolled, for the bottom strip
        self.assertIn('the rect of stack kStack & tab & the vScroll of stack kStack', self.text)

    def test_the_cards_alternate(self):
        self.assertIn('set the backgroundColor of card 1 of stack kStack to "black"', self.text)
        self.assertIn('if n mod 2 is 0 then', self.text)


def read(*parts):
    with open(os.path.join(ROOT, *parts), encoding='utf-8') as f:
        return f.read()


def code_of(text):
    """C++ without its comments."""
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    return re.sub(r'//[^\n]*', '', text)


def function(text, signature):
    m = re.search(re.escape(signature) + r'.*?\n\}', text, re.S)
    if m is None:
        raise AssertionError('no %s' % signature)
    return code_of(m.group(0))


def translate(rect, dy):
    x, y, w, h = rect
    return (x, y + dy, w, h)


def intersect(a, b):
    left, top = max(a[0], b[0]), max(a[1], b[1])
    right, bottom = min(a[0] + a[2], b[0] + b[2]), min(a[1] + a[3], b[1] + b[3])
    return (left, top, max(0, right - left), max(0, bottom - top))


def dirtied(rect_given, visible, scroll):
    """What OXTStack::dirtyrect dirties, in stack coordinates: the rect it
    is given, in card coordinates, shifted up by the scroll
    (gettransform) and clipped to the visible rect."""
    return intersect(visible, translate(rect_given, -scroll))


class EngineFix(unittest.TestCase):
    """dirtyall hands dirtyrect the visible rect in card coordinates
    (getvisiblerect: the stack's visible rect through the inverse of its
    transform), not in stack coordinates."""

    def test_dirtyall_dirties_the_visible_rect_in_card_coordinates(self):
        body = function(read('engine', 'src', 'stackredraw.cpp'), 'void OXTStack::dirtyall(void)')
        self.assertIn('dirtyrect(getvisiblerect());', body)
        self.assertNotIn('dirtyrect(view_getstackvisiblerect())', body)

    def test_getvisiblerect_is_the_visible_rect_in_card_coordinates(self):
        body = function(read('engine', 'src', 'stackredraw.cpp'), 'OXTRectangle OXTStack::getvisiblerect(void)')
        self.assertIn('view_getstackvisiblerect()', body)
        self.assertIn('OXTGAffineTransformInvert(gettransform())', body)
        body = function(read('engine', 'src', 'stackredraw.cpp'), 'OXTGAffineTransform OXTStack::gettransform(void) const')
        self.assertIn('OXTGAffineTransformMakeTranslation(0.0, -(OXTGFloat)getscroll())', body)

    def test_the_arithmetic(self):
        # kRect's window with the Mac's 22 points of menu bar scrolled away
        visible, scroll = (0, 0, 400, 278), 22
        # before: the stack rect taken for a card one, 22 points short
        self.assertEqual(dirtied(visible, visible, scroll), (0, 0, 400, 256))
        # after: the visible rect in card coordinates, the whole window
        self.assertEqual(dirtied(translate(visible, scroll), visible, scroll), visible)
        # with no scroll (every other platform) the two are the same
        self.assertEqual(dirtied(visible, visible, 0), dirtied(translate(visible, 0), visible, 0))


if __name__ == '__main__':
    unittest.main()
