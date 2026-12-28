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

"""Which sizes of its window a stack is given on Android
(engine/src/java/com/runrev/android/StackSize.java): the class knows nothing of
Android, so it is compiled and asked here, for phones, foldables, two apps side
by side and the keyboard. What Android itself does is tried on the emulator
(tools/ci/android_check.py sizes)."""

import os
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
JAVA = os.path.join(ROOT, 'engine', 'src', 'java', 'com', 'runrev', 'android')

# Does with each size what Engine.onSizeChanged does with it, and says the size
# that the stack has then. A line has: turn or size, the view's width and
# height, the window's, whether the keyboard shows, whether the window's insets
# say so, and what the keyboard takes of the view (-1: not known)
DRIVER = '''package com.runrev.android;
import java.util.Scanner;
class StackSizeDriver
{
    public static void main(String[] args)
    {
        StackSize t_size = new StackSize();
        int t_width = 0, t_height = 0;
        Scanner t_in = new Scanner(System.in);
        while (t_in.hasNext())
        {
            boolean t_turn = t_in.next().equals("turn");
            int w = t_in.nextInt(), h = t_in.nextInt(), ww = t_in.nextInt(), wh = t_in.nextInt();
            boolean t_keyboard = t_in.nextBoolean(), t_by_insets = t_in.nextBoolean();
            int t_keyboard_height = t_in.nextInt();
            boolean t_covered = !t_turn && t_keyboard && t_keyboard_height < 0;
            if (!t_turn && t_keyboard && !t_covered)
                h += t_keyboard_height;
            if (t_turn || t_size.changes(w, h, ww, wh, t_covered, t_by_insets))
            {
                boolean t_guessed = t_covered;
                if (t_covered)
                    h = t_size.heightWithoutKeyboard(h, wh);
                t_width = w;
                t_height = h;
                t_size.set(w, h, ww, wh, t_guessed);
            }
            System.out.println(t_width + "x" + t_height);
        }
    }
}
'''

BARS = 200          # the status bar and the navigation bar
KEYBOARD = 900


def view(window, keyboard=0, bars=BARS):
    """The engine's view in WINDOW: without the bars and the keyboard."""
    return window[0], window[1] - bars - keyboard


