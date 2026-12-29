#!/usr/bin/env python3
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

"""Tests for the drawing diff on paper (tools/ci/drawing_diff_printer.py): the
pages of a printer of Windows, compared.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import shutil
import sys
import tempfile
import unittest
from unittest import mock

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, CI)
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import drawing_diff  # noqa: E402
import drawing_diff_printer  # noqa: E402
from printed_pdf import box, printed_pdf, text  # noqa: E402

CASES = drawing_diff.MIN_CASES


class Work(unittest.TestCase):
    def setUp(self):
        self.work = tempfile.mkdtemp(prefix='oxt-printed-cards-test-')
        self.runs = 0

    def tearDown(self):
        shutil.rmtree(self.work, ignore_errors=True)

    def run_of(self, page=None, ideal=None, cases=CASES, log=None, **more):
        """A folder as an engine and the printer leave it: a page for each card in
        each of the two files, with another one for case-004."""
        self.runs += 1
        folder = os.path.join(self.work, 'run%d' % self.runs)
        for job, other in zip(drawing_diff_printer.PRINTED, (page, ideal)):
            pages = [(612, 792, text(72, 90, 12, 'case %d' % i)) for i in range(cases)]
            if other is not None:
                pages[4] = (612, 792, other)
            part = os.path.join(folder, job)
            os.makedirs(part)
            with open(os.path.join(part, job + '.pdf'), 'wb') as f:
                f.write(printed_pdf(pages, **more))
            lines = ['PAGE %d case-%03d' % (i + 1, i) for i in range(cases)]
            lines = ['INFO platform=Win32'] + lines + ['DONE %d 0' % cases]
            with open(os.path.join(part, 'log.txt'), 'w', encoding='utf-8') as f:
                f.write('\n'.join(lines if log is None else log) + '\n')
        return folder

    def write(self, *lines):
        """A --changed file."""
        path = os.path.join(self.work, 'changed.txt')
        with open(path, 'w', encoding='utf-8') as f:
            f.write('\n'.join(lines) + '\n')
        return path


class Pages(Work):
    """What is read of a file, and what of it is a difference."""

    TWO = [(612, 792, box(10, 20, 30, 40) + text(72, 90, 12, 'one')), (612, 792, text(72, 90, 12, 'two'))]

    def compare(self, old, new, *changed):
        return drawing_diff_printer.compare(drawing_diff_printer.read_printed(old), drawing_diff_printer.read_printed(new),
                                            changed)

    def test_the_pages_are_in_their_order(self):
        pages = drawing_diff_printer.printed_pages(printed_pdf(self.TWO))
        self.assertEqual([b'<%s>' % x.encode('utf-16-be').hex().upper().encode() in page[1]
                          for page, x in zip(pages, ('one', 'two'))], [True, True])

    def test_two_runs_alike_are_the_same(self):
        self.assertEqual(self.compare(self.run_of(), self.run_of(made='20270101000000Z', title='Another')), [])

    def test_what_a_page_calls_its_fonts_is_no_difference(self):
        # Their numbers follow the order in which the cards before used them
        def pages(first, second, **high):
            drawn = [(612, 792, text(9, 9, 9, 'a', first) + text(9, 30, 9, 'b', second))]
            return drawing_diff_printer.printed_pages(printed_pdf(drawn, fonts=[high]))
        one = pages('F1', 'F2', F1=700, F2=900)
        self.assertEqual(one, pages('F2', 'F1', F1=900, F2=700))
        self.assertNotEqual(one, pages('F2', 'F1', F1=700, F2=900))

    def test_a_letter_a_shape_and_the_paper_are_differences(self):
        plain = text(72, 90, 12, 'case 4')
        for page in (text(72, 90, 12.1, 'case 4'), text(72.1, 90, 12, 'case 4'), text(72, 90, 12, 'case 5'),
                     text(72, 90, 12, 'case 4', colour='1 0 0'), plain + box(1, 2, 3, 4)):
            found = self.compare(self.run_of(), self.run_of(page))
            self.assertEqual([x[:2] for x in found], [('page', 'printed/case-004')])
            self.assertRegex(found[0][2], '^`.*` was, `.*` is$')
        found = self.compare(self.run_of(), self.run_of(ideal=text(72, 90, 11, 'case 4')))
        self.assertEqual([x[:2] for x in found], [('page', 'printed-ideal/case-004')])
        old = drawing_diff_printer.read_printed(self.run_of())
        says, drawing = old['printed/case-001']
        new = dict(old, **{'printed/case-001': (says.replace(b'612', b'595'), drawing)})
        self.assertEqual([x[:2] for x in drawing_diff_printer.compare(old, new)], [('page', 'printed/case-001')])

    def test_one_cause_does_not_hide_the_others(self):
        old = self.run_of(box(1, 2, 3, 4) + box(5, 2, 3, 4) + box(9, 2, 3, 4) + text(72, 90, 12, 'case 4'))
        new = self.run_of(box(1, 2, 3, 5) + box(5, 2, 3, 5) + text(72, 90, 12, 'case 4'))
        (kind, page, says), = self.compare(old, new)
        self.assertEqual((kind, page), ('page', 'printed/case-004'))
        # the second box differs as the first one does, and the third is of another kind
        self.assertIn(', and 3 shapes and pictures of the page differ; `', says)
        self.assertEqual(says.count('` was, `'), 2)
        self.assertTrue(says.endswith('`None` is'), says)

    def test_text_may_differ_where_it_was_changed_and_nothing_else(self):
        old = self.run_of(box(1, 2, 3, 4) + text(72, 90, 11, 'case 4'))
        larger = self.run_of(box(1, 2, 3, 4) + text(72, 90, 12, 'case 4'))
        entry = ('printed/case-00[45]', 'its size')
        self.assertEqual(self.compare(old, larger, entry), [('changed page', 'printed/case-004', 'its size')])
        # an entry for the card's PDF, or for its page in the other file, is none for this one
        for other in ('case-004', 'printed-ideal/case-004'):
            self.assertEqual(self.compare(old, larger, (other, 'x'))[0][0], 'page')
        for page in (text(72, 90, 12, 'case 4'), box(1, 2, 3, 5) + text(72, 90, 12, 'case 4'),
                     box(1, 2, 3, 4, '0 0 1') + text(72, 90, 12, 'case 4')):
            self.assertEqual(self.compare(old, self.run_of(page), entry)[0][0], 'page')

    def test_the_colour_behind_text_may_be_as_large_as_the_text(self):
        # Windows' printer draws it so, and the rectangle of a graphic with other words
        def behind(width, height, colour='1 .86 .47', left=72):
            right, bottom = left + width, 90 + height
            return ('%s rg %g 90 m %g 90 l %g %d l %g %d l h f\n' % (colour, left, right, right, bottom, left, bottom)).encode()
        old = self.run_of(behind(60, 20) + box(1, 2, 3, 4) + text(72, 90, 12, 'case 4'))
        smaller = self.run_of(behind(53, 18) + box(1, 2, 3, 4) + text(72, 90, 11, 'case 4'))
        entries = ('printed/*', 'its size'), ('behind-text/printed/case-004', 'as large as the text')
        found = self.compare(old, smaller, *entries)
        self.assertEqual(found, [('changed colour', 'printed/case-004', 'as large as the text')])
        self.assertEqual(drawing_diff_printer.failing(found), [])
        for some in entries[:1], entries[1:]:
            self.assertEqual(self.compare(old, smaller, *some)[0][0], 'page')
        # where the text alone differs the entry is not needed
        self.assertEqual(self.compare(old, self.run_of(behind(60, 20) + box(1, 2, 3, 4) + text(72, 90, 11, 'case 4')),
                                      *entries)[0][0], 'changed page')
        # it begins where the text does, which can be between two points
        found = self.compare(old, self.run_of(behind(60, 18, left=73.2) + box(1, 2, 3, 4) + text(72.9, 90, 11, 'case 4')),
                             *entries)
        self.assertEqual(found, [('changed colour', 'printed/case-004', 'as large as the text')])
        for page in (behind(53, 18, '0 0 1') + box(1, 2, 3, 4), box(1, 2, 3, 4) + behind(53, 18), box(1, 2, 3, 4),
                     behind(53, 18) + box(1, 2, 3, 5), behind(62, 18) + box(1, 2, 3, 4), behind(53, 21) + box(1, 2, 3, 4),
                     behind(53, 18, left=71.5) + box(1, 2, 3, 4), behind(53, 18, left=73.6) + box(1, 2, 3, 4)):
            self.assertEqual(self.compare(old, self.run_of(page + text(72, 90, 11, 'case 4')), *entries)[0][0], 'page')

    def test_a_page_says_what_else_differs_where_its_text_may(self):
        old = self.run_of(text(72, 90, 11, 'case 4') + box(1, 2, 3, 4) + box(5, 6, 7, 8))
        new = self.run_of(text(72, 90, 12, 'case 4') + box(1, 2, 3, 4) + box(5, 6, 7, 9))
        found = self.compare(old, new, ('printed/*', 'its size'))
        self.assertEqual([x[:2] for x in found], [('page', 'printed/case-004')])
        self.assertIn('[9.333333, 10.666667]', found[0][2])
        self.assertIn('[9.333333, 12.0]', found[0][2])

    # The line of a border as the engine has it drawn: how it is set, its corners and its end
    LINE = '0.000000 RG\n0 J\n%d j\n%s M\n1.333 w\n%s\n%s\nQ\n'
    CORNERS = '508.670013 110.000000 m\n508.670013 200.000000 l\n20.670000 200.000000 l\n20.670000 110.000000 l\nh'

    def line(self, limit, path=CORNERS, join=0, how='S'):
        return (('q\n' + self.LINE) % (join, limit, path, how)).encode() + text(72, 90, 12, 'case 4')

    def test_how_far_a_corner_may_reach_counts_where_it_does(self):
        def alike(one, other):
            return self.compare(self.run_of(one), self.run_of(other)) == []
        self.assertTrue(alike(self.line('10.000000'), self.line('2.000000')))
        self.assertTrue(alike(self.line('10.000000', how='s'), self.line('1.500000', how='s')))
        # a right angle is cut off below the root of 2, and a sharper one before
        self.assertFalse(alike(self.line('10.000000'), self.line('1.400000')))
        sharp = '0 0 m\n100 10 l\n0 20 l'
        self.assertFalse(alike(self.line('11.000000', sharp), self.line('10.000000', sharp)))
        self.assertTrue(alike(self.line('11.000000', sharp), self.line('10.100000', sharp)))
        # the corner where the line ends is one if it is closed there
        corner = '100 10 m\n0 20 l\n0 0 l'
        self.assertTrue(alike(self.line('11.000000', corner), self.line('10.000000', corner)))
        for path, how in ((corner + '\nh', 'S'), (corner + '\n100 10 l\nh', 'S'), (corner, 's')):
            self.assertFalse(alike(self.line('11.000000', path, how=how), self.line('10.000000', path, how=how)))
        # one that is round or cut off anyway does not reach anywhere
        self.assertTrue(alike(self.line('11.000000', sharp, join=1), self.line('10.000000', sharp, join=1)))
        # and nobody knows it of a curve
        curve = '0 0 m\n10 0 20 10 20 20 c'
        self.assertFalse(alike(self.line('11.000000', curve), self.line('10.000000', curve)))

    def test_a_miter_limit_holds_until_there_is_another(self):
        def without(drawing):
            return drawing_diff_printer.without_idle_limits(drawing)
        sharp, flat = b' 0 0 m 100 10 l 0 20 l S', b' 0 0 m 100 0 l 100 9 l S'
        self.assertEqual(without(b'2 M 1 w' + flat), b' 1 w' + flat)
        self.assertEqual(without(b'1 w 2 M' + flat + sharp), b'1 w 2 M' + flat + sharp)
        self.assertEqual(without(b'2 M q 3 M' + flat + b' Q' + sharp), b'2 M q' + flat + b' Q' + sharp)
        self.assertEqual(without(b'q 2 M Q' + sharp), b'q Q' + sharp)
        self.assertEqual(without(b'2 M 0 0 9 9 re f'), b' 0 0 9 9 re f')
        words = text(72, 90, 12, 'words') + box(1, 2, 3, 4)
        self.assertEqual(without(words), words)

    def test_a_limit_beyond_what_is_filled_shows_nothing(self):
        def sides(left, top, right, bottom):
            return b' %g %g m %g %g l %g %g l %g %g l h' % (left, top, right, top, right, bottom, left, bottom)

        def page(limit, what, around=b' .75 0 0 -.75 0 792 cm'):
            return around + b' q' + limit + b' W* n 1 .86 .86 rg' + what + b' Q' + sides(1, 2, 3, 4) + b' f'
        line, under, a_dot_more = sides(60, 264, 900, 286.72), sides(109.28, 264, 642.72, 286.72), sides(109.28, 264, 642.72, 286.88)
        fill = line + b' f'

        def alike(old, new):
            found = {self.compare(self.run_of(old, old), self.run_of(new, new)) == [],
                     self.compare(self.run_of(new, new), self.run_of(old, old)) == []}
            self.assertEqual(len(found), 1)
            return found.pop()
        self.assertTrue(alike(page(under, fill), page(a_dot_more, fill)))
        self.assertTrue(alike(page(under, line + b' f*'), page(a_dot_more, line + b' f*')))
        # as large as all that is filled within it
        lower = sides(200, 280, 300, 290) + b' f'
        self.assertFalse(alike(page(under, fill + lower), page(a_dot_more, fill + lower)))
        self.assertTrue(alike(page(sides(109.28, 264, 642.72, 290), fill + lower), page(sides(109.28, 264, 642.72, 299), fill + lower)))
        # where it hides or shows something of the box, or of anything else, it is one
        self.assertFalse(alike(page(under, fill), page(sides(109.28, 264, 642.72, 286.56), fill)))
        self.assertFalse(alike(page(under, fill), page(sides(109.44, 264, 642.72, 286.72), fill)))
        self.assertFalse(alike(page(under, fill), page(under, sides(60, 264, 900, 286.88) + b' f')))
        for other in (line + b' S', fill + line + b' S', fill + b' ' + text(72, 90, 12, 'words'), b' q 2 0 0 2 0 0 cm' + fill + b' Q',
                      b' 60 264 840 22.72 re f'):
            self.assertFalse(alike(page(under, other), page(a_dot_more, other)), other)
        # and what is not limited by it any more says nothing of it
        for drawing in (page(under, b''), under + b' W n', sides(1, 2, 3, 4) + b' f', b' q' + line + b' 5 5 l W n' + fill + b' Q'):
            self.assertEqual(drawing_diff_printer.without_idle_edges(drawing), drawing)

    def test_what_is_drawn_may_differ_where_it_was_changed(self):
        # the engine draws lines and shapes another way, on the pages that are named
        old = self.run_of(box(1, 2, 3, 4) + text(72, 90, 11, 'case 4'))
        entries = ('printed/*', 'its size'), ('drawn/printed/case-004', 'a line has its ends')
        for page in (box(1, 2, 3, 5) + text(72, 90, 12, 'case 4'), text(72, 90, 11, 'case 4')):
            found = self.compare(old, self.run_of(page), *entries)
            self.assertEqual(found, [('changed drawing', 'printed/case-004', 'a line has its ends')])
            self.assertEqual(drawing_diff_printer.failing(found), [])
            for some in entries[:1], entries[1:]:
                self.assertEqual(self.compare(old, self.run_of(page), *some)[0][0], 'page')
        # where the text alone differs the entry is not needed
        self.assertEqual(self.compare(old, self.run_of(box(1, 2, 3, 4) + text(72, 90, 12, 'case 4')), *entries)[0][0],
                         'changed page')
        # and what the page says of itself is none of it
        old = drawing_diff_printer.read_printed(old)
        says, drawing = old['printed/case-004']
        new = dict(old, **{'printed/case-004': (says.replace(b'612', b'595'), box(1, 2, 3, 5) + drawing)})
        self.assertEqual(drawing_diff_printer.compare(old, new, entries)[0][0], 'page')

    def test_what_a_page_paints_but_for_its_text(self):
        def painted(drawing):
            return drawing_diff_printer.painted(drawing)
        shape, words = box(1, 2, 3, 4), text(72, 90, 12, 'words')
        self.assertEqual(painted(words), [])
        self.assertEqual(len(painted(shape)), 1)
        self.assertEqual(painted(words + shape), painted(shape + text(9, 9, 9, 'x')))
        # what is set outside of what draws counts too, and only while it is set
        self.assertNotEqual(painted(shape), painted(b'2 0 0 2 0 0 cm ' + shape))
        self.assertEqual(painted(shape), painted(b'q 2 0 0 2 0 0 cm 5 w Q ' + shape))
        self.assertNotEqual(painted(shape), painted(b'0 0 9 9 re W n ' + shape))
        self.assertNotEqual(painted(shape), painted(b'/a gs ' + shape))
        self.assertNotEqual(painted(b'1 w 0 0 m 9 9 l S'), painted(b'2 w 0 0 m 9 9 l S'))
        self.assertNotEqual(painted(b'/a Do'), painted(b'/b Do'))
        # and what sets a colour takes the place of what set it another way
        self.assertEqual(painted(b'1 0 0 rg 0.5 g 0 0 1 1 re f'), painted(b'0.5 g 0 0 1 1 re f'))
        with self.assertRaisesRegex(ValueError, 'a drawing with xx'):
            painted(b'1 xx')

    def test_a_page_only_one_engine_printed_is_a_difference(self):
        found = self.compare(self.run_of(cases=CASES + 1), self.run_of())
        self.assertEqual([x[:2] for x in found], [('cases', 'printed/case-%03d' % CASES),
                                                  ('cases', 'printed-ideal/case-%03d' % CASES)])
        self.assertIn('by the old engine only', found[0][2])

    def refused(self, folder):
        with self.assertRaises(drawing_diff.NotARun) as caught:
            drawing_diff_printer.read_printed(folder)
        return str(caught.exception)

    def test_a_run_that_is_not_whole_is_refused(self):
        self.assertIn('the script did not run there', self.refused(os.path.join(self.work, 'nowhere')))
        self.assertIn('the script ended with nothing', self.refused(self.run_of(log=[])))
        self.assertIn('the script ended with ERROR no printer',
                      self.refused(self.run_of(log=['ERROR no printer', 'DONE 1 0'])))
        self.assertIn('the script ended with PAGE 1 case-000', self.refused(self.run_of(log=['PAGE 1 case-000'])))
        self.assertIn('printed.pdf has %d pages, and the script printed 1' % CASES,
                      self.refused(self.run_of(log=['PAGE 1 case-000', 'DONE 1 0'])))
        self.assertIn('printed.pdf has 9 pages', self.refused(self.run_of(cases=9)))
        folder = self.run_of()
        path = os.path.join(folder, 'printed-ideal', 'printed-ideal.pdf')
        with open(path, 'r+b') as f:
            f.truncate(5000)
        self.assertIn('printed-ideal.pdf could not be read', self.refused(folder))
        os.remove(path)
        self.assertIn('printed-ideal.pdf could not be read', self.refused(folder))


class Checks(Work):
    """Both engines, one after the other."""

    def check(self, *folders, **how):
        """The status of a check whose engines print these, and what it says."""
        self.asked = []

        def printed(engine, out, timeout, printer):
            self.asked.append((engine, os.path.basename(out), printer))
            return drawing_diff_printer.read_printed(folders[len(self.asked) - 1])
        with mock.patch.object(drawing_diff_printer.sys, 'platform', how.get('platform', 'win32')), \
                mock.patch.object(drawing_diff_printer, 'log') as said, mock.patch.object(drawing_diff, 'log', said), \
                mock.patch.object(drawing_diff_printer, 'run_and_read', printed):
            status = drawing_diff_printer.main(['check', '--old', 'a', '--new', 'b', '--out',
                                                os.path.join(self.work, 'out')] + how.get('more', []))
        return status, '\n'.join(str(x.args[0]) for x in said.call_args_list)

    def test_both_print(self):
        old, new = self.run_of(), self.run_of(text(72, 90, 11, 'case 4'))
        status, said = self.check(old, old)
        self.assertEqual(status, drawing_diff.SAME)
        self.assertEqual(self.asked, [('a', 'old', 'Microsoft Print to PDF'), ('b', 'new', 'Microsoft Print to PDF')])
        self.assertIn('Every page of the old engine and the new engine is the same: %d of %d.' % ((CASES * 2,) * 2), said)
        status, said = self.check(old, new, old, more=['--printer', 'One'])
        self.assertEqual(status, drawing_diff.DIFFERENT)
        self.assertEqual(self.asked, [('a', 'old', 'One'), ('b', 'new', 'One'), ('a', 'old-again', 'One')])
        self.assertIn('1 page(s) differ between the old engine and the new engine:\n  printed/case-004: `', said)

    def test_an_engine_that_never_prints_the_same_shows_nothing(self):
        old, new = self.run_of(), self.run_of(text(72, 90, 11, 'case 4'))
        self.assertEqual(self.check(old, new, new)[0], drawing_diff.BROKEN)

    def test_a_page_that_was_changed_on_purpose_passes(self):
        path = self.write('printed/*   its size', 'printed-ideal/case-001   not needed', 'case-002   of another check')
        status, said = self.check(self.run_of(), self.run_of(text(72, 90, 11, 'case 4')), more=['--changed', path])
        self.assertEqual(status, drawing_diff.SAME)
        self.assertEqual(len(self.asked), 2)
        self.assertIn('Every other page of the old engine and the new engine is the same: %d of %d.'
                      % (CASES * 2 - 1, CASES * 2), said)
        self.assertIn('1 page(s) differ in their text, which was changed on purpose: its size (printed/case-004)', said)
        self.assertEqual(said.split('\n')[-1],
                         'Nothing needed these entries of the --changed file any more: printed-ideal/case-001.')

    def test_it_is_for_windows(self):
        status, said = self.check(platform='linux')
        self.assertEqual((status, self.asked), (drawing_diff.BROKEN, []))
        self.assertIn('the printers are those of Windows', said)

    def test_each_file_is_printed_by_an_engine_started_for_it(self):
        started, files = [], []

        def run_engine(engine, out, timeout, more=None):
            started.append((engine, os.path.relpath(out, self.work), timeout, more))
            return 0
        with mock.patch.object(drawing_diff, 'run_engine', run_engine), \
                mock.patch.object(drawing_diff_printer, 'wait_for_file', files.append), \
                mock.patch.object(drawing_diff_printer, 'read_printed', lambda out: out):
            out = os.path.join(self.work, 'x')
            self.assertEqual(drawing_diff_printer.run_and_read('engine', out, 9, 'One'), out)
        self.assertEqual(started, [('engine', os.path.join('x', job), 9, {
            'OXT_DRAWING_PRINTER': 'One', 'OXT_DRAWING_PRINTED': job}) for job in ('printed', 'printed-ideal')])
        self.assertEqual(files, [os.path.join(out, job, job + '.pdf') for job in ('printed', 'printed-ideal')])

    def test_an_engine_that_does_not_end(self):
        with mock.patch.object(drawing_diff, 'run_engine', return_value=None), \
                self.assertRaisesRegex(drawing_diff.NotARun, 'engine did not print in 9 seconds'):
            drawing_diff_printer.run_and_read('engine', self.work, 9, 'One')

    def test_the_file_is_there_when_windows_has_written_its_end(self):
        path, now = os.path.join(self.work, 'a.pdf'), [0]

        def sleep(seconds):
            now[0] += seconds
            if now[0] > 3:
                with open(path, 'wb') as f:
                    f.write(printed_pdf(Pages.TWO) if now[0] > 5 else b'%PDF-1.7 ' * 9)
        with mock.patch.object(drawing_diff_printer, 'time', mock.Mock(time=lambda: now[0], sleep=sleep)):
            drawing_diff_printer.wait_for_file(path)
            self.assertTrue(5 < now[0] < 6, now)
            drawing_diff_printer.wait_for_file(path + '.none', 10)
            self.assertGreater(now[0], 15)


class Script(unittest.TestCase):
    def test_the_script_knows_the_names_that_are_given_to_it(self):
        with open(drawing_diff.SCRIPT, encoding='utf-8') as f:
            script = f.read()
        for name in ('$OXT_DRAWING_PRINTER', '$OXT_DRAWING_PRINTED', '"PAGE"', '"printed-ideal"'):
            self.assertIn(name, script)
        self.assertEqual(drawing_diff_printer.PRINTED, ('printed', 'printed-ideal'))


if __name__ == '__main__':
    unittest.main()
