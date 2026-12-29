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

"""tools/ci/check_ide_stacks.py's reading and checking of clone patches (a
copy of a control in a binary IDE stack), on made-up patch files and stack
files, and the Android card's "Post Notifications" box: its patches, and
the card, the builder and the Java layer agreeing on its name. No engine
is needed (tools/oxt/ide-stack-patch.sh --check, in the Linux build, checks
the copy's properties with one).

  python3 -m unittest discover -s tools/ci/tests
"""

import contextlib
import io
import os
import re
import sys
import tempfile
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
sys.path.insert(0, CI)

import check_ide_stacks as cis  # noqa: E402

PATCHES = os.path.join(REPO, 'tools', 'oxt', 'ide-stack-patches')
SETTINGS = 'Toolset/palettes/standalone settings/revstandalonesettings.8.rev'
CARD_BOX = 'android-card-post-notifications-1.txt'
CARD_GROUPS = 'android-card-post-notifications-2.txt'
LAN_BOX = 'android-card-local-network.txt'
SCRIPTS = os.path.join(REPO, 'stack-scripts', 'ide', 'Toolset', 'palettes', 'standalone settings',
                       'revstandalonesettings.8.rev.bst', 'scripts')

CLONE = ('file: Toolset/x.rev\n'
         'object: button "A" of card 1\n'
         'clone: B\n'
         'unique-id: 1793989825265\n'
         'property: label\n'
         'to: Bee\n'
         'property: rect\n'
         'to: 1,2,3,4\n')


def read(*path):
    with open(os.path.join(REPO, *path), encoding='utf-8') as f:
        return f.read()


def rect(text):
    return [int(v) for v in text.split(',')]


class ReadClonePatch(unittest.TestCase):
    """read_patch reads a clone patch as the patch tool does, and refuses
    what the patch tool refuses"""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()

    def tearDown(self):
        self.tmp.cleanup()

    def patch(self, text):
        path = os.path.join(self.tmp.name, 'p.txt')
        with open(path, 'w', encoding='utf-8') as f:
            f.write(text)
        return cis.read_patch(path)

    def refused(self, text, says):
        with self.assertRaises(ValueError) as e:
            self.patch(text)
        self.assertIn(says, str(e.exception))

    def test_reads_a_clone_patch(self):
        self.assertEqual(self.patch('# a comment\n\n' + CLONE),
                         ('clone', 'Toolset/x.rev', 'button "A" of card 1', 'B', '1793989825265',
                          [('label', 'Bee'), ('rect', '1,2,3,4')]))
        # no properties: the copy where clone puts it
        self.assertEqual(self.patch(CLONE.split('property:')[0])[5], [])

    def test_the_android_card_patch(self):
        self.assertEqual(cis.read_patch(os.path.join(PATCHES, CARD_BOX)), (
            'clone', SETTINGS,
            'button "AD" of group "permissions" of group "Application Permissions" of group "Android Settings" '
            'of card "Android"',
            'POST_NOTIFICATIONS', '1793989825265',
            [('label', 'Post Notifications'), ('rect', '589,643,728,666')]))

    def test_refusals(self):
        for text, says in (
                (CLONE.replace('unique-id: 1793989825265\n', ''), 'needs file:, object:, clone: and unique-id:'),
                (CLONE.replace('1793989825265', '179398982526'), 'unique-id: (13 digits'),
                (CLONE.replace('1793989825265', '0793989825265'), 'unique-id: (13 digits'),
                (CLONE.replace('file: Toolset/x.rev\n', ''), 'needs file:'),
                (CLONE.replace('clone: B', 'clone: '), 'needs file:, object:, clone:'),
                (CLONE.replace('clone: B', 'clone: "B"'), 'no quote'),
                (CLONE.replace('clone: B', 'clone: A > B'), 'no quote and no " > "'),
                (CLONE.replace('property: label', 'property: name'), 'does not set name'),
                (CLONE.replace('property: label', 'property: Layer'), 'does not set Layer'),
                (CLONE.replace('property: label', 'property: id'), 'does not set id'),
                (CLONE.replace('property: label', 'property: the label'), 'not a property name'),
                (CLONE.replace('property: rect', 'property: label'), 'label is set twice'),
                (CLONE.replace('to: Bee\n', ''), 'the property label of the clone needs to:'),
                (CLONE.replace('property: label\n', ''), 'to: without its property:'),
                (CLONE.replace('to: Bee\n', 'to: Bee\nto: Bea\n'), 'to: without its property:'),
                (CLONE + 'property: width\n', 'the property width of the clone needs to:'),
                (CLONE + 'object: button "C" of card 1\n', 'a clone patch copies one object'),
                (CLONE + 'file: Toolset/y.rev\n', 'a clone patch copies one object'),
                ('file: Toolset/x.rev\nclone: B\nunique-id: 1793989825265\n', 'clone: before object:'),
                ('file: Toolset/x.rev\nobject: button "A" of card 1\nproperty: label\nfrom: a\nto: b\nclone: B\n',
                 'a clone patch is a file of its own'),
                (CLONE + 'from: x\n', 'not a patch line'),
                (CLONE + 'replace:\n|a|\n', 'not a patch line: replace:'),
                (CLONE + 'with:\n|a|\n', 'not a patch line: with:'),
                (CLONE + 'image: x.png\n', 'a patch is a script, a property or an image patch')):
            with self.subTest(says=says, text=text):
                self.refused(text, says)

    def test_other_patches_read_as_before(self):
        self.assertEqual(self.patch('file: Toolset/x.rev\nobject: button "A" of card 1\nproperty: label\n'
                                    'from: a\nto: b\n'),
                         ('property', 'Toolset/x.rev', [('button "A" of card 1', 'label', 'a', 'b')]))
        self.assertEqual(self.patch('file: Toolset/x.rev\nobject: stack\nreplace:\n|on a|\nwith:\n|on b|\n'),
                         ('script', 'Toolset/x.rev', 'stack', b'on a\n', b'on b\n'))

    def test_every_patch_of_the_repository_reads(self):
        kinds = {}
        for name in sorted(os.listdir(PATCHES)):
            if name.endswith('.txt'):
                kind = cis.read_patch(os.path.join(PATCHES, name))[0]
                kinds[kind] = kinds.get(kind, 0) + 1
        self.assertGreaterEqual(kinds.get('clone', 0), 1)
        self.assertGreater(kinds.get('script', 0), 10)
        self.assertGreater(kinds.get('scripts', 0), 10)