@unittest.skipUnless(shutil.which('javac') and shutil.which('java'), 'no JDK')
class StackSizes(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.mkdtemp()
        driver = os.path.join(cls.folder, 'StackSizeDriver.java')
        with open(driver, 'w', encoding='utf-8') as f:
            f.write(DRIVER)
        subprocess.run(['javac', '-encoding', 'UTF-8', '-d', cls.folder, os.path.join(JAVA, 'StackSize.java'), driver],
                       check=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.folder)

    def sizes(self, by_insets, *steps):
        """The stack's sizes after STEPS, each (what, the window, the height of
        the keyboard, the bars)."""
        lines = []
        for step in steps:
            what, window, keyboard, bars = (step + (0, BARS)[len(step) - 2:])[:4]
            w, h = view(window, keyboard, bars)
            lines.append('%s %d %d %d %d %s %s %d' % (
                what, w, h, window[0], window[1], str(keyboard > 0).lower(), str(by_insets).lower(),
                keyboard if by_insets else -1))
        out = subprocess.run(['java', '-cp', self.folder, 'com.runrev.android.StackSizeDriver'],
                             input='\n'.join(lines), stdout=subprocess.PIPE, universal_newlines=True, check=True).stdout
        return [tuple(int(n) for n in x.split('x')) for x in out.split()]

    def both(self, *steps):
        """The same answers where the insets say when the keyboard shows and
        where the window is measured."""
        said, measured = self.sizes(True, *steps), self.sizes(False, *steps)
        self.assertEqual(said, measured)
        return said

    PHONE = (1080, 2340)
    ON_ITS_SIDE = (2340, 1080)
    OPENED = (2208, 1840)

    def test_the_keyboard_is_no_new_size(self):
        full = view(self.PHONE)
        self.assertEqual(self.both(('turn', self.PHONE), ('size', self.PHONE, KEYBOARD), ('size', self.PHONE, 700),
                                   ('size', self.PHONE)), [full] * 4)

    def test_a_turn(self):
        self.assertEqual(self.both(('turn', self.PHONE), ('turn', self.ON_ITS_SIDE), ('size', self.ON_ITS_SIDE, 500),
                                   ('size', self.ON_ITS_SIDE), ('turn', self.PHONE)),
                         [view(self.PHONE)] + [view(self.ON_ITS_SIDE)] * 3 + [view(self.PHONE)])

    def test_a_turn_that_the_stack_did_not_ask_for(self):
        self.assertEqual(self.both(('turn', self.PHONE), ('size', self.ON_ITS_SIDE)),
                         [view(self.PHONE), view(self.ON_ITS_SIDE)])

    def test_a_foldable(self):
        self.assertEqual(self.both(('turn', self.PHONE), ('size', self.OPENED), ('size', self.PHONE)),
                         [view(self.PHONE), view(self.OPENED), view(self.PHONE)])

    def test_two_apps_one_over_the_other(self):
        # the line between them is moved: only the height changes
        half, more = (1080, 1150), (1080, 1500)
        self.assertEqual(self.both(('turn', self.PHONE), ('size', half), ('size', more), ('size', half),
                                   ('size', self.PHONE)),
                         [view(self.PHONE), view(half), view(more), view(half), view(self.PHONE)])

    def test_two_apps_side_by_side(self):
        half = (1160, 1080)
        self.assertEqual(self.both(('turn', self.ON_ITS_SIDE), ('size', half), ('size', half, 400), ('size', half)),
                         [view(self.ON_ITS_SIDE)] + [view(half)] * 3)

    def test_opened_while_the_keyboard_shows(self):
        # the stack has the height that it has without the keyboard
        self.assertEqual(self.both(('turn', self.PHONE), ('size', self.PHONE, KEYBOARD), ('size', self.OPENED, 700),
                                   ('size', self.OPENED)),
                         [view(self.PHONE)] * 2 + [view(self.OPENED)] * 2)

    def test_opened_with_the_keyboard_and_other_bars(self):
        # where nothing says how high the keyboard is, the height is put right
        # when it goes
        steps = (('turn', self.PHONE), ('size', self.PHONE, KEYBOARD), ('size', self.OPENED, 700, 260),
                 ('size', self.OPENED, 0, 260))
        self.assertEqual(self.sizes(True, *steps)[2:], [view(self.OPENED, 0, 260)] * 2)
        self.assertEqual(self.sizes(False, *steps)[2:], [view(self.OPENED), view(self.OPENED, 0, 260)])

    def test_the_bars_change_while_the_keyboard_shows(self):
        # where it is known how high the keyboard is, at once (seen on Android
        # 16, as a foldable was opened: the bars came after its window); else
        # when it goes
        steps = (('turn', self.PHONE), ('size', self.PHONE, KEYBOARD), ('size', self.OPENED, 700, 184),
                 ('size', self.OPENED, 700), ('size', self.OPENED, 650), ('size', self.OPENED))
        self.assertEqual(self.sizes(True, *steps)[2:], [view(self.OPENED, 0, 184)] + [view(self.OPENED)] * 3)
        self.assertEqual(self.sizes(False, *steps)[-1], view(self.OPENED))

    def test_a_bar_below_the_keyboard_changes(self):
        # the keyboard reaches as high as before, so the view has the size it
        # had, and what the keyboard takes of it is another height (seen on
        # Android 16, as a foldable was opened while the keyboard showed)
        steps = (('turn', self.PHONE), ('size', self.PHONE, KEYBOARD), ('size', self.OPENED, 700, 184),
                 ('size', self.OPENED, 684), ('size', self.OPENED))
        self.assertEqual(view(self.OPENED, 700, 184), view(self.OPENED, 684))
        self.assertEqual(self.sizes(True, *steps)[2:], [view(self.OPENED, 0, 184)] + [view(self.OPENED)] * 2)

    def test_the_bars_change(self):
        # the navigation bar becomes a line, and a bar again
        low, high = (('size', self.PHONE, 0, bars) for bars in (100, BARS))
        self.assertEqual(self.sizes(True, ('turn', self.PHONE), low, high),
                         [view(self.PHONE), view(self.PHONE, 0, 100), view(self.PHONE)])

    def test_the_bars_come_after_the_window(self):
        # Android gives the view the size of a new window first and puts the
        # bars in it a moment later (seen on Android 13, as a foldable was
        # opened and closed): no keyboard shows, so the lower size is the
        # stack's
        steps = (('turn', self.PHONE), ('size', self.OPENED, 0, 0), ('size', self.OPENED), ('size', self.PHONE, 0, 63),
                 ('size', self.PHONE))
        self.assertEqual(self.sizes(True, *steps),
                         [view(self.PHONE), view(self.OPENED, 0, 0), view(self.OPENED), view(self.PHONE, 0, 63),
                          view(self.PHONE)])

    def test_a_keyboard_that_is_told_of_too_late(self):
        # a window that is measured can get lower before the keyboard is known
        steps = 'turn 1080 2140 1080 2340 false false -1\nsize 1080 1240 1080 2340 false false -1\n' \
                'size 1080 1240 1080 1440 true false -1\nsize 1080 2140 1080 2340 false false -1'
        out = subprocess.run(['java', '-cp', self.folder, 'com.runrev.android.StackSizeDriver'], input=steps,
                             stdout=subprocess.PIPE, universal_newlines=True, check=True).stdout
        self.assertEqual(out.split(), ['1080x2140'] * 4)

    def test_a_keyboard_that_takes_nothing(self):
        # a foldable is opened while the keyboard shows (seen on Android 13):
        # the bars of the other screen are lower, and the view has all of its
        # height while the insets still say that the keyboard shows. No other
        # size comes when it has gone
        steps = 'turn 1080 2140 1080 2340 false {0} -1\nsize 1080 1240 1080 2340 true {0} -1\n' \
                'size 1764 1300 1872 2160 true {0} -1\nsize 1764 1975 1872 2160 true {0} -1'
        for by_insets in 'true', 'false':
            out = subprocess.run(['java', '-cp', self.folder, 'com.runrev.android.StackSizeDriver'],
                                 input=steps.format(by_insets), stdout=subprocess.PIPE, universal_newlines=True,
                                 check=True).stdout
            self.assertEqual(out.split(), ['1080x2140'] * 2 + ['1764x1960', '1764x1975'])

    def test_a_window_that_is_put_away(self):
        self.assertEqual(self.both(('turn', self.PHONE), ('size', (0, 0)), ('size', self.PHONE)),
                         [view(self.PHONE)] * 3)


class StackSizeInTheEngine(unittest.TestCase):
    def test_the_view_asks_it(self):
        with open(os.path.join(JAVA, 'Engine.java'), encoding='utf-8') as f:
            changed = re.search(r'(?s)protected void onSizeChanged\(int w, int h, int oldw, int oldh\)\n\t{\n(.*?)\n\t}\n',
                                f.read()).group(1)
        code = ' '.join(re.sub(r'//[^\n]*', '', changed).split())
        # the first size and a turn as before, then every other
        self.assertIn('if ((oldw == 0 && oldh == 0) || m_orientation_sizechange) {', code)
        self.assertIn('else { int t_keyboard_height = t_keyboard ? LiveCodeActivity.keyboardHeight() : 0; '
                      'boolean t_covered = t_keyboard_height < 0; if (!t_covered) h += t_keyboard_height; '
                      'if (m_stack_size.changes(w, h, t_window_width, t_window_height, t_covered, t_insets_say))', code)
        # a keyboard is what takes something of the window
        self.assertIn('t_keyboard = t_insets != null && t_insets.isVisible(WindowInsets.Type.ime()) && '
                      't_insets.getInsets(WindowInsets.Type.ime()).bottom > 0;', code)
        # and what the stack got is what the next size is compared with
        self.assertLess(code.index('if (t_rect == null) return; m_stack_size.set(t_rect.width(), t_rect.height(), '
                                   't_window_width, t_window_height, t_guessed);'), code.index('doReconfigure('))

    def test_a_bar_below_the_keyboard_is_told(self):
        # such a change gives the view no other size, so Android calls no
        # onSizeChanged: the activity, which hears of the insets, says so, and
        # the view looks again once it is laid out
        def code(name):
            with open(os.path.join(JAVA, name), encoding='utf-8') as f:
                return ' '.join(re.sub(r'//[^\n]*', '', f.read()).split())
        self.assertIn('boolean t_bars_below = t_keyboard_height != s_keyboard_height && '
                      'p_view.getPaddingBottom() == t_bars.bottom; s_keyboard_height = t_keyboard_height; '
                      'p_view.setPadding(t_bars.left, t_bars.top, t_bars.right, t_bars.bottom); '
                      'if (t_bars_below && s_main_view != null) s_main_view.barsBelowKeyboardChanged();',
                      code('LiveCodeActivity.java'))
        engine = code('Engine.java')
        self.assertIn('void barsBelowKeyboardChanged() { post(new SizeWithOtherBars()); }', engine)
        self.assertIn('void sizeWithOtherBars() { '
                      'if (!m_orientation_sizechange && getWidth() > 0 && getHeight() > 0) '
                      'onSizeChanged(getWidth(), getHeight(), getWidth(), getHeight()); }', engine)
        self.assertIn('class SizeWithOtherBars implements Runnable { @Override public void run() { '
                      'sizeWithOtherBars(); } }', engine)

    def test_it_is_built(self):
        with open(os.path.join(ROOT, 'engine', 'engine-sources.gypi'), encoding='utf-8') as f:
            self.assertIn("'src/java/com/runrev/android/StackSize.java',", f.read())


if __name__ == '__main__':
    unittest.main()
