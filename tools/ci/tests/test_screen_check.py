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

"""tools/ci/screen_check.py, without an engine and without a screen: how the screens
stand, what the other program is told, and the files with what comes."""

import os
import re
import sys
import unittest
from unittest import mock

HERE = os.path.dirname(os.path.abspath(__file__))
CI = os.path.dirname(HERE)
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)
import input_check as ic  # noqa: E402
import screen_check as sc  # noqa: E402
import window_check as wc  # noqa: E402

WORKFLOWS = os.path.join(REPO, '.github', 'workflows')
LINUX = ['linux-' + name for name in sc.MANAGERS]


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


def on(platform):
    """As if this computer had that system"""
    return mock.patch.object(sc, 'PLATFORM', platform)


class Layouts(unittest.TestCase):
    def test_those_of_a_mac(self):
        self.assertEqual({name: sc.layout_of('mac', name) for name in sc.LAYOUTS}, {
            'one': [(1280, 960, 0, 0)],
            'one, smaller': [(1024, 768, 0, 0)],
            'right': [(1280, 960, 0, 0), (1024, 768, 1280, 0)],
            'right, lower': [(1280, 960, 0, 0), (1024, 768, 1280, 256)],
            'left': [(1280, 960, 0, 0), (1024, 768, -1024, 0)],
            'below': [(1280, 960, 0, 0), (1024, 768, 0, 960)],
            'above': [(1280, 960, 0, 0), (1024, 768, 0, -768)],
            'three': [(1280, 960, 0, 0), (1024, 768, -1024, 0), (800, 600, 1280, 0)]})
        for kind in ('windows', 'linux-openbox'):
            for name in sc.LAYOUTS:
                self.assertEqual(sc.layout_of(kind, name), sc.LAYOUTS[name])

    def test_what_is_in_the_corner_of_the_main_one(self):
        for kind, at, corner in (('mac', '1100,836', '1270,950'), ('windows', '1100,900', '1270,1014')):
            actions = dict(sc.on_one(kind))
            self.assertIn('do set the loc of stack "Main" to ' + at, actions['the main one becomes smaller'])
            self.assertIn('do set the bottomRight of stack "Main" to ' + corner,
                          actions['a menu at the corner of the main one: comboBox'])

    def test_the_main_one_is_the_largest(self):
        for name, screens in sc.LAYOUTS.items():
            sizes = [width * height for width, height, _, _ in screens]
            self.assertEqual(max(sizes), sizes[0], name)

    def test_the_screens_lie_side_by_side(self):
        for name, screens in sc.LAYOUTS.items():
            taken = set()
            for width, height, x, y in screens:
                here = {(a, b) for a in range(x, x + width, 32) for b in range(y, y + height, 32)}
                self.assertFalse(here & taken, name)
                taken |= here
            # (the desktop begins at its top left, on Linux)
            self.assertEqual((min(x for _, _, x, _ in screens), min(y for _, _, _, y in screens)), (0, 0), name)

    def test_the_server_can_have_them(self):
        width, height = (int(n) for n in re.search(r'Virtual (\d+) (\d+)', sc.XORG).groups())
        modes = re.findall(r'"(\d+x\d+)"', sc.XORG)
        for name, screens in sc.LAYOUTS.items():
            for w, h, x, y in screens:
                self.assertIn('%dx%d' % (w, h), modes, name)
                self.assertTrue(x + w <= width and y + h <= height, name)

    def arranged(self, layout):
        with mock.patch.object(sc.subprocess, 'run') as ran:
            sc.arrange(':7', layout)
        self.assertEqual({call[1]['env']['DISPLAY'] for call in ran.call_args_list}, {':7'})
        return [' '.join(call[0][0]) for call in ran.call_args_list]

    def test_what_xrandr_is_told(self):
        self.assertEqual(self.arranged('one'), [
            'xrandr --output DUMMY0 --mode 1280x1024 --pos 0x0 --primary --output DUMMY1 --off --output DUMMY2 --off'
            ' --output DUMMY3 --off', 'xrandr'])
        self.assertEqual(self.arranged('left'), [
            'xrandr --addmode DUMMY1 1024x768',
            'xrandr --output DUMMY0 --mode 1280x1024 --pos 1024x0 --primary --output DUMMY1 --mode 1024x768 --pos 0x0'
            ' --output DUMMY2 --off --output DUMMY3 --off', 'xrandr'])