class CheckClonePatches(unittest.TestCase):
    """check_patches finds a clone's name and unique id in its stack file's
    bytes, and says which is missing"""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        os.makedirs(os.path.join(self.tmp.name, *cis.PATCH_DIR.split(os.sep)))
        os.makedirs(os.path.join(self.tmp.name, 'ide', 'Toolset'))
        with open(os.path.join(self.tmp.name, cis.PATCH_DIR, 'x-1.txt'), 'w', encoding='utf-8') as f:
            f.write(CLONE)

    def tearDown(self):
        self.tmp.cleanup()

    def check(self, data):
        with open(os.path.join(self.tmp.name, 'ide', 'Toolset', 'x.rev'), 'wb') as f:
            f.write(data)
        failures = []
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            cis.check_patches(self.tmp.name, failures)
        return failures, out.getvalue()

    def test_applied(self):
        failures, out = self.check(b'REVO8100\x00\x01B\x00\x0e1793989825265\x00')
        self.assertEqual(failures, [])
        self.assertIn('ok      x-1.txt: B, the copy of button "A" of card 1, is in ide/Toolset/x.rev', out)

    def test_not_applied(self):
        for data, missing in ((b'REVO8100 B', 'the unique id of B, the copy of button "A" of card 1, is not'),
                              (b'REVO8100 1793989825265', 'the name of B, the copy of button "A" of card 1, is not'),
                              (b'REVO8100', 'the name and the unique id of B, the copy of button "A" of card 1, are not')):
            with self.subTest(missing=missing):
                failures, _ = self.check(data)
                self.assertEqual(len(failures), 1)
                self.assertEqual(failures[0][0], 'ide/Toolset/x.rev')
                self.assertIn('x-1.txt is not applied: ' + missing, failures[0][1])
                self.assertIn('run tools/oxt/ide-stack-patch.sh', failures[0][1])

    def test_a_bad_patch_is_a_failure(self):
        with open(os.path.join(self.tmp.name, cis.PATCH_DIR, 'x-1.txt'), 'w', encoding='utf-8') as f:
            f.write(CLONE.replace('1793989825265', '1'))
        failures, _ = self.check(b'B 1793989825265')
        self.assertEqual(len(failures), 1)
        self.assertIn('unique-id: (13 digits', failures[0][1])


