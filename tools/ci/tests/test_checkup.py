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

"""Beyond Checkup (tools/checkup), as far as its source shows it:

  - every file of tests that it takes to people's computers is there, and
    has no word in it that acts on anything outside the engine and the
    temporary folder;
  - nothing in it sends anything: the addresses it knows are the forum's and
    those of new issues in the project's own repositories, opened in the
    browser when their buttons are pressed;
  - every benchmark has a line in benchmarks.txt, and a handler;
  - the check reads a report rightly, and collect.py makes one table of
    many reports.

tests/lcs/checkup/checkup.livecodescript has the report's own tests, in the
engine, and tools/ci/checkup_check.py runs the checkup."""

import os
import re
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
CHECKUP = os.path.join(REPO, 'tools', 'checkup')
sys.path.insert(0, os.path.dirname(HERE))
sys.path.insert(0, CHECKUP)

import build_checkup  # noqa: E402
import checkup_check  # noqa: E402
import collect  # noqa: E402

# What a test that runs on somebody else's computer may not have in it
NOT_THERE = {
    'the clipboard': r'clipboard|^\s*(cut|copy|paste)\b|\bcopy\b.*\bto\b',
    'other programs': r'\blaunch\b|shell *\(|open (elevated )?process|start process|\bkill\b|TestRunStack|TestRunScript',
    'the registry': r'registry',
    'the network': r'open (secure |datagram )?socket|\baccept |\burl *\(? *"https?:|^\s*post |load url|liburl|hostNameTo|hostAddressTo',
    'a sound': r'\bbeep\b|^\s*play\b|start player|revSpeak',
    'a question': r'^\s*(answer|ask)\b',
    'a printer': r'^\s*print\b|open printing|open printer',
    'folders of the user': r'specialFolderPath *\( *"(desktop|documents|home|support|preferences|asmy)',
    'the end of the engine': r'^\s*quit\b',
    'the real mouse': r'screenMouseLoc|\bwarp',
    'the environment': r'^\s*put .* into \$',
}


def read(*path):
    with open(os.path.join(*path), encoding='utf-8-sig', errors='replace') as f:
        return f.read()


def code(text):
    """A script without its comments, and without the long texts in it, which
    are scripts and lists of words that a test only reads."""
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'"[^"\n]{58,}"', '""', text)
    return re.sub(r'(?m)(^|\s)(--|#|//).*$', '', text)


REPORT = '''Beyond Checkup report
checkup\t1 for 0.2.10
made\t2026-12-31 04:00 UTC
from\tAda

[computer]
program\tOXT-Beyond
version\t0.2.10
build\t202612310019
system\tWindows 10 26H2 build 26300
processor\tx86_64

[install] good
summary\tAll 1,773 scripts of the IDE compile.

[engine] good
summary\tAll 1,600 tests that apply here passed.
tests run\t1704 of 1704
failed\t0

[text] look
summary\tNo font here has Ethiopic.

[response] good
summary\tMessages come on time.

[speed] good
summary\tSpeed 100
index\t100
adds\t30.0 ms, 100 (1.5 million additions)
databaseRead\tcould not be timed (5,000 rows)
'''


class TestFiles(unittest.TestCase):
    def test_tests_are_there_and_named_once(self):
        listed = [path for path, _ in build_checkup.listed()]
        self.assertGreater(len(listed), 200)
        self.assertEqual(sorted(set(listed)), sorted(listed))
        for path in listed:
            self.assertTrue(os.path.isfile(os.path.join(REPO, 'tests', 'lcs', path)),
                            '%s is gone from tests/lcs: take it out of tools/checkup/tests.txt' % path)
        for path, without in build_checkup.listed():
            self.assertLessEqual(set(without), set(build_checkup.tests_in(read(REPO, 'tests', 'lcs', path))), path)

    def test_tests_leave_the_computer_alone(self):
        for path, _ in build_checkup.listed():
            text = code(read(REPO, 'tests', 'lcs', path))
            for what, pattern in NOT_THERE.items():
                found = re.search(pattern, text, re.I | re.M)
                self.assertIsNone(found, '%s has to do with %s (%r), so it cannot run on people\'s computers: '
                                         'take it out of tools/checkup/tests.txt' % (path, what, found and found.group(0)))

    def test_nothing_is_sent(self):
        for name in ('checkup', 'card', 'runner'):
            text = code(read(CHECKUP, name + '.livecodescript'))
            self.assertLessEqual(set(re.findall(r'https?://[^"\s]*', text)), {'https://openxtalk.org/forum/', 'https://github.com/'})
            text = text.replace('launch url "https://openxtalk.org/forum/"', '')
            self.assertIsNone(re.search(NOT_THERE['the network'], text, re.I | re.M), name)
        card = code(read(CHECKUP, 'card.livecodescript'))
        self.assertEqual(card.count('launch url'), 2)
        # (GitHub only after the user has said yes)
        github = card[card.index('on cwGitHub'):card.index('end cwGitHub')]
        self.assertLess(github.index('if it is not "Open GitHub"'), github.index('launch url'))
        self.assertLess(github.index('if it is not "Open GitHub"'), github.index('clipboardData'))

    def test_the_users_things_are_not_opened(self):
        text = code(read(CHECKUP, 'checkup.livecodescript'))
        self.assertNotRegex(text, r'(?i)the (openStacks|mainStacks|stacks)\b')
        self.assertNotRegex(text, r'(?i)\bsave\b')


