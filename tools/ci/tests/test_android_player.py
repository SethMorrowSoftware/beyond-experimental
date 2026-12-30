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

"""The Android Stack Player's build and device check
(tools/android-player/build_android_player.py): what it reads from the IDE's lines,
from aapt2 and from the device, on made-up answers, and that the player's
scripts, the build script and the check agree on the names they share."""

import os
import re
import struct
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
PLAYER = os.path.join(REPO, 'tools', 'android-player')
sys.path.insert(0, PLAYER)

import build_android_player as bp  # noqa: E402


def text(*parts):
    with open(os.path.join(REPO, *parts), encoding='utf-8') as f:
        return f.read()


BADGING = """package: name='org.openxtalk.stackplayer' versionCode='1' versionName='1.0.0'
sdkVersion:'21'
targetSdkVersion:'36'
uses-permission: name='android.permission.INTERNET'
uses-permission: name='org.openxtalk.stackplayer.DYNAMIC_RECEIVER_NOT_EXPORTED_PERMISSION'
application-label:'OXT Stack Player'
"""

FILTER = """      E: activity (line=24)
        A: http://schemas.android.com/apk/res/android:name(0x01010003)="org.openxtalk.stackplayer.mblandroid" (Raw: "x")
          E: intent-filter (line=32)
            E: action (line=33)
              A: http://schemas.android.com/apk/res/android:name(0x01010003)="android.intent.action.MAIN" (Raw: "x")
          E: intent-filter (line=37)
            E: action (line=37)
              A: http://schemas.android.com/apk/res/android:name(0x01010003)="android.intent.action.VIEW" (Raw: "x")
            E: data (line=37)
              A: http://schemas.android.com/apk/res/android:scheme(0x01010027)="content" (Raw: "content")
            E: data (line=37)
              A: http://schemas.android.com/apk/res/android:mimeType(0x01010026)="application/octet-stream" (Raw: "x")
      E: provider (line=40)
"""


class BuildLines(unittest.TestCase):
    def test_a_build_that_worked(self):
        r = bp.build_results(['INFO version 9.7.1 1', 'INFO warnings ', 'BUILD OK /w/OXT-Stack-Player.apk', 'DONE'])
        self.assertEqual(r['ok'], '/w/OXT-Stack-Player.apk')
        self.assertIsNone(r['failed'])
        self.assertTrue(r['done'])
        self.assertEqual(r['info']['version'], '9.7.1 1')

    def test_a_build_that_failed(self):
        r = bp.build_results(['ERROR 219,3,1', 'BUILD FAILED no SDK', 'DONE'])
        self.assertIsNone(r['ok'])
        self.assertEqual(r['failed'], 'no SDK')
        self.assertEqual(r['errors'], ['219,3,1'])

    def test_an_ide_that_stopped(self):
        r = bp.build_results(['INFO version 9.7.1 1'])
        self.assertFalse(r['done'])
        self.assertIsNone(r['ok'])