class ScriptPatchOfAClone(unittest.TestCase):
    """A script patch of a copy that a clone patch makes (the Card
    Navigator's "Clone Card", "New Card" with one line changed) leaves the
    replaced text in the copy's source: it may stay once for each such
    patch, and not for a patch of an object that is no copy"""

    SCRIPT = ('file: Toolset/x.rev\nobject: button "%s" of card 1\n'
              'replace:\n|   new card|\nwith:\n|   clone this card|\n')

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        os.makedirs(os.path.join(self.tmp.name, *cis.PATCH_DIR.split(os.sep)))
        os.makedirs(os.path.join(self.tmp.name, 'ide', 'Toolset'))
        with open(os.path.join(self.tmp.name, cis.PATCH_DIR, 'x-1.txt'), 'w', encoding='utf-8') as f:
            f.write(CLONE)

    def tearDown(self):
        self.tmp.cleanup()

    def check(self, target, data):
        with open(os.path.join(self.tmp.name, cis.PATCH_DIR, 'x-2.txt'), 'w', encoding='utf-8') as f:
            f.write(self.SCRIPT % target)
        with open(os.path.join(self.tmp.name, 'ide', 'Toolset', 'x.rev'), 'wb') as f:
            f.write(data)
        failures = []
        with contextlib.redirect_stdout(io.StringIO()):
            cis.check_patches(self.tmp.name, failures)
        return failures

    def test_the_source_keeps_the_text(self):
        # A ("new card") and its copy B ("clone this card")
        self.assertEqual(self.check('B', b'REVO8100 B 1793989825265 '
                                         b'  new card\n   clone this card\n'), [])

    def test_only_once(self):
        failures = self.check('B', b'REVO8100 B 1793989825265 '
                                   b'\n   new card\n   new card\n   clone this card\n')
        self.assertEqual(len(failures), 1)
        self.assertIn('replaced text 2 time(s)', failures[0][1])

    def test_not_for_an_object_that_is_no_copy(self):
        failures = self.check('A', b'REVO8100 B 1793989825265 '
                                   b'  new card\n   clone this card\n')
        self.assertEqual(len(failures), 1)
        self.assertIn('x-2.txt is not applied to button "A" of card 1', failures[0][1])
        self.assertIn('replaced text 1 time(s)', failures[0][1])

    def test_the_copy_must_be_patched(self):
        failures = self.check('B', b'REVO8100 B 1793989825265   new card\n')
        self.assertEqual(len(failures), 1)
        self.assertIn('replacement found 0 time(s)', failures[0][1])


# A script patch file with three pairs: two for one object, one for another
PAIRS = ('file: Toolset/x.rev\n'
         'object: button id 1003 of card id 1002\n'
         'replace:\n|on mouseUp|\n|   put 1 into tA|\nwith:\n|on mouseUp|\n|   local tA|\n|   put 1 into tA|\n'
         'replace:\n|   send go to me|\nwith:\n|   send "go" to me|\n'
         'object: card id 1002\n'
         'replace:\n|   set the style of me to modeless|\nwith:\n|   set the style of me to "modeless"|\n')


