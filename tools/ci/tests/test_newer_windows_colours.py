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
"""The small print of Home and of the windows in the Learn kit's look, and
the soft lights of their banners:

- small print on a light page was 148,163,184, under two and a half to one.
  "muted" is now a grey that can be read on the page and on a white panel,
  and what stands on a sidebar or a code panel, which are dark in both
  appearances, takes "sideMuted";
- the dates in Release Notes' list can be read on the chosen release;
- the banner of Home has a shade behind its words, but not in a browser,
  where each layer is drawn in software sixty times a second;
- a banner's lights have the banner's own shape, so that none of a light
  shows outside it.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
PALETTES = os.path.join(REPO, 'ide', 'Toolset', 'palettes')
KIT = os.path.join(PALETTES, 'learn', 'revlearnkit.livecodescript')
LEARN = os.path.join(PALETTES, 'learn', 'revlearn.livecodescript')
ACADEMY = os.path.join(PALETTES, 'academy', 'revacademy.livecodescript')
COMMUNITY = os.path.join(PALETTES, 'community', 'revcommunitystacks.livecodescript')
COMPONENTS = os.path.join(PALETTES, 'components', 'revcomponents.livecodescript')
NOTES = os.path.join(PALETTES, 'updates', 'revreleasenotes.livecodescript')
HOME = os.path.join(PALETTES, 'web home', 'revwebhome.livecodescript')
CHAT = os.path.join(REPO, 'ide', 'Extensions', 'org.openxtalk.plugin.xtalkchat', 'xtalkchat-window.livecodescript')


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read().lstrip('\ufeff')


def handler(text, name):
    m = re.search(r'^[ \t]*(?:private[ \t]+)?(?:command|on|function)[ \t]+%s\b(.*?)^[ \t]*end[ \t]+%s\b'
                  % (re.escape(name), re.escape(name)), text, re.M | re.S)
    if m is None:
        raise AssertionError('no handler ' + name)
    return m.group(1)


def code(body):
    """The handler without its comments, each statement on one line"""
    lines = [re.sub(r'(^|\s)--.*$', '', line) for line in body.splitlines()]
    return re.sub(r'\\[ \t]*\n[ \t]*', ' ', '\n'.join(lines))


def palette(text, name):
    """The colours a kit's function answers: ({light}, {dark})"""
    body = handler(text, name)
    dark, light = body.split('end switch', 1)
    pairs = re.compile(r'case "(\w+)"\s*\n\s*return "([\d,]+)"')
    first = {k: rgb(v) for k, v in pairs.findall(light)}
    return first, dict(first, **{k: rgb(v) for k, v in pairs.findall(dark)})


def rgb(text):
    return tuple(int(c) for c in text.split(','))


def luminance(colour):
    total = 0
    for c, w in zip(colour, (0.2126, 0.7152, 0.0722)):
        v = c / 255
        v = v / 12.92 if v <= 0.03928 else ((v + 0.055) / 1.055) ** 2.4
        total += v * w
    return total


def contrast(a, b):
    a, b = sorted((luminance(a), luminance(b)), reverse=True)
    return (a + 0.05) / (b + 0.05)


class SmallPrintCanBeRead(unittest.TestCase):

    def palettes(self):
        for name, path, function in (('the Learn kit', KIT, 'lkColor'), ('Home', HOME, 'hmColor')):
            for look, colours in zip(('light', 'dark'), palette(read(path), function)):
                yield '%s, %s' % (name, look), colours

    def test_on_the_page_and_on_a_panel(self):
        for name, colours in self.palettes():
            for ground in ('bg', 'panel'):
                with self.subTest(palette=name, ground=ground):
                    self.assertGreater(contrast(colours['muted'], colours[ground]), 4.3)

    def test_on_a_sidebar_and_on_a_code_panel(self):
        for name, colours in self.palettes():
            for ground in ('side', 'side2', 'code'):
                with self.subTest(palette=name, ground=ground):
                    self.assertGreater(contrast(colours['sideMuted'], colours[ground]), 4.5)

    def test_home_has_the_kits_greys(self):
        for kit, home in zip(palette(read(KIT), 'lkColor'), palette(read(HOME), 'hmColor')):
            self.assertEqual(kit['muted'], home['muted'])
            self.assertEqual(kit['sideMuted'], home['sideMuted'])