class Package(unittest.TestCase):
    def test_the_internet_alone(self):
        self.assertEqual(bp.badging_problems(BADGING), [])

    def test_another_permission_is_a_problem(self):
        for more in ('android.permission.CAMERA', 'android.permission.READ_EXTERNAL_STORAGE',
                     'android.permission.READ_CONTACTS'):
            with self.subTest(more):
                problems = bp.badging_problems(BADGING + "uses-permission: name='%s'\n" % more)
                self.assertEqual(len(problems), 1)
                self.assertIn(more, problems[0])

    def test_a_permission_only_below_an_api_is_a_problem_too(self):
        problems = bp.badging_problems(
            BADGING + "uses-permission-sdk-23: name='android.permission.ACCESS_FINE_LOCATION'\n")
        self.assertEqual(len(problems), 1)

    def test_no_internet_is_a_problem(self):
        problems = bp.badging_problems(BADGING.replace("uses-permission: name='android.permission.INTERNET'\n", ''))
        self.assertEqual(len(problems), 1)
        self.assertIn('no permission', problems[0])

    def test_another_name_is_a_problem(self):
        problems = bp.badging_problems(BADGING.replace("name='org.openxtalk.stackplayer' v", "name='com.example' v"))
        self.assertTrue(any('com.example' in x for x in problems))

    def test_the_document_filter(self):
        self.assertEqual(bp.document_filter_problems(FILTER), [])

    def test_no_document_filter_is_a_problem(self):
        for gone in ('android.intent.action.VIEW', '="content"', '="application/octet-stream"'):
            with self.subTest(gone):
                self.assertEqual(len(bp.document_filter_problems(FILTER.replace(gone, '="other"'))), 1)

    def test_a_filter_of_another_component_does_not_count(self):
        # the VIEW action in one filter, the content scheme in the next
        split = FILTER.replace('            E: data (line=37)\n              A: http://schemas.android.com/apk/res/android:scheme',
                               '          E: intent-filter (line=38)\n              A: http://schemas.android.com/apk/res/android:scheme')
        self.assertEqual(len(bp.document_filter_problems(split)), 1)


class DeviceLines(unittest.TestCase):
    LOGCAT = """11-18 22:00:01.000  4242  4260 I revandroid: OXT Stack Player: ready 9.7.1 android
11-18 22:00:01.100  4242  4260 I revandroid: OXT Stack Player: open button at 540,470 scale 2.75 stack 0,0,393,851 screen 0,0,393,851
11-18 22:00:05.000  4242  4260 I revandroid: OXT Stack Player sample: opened in /data/user/0/org.openxtalk.stackplayer/files/Stack Player/PlayerSample
11-18 22:00:05.100  4242  4260 I revandroid: OXT Stack Player: opened Player Sample\r
11-18 22:00:06.000  1000  1000 I other: nothing of the player
"""

    def test_what_the_player_said(self):
        self.assertEqual(bp.said(self.LOGCAT), [
            'ready 9.7.1 android', 'open button at 540,470 scale 2.75 stack 0,0,393,851 screen 0,0,393,851',
            'opened Player Sample'])

    def test_what_the_sample_said(self):
        self.assertEqual(bp.said(self.LOGCAT, bp.SAMPLE_SAYS), [
            'opened in /data/user/0/org.openxtalk.stackplayer/files/Stack Player/PlayerSample'])

    def test_a_node_by_its_text(self):
        xml = ('UI hierchary dumped to: /sdcard/x.xml\n<?xml version="1.0"?><hierarchy rotation="0">'
               '<node text="" bounds="[0,0][1080,2340]"><node text="Downloads" bounds="[0,200][400,300]"/>'
               '<node text="PlayerSample.oxtstack" bounds="[100,600][500,700]"/></node></hierarchy>')
        self.assertEqual(bp.node_centre(xml, 'PlayerSample.oxtstack'), (300, 650))
        self.assertEqual(bp.node_centre(xml, 'Downloads'), (200, 250))
        self.assertIsNone(bp.node_centre(xml, 'Missing.oxtstack'))
        self.assertIsNone(bp.node_centre('ERROR: could not get idle state.', 'Downloads'))

    def test_what_android_refused(self):
        log = ('11-18 22:37:43.100  1234  1250 W UriGrantsManagerService: For security reasons, the system cannot '
               'issue a Uri permission grant to content://x\n'
               '11-18 22:37:43.200  4321  4400 I OXT     : OXT Stack Player: taking content\n'
               '11-18 22:37:43.300  4321  4400 W System.err: java.lang.SecurityException: Permission Denial: reading\n')
        got = bp.refusals(log)
        self.assertEqual(len(got), 2)
        self.assertTrue(got[0].startswith('W UriGrantsManagerService: For security reasons'))
        self.assertTrue(got[1].startswith('W System.err: java.lang.SecurityException'))
        self.assertEqual(bp.refusals('11-18 22:37:43.200  4321  4400 I OXT     : fine\n'), [])

    def test_the_document_android_lent(self):
        dump = ('Granted Uri Permissions:\n'
                '  * UID 10111 holds:\n'
                '    UriPermission{1a2b3c 0 @ content://other.provider/document/9 [user 0]}\n'
                '      targetUserId=0 sourcePkg=other.provider targetPkg=some.other.app\n'
                '  * UID 10174 holds:\n'
                '    UriPermission{4d5e6f 0 @ content://com.android.providers.downloads.documents/document/msf%3A31 [user 0]}\n'
                '      targetUserId=0 sourcePkg=com.android.providers.downloads targetPkg=org.openxtalk.stackplayer\n')
        self.assertEqual(bp.lent_address(dump, bp.IDENTIFIER),
                         'content://com.android.providers.downloads.documents/document/msf%3A31')
        self.assertIsNone(bp.lent_address(dump, 'org.nobody'))
        self.assertIsNone(bp.lent_address('', bp.IDENTIFIER))

    def test_the_documents_address(self):
        self.assertEqual(bp.document_address('PlayerSample.oxtstack'),
                         'content://com.android.externalstorage.documents/document/primary%3ADownload%2FPlayerSample.oxtstack')