class ScriptPatchPairs(unittest.TestCase):
    """A script patch file may hold several replace:/with: pairs, for one
    object or, after another object:, for another object of the same stack
    file: each pair is a patch of its own (<file>, <file> #2, ...), read
    and checked as the patch tool reads and applies them"""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        os.makedirs(os.path.join(self.tmp.name, *cis.PATCH_DIR.split(os.sep)))
        os.makedirs(os.path.join(self.tmp.name, 'ide', 'Toolset'))

    def tearDown(self):
        self.tmp.cleanup()

    def patch(self, text):
        path = os.path.join(self.tmp.name, 'p.txt')
        with open(path, 'w', encoding='utf-8') as f:
            f.write(text)
        return cis.read_patch(path)

    def test_reads_the_pairs(self):
        self.assertEqual(self.patch('# three pairs\n' + PAIRS), ('scripts', 'Toolset/x.rev', [
            ('button id 1003 of card id 1002', b'on mouseUp\n   put 1 into tA\n',
             b'on mouseUp\n   local tA\n   put 1 into tA\n'),
            ('button id 1003 of card id 1002', b'   send go to me\n', b'   send "go" to me\n'),
            ('card id 1002', b'   set the style of me to modeless\n',
             b'   set the style of me to "modeless"\n')]))

    def test_one_pair_reads_as_before(self):
        one = PAIRS.split('replace:\n|   send')[0]
        self.assertEqual(self.patch(one), ('script', 'Toolset/x.rev', 'button id 1003 of card id 1002',
                                           b'on mouseUp\n   put 1 into tA\n',
                                           b'on mouseUp\n   local tA\n   put 1 into tA\n'))

    def test_each_pair_is_a_patch_named_as_the_tool_names_it(self):
        patches = cis.script_patches('strict-x.txt', self.patch(PAIRS))
        self.assertEqual([n for n, _ in patches], ['strict-x.txt', 'strict-x.txt #2', 'strict-x.txt #3'])
        self.assertEqual([p[0] for _, p in patches], ['script'] * 3)
        self.assertEqual(patches[2][1][2], 'card id 1002')

    def test_refusals(self):
        for text, says in (
                (PAIRS.replace('with:\n|on mouseUp|\n|   local tA|', 'replace:\n|on mouseUp|\n|   local tA|'),
                 'replace: again before with:'),
                (PAIRS.replace('replace:\n|   send go to me|\n', ''), 'with: without its replace:'),
                (PAIRS.replace('with:\n|   set the style of me to "modeless"|\n', ''),
                 'needs file:, object:, replace: and with:'),
                (PAIRS.replace('|   send "go" to me|', '|   send go to me|\n|   send "go" to me|'),
                 'the replacement contains the text to replace'),
                (PAIRS + 'file: Toolset/y.rev\n', 'a script patch file patches one stack file'),
                (PAIRS.replace('with:\n|   send "go" to me|\n', 'object: card id 1002\n'),
                 'object: in a replace: without its with:')):
            with self.subTest(says=says):
                with self.assertRaises(ValueError) as e:
                    self.patch(text)
                self.assertIn(says, str(e.exception))

    def check(self, data):
        with open(os.path.join(self.tmp.name, cis.PATCH_DIR, 'strict-x.txt'), 'w', encoding='utf-8') as f:
            f.write(PAIRS)
        with open(os.path.join(self.tmp.name, 'ide', 'Toolset', 'x.rev'), 'wb') as f:
            f.write(data)
        failures = []
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            cis.check_patches(self.tmp.name, failures)
        return failures, out.getvalue()

    def test_every_pair_applied(self):
        failures, out = self.check(b'REVO8100 on mouseUp\n   local tA\n   put 1 into tA\n   send "go" to me\n'
                                   b'end mouseUp\n\x00   set the style of me to "modeless"\n')
        self.assertEqual(failures, [])
        self.assertIn('ok      strict-x.txt: applied to ide/Toolset/x.rev, button id 1003 of card id 1002', out)
        self.assertIn('ok      strict-x.txt #2: applied', out)
        self.assertIn('ok      strict-x.txt #3: applied to ide/Toolset/x.rev, card id 1002', out)

    def test_one_pair_not_applied(self):
        failures, _ = self.check(b'REVO8100 on mouseUp\n   local tA\n   put 1 into tA\n   send go to me\n'
                                 b'end mouseUp\n\x00   set the style of me to "modeless"\n')
        self.assertEqual(len(failures), 1)
        self.assertIn('strict-x.txt #2 is not applied to button id 1003 of card id 1002', failures[0][1])
        self.assertEqual(failures[0][0], 'ide/Toolset/x.rev')


