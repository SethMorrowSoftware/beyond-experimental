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

"""tools/oxt/legacy_todo.py, which writes LEGACY-TODO.md: the notes of the
inherited code, each quoted as code, as it is in the source (so that a
note's "LiveCode builder" is a quote and not the docs' own words, and its
HTML or Markdown is not read as such); the search the file's
introduction shows is the search the script runs; and OXT-Beyond's own
website, workflows and comments on the Mac's menu bar hack are not
taken for legacy notes.

  python3 -m unittest discover -s tools/ci/tests
"""

import importlib.util
import os
import re
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
TOOL = os.path.join(REPO, 'tools', 'oxt', 'legacy_todo.py')

spec = importlib.util.spec_from_file_location('legacy_todo', TOOL)
lt = importlib.util.module_from_spec(spec)
spec.loader.exec_module(lt)


def unfence(p_span):
    """The text a CommonMark code span shows: the fence taken off, and one
    space from each end when both ends have one."""
    m = re.fullmatch(r'(`+)(.*?)\1', p_span, re.S)
    assert m, p_span
    text = m.group(2)
    if len(text) > 1 and text.startswith(' ') and text.endswith(' ') and text.strip(' '):
        text = text[1:-1]
    assert '`' * len(m.group(1)) not in text, p_span
    return text


class CodeSpanTest(unittest.TestCase):

    def test_a_note_is_quoted_as_it_is(self):
        for text in ('FIXME this should use proper LiveCode builder syntax for string',
                     '<pre class="code"><code>put x</code>',
                     'TODO: a | b, *not emphasis*, [not a link](x)',
                     'HACK `quoted` once',
                     'TODO ``two`` and `one`',
                     '`TODO` at both ends `',
                     'x'):
            span = lt.code_span(text)
            self.assertEqual(unfence(span), text, span)

    def test_the_fence_is_longer_than_any_backticks_in_the_note(self):
        self.assertEqual(lt.code_span('a ``b`` c'), '```a ``b`` c```')
        self.assertEqual(lt.code_span('`a`'), '`` `a` ``')
        self.assertEqual(lt.code_span('plain'), '`plain`')

    def test_an_empty_note_is_empty(self):
        self.assertEqual(lt.code_span(''), '')


class RenderTest(unittest.TestCase):

    def test_each_note_is_linked_to_its_line_and_quoted_as_code(self):
        notes = {'FIXME': [('tests/_testrunner.lcb', 69,
                            'FIXME this should use proper LiveCode builder syntax for string')],
                 'HACK': [('engine/src/a b.cpp', 7, 'hack | here')],
                 'TODO': []}
        text = lt.render(notes)
        self.assertIn('- [tests/_testrunner.lcb:69](tests/_testrunner.lcb#L69) '
                      '`FIXME this should use proper LiveCode builder syntax for string`\n', text)
        # no table is near, so a bar is left as it is; a space in a path
        # is escaped in the link only
        self.assertIn('- [engine/src/a b.cpp:7](engine/src/a%20b.cpp#L7) `hack | here`\n', text)


class SearchTest(unittest.TestCase):

    def test_the_introduction_shows_the_search_the_script_runs(self):
        command = re.search(r"```sh\n(.*?)\n```", lt.INTRO, re.S).group(1)
        shown = re.findall(r"'(:![^']+)'", command)
        self.assertEqual(shown, [p for p in lt.PATHSPEC if p.startswith(':!')])
        self.assertEqual(lt.PATHSPEC[0], '.')

    def test_oxt_beyonds_own_website_and_workflows_are_left_out(self):
        for own in (':!tools/ci', ':!tools/oxt', ':!tools/pages', ':!.github'):
            self.assertIn(own, lt.PATHSPEC)

    def test_the_menu_bar_hack_is_a_name_not_a_note(self):
        self.assertFalse(lt.is_note('HACK', 'engine/src/stackredraw.cpp',
                                    '    //   LiveCode): on a Mac, with the menu bar hack (a stack whose menubar'))
        self.assertFalse(lt.is_note('HACK', 'engine/src/stackredraw.cpp',
                                    '    //   and a Mac stack without the hack) the two are the same rect.'))
        # a real note in the same file, or the same words elsewhere, is one
        self.assertTrue(lt.is_note('HACK', 'engine/src/stackredraw.cpp', '// HACK: redraw it all'))
        self.assertTrue(lt.is_note('HACK', 'engine/src/font.cpp',
                                   '// This is a really ugly hack to get LTR/RTL overrides working'))

    def test_the_older_exclusions_still_hold(self):
        self.assertFalse(lt.is_note('TODO', 'ide/x.livecodescript', 'set the icon to "lc-todo-list"'))
        self.assertFalse(lt.is_note('TODO', 'extensions/libraries/timezone/tz/zic.c', 'char *todo;'))
        self.assertTrue(lt.is_note('TODO', 'engine/src/x.cpp', '// TODO: free it'))


if __name__ == '__main__':
    unittest.main()