class Scenarios(unittest.TestCase):
    def test_those_of_each_platform(self):
        with on('linux'):
            for kind in LINUX + ['windows']:
                names = [name for name, _ in sc.scenarios(kind)]
                self.assertEqual(len(set(names)), len(names))
                self.assertIn('one is taken away', names)
                # (Wine has no panels)
                self.assertEqual('a panel at the left of screen 1' in names, kind != 'windows')
                wine = names
        with on('mac'):
            # (no script runs while a menu of the system is open, and no other program can have a
            # panel at an edge of the screen)
            self.assertEqual([name for name, _ in sc.scenarios('mac')],
                             [name for name in wine if not name.endswith((': pulldown', ': option', ': popup'))
                              and not re.match('the backdrop.* a panel ', name)])

    def test_windows_has_no_second_one(self):
        with on('windows'):
            for name, actions in sc.scenarios('windows'):
                self.assertNotIn('second', name)
                for action in actions:
                    word, _, rest = action.partition(' ')
                    if word == 'screens':
                        self.assertEqual(len(sc.LAYOUTS[rest]), 1, name)
                    self.assertNotRegex(action, r'\b(1[3-9]|2\d)\d\d,', name)

    def test_the_stacks_of_the_scenarios(self):
        with on('linux'):
            for name, actions in sc.scenarios('linux-none'):
                made = {stack for action in actions for stack in re.findall(r'^do makeStack "(\w+)"', action)}
                for action in actions:
                    used = set(re.findall(r'stack "(\w+)"', action))
                    if action.startswith(('open menu ', 'over ', 'maximize ', 'restore ')):
                        used.add(action.split(' ')[-2 if ',' in action else -1])
                    self.assertLessEqual(used, made, name)

    def test_what_is_done_at_the_corner_is_in_the_stack(self):
        for _, actions in sc.at_the_corner('windows', 'it', 1280, 1024):
            for action in actions:
                if action.startswith(('open menu ', 'over ', 'do screenCheck', 'later ')):
                    # (it is 300 pixels wide and 200 high)
                    x, y = (int(n) for n in re.search(r'(\d+),(\d+)"?(,|$)', action).group(1, 2))
                    self.assertTrue(x < 300 and y < 200, action)


class StandIn(sc.Screens):
    """What the engine and the other program do, without either"""
    def __init__(self, platform='linux'):
        self.platform = platform
        self.test = mock.Mock(env={'DISPLAY': ':7'})
        self.layout, self.has_panel, self.has_begun = 'right', False, True
        self.seen, self.order = {}, None
        self.happened = []

    def do(self, script):
        self.happened.append(script)
        return '0' if script == 'say windowCheckWindows()' else ''

    def tell(self, lines):
        self.happened += lines
        return []

    def windows(self):
        return []

    def named(self, name):
        return {'name': name, 'at': [970, 814], 'size': [300, 200]}