class LaterPatchOfTheSameText(unittest.TestCase):
    """A later patch may change the text that an earlier one wrote (forum,
    bwmilby, December 2026: a call that the strict-compilation patch had
    put in quotes got a new name). The earlier patch is applied then,
    though neither of its texts is in the stack file"""

    PATCH = ('file: Toolset/x.rev\nobject: %s\n'
             'replace:\n%s|   send %s to stack "home"|\nwith:\n%s|   send %s to stack "home"|\n')
    ONE = 'button id 1461 of card id 1402'
    LINE = '|   set the cMem of me to 1|\n'

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        os.makedirs(os.path.join(self.tmp.name, *cis.PATCH_DIR.split(os.sep)))
        os.makedirs(os.path.join(self.tmp.name, 'ide', 'Toolset'))

    def tearDown(self):
        self.tmp.cleanup()

    def patch(self, name, old, new, obj=ONE, line=''):
        with open(os.path.join(self.tmp.name, cis.PATCH_DIR, name), 'w', encoding='utf-8') as f:
            f.write(self.PATCH % (obj, line, old, line, new))

    def check(self, *calls):
        with open(os.path.join(self.tmp.name, 'ide', 'Toolset', 'x.rev'), 'wb') as f:
            f.write(b'REVO7000')
            for call in calls:
                f.write(b'\x00on mouseUp\n   set the cMem of me to 1\n   send %s to stack "home"\nend mouseUp\n'
                        % call.encode())
        failures = []
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            cis.check_patches(self.tmp.name, failures)
        return [text for _, text in failures], out.getvalue()

    def test_a_later_file(self):
        # the later patch finds less of the script than the first one wrote
        self.patch('strict-x.txt', 'hToggle', '"hToggle"', line=self.LINE)
        self.patch('x-names.txt', '"hToggle"', '"revToggle"')
        failures, out = self.check('"revToggle"')
        self.assertEqual(failures, [])
        self.assertIn('ok      strict-x.txt: applied to ide/Toolset/x.rev, %s, and changed again by x-names.txt'
                      % self.ONE, out)
        self.assertIn('ok      x-names.txt: applied to ide/Toolset/x.rev, %s\n' % self.ONE, out)

    def test_two_later_files(self):
        self.patch('a.txt', 'one', 'two')
        self.patch('b.txt', 'two', 'three')
        self.patch('c.txt', 'three', 'four')
        self.assertEqual(self.check('four')[0], [])

    def test_a_later_file_that_puts_it_back(self):
        self.patch('a.txt', 'one', 'two')
        self.patch('b.txt', 'two', 'one')
        self.assertEqual(self.check('one')[0], [])

    def test_a_later_file_that_writes_the_first_ones_text_again(self):
        # two patches write "two", and the script has it once
        self.patch('a.txt', 'one', 'two')
        self.patch('b.txt', 'two', 'three')
        self.patch('c.txt', 'three', 'two')
        self.assertEqual(self.check('two')[0], [])
        failures, _ = self.check('three')
        self.assertEqual([f.split(' ')[0] for f in failures], ['c.txt'])

    def test_only_a_later_one(self):
        # x-2.txt comes before x.txt: "-" is before "."
        self.patch('x.txt', 'hToggle', '"hToggle"')
        self.patch('x-2.txt', '"hToggle"', '"revToggle"')
        failures, _ = self.check('"revToggle"')
        self.assertEqual(len(failures), 1)
        self.assertIn('x.txt is not applied', failures[0])

    def test_the_later_one_must_be_applied(self):
        self.patch('a.txt', 'one', 'two')
        self.patch('b.txt', 'two', 'three')
        for call, missing in (('one', ['a.txt', 'b.txt']), ('two', ['b.txt']), ('five', ['a.txt', 'b.txt'])):
            with self.subTest(call=call):
                failures, _ = self.check(call)
                self.assertEqual([f.split(' ')[0] for f in failures], missing)

    def test_two_objects_with_the_same_script(self):
        # as the two copies of a script editor pane: each change is made twice
        two = 'button id 1462 of card id 1402'
        self.patch('a-1.txt', 'one', 'two')
        self.patch('a-2.txt', 'one', 'two', obj=two)
        self.patch('b-1.txt', 'two', 'three')
        self.patch('b-2.txt', 'two', 'three', obj=two)
        self.assertEqual(self.check('three', 'three')[0], [])
        failures, _ = self.check('one', 'three')
        self.assertEqual([f.split(' ')[0] for f in failures], ['a-1.txt', 'a-2.txt', 'b-1.txt', 'b-2.txt'])


