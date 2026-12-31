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

"""Which part of a large screen a stack has that is made for one orientation, in an
app for Android 17 (engine/src/java/com/runrev/android/StackShape.java): the class
knows nothing of Android, so it is compiled and asked here, for tablets, foldables
and phones. What Android itself does is tried on the emulator
(tools/ci/android_check.py sizes)."""

import os
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
JAVA = os.path.join(ROOT, 'engine', 'src', 'java', 'com', 'runrev', 'android')

# Does what the layout of the stack does (LiveCodeActivity.ShapeLayout), and says
# after each line whether the window has the shape that the stack asked for, the
# shape of the stack's part (0: the whole window), where that begins, and how the
# display is turned as it sees it, for each way that the display can be turned
DRIVER = '''package com.runrev.android;
import java.util.Scanner;
class StackShapeDriver
{
    public static void main(String[] args)
    {
        StackShape t_shape = new StackShape();
        int w = 0, h = 0;
        Scanner t_in = new Scanner(System.in);
        while (t_in.hasNext())
        {
            String t_what = t_in.next();
            boolean t_fits = true;
            if (t_what.equals("large"))
            {
                System.out.println(StackShape.isLargeScreen(t_in.nextInt(), t_in.nextInt(), t_in.nextFloat()));
                continue;
            }
            if (t_what.equals("window"))
            {
                w = t_in.nextInt();
                h = t_in.nextInt();
                t_shape.setWindow(w, h, t_in.nextBoolean());
            }
            else if (t_what.equals("proportion"))
                t_shape.setProportion(t_in.nextFloat());
            else if (t_what.equals("ask"))
                t_fits = t_shape.ask(t_in.nextInt());
            else
                t_shape.settle();
            System.out.println(t_fits + " " + t_shape.shape() + " " + t_shape.insetX(w, h) + " " + t_shape.insetY(w, h) +
                " " + t_shape.rotation(0) + " " + t_shape.rotation(90) + " " + t_shape.rotation(180) + " " + t_shape.rotation(270));
        }
    }
}
'''

# android.content.pm.ActivityInfo's SCREEN_ORIENTATION_..., as its documentation
# has them, by the shape they ask for
PORTRAIT_ASKED = {'PORTRAIT': 1, 'SENSOR_PORTRAIT': 7, 'REVERSE_PORTRAIT': 9, 'USER_PORTRAIT': 12}
LANDSCAPE_ASKED = {'LANDSCAPE': 0, 'SENSOR_LANDSCAPE': 6, 'REVERSE_LANDSCAPE': 8, 'USER_LANDSCAPE': 11}
ANY_ASKED = {'UNSPECIFIED': -1, 'USER': 2, 'BEHIND': 3, 'SENSOR': 4, 'NOSENSOR': 5, 'FULL_SENSOR': 10,
             'FULL_USER': 13, 'LOCKED': 14}
ANY, PORTRAIT, LANDSCAPE = 0, 1, 2

# The orientations of the engine (engine/src/mblandroidorientation.cpp), and what
# it asks Android for with each (Engine.s_orientation_map)
UPRIGHT, LEFT, UPSIDE_DOWN, RIGHT = range(4)
ASKED = {UPRIGHT: 1, LEFT: 8, UPSIDE_DOWN: 9, RIGHT: 0}