class Does(unittest.TestCase):
    def setUp(self):
        for what in (mock.patch.object(sc.time, 'sleep'), mock.patch.object(wc.time, 'sleep'),
                     mock.patch.object(sc, 'arrange', lambda *args: self.arranged.append(args))):
            what.start()
            self.addCleanup(what.stop)
        self.arranged = []

    def test_the_screens_are_others(self):
        for here, platform, told in (('linux', 'linux', []), ('linux', 'windows', ['screens'])):
            stand_in = StandIn(platform)
            self.arranged = []
            with on(here):
                stand_in.act('screens left')
                stand_in.act('screens left')
            self.assertEqual(self.arranged, [(':7', 'left')])
            self.assertEqual(stand_in.happened, told)

    def test_the_only_screen_is_smaller(self):
        stand_in = StandIn('windows')
        with on('windows'):
            stand_in.act('screens one, smaller')
        self.assertEqual((self.arranged, stand_in.happened), ([], ['screen 1024 768']))

    def test_a_mac_is_given_others(self):
        stand_in = StandIn('mac')
        with on('mac'):
            stand_in.act('screens one, smaller')
            stand_in.act('screens left')
        self.assertEqual((self.arranged, stand_in.happened),
                         ([], ['screens 1024,768,0,0', 'screens 1280,960,0,0 1024,768,-1024,0']))
        # (it does not begin with the one of window_check.py)
        self.assertIn('mac', wc.Windows.BEFORE)
        self.assertNotIn('mac', sc.Screens.BEFORE)

    def test_a_mac_tells_of_them_as_often_as_it_likes(self):
        smaller, one = 'the screens are 0,0,1024,768', 'the screens are 0,0,1280,960'
        told, main = 'desktopChanged of another stack', 'desktopChanged of Main'
        self.assertEqual(sc.told_once([smaller, told] * 2 + [one, told] * 3 + ['openStack of Main']),
                         [smaller, told, one, told, 'openStack of Main'])
        # (another stack is told, or there is something between them)
        for lines in ([one, told, one, main], [one, main, 'moveStack(200,150) of Main', one, main],
                      [one, told, smaller, told, one, told], [told, told], [one, told, '--', one, told],
                      ['mouseDown(1) of Main', told] * 2, []):
            self.assertEqual(sc.told_once(lines), lines)
        for platform, times in (('mac', 1), ('linux', 2)):
            stand_in = StandIn(platform)
            with on(platform), mock.patch.object(stand_in, 'look', lambda: [one, told] * 2):
                self.assertEqual(stand_in.scenario(['look']), [one, told] * times)

    def test_a_panel(self):
        stand_in = StandIn()
        for edge, number, told in (('left', 1, '0 0 40 1024'), ('right', 2, '2264 0 40 768'),
                                   ('top', 2, '1280 0 1024 40'), ('bottom', 1, '0 984 1280 40')):
            self.assertEqual(stand_in.lines_of('panel %s %d' % (edge, number)), ['panel %s %s' % (edge, told)])
        self.assertTrue(stand_in.has_panel)
        with on('linux'):
            stand_in.clear()
        self.assertEqual(stand_in.happened[0], 'no panel')
        self.assertFalse(stand_in.has_panel)

    def test_a_scenario_begins_with_the_screens_as_they_were(self):
        for platform, first in (('linux', 'right'), ('mac', 'right'), ('windows', 'one')):
            stand_in = StandIn(platform)
            with on(platform):
                stand_in.act('screens one, smaller')
                stand_in.scenario(['look'])
            self.assertEqual(stand_in.layout, first)
            self.assertIn('screenCheckEnd', stand_in.happened)
            self.assertIn('screenCheckLook', stand_in.happened)

    def test_the_mouse(self):
        stand_in = StandIn()
        self.assertEqual(stand_in.lines_of('open menu Main 280,180'), ['move 1250 994', 'press 1', 'wait 200'])
        self.assertEqual(stand_in.lines_of('over Main 280,180'), ['move 1250 994', 'move 1251 994'])
        self.assertEqual(stand_in.lines_of('no menu')[0], 'move 10 700')
        self.assertEqual(stand_in.lines_of('maximize Main'), ['taskbar maximize Main'])