class FakeDevice(bp.Device):
    """A device whose dumpsys and uiautomator answers are made up: windows
    is what `dumpsys window` says at each asking (the last one from then
    on), and every tap is kept."""

    def __init__(self, windows, ui):
        self.windows, self.xml, self.taps, self.anr_taps, self.anr_waits = list(windows), ui, [], 0, {}

    def __call__(self, *cmd, timeout=180):
        if cmd[:3] == ('shell', 'dumpsys', 'window'):
            return 0, self.windows.pop(0) if len(self.windows) > 1 else self.windows[0]
        if cmd[:3] == ('shell', 'input', 'tap'):
            self.taps.append((int(cmd[3]), int(cmd[4])))
        return 0, ''

    def ui(self):
        return self.xml


class NotResponding(unittest.TestCase):
    """Another app's "isn't responding" dialog in front of the player is
    answered with Wait; the player's own never is."""

    ANR = '  mCurrentFocus=Window{d8f60a2 u0 Application Not Responding: %s}\n'
    PLAYER = '  mCurrentFocus=Window{1 u0 org.openxtalk.stackplayer/org.openxtalk.stackplayer.Player}\n'
    DIALOG = ('<?xml version="1.0"?><hierarchy><node resource-id="android:id/aerr_close" bounds="[100,900][980,1000]" />'
              '<node resource-id="android:id/aerr_wait" bounds="[100,1000][980,1100]" /></hierarchy>')

    def setUp(self):
        self.sleep, bp.time.sleep = bp.time.sleep, lambda s: None
        self.log, bp.log = bp.log, lambda *a: None

    def tearDown(self):
        bp.time.sleep, bp.log = self.sleep, self.log

    def test_whose_dialog_it_is(self):
        self.assertEqual(bp.other_anr(self.ANR % 'com.android.systemui'), 'com.android.systemui')
        self.assertIsNone(bp.other_anr(self.ANR % bp.IDENTIFIER))
        self.assertIsNone(bp.other_anr(self.PLAYER))
        self.assertIsNone(bp.other_anr(''))

    def test_wait_is_tapped_until_the_dialog_has_gone(self):
        d = FakeDevice([self.ANR % 'com.android.systemui', self.PLAYER], self.DIALOG)
        self.assertEqual(d.clear(), ['com.android.systemui'])
        self.assertEqual(d.taps, [(540, 1050)])

    def test_nothing_is_tapped_with_the_player_in_front(self):
        d = FakeDevice([self.PLAYER], self.DIALOG)
        self.assertEqual(d.clear(), [])
        self.assertEqual(d.taps, [])

    def test_the_players_own_dialog_is_left(self):
        d = FakeDevice([self.ANR % bp.IDENTIFIER], self.DIALOG)
        self.assertEqual(d.clear(), [])
        self.assertEqual(d.taps, [])

    def test_a_dialog_with_no_wait_button_is_not_tapped(self):
        d = FakeDevice([self.ANR % 'com.android.systemui'], '<hierarchy></hierarchy>')
        self.assertEqual(d.clear(), [])
        self.assertEqual(d.taps, [])

    def test_an_app_that_waiting_does_not_help_is_closed(self):
        ui, other = (self.ANR % package for package in ('com.android.systemui', 'com.android.launcher3'))
        d = FakeDevice([ui, self.PLAYER], self.DIALOG)
        d.clear()
        for windows in ([ui, ui, self.PLAYER], [other, self.PLAYER]):
            d.windows = windows
            d.clear()
        self.assertEqual(d.taps, [(540, 1050), (540, 1050), (540, 950), (540, 1050)])

    def test_a_dialog_that_never_goes_ends_the_taps(self):
        d = FakeDevice([self.ANR % 'com.android.systemui'], self.DIALOG)
        for _ in range(10):
            d.clear()
        self.assertEqual(len(d.taps), bp.ANR_TAPS_IN_ALL)

    def test_the_check_looks_before_each_thing_it_does_on_the_screen(self):
        source = text('tools', 'android-player', 'build_android_player.py')
        device = source[source.index('def device(args):'):source.index('def picker(')]
        for before in ("keyboard = d.keyboard()\n        step('start: no keyboard",
                       "problem = card_problem(d.screen(), spot)\n            step('start:",
                       "at = count()\n        d('shell', 'am', 'start', '-a', 'android.intent.action.VIEW', '-d', 'file:",
                       "problem = card_problem(d.screen(), spot)\n                step('back:"):
            at = device.index(before)
            self.assertIn('d.clear()', device[at - 40:at], before)
        self.assertIn('    d.clear()\n    at = count()\n    focus = d.focus()\n', source[source.index('def back('):])