class WhatIsOnADarkPanel(unittest.TestCase):
    """takes the grey for it: the page's is too dark there"""

    SIDES = ((COMPONENTS, 'cpBuildSide'), (COMMUNITY, 'csBuildSide'), (NOTES, 'rnBuildSide'),
             (ACADEMY, 'acBuildPlayground'), (ACADEMY, 'acShowOutput'))
    HOME_LABELS = ('spkCodeTitle', 'spkLiveLabel', 'mvFps', 'mvCodeTitle', 'apCodeTitle')

    def test_the_sidebars_and_the_playground(self):
        for path, name in self.SIDES:
            with self.subTest(handler=name):
                body = code(handler(read(path), name))
                self.assertIn('lkColor("sideMuted")', body)
                self.assertNotIn('lkColor("muted")', body)

    def test_the_search_fields_hints(self):
        for path, name in ((COMMUNITY, 'csBuildSide'), (NOTES, 'rnBuildSide')):
            with self.subTest(handler=name):
                line = [l for l in code(handler(read(path), name)).splitlines() if 'lkLabel("searchHint"' in l]
                self.assertEqual(len(line), 1)
                self.assertIn('lkColor("sideMuted")', line[0])

    def test_the_code_panels_of_home(self):
        text = code(read(HOME))
        for label in self.HOME_LABELS:
            with self.subTest(label=label):
                lines = [l for l in text.splitlines() if 'hmLabel("%s"' % label in l]
                self.assertEqual(len(lines), 1)
                self.assertIn('hmColor("sideMuted")', lines[0])

    def test_the_dates_of_the_release_notes(self):
        body = code(handler(read(NOTES), 'rnFillIndex'))
        self.assertNotIn('#64748b', body)
        self.assertEqual(body.count('lkHex(lkColor("sideMuted"))'), 3)
        # on the chosen release, whose ground is mixed with the look's violet
        self.assertIn('set the hiliteColor of tObj to lkMix(lkColor("side2"), lkColor("violet"), 0.45)',
                      code(handler(read(NOTES), 'rnBuildSide')))
        light, _ = palette(read(KIT), 'lkColor')
        chosen = tuple(round(s + (v - s) * 0.45) for s, v in zip(light['side2'], (124, 58, 237)))
        self.assertGreater(contrast(light['sideMuted'], chosen), 3.8)

    def test_the_line_numbers_of_the_playground(self):
        body = code(handler(read(ACADEMY), 'acBuildPlayground'))
        light, dark = palette(read(KIT), 'lkColor')
        numbers = re.findall(r'set the textColor of tObj to "([\d,]+)"', body)
        self.assertTrue(numbers)
        for colour in numbers:
            for look in (light, dark):
                self.assertGreater(contrast(rgb(colour), look['code']), 3.5)


class TheBannersOfHomeAndTheChat(unittest.TestCase):

    def test_the_shade_is_not_drawn_in_a_browser(self):
        body = code(handler(read(HOME), 'hmBuildHome'))
        block = re.search(r'^( *)if not hmOnWeb\(\) then\n(.*?)^\1end if', body, re.M | re.S)
        self.assertIsNotNone(block)
        self.assertIn('hmBox("heroShade"', block.group(2))
        self.assertEqual(body.count('"heroShade"'), 1)

    def test_the_shade_is_behind_the_words(self):
        # what is made later is in front
        body = code(handler(read(HOME), 'hmBuildHome'))
        shade = body.index('hmBox("heroShade"')
        words = [m.start() for m in re.finditer(r'hmLabel\("hero', body)]
        self.assertTrue(words)
        self.assertLess(shade, min(words))

    def test_a_light_has_its_banners_shape(self):
        # the chat's welcome: three lights, each the banner's box with its
        # round corners, and placed again when the banner's height is known
        body = code(handler(read(CHAT), 'xtcwRenderWelcome'))
        self.assertNotIn('lkOval("w_glow', body)
        self.assertRegex(body, r'lkBox\("w_glow" & tIndex, lkR\(tX, tY, tX \+ tCol, tY \+ 210\), "255,255,255", 22,')
        self.assertRegex(body, r'set the rect of graphic \("w_glow" & tIndex\) to tX, tY, tX \+ tCol, tBottom')
        banner = re.search(r'lkBox\("w_(?:banner|hero|card)[^"]*", [^\n]*?, (\d+), "welcome"\)', body)
        if banner is not None:
            self.assertEqual(banner.group(1), '22')
        # an example's card
        body = code(handler(read(LEARN), 'leExampleCard'))
        self.assertNotIn('lkOval(tName & "_glow"', body)
        glow = body.index('lkBox(tName & "_glow"')
        # the seam, which squares the banner's foot, is over the light
        self.assertLess(glow, body.index('lkBox(tName & "_seam"'))


if __name__ == '__main__':
    unittest.main()