class Files(unittest.TestCase):
    def test_each_scenario_is_written_down(self):
        for kind in LINUX + ['windows', 'mac']:
            with on(kind.split('-')[0]):
                names = [name for name, _ in sc.scenarios(kind)]
            self.assertEqual(list(ic.read_expected(kind, sc.FOLDER)), names, kind)

    def test_a_mac_need_not_tell_what_the_screens_are_on_the_way(self):
        known = ic.read_expected('mac', sc.FOLDER)
        for name, lines in known.items():
            plain = [wc.bare(line) for line in lines]
            self.assertEqual(sc.told_once(plain), plain, name)
            # (the message comes a moment after the change, and a script asks for the screens
            # then: they may be the last ones already)
            for part in '\n'.join(lines).split('\n--\n'):
                screens = [line for line in part.split('\n') if wc.bare(line).startswith(sc.SCREENS)]
                for line in screens[:-1]:
                    self.assertTrue(wc.may_be(line), '%s: %s' % (name, line))
        # one goes while the backdrop is up, and it is told of only once they are the last ones
        wanted = known['the backdrop, and one is taken away']
        plain = [wc.bare(line) for line in wanted]
        at = plain.index(sc.SCREENS + '0,0,1024,768')
        self.assertEqual(plain[at + 1:at + 5], [sc.TOLD + 'Main', 'moveStack(200,150) of Main',
                                                sc.SCREENS + '0,0,1280,960', sc.TOLD + 'Main'])
        self.assertTrue(wc.is_as(wanted, plain))
        self.assertTrue(wc.is_as(wanted, plain[:at] + plain[at + 2:]))
        self.assertFalse(wc.is_as(wanted, plain[:at + 3] + plain[at + 5:]))
        wanted = known['a stack opens where a screen was']
        others = [wc.bare(line) for line in wanted if not wc.bare(line).startswith((sc.SCREENS, sc.TOLD))]
        smaller, one = ([sc.SCREENS + screens, sc.TOLD + 'another stack'] for screens in ('0,0,1024,768', '0,0,1280,960'))
        for told in (one, smaller + one):
            self.assertTrue(wc.is_as(wanted, told + others), told)
        for told in ([], smaller, one + smaller):
            self.assertFalse(wc.is_as(wanted, told + others), told)

    def test_the_other_programs_know_what_they_are_told(self):
        for name, word in (('x11_peer.py', "'panel'"), ('windows_peer.cpp', '"screen"'), ('windows_peer.cpp', '"screens"'),
                           ('mac_peer.mm', '@"screens"')):
            self.assertIn(word, read(os.path.join(CI, name)))

    def test_the_scripts_have_what_the_check_calls(self):
        with on('linux'):
            actions = ' '.join(action for _, actions in sc.scenarios('linux-none') for action in actions)
        called = set(re.findall(r'\bscreenCheck\w+', read(sc.__file__) + actions))
        self.assertGreater(len(called), 4)
        for handler in called:
            self.assertRegex(read(sc.SCRIPT), r'(?m)^(on|function|command) %s\b' % handler)
        for handler in set(re.findall(r'\bwindowCheck\w+', read(sc.SCRIPT) + actions)):
            self.assertRegex(read(wc.SCRIPT), r'(?m)^( +put ")?(on|function|command) %s\b' % handler)

    def test_it_adds_to_a_handler_that_is_there(self):
        self.assertIn('"on " & tMessage & " p1, p2, p3, p4"', read(wc.SCRIPT))
        self.assertIn('"on desktopChanged p1, p2, p3, p4"', read(sc.SCRIPT))
        self.assertIn(',desktopChanged,', read(wc.SCRIPT))

    def test_run_in_the_builds(self):
        for name, times in (('build-linux.yml', 1), ('linux-gtk3.yml', 1), ('build-macos.yml', 1),
                            ('build-windows.yml', 2)):
            workflow = read(os.path.join(WORKFLOWS, name))
            self.assertEqual(len(re.findall(r'python3? tools/ci/screen_check\.py --engine', workflow)), times, name)

    def test_a_mac_whose_screen_can_have_another_size(self):
        # (that of GitHub's Intel Macs cannot, and both checks give it one)
        workflow = read(os.path.join(WORKFLOWS, 'build-macos.yml'))
        for check in ('window_check', 'screen_check'):
            step = workflow[:workflow.index('tools/ci/%s.py --engine' % check)].rsplit('      - name: ', 1)[1]
            self.assertIn("if: ${{ !cancelled() && matrix.arch == 'arm64' }}\n", step, check)

    def test_the_desktop_of_a_mac_stays_as_it_is(self):
        workflow = read(os.path.join(WORKFLOWS, 'build-macos.yml'))
        settled = workflow.index('defaults write com.apple.dock autohide -bool true')
        for check in ('input_check', 'window_check', 'screen_check'):
            self.assertLess(settled, workflow.index('tools/ci/%s.py --engine' % check), check)


if __name__ == '__main__':
    unittest.main()