class Playing(FakeDevice):
    """A player with a stack that plays. Another app's dialog comes with the
    first press of Back or not, and that press is lost, or gets there and
    leaves the stack where it is (stays), or neither."""

    def __init__(self, dialog=False, lost=0, stays=False):
        super().__init__([NotResponding.PLAYER], NotResponding.DIALOG)
        self.dialog, self.lost, self.stays = dialog, lost, stays
        self.presses, self.lines = 0, ['opened Player Sample']

    def __call__(self, *cmd, timeout=180):
        if cmd == ('shell', 'input', 'keyevent', '4'):
            self.presses += 1
            if self.dialog and self.presses == 1:
                self.windows = [NotResponding.ANR % 'com.android.systemui', NotResponding.PLAYER]
            if self.presses > self.lost:
                self.lines.append('back')
                if self.presses > 1 or not self.stays:
                    self.lines.append('home from Player Sample')
        return super().__call__(*cmd, timeout=timeout)

    def logcat(self):
        return ''.join('I revandroid: OXT Stack Player: %s\n' % line for line in self.lines)


class Back(unittest.TestCase):
    """The key that brings the library back, on a device whose other apps may
    not respond"""

    def setUp(self):
        # (a clock that goes on when something sleeps)
        self.saved = bp.time.sleep, bp.time.time, bp.log
        self.now, self.logged = 0, []
        bp.time.sleep, bp.time.time, bp.log = self.sleeps, lambda: self.now, lambda line='': self.logged.append(line)

    def tearDown(self):
        bp.time.sleep, bp.time.time, bp.log = self.saved

    def sleeps(self, seconds):
        self.now += seconds

    def back(self, device):
        return bp.back(device, lambda: len(bp.said(device.logcat())), 30)

    def test_the_first_press_is_answered(self):
        device = Playing()
        self.assertEqual(self.back(device), ('home from Player Sample', ['back', 'home from Player Sample'], ''))
        self.assertEqual((device.presses, self.logged), (1, []))

    def test_a_press_that_another_app_s_dialog_took(self):
        device = Playing(dialog=True, lost=1)
        line, lines, _ = self.back(device)
        self.assertEqual((line, lines), ('home from Player Sample', ['back', 'home from Player Sample']))
        self.assertEqual((device.presses, len(device.taps)), (2, 1))
        self.assertIn('Back was pressed again', self.logged[-1])

    def test_a_press_that_is_lost_with_no_dialog_there(self):
        line, _, why = self.back(Playing(lost=1))
        self.assertIsNone(line)
        self.assertIn('no answer to Back in 20 s', why)
        self.assertTrue(why.endswith('a second Back came home'))

    def test_a_player_that_got_the_press_and_stays(self):
        # the first press reached it, so the dialog is no excuse
        line, lines, why = self.back(Playing(dialog=True, stays=True))
        self.assertIsNone(line)
        self.assertEqual(lines, ['back', 'back', 'home from Player Sample'])
        self.assertTrue(why.endswith('a second Back came home'))

    def test_a_stack_that_never_comes_home(self):
        line, lines, why = self.back(Playing(dialog=True, lost=9))
        self.assertEqual((line, lines), (None, []))
        self.assertTrue(why.endswith('a second Back did nothing either'))