class AndroidCardBox(unittest.TestCase):
    """The Android card's "Post Notifications" box: the patch makes it in
    the group that stores each box under its name, the builder declares
    that name as android.permission.<name>, and it is the permission the
    Java layer asks for; the groups around it grow to hold it"""

    def test_the_stack_has_it(self):
        failures = []
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            cis.check_patches(REPO, failures)
        self.assertEqual(failures, [])
        self.assertIn('ok      %s: POST_NOTIFICATIONS, the copy of button "AD"' % CARD_BOX, out.getvalue())

    def test_it_is_a_permission_box(self):
        _, stack, obj, name, _, props = cis.read_patch(os.path.join(PATCHES, CARD_BOX))
        # a copy of another box of the group "permissions"
        self.assertTrue(obj.startswith('button "AD" of group "permissions" of '), obj)
        # whose mouseUp stores every box by its short name
        group = read(SCRIPTS, 'stack_revStandaloneSettings_group_id_2401.livecodescript')
        self.assertIn('group "permissions" (id 2401)', group)
        for part in ('repeat with i = 1 to the number of buttons of me',
                     'get the short name of button i of me', 'put "true" into tArray[it]',
                     'storeSetting "application permissions", tArray'):
            self.assertIn(part, group)
        # the card sets each box from the stack's settings by its name
        card = read('ide', 'Toolset', 'palettes', 'standalone settings',
                    'revstandalonesettingsandroidbehavior.livecodescript')
        self.assertIn('set the hilite of button i of group "permissions" to '
                      'computeDefault(tSettings["android,application permissions"][it], false)', card)
        # the builder declares every name as android.permission.<name>
        builder = read('ide-support', 'revsaveasandroidstandalone.livecodescript')
        self.assertIn('repeat for each key tPermission in pSettings["android,application permissions"]', builder)
        self.assertIn('"android.permission."&tPermission&quote', builder)
        # the permission the Java layer asks for, and the one the Java
        # layer's probe declares
        java = read('engine', 'src', 'java', 'com', 'runrev', 'android', 'NotificationModule.java')
        self.assertIn('POST_NOTIFICATIONS = "android.permission.%s";' % name, java)
        probe = read('tools', 'ci', 'android-check.livecodescript')
        self.assertIn('tSettings["android,application permissions"]["%s"]' % name, probe)
        self.assertEqual(dict(props)['label'], 'Post Notifications')
        self.assertEqual(stack, SETTINGS)

    def test_the_docs_name_it(self):
        label = dict(cis.read_patch(os.path.join(PATCHES, CARD_BOX))[5])['label']
        guide = read('ide', 'Documentation', 'guides', 'Deploying Your Application.md')
        rows = [line for line in guide.split('\n') if line.startswith('| **')]
        row = [line for line in rows if line.startswith('| **%s**' % label)]
        self.assertEqual(len(row), 1)
        self.assertIn('Android 13 and newer', row[0])
        # a row of the table as wide as the others, after "Ad Support"
        self.assertEqual(len(row[0]), len([r for r in rows if r.startswith('| **Ad Support**')][0]))
        self.assertEqual(rows.index(row[0]), [i for i, r in enumerate(rows) if r.startswith('| **Ad Support**')][0] + 1)
        entry = read('docs', 'dictionary', 'command', 'mobileCreateLocalNotification.lcdoc')
        self.assertIn('Tick "%s" among the\nApplication Permissions of the Android standalone settings' % label, entry)

    def test_it_lines_up_and_its_groups_hold_it(self):
        box = rect(dict(cis.read_patch(os.path.join(PATCHES, CARD_BOX))[5])['rect'])
        # the right-hand column of the permissions, as the Linux fit patch
        # left "Ad Support" (button id 2854), one row below it
        fit = cis.read_patch(os.path.join(PATCHES, 'standalone-settings-fit-linux.txt'))[2]
        ad = rect([to for obj, prop, _, to in fit if obj == 'button id 2854 of card "Android"' and prop == 'rect'][0])
        self.assertEqual((box[0], box[2]), (ad[0], ad[2]))
        self.assertEqual(box[3] - box[1], ad[3] - ad[1])
        self.assertEqual(box[1], ad[1] + 19)
        # each group's bottom edge is the bottom of the lowest box, "Local
        # Network" (below), plus its margins of 4; nothing else of a group
        # moves
        lan = rect(dict(cis.read_patch(os.path.join(PATCHES, LAN_BOX))[5])['rect'])
        self.assertGreater(lan[3], box[3])
        _, stack, groups = cis.read_patch(os.path.join(PATCHES, CARD_GROUPS))
        self.assertEqual(stack, SETTINGS)
        self.assertEqual([g[0].split(' of ')[0] for g in groups],
                         ['group "permissions"', 'group "Application Permissions"', 'group "Android Settings"'])
        inner = lan[3]
        for obj, prop, old, new in groups:
            self.assertEqual(prop, 'rect')
            old, new = rect(old), rect(new)
            # "Android Settings" is also as wide as the window (754), for
            # the "Target" menu (android-card-target-api-5.txt), as one
            # patch holds each property
            if obj.startswith('group "Android Settings"'):
                self.assertEqual((old[2], new[2]), (740, 754))
                old[2] = new[2]
            self.assertEqual(old[:3], new[:3], obj)
            self.assertEqual(new[3], inner + 4, obj)
            self.assertGreater(new[3], old[3], obj)
            inner = new[3]
        # inside the window, which the card makes 700 high
        self.assertLessEqual(inner, 700)
        settings = read('ide', 'Toolset', 'palettes', 'standalone settings', 'revstandalonesettingsbehavior.livecodescript')
        self.assertRegex(settings, r'if tSelectedOpt is "Android" then\s+set the rect of stack "revStandaloneSettings" to .* \+700\)\n')
        # the boxes come first (patches apply in name order)
        self.assertLess(CARD_BOX, CARD_GROUPS)
        self.assertLess(LAN_BOX, CARD_GROUPS)