class TestBenchmarks(unittest.TestCase):
    def test_each_has_a_line_and_a_handler(self):
        rows = [line.split('\t') for line in read(CHECKUP, 'benchmarks.txt').splitlines()
                if line.strip() and not line.startswith('#')]
        for row in rows:
            self.assertEqual(len(row), 4, row)
            self.assertIn(row[1], ('Script', 'Drawing', 'Files', 'Database', 'Start'))
            self.assertGreater(float(row[3]), 0)
        runner = read(CHECKUP, 'runner.livecodescript')
        core = read(CHECKUP, 'checkup.livecodescript')
        handlers = set(re.findall(r'(?m)^on bench_(\w+)', runner)) | set(re.findall(r'(?m)^on ckBench_(\w+)', core))
        self.assertEqual({row[0] for row in rows}, handlers | {'startEngine'})
        asked = re.search(r'repeat for each item tName in "(adds[^"]*)"', runner).group(1).split(',') + \
            re.search(r'repeat for each item tName in "(redraw[^"]*)"', core).group(1).split(',')
        self.assertEqual(set(asked), handlers)


class TestTheCheck(unittest.TestCase):
    def test_the_folder_it_starts_from_is_locked(self):
        with tempfile.TemporaryDirectory() as folder:
            checkup_check.lock(folder)
            locked = checkup_check.is_locked(folder)
            checkup_check.lock(folder, False)
            self.assertFalse(checkup_check.is_locked(folder))
            self.assertEqual(os.listdir(folder), [])
        if not locked and hasattr(os, 'geteuid') and os.geteuid() == 0:
            self.skipTest('root may write everywhere')
        self.assertTrue(locked)


class TestReports(unittest.TestCase):
    def test_a_good_report(self):
        self.assertEqual(checkup_check.judge(REPORT, ['/home/ada']), [])

    def test_what_is_wrong_is_found(self):
        for change, said in (((('[engine] good', '[engine] bad'),), '[engine] is bad'),
                             ((('1704 of 1704', '900 of 1704'),), 'only 900 of 1704'),
                             ((('30.0 ms, 100', 'could not be timed'),), 'the benchmark adds'),
                             ((('[text] look', '[other] look'),), 'has no [text]'),
                             ((('from\tAda', 'from\t/home/ada'),), 'has a name')):
            text = REPORT
            for old, new in change:
                self.assertIn(old, text)
                text = text.replace(old, new)
            self.assertTrue(any(said in w for w in checkup_check.judge(text, ['/home/ada'])), said)

    def test_the_appearance_is_the_one_asked_for(self):
        dark = REPORT.replace('processor\tx86_64', 'processor\tx86_64\nappearance\tdark')
        self.assertEqual(checkup_check.judge_appearance(dark, 'dark'), [])
        self.assertEqual(checkup_check.judge_appearance(REPORT, None), [])
        self.assertEqual(len(checkup_check.judge_appearance(dark, 'light')), 1)
        self.assertEqual(len(checkup_check.judge_appearance(REPORT, 'dark')), 1)

    def test_the_table(self):
        with tempfile.TemporaryDirectory() as folder:
            for name, text in (('a.txt', REPORT), ('b.txt', REPORT.replace('[engine] good', '[engine] bad')
                                                   .replace('failed\t0', 'failed\t1\n   core/a.livecodescript TestB\tfails: x')),
                               ('c.txt', 'something else')):
                with open(os.path.join(folder, name), 'w', encoding='utf-8') as f:
                    f.write(text)
            reports, others = collect.gather([folder])
            self.assertEqual((len(reports), len(others)), (2, 1))
            table = collect.markdown(reports)
            self.assertIn('| OXT-Beyond 0.2.10 (202612310019) | Windows 10 26H2 build 26300 | x86_64 |', table)
            self.assertIn('core/a.livecodescript TestB', table)

    def test_a_report_in_an_issue(self):
        around = '**What Beyond Checkup found**\r\n\r\n- Speed\r\n\r\n```text\r\n%s\r\n```\r\nThank you\r\n'
        report = collect.parse(collect.in_issue(around % REPORT.replace('\n', '\r\n')))
        self.assertEqual(report['computer', 'version'], '0.2.10')
        self.assertEqual(report['speed', 'databaseRead'], 'could not be timed (5,000 rows)')
        # pasted below the lines, not between them
        self.assertEqual(collect.parse(collect.in_issue(around % '' + REPORT))['computer', 'version'], '0.2.10')
        self.assertIsNone(collect.in_issue(around % ''))
        self.assertIsNone(collect.in_issue(None))


if __name__ == '__main__':
    unittest.main()