def screencap(width, height, colour, header=16, spots=()):
    """A raw screencap of one colour, with the pixels of spots ((x, y,
    colour), ...) another."""
    pixels = bytearray(bytes(colour) + b'\xff') * (width * height)
    for x, y, c in spots:
        at = (y * width + x) * 4
        pixels[at:at + 3] = bytes(c)
    words = struct.pack('<III', width, height, 1) + (struct.pack('<I', 1) if header == 16 else b'')
    return words + bytes(pixels)


class Screen(unittest.TestCase):
    SPOT = (540, 520, 3.0)  # the Open button, at 3 device pixels a point

    def test_the_card_is_on_the_screen(self):
        self.assertEqual(bp.card_problem(screencap(60, 600, bp.CARD_COLOUR), self.SPOT), '')

    def test_both_headers(self):
        for header in (12, 16):
            width, height, pixels = bp.screen_pixels(screencap(4, 3, (1, 2, 3), header))
            self.assertEqual((width, height, len(pixels)), (4, 3, 48))

    def test_a_black_screen_is_not_the_card(self):
        # the player saved unseen: the engine drew nothing
        self.assertIn('#000000', bp.card_problem(screencap(60, 600, (0, 0, 0)), self.SPOT))

    def test_black_is_not_the_card_though_the_card_is_dark(self):
        self.assertTrue(bp.card_problem(screencap(60, 600, (6, 6, 6)), self.SPOT))

    def test_the_stack_that_played_is_not_the_card(self):
        self.assertIn('#1F9E5A', bp.card_problem(screencap(60, 600, (31, 158, 90)), self.SPOT))

    def test_the_margin_is_where_it_looks(self):
        # x = 6 points in, at the button's height: a card there and black
        # everywhere else is the card
        shot = screencap(60, 600, (0, 0, 0), spots=[(18, 520, bp.CARD_COLOUR)])
        self.assertEqual(bp.card_problem(shot, self.SPOT), '')

    def test_a_picture_that_is_no_screencap(self):
        with self.assertRaises(bp.CheckError):
            bp.screen_pixels(b'\x89PNG\r\n')
        with self.assertRaises(bp.CheckError):
            bp.screen_pixels(struct.pack('<III', 4, 3, 1) + b'\0' * 7)

    def test_where_the_open_button_is(self):
        lines = ['ready 9.6.3 android', 'open button at 540,520 scale 2.625 stack 0,0,411,820 screen 0,0,411,820']
        self.assertEqual(bp.open_button_spot(lines), (540, 520, 2.625))
        self.assertIsNone(bp.open_button_spot(['ready']))