class LocalNetworkBox(unittest.TestCase):
    """The Android card's "Local Network" box, made as "Post Notifications"
    is: the permission the Java layer asks for, which the builder declares for
    an app that targets API 37 or newer (test_android_builder.py)"""

    def test_the_stack_has_it(self):
        failures = []
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            cis.check_patches(REPO, failures)
        self.assertEqual(failures, [])
        self.assertIn('ok      %s: ACCESS_LOCAL_NETWORK, the copy of button "AD"' % LAN_BOX, out.getvalue())

    def test_it_is_the_permission_the_java_layer_asks_for(self):
        kind, stack, obj, name, unique, props = cis.read_patch(os.path.join(PATCHES, LAN_BOX))
        self.assertEqual((kind, stack), ('clone', SETTINGS))
        # beside "Post Notifications": what the card and the group do with it
        # they do with every box (AndroidCardBox.test_it_is_a_permission_box)
        post = cis.read_patch(os.path.join(PATCHES, CARD_BOX))
        self.assertEqual(obj, post[2])
        self.assertNotEqual(unique, post[4])
        self.assertEqual(dict(props)['label'], 'Local Network')
        java = read('engine', 'src', 'java', 'com', 'runrev', 'android', 'LocalNetwork.java')
        self.assertIn('ACCESS_LOCAL_NETWORK = "android.permission.%s";' % name, java)
        self.assertIn('(Local Network among the Application Permissions of the Android standalone settings)', java)

    def test_it_has_the_next_row_of_the_left_hand_column(self):
        box = rect(dict(cis.read_patch(os.path.join(PATCHES, LAN_BOX))[5])['rect'])
        post = rect(dict(cis.read_patch(os.path.join(PATCHES, CARD_BOX))[5])['rect'])
        # one row (19) below "NFC Tag Reading" (the stack's dump: 418,643,570,666),
        # which is beside "Post Notifications", at the left-hand column's edge
        self.assertEqual((post[1], post[3]), (643, 666))
        self.assertEqual(box[:2], [418, 643 + 19])
        self.assertEqual((box[2] - box[0], box[3] - box[1]), (post[2] - post[0], post[3] - post[1]))
        self.assertLess(box[2], post[0])

    def test_the_documents_name_it(self):
        guide = read('ide', 'Documentation', 'guides', 'Deploying Your Application.md')
        rows = [line for line in guide.split('\n') if line.startswith('| **')]
        at = [i for i, r in enumerate(rows) if r.startswith('| **Local Network**')]
        self.assertEqual(len(at), 1)
        self.assertTrue(rows[at[0] - 1].startswith('| **Post Notifications**'))
        self.assertEqual(len(rows[at[0]]), len(rows[at[0] - 1]))
        self.assertIn('for an application that is made for API 37, and for no other', rows[at[0]])
        for text in guide, read('docs', 'dictionary', 'command', 'androidRequestPermission.lcdoc'):
            self.assertIn('android.permission.ACCESS_LOCAL_NETWORK', text)
        self.assertIn('Tick **Local Network** among the Application Permissions', ' '.join(guide.split()))


if __name__ == '__main__':
    unittest.main()
