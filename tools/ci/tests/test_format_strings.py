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

"""Every "..." % (a, b, ...) in the scripts under tools/ has as many values
as the text has places for them.

A check's words for what went wrong are mostly written only when it fails,
so a mistake in them shows on no green run: Beyond Remote's dead-runner
check (tools/ci/remote_check.py) put four values into a text with three
%r, and when the check failed on a Windows build (December 2026) Python
threw "not all arguments converted" in place of saying why, and the rest
of the Beyond Remote check never ran. This reads every script's source, so
the lines a passing run never reaches are checked too.

Only a literal text with a written-out tuple is checked: a text with
named places (%(name)s) takes a dictionary, and a single value or a
tuple made elsewhere is not counted here.

  python3 -m unittest discover -s tools/ci/tests
"""

import ast
import os
import re
import unittest

TOOLS = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))

# One %-conversion: an optional (name), flags, a width and a precision
# (either may be * and take a value of its own), a length modifier and the
# conversion. %% takes no value.
SPEC = re.compile(r'%(?:\((?P<key>[^)]*)\))?[-#0 +]*(?P<width>\*|\d+)?(?:\.(?P<prec>\*|\d+))?[hlL]?'
                  r'(?P<conv>[diouxXeEfFgGcrsa%])')


def places(text):
    """How many values text % (...) takes, or None for a text with named
    places, which takes a dictionary instead."""
    count = 0
    for m in SPEC.finditer(text):
        if m.group('conv') == '%':
            continue
        if m.group('key') is not None:
            return None
        count += 1 + (m.group('width') == '*') + (m.group('prec') == '*')
    return count


def mismatches(source, filename='<text>'):
    """(line, places, values) for each "..." % (...) in source whose tuple
    has a different number of values than the text has places."""
    found = []
    for node in ast.walk(ast.parse(source, filename)):
        if isinstance(node, ast.BinOp) and isinstance(node.op, ast.Mod):
            text, values = node.left, node.right
        else:
            continue
        if not (isinstance(text, ast.Constant) and isinstance(text.value, str)):
            continue
        if not isinstance(values, ast.Tuple) or any(isinstance(e, ast.Starred) for e in values.elts):
            continue
        wanted = places(text.value)
        if wanted is not None and wanted != len(values.elts):
            found.append((node.lineno, wanted, len(values.elts)))
    return found


def scripts():
    for root, dirs, files in os.walk(TOOLS):
        dirs[:] = sorted(d for d in dirs if d not in ('node_modules', '__pycache__'))
        for name in sorted(files):
            if name.endswith('.py'):
                yield os.path.join(root, name)


class FormatStringsTest(unittest.TestCase):

    def test_counting(self):
        self.assertEqual(places('%s and %r'), 2)
        self.assertEqual(places('100%% of %d'), 1)
        self.assertEqual(places('%-10s|%5.2f|%*d|%.*f'), 6)
        self.assertEqual(places('%(a)s %(b)r'), None)
        self.assertEqual(places('no places'), 0)

    def test_a_tuple_of_the_wrong_length_is_found(self):
        # remote_check.py's line as it was: three places, four values
        source = "detail = ' runs: %r; logged: %r; left: %r' % (a, b, c, d)\n"
        self.assertEqual(mismatches(source), [(1, 3, 4)])
        self.assertEqual(mismatches("x = '%s %s' % (a,)\n"), [(1, 2, 1)])

    def test_what_is_not_counted_is_left_alone(self):
        for source in ("x = '%s %s' % (a, b)\n",       # right
                       "x = '%s' % a\n",              # one value, not a tuple
                       "x = '%s %s' % pair\n",        # a tuple made elsewhere
                       "x = '%s %s' % (*pair,)\n",    # its length is not written
                       "x = '%(a)s' % {'a': 1}\n",    # named places
                       "x = n % (a, b)\n"):           # not a text
            self.assertEqual(mismatches(source), [], source)

    def test_every_script_under_tools(self):
        checked = 0
        problems = []
        for path in scripts():
            with open(path, encoding='utf-8') as f:
                source = f.read()
            try:
                found = mismatches(source, path)
            except SyntaxError:
                continue   # a script for another Python is not this test's to read
            checked += 1
            problems += ['%s:%d: %d place(s) for %d value(s)' % (os.path.relpath(path, TOOLS), line, wanted, got)
                         for line, wanted, got in found]
        self.assertGreater(checked, 100)
        self.assertEqual(problems, [])


if __name__ == '__main__':
    unittest.main()