class SharedNames(unittest.TestCase):
    """The player's two scripts, its build script and its check are four
    files that must say the same names."""

    def setUp(self):
        self.player = text('tools', 'android-player', 'stack-player.livecodescript')
        self.back = text('tools', 'android-player', 'stack-player-back.livecodescript')
        self.build = text('tools', 'android-player', 'build-player.livecodescript')

    def constant(self, source, name):
        m = re.search(r'^constant %s = "([^"]*)"' % name, source, re.M)
        self.assertIsNotNone(m, name)
        return m.group(1)

    def test_the_stack_name(self):
        names = {self.constant(x, 'kPlayerName') for x in (self.player, self.back, self.build)}
        self.assertEqual(names, {'OXT Stack Player'})

    def test_the_identifier(self):
        self.assertEqual(self.constant(self.build, 'kIdentifier'), bp.IDENTIFIER)

    def test_the_log_prefix(self):
        says = self.constant(self.player, 'kSays')
        self.assertIsNotNone(bp.SAYS.search(says + ' ready'))
        self.assertIn('"OXT Stack Player sample: ', self.build)

    def test_the_sample(self):
        self.assertIn('"%s", "%s"' % (bp.SAMPLE_STACK, bp.SAMPLE), self.build)

    def test_the_document_types_are_what_verify_looks_for(self):
        self.assertIn('application/octet-stream', self.constant(self.build, 'kDocumentTypes'))

    def test_the_app_asks_for_the_internet_alone(self):
        asked = re.findall(r'pSettings\["android,application permissions"\]\["([A-Z_]+)"\]', self.build)
        self.assertEqual(asked, ['INTERNET'])
        self.assertIn('delete variable pSettings["android,application permissions"]', self.build)

    def test_the_back_script_handles_what_the_player_leaves_to_it(self):
        for handler in ('backKey', 'urlWakeUp', 'errorDialog'):
            self.assertRegex(self.back, r'(?m)^on %s\b' % handler)
            self.assertNotRegex(self.player, r'(?m)^on %s\b' % handler)

    def test_the_handlers_the_back_script_and_the_check_name_are_there(self):
        for handler in ('playerCurrent', 'playerSay', 'playerHome', 'playerTakeAddress', 'playerScriptError',
                        'playerMake'):
            self.assertRegex(self.player, r'(?m)^(command|function) %s\b' % handler)
        for line in ('"ready"', '"library"', '"open button at"', '"opened"', '"home from"', '"imported"',
                     '"problem"', '"chose nothing"', '"taking"'):
            self.assertIn('playerSay ' + line, self.player)

    def test_the_log_never_has_an_address(self):
        # what is taken in is said by its kind, never by its address
        self.assertIn('playerSay "taking" && playerAddressKind(pAddress)', self.player)
        self.assertNotRegex(self.player, r'playerSay[^\n]*&& pAddress')

    def test_the_card_colour_is_what_the_check_looks_for(self):
        self.assertEqual(self.constant(self.player, 'kBackground'), '#%02X%02X%02X' % bp.CARD_COLOUR)
        self.assertIn('set the backgroundColor of this card of stack kPlayerName to kBackground', self.player)
        # never the stack's: a stack that plays falls back on it for its colours
        self.assertNotRegex(self.player, r'set the (background|foreground|hilite)Color of stack kPlayerName')

    def test_the_player_is_saved_seen(self):
        # Android draws nothing of a stack saved invisible
        make = self.build[self.build.index('private command makePlayer'):self.build.index('end makePlayer')]
        self.assertIn('create invisible stack kPlayerName', make)
        self.assertTrue(make.rstrip().endswith('set the visible of stack kPlayerName to true'), make[-200:])

    def test_the_workflow_runs_each_step(self):
        workflow = text('.github', 'workflows', 'android-player.yml')
        for command in ('library', 'build', 'verify', 'device'):
            self.assertIn('build_android_player.py %s ' % command, workflow)


if __name__ == '__main__':
    unittest.main()