@unittest.skipUnless(shutil.which('javac') and shutil.which('java'), 'no JDK')
class StackShapes(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.mkdtemp()
        driver = os.path.join(cls.folder, 'StackShapeDriver.java')
        with open(driver, 'w', encoding='utf-8') as f:
            f.write(DRIVER)
        subprocess.run(['javac', '-encoding', 'UTF-8', '-d', cls.folder, os.path.join(JAVA, 'StackShape.java'), driver],
                       check=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.folder)

    def run_steps(self, *steps):
        return subprocess.run(['java', '-cp', self.folder, 'com.runrev.android.StackShapeDriver'],
                              input='\n'.join(steps), stdout=subprocess.PIPE, universal_newlines=True,
                              check=True).stdout.splitlines()

    def after(self, *steps):
        """For each step: whether the window fits what was asked for, the shape of
        the stack's part, its distance from the sides and from top and bottom, and
        the four rotations."""
        answers = []
        for line in self.run_steps(*steps):
            x = line.split()
            answers.append((x[0] == 'true',) + tuple(int(n) for n in x[1:]))
        return answers

    def places(self, *steps):
        return [x[1:4] for x in self.after(*steps)]

    TABLET = 'window 2560 1600 true'
    TABLET_UPRIGHT = 'window 1600 2560 true'

    def test_a_portrait_stack_stands_upright_in_the_middle(self):
        # as Android 17 places an app that targets 36 and says that it is not
        # ready, where the device's maker has set no proportion: 1600 high, and
        # 1600 / 2560 of that wide
        self.assertEqual(self.places('ask 1', self.TABLET)[-1], (PORTRAIT, 780, 0))
        # a foldable, opened
        self.assertEqual(self.places('ask 1', 'window 2208 1840 true')[-1], (PORTRAIT, 337, 0))

    def test_a_landscape_stack_lies_in_the_middle(self):
        self.assertEqual(self.places('ask 6', self.TABLET_UPRIGHT)[-1], (LANDSCAPE, 0, 780))
        self.assertEqual(self.places('ask 0', 'window 1840 2208 true')[-1], (LANDSCAPE, 0, 337))

    def test_the_proportion_that_the_maker_has_set(self):
        # Google's emulator with Android 17 stood the app for 36 in 1200 x 1600
        # of its tablet's 2560 x 1600
        self.assertEqual(self.places('proportion 1.3333334', 'ask 1', self.TABLET, self.TABLET_UPRIGHT, 'ask 0', 'settle'),
                         [(ANY, 0, 0), (ANY, 0, 0), (PORTRAIT, 680, 0), (ANY, 0, 0), (ANY, 0, 0), (LANDSCAPE, 0, 680)])
        self.assertEqual(self.places('proportion 1.3333334', 'ask 1', 'window 2208 1840 true')[-1], (PORTRAIT, 414, 0))
        # what Android takes for none (up to 1.005): the screen's own
        for none in '0.0', '1.0', '1.005', '-1.0':
            self.assertEqual(self.places('proportion ' + none, 'ask 1', self.TABLET)[-1], (PORTRAIT, 780, 0), none)

    def test_a_window_that_fits_is_the_stacks_as_it_is(self):
        for ask, window in (1, self.TABLET_UPRIGHT), (6, self.TABLET), (1, 'window 1600 1600 true'), \
                (0, 'window 1600 1600 true'), (1, 'window 0 0 true'):
            self.assertEqual(self.places('ask %d' % ask, window)[-1], (ANY, 0, 0), (ask, window))

    def test_where_android_keeps_the_orientation_nothing_changes(self):
        # a phone, for a moment, before Android has turned its window
        self.assertEqual(self.places('ask 1', 'window 2340 1080 false', 'ask 0', 'ask 1', 'settle'), [(ANY, 0, 0)] * 5)
        self.assertEqual(self.after('window 2340 1080 false', 'ask 1')[-1], (True, ANY, 0, 0, 0, 90, 180, 270))

    def test_the_device_is_turned(self):
        self.assertEqual(self.places('ask 1', self.TABLET, self.TABLET_UPRIGHT, self.TABLET)[1:],
                         [(PORTRAIT, 780, 0), (ANY, 0, 0), (PORTRAIT, 780, 0)])

    def test_a_stack_for_every_orientation(self):
        # the engine asks for the new orientation as the device is turned, a
        # moment before Android has turned the window: the stack stays as it is
        # until then, and has the whole window all the time
        steps = self.after('ask 1', self.TABLET_UPRIGHT, 'ask 0', self.TABLET, 'settle', 'ask 1', self.TABLET_UPRIGHT)
        self.assertEqual([x[1:4] for x in steps], [(ANY, 0, 0)] * 7)
        self.assertEqual([x[0] for x in steps], [True, True, False, True, True, False, True])

    def test_a_window_that_does_not_turn(self):
        # the user has locked its rotation, or the script asks for the other shape
        self.assertEqual(self.places(self.TABLET_UPRIGHT, 'ask 0', 'settle', 'ask 1', 'ask 0', 'settle', 'ask -1')[1:],
                         [(ANY, 0, 0), (LANDSCAPE, 0, 780), (ANY, 0, 0), (ANY, 0, 0), (LANDSCAPE, 0, 780), (ANY, 0, 0)])

    def test_a_foldable_is_opened_and_closed(self):
        self.assertEqual(self.places('ask 1', 'window 1080 2340 false', 'window 2208 1840 true', 'window 1080 2340 false'),
                         [(ANY, 0, 0), (ANY, 0, 0), (PORTRAIT, 337, 0), (ANY, 0, 0)])

    def test_what_each_orientation_asks_for(self):
        for shape, asked in (PORTRAIT, PORTRAIT_ASKED), (LANDSCAPE, LANDSCAPE_ASKED), (ANY, ANY_ASKED):
            for name, number in asked.items():
                kept = [self.places('ask %d' % number, window)[-1][0] for window in (self.TABLET, self.TABLET_UPRIGHT)]
                self.assertEqual(kept, [PORTRAIT if shape == PORTRAIT else ANY, LANDSCAPE if shape == LANDSCAPE else ANY],
                                 name)

    def test_a_large_screen_is_600_dp_wide_either_way(self):
        # Android's sw600dp, a Nexus 7's 800 pixels at 213 dpi among them
        self.assertEqual(self.run_steps('large 1200 1920 2.0', 'large 1920 1200 2.0', 'large 1199 1920 2.0',
                                        'large 1920 1199 2.0', 'large 1080 2340 2.75', 'large 800 1280 1.3312501'),
                         ['true', 'true', 'false', 'false', 'false', 'true'])

    def test_the_engine_finds_the_orientation_that_was_asked_for(self):
        # with the maps of engine/src/mblandroidorientation.cpp, from the shape and
        # the rotation that the Java layer gives it
        display = {PORTRAIT: (UPRIGHT, UPRIGHT, UPSIDE_DOWN, UPSIDE_DOWN), LANDSCAPE: (RIGHT, LEFT, LEFT, RIGHT)}
        other = {PORTRAIT: LANDSCAPE, LANDSCAPE: PORTRAIT}
        for asked, orientation in ASKED.items():
            shape = PORTRAIT if asked in (UPRIGHT, UPSIDE_DOWN) else LANDSCAPE
            window = self.TABLET if shape == PORTRAIT else self.TABLET_UPRIGHT
            answer = self.after('ask %d' % orientation, window)[-1]
            self.assertEqual(answer[1], shape)
            for i, rotation in enumerate(answer[4:]):
                self.assertEqual(display[shape][rotation // 90], asked, (asked, i * 90))
                # and which shape the device has as it is not turned: the display's
                # own, which is the window's now, or the other after a quarter turn
                natural = other[shape] if i % 2 == 0 else shape
                self.assertEqual(shape if rotation in (0, 180) else other[shape], natural, (asked, i * 90))


class StackShapeInTheEngine(unittest.TestCase):
    @staticmethod
    def read(*path):
        with open(os.path.join(ROOT, *path), encoding='utf-8') as f:
            return f.read()

    def method(self, name, head):
        text = self.read('engine', 'src', 'java', 'com', 'runrev', 'android', name)
        body = re.search(r'(?sm)^(\t| {4})%s\n\1\{\n(.*?)\n\1\}\n' % re.escape(head), text).group(2)
        return ' '.join(re.sub(r'//[^\n]*', '', body).split())

    def test_the_maps_are_the_engines(self):
        cpp = re.sub(r'\s+', '', self.read('engine', 'src', 'mblandroidorientation.cpp'))
        names = {UPRIGHT: 'Portrait', LEFT: 'LandscapeLeft', UPSIDE_DOWN: 'PortraitUpsideDown', RIGHT: 'LandscapeRight'}
        for which, order in ('portrait', (UPRIGHT, UPRIGHT, UPSIDE_DOWN, UPSIDE_DOWN)), \
                ('landscape', (RIGHT, LEFT, LEFT, RIGHT)):
            self.assertRegex(cpp, r's_%s_display_map\[\]=\{%s,?\};' % (
                which, ','.join('kOXTDisplayOrientation' + names[x] for x in order)))
        self.assertIn('ActivityInfo.SCREEN_ORIENTATION_PORTRAIT, 8, 9, ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE, };',
                      ' '.join(re.sub(r'//[^\n]*', '', self.read('engine', 'src', 'java', 'com', 'runrev', 'android',
                                                                 'Engine.java')).split()))

    def test_only_an_app_for_android_17_that_is_not_ready(self):
        code = self.method('LiveCodeActivity.java', 'protected boolean losesOrientation()')
        self.assertIn('if (getApplicationInfo().targetSdkVersion < 37 || '
                      'getApplicationInfo().category == ApplicationInfo.CATEGORY_GAME) return false;', code)
        self.assertIn('getProperty(RESTRICTED_RESIZABILITY, getPackageName()).getBoolean()', code)
        # every other stack has the layout that it had
        self.assertIn('s_main_layout = new FrameLayout(this); '
                      'if (Build.VERSION.SDK_INT >= 37 && losesOrientation()) '
                      's_main_layout = s_shape_layout = new ShapeLayout(this);',
                      self.method('LiveCodeActivity.java', 'protected void onCreate(Bundle p_saved_state)'))

    def test_the_proportion_is_androids(self):
        # from the activity's own resources: the system's (Resources.getSystem)
        # are without the overlay that a maker sets it with
        code = self.read('engine', 'src', 'java', 'com', 'runrev', 'android', 'LiveCodeActivity.java')
        layout = code[code.index('public ShapeLayout(LiveCodeActivity p_activity)'):]
        self.assertIn('m_shape.setProportion(keptProportion(p_activity.getResources()));',
                      layout[:layout.index('\n        }\n')])
        self.assertIn('p_resources.getIdentifier("config_fixedOrientationLetterboxAspectRatio", "dimen", "android");',
                      layout[layout.index('float keptProportion(Resources p_resources)'):])

    def test_it_reads_what_the_builder_writes(self):
        java = re.search(r'RESTRICTED_RESIZABILITY = "([^"]+)"',
                         self.read('engine', 'src', 'java', 'com', 'runrev', 'android', 'LiveCodeActivity.java')).group(1)
        self.assertIn('constant kRestrictedResizability = "%s"\n' % java,
                      self.read('ide-support', 'revsaveasandroidstandalone.livecodescript'))

    def test_another_part_is_another_space(self):
        code = self.method('Engine.java', 'protected void onSizeChanged(int w, int h, int oldw, int oldh)')
        self.assertLess(code.index('if (LiveCodeActivity.keptShape() != m_kept_shape) { '
                                   'm_kept_shape = LiveCodeActivity.keptShape(); m_orientation_sizechange = false; '
                                   'forgetWorkareas(); }'),
                        code.index('if ((oldw == 0 && oldh == 0) || m_orientation_sizechange) {'))

    def test_it_is_built(self):
        self.assertIn("'src/java/com/runrev/android/StackShape.java',", self.read('engine', 'engine-sources.gypi'))


if __name__ == '__main__':
    unittest.main()
