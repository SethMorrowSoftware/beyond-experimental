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

"""tools/ci/drag_drop_check.py: how it judges what the two programs wrote,
and that the workflow runs it.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.dirname(HERE))

import drag_drop_check as ddc  # noqa: E402

CLIPBOARD = 'CLIPBOARD Copied before'
TEXT = ['DROP Takes', 'PART Takes text Plain words, caf\u00e9', 'PART Takes html <p>Plain words, caf&eacute;</p>', CLIPBOARD]
FILES = ['DROP Takes', 'PART Takes files /etc/hostname|/etc/hosts', CLIPBOARD]


def failed(results):
    return [what for ok, what, _ in results if not ok]


class JudgeTest(unittest.TestCase):
    def test_what_arrives_passes(self):
        self.assertEqual(failed(ddc.taken_verdict('x', 'Text', ['START Text', 'END Text copy'], TEXT)), [])
        self.assertEqual(failed(ddc.taken_verdict('x', 'Files', ['END Files copy'], FILES)), [])

    def test_a_drop_without_its_data_fails(self):
        # What the releases to 0.2.9 did to another program: dragDrop came,
        # and dragData was empty
        for lines in (['DROP Takes'], ['DROP Takes', 'PART Takes text '], ['DROP Takes', 'PART Takes text caf']):
            self.assertEqual(failed(ddc.taken_verdict('x', 'Text', ['END Text copy'], lines + [CLIPBOARD])),
                             ['x: with the data'])
        self.assertEqual(failed(ddc.taken_verdict('x', 'Files', ['END Files copy'], [FILES[0], CLIPBOARD])),
                         ['x: with the data'])

    def test_files_are_their_paths_and_nothing_else(self):
        # What the releases to 0.2.9 gave
        for thing, files in (('Files', '/etc/hostname|file:///etc/hosts|'), ('File', '/etc/hostname|')):
            self.assertEqual(failed(ddc.taken_verdict('x', thing, ['END %s copy' % thing],
                                                      ['DROP Takes', 'PART Takes files ' + files, CLIPBOARD])),
                             ['x: with the data'])
        self.assertEqual(failed(ddc.taken_verdict('x', 'File', ['END File copy'],
                                                  ['DROP Takes', 'PART Takes files /etc/hostname', CLIPBOARD])), [])

    def test_the_clipboard_is_as_it_was(self):
        # The releases to 0.2.9 gave another program what was being dragged
        for lines in ([], ['CLIPBOARD '], ['CLIPBOARD Plain words, caf\u00e9']):
            self.assertEqual(failed(ddc.taken_verdict('x', 'Text', ['END Text copy'], TEXT[:-1] + lines)),
                             ['x: and the clipboard is as it was'])

    def test_no_drop_fails(self):
        self.assertEqual(failed(ddc.taken_verdict('x', 'Text', ['END Text copy'], [])),
                         ['x: the place got dragDrop', 'x: with the data', 'x: and the clipboard is as it was'])

    def test_a_drag_that_does_not_end_fails(self):
        for ends in ([], ['END Text none'], ['END Styled copy'], ['END Text copy', 'END Text copy']):
            self.assertEqual(failed(ddc.taken_verdict('x', 'Text', ends, TEXT)), ['x: the drag ended as a copy'])

    def test_the_place_knows_what_a_drop_comes_from(self):
        inside, outside = ['DROP Takes', 'BETWEEN Text Takes'], ['DROP Takes', 'BETWEEN - Takes']
        self.assertEqual(failed(ddc.between_verdict('x', 'Text', inside, False)), [])
        self.assertEqual(failed(ddc.between_verdict('x', 'Text', outside, True)), [])
        for lines, other in ((inside, True), (outside, False), ([], False), (['BETWEEN Text -'], False)):
            self.assertEqual(failed(ddc.between_verdict('x', 'Text', lines, other)), ['x: and what it came from'])

    def test_a_drag_leaves_the_place_that_it_is_let_go_over(self):
        # (up to 0.2.9 it did not)
        there = ['ENTER Takes', 'LEAVE Takes', 'ENTER Refuses']
        for lines in (there + ['END Text none', 'LEAVE Refuses'], there + ['LEAVE Refuses', 'END Text none']):
            self.assertEqual(failed(ddc.refused_verdict('x', 'Text', lines)), [])
        self.assertEqual(failed(ddc.refused_verdict('x', 'Text', there + ['END Text none'])),
                         ['x: the drag left the last place'])

    def test_a_handler_in_the_middle_of_a_drag(self):
        def verdict(lines, exit_code, left='-|b'):
            return ddc.scripted_verdict('dragDrop', 'delete field "one"', left, lines, exit_code)[0]
        self.assertTrue(verdict(['READY', 'DONE', 'LEFT -|b'], 0)[0])
        self.assertTrue(verdict(['READY', 'DONE', 'LEFT a|b'], 0, None)[0])
        for lines, exit_code, detail in ((['READY', 'LEFT -|b'], 0, 'did not do it'),
                                         (['READY', 'DONE'], None, 'stopped answering'),
                                         (['READY', 'DONE'], -11, 'exit code -11'),
                                         (['READY', 'DONE'], 0, 'exit code 0'),
                                         (['READY', 'DONE', 'LEFT a|b'], 0, "['a|b']")):
            ok, what, got = verdict(lines, exit_code)
            self.assertFalse(ok)
            self.assertIn(detail, got)
            self.assertEqual(what, 'dragDrop does "delete field "one"": the program runs on')

    def test_what_nothing_takes(self):
        self.assertEqual(failed(ddc.refused_verdict('x', 'Text', ['END Text none'])), [])
        self.assertEqual(failed(ddc.refused_verdict('x', 'Text', [])), ['x: the drag ended with no action'])
        self.assertEqual(failed(ddc.refused_verdict('x', 'Text', ['DROP Refuses', 'END Text copy'])),
                         ['x: no dragDrop', 'x: the drag ended with no action'])


class ScriptTest(unittest.TestCase):
    """The names and places that the check has in common with its stack."""

    def test_the_stack_has_the_things_and_places(self):
        with open(ddc.SCRIPT, encoding='utf-8') as f:
            script = f.read()
        for name in list(ddc.THINGS) + list(ddc.PLACES):
            self.assertRegex(script, r'"%s"' % name)
        self.assertEqual(sorted(ddc.THINGS), sorted(list(ddc.PARTS) + list(ddc.FILES)))
        for line in ('READY', 'ENTER', 'LEAVE', 'DROP', 'PART', 'CLIPBOARD', 'BETWEEN', 'END'):
            self.assertRegex(script, r'"%s[" ]' % line)
        for name in re.findall(r'\$(OXT_\w+)', script):
            self.assertIn(name, ('OXT_DND_LOG', 'OXT_DND_AT', 'OXT_DND_COPIES'))

    def test_the_other_stack_has_the_messages(self):
        with open(ddc.SCRIPTS, encoding='utf-8') as f:
            script = f.read()
        for _, _, message, _, _ in ddc.SCRIPTED:
            self.assertRegex(script, r'(?m)^on %s\n(   .*\n)*?   +doIt "%s"\n' % (message, message))
        for line in ('READY', 'DONE', 'LEFT'):
            self.assertRegex(script, r'logLine "%s"' % line)
        for name in re.findall(r'\$(OXT_\w+)', script):
            self.assertIn(name, ('OXT_DRAG_LOG', 'OXT_DRAG_ON', 'OXT_DRAG_DO'))


class WorkflowTest(unittest.TestCase):
    def test_workflow_runs_the_check(self):
        with open(os.path.join(ROOT, '.github/workflows/build-linux.yml'), encoding='utf-8') as f:
            self.assertTrue('tools/ci/drag_drop_check.py' in f.read())


if __name__ == '__main__':
    unittest.main()
