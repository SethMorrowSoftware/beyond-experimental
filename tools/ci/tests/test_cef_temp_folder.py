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

"""A browser on Linux where the folder for temporary files has a long path.

From 0.2.8-dp.2 to 0.2.10 the first browser (the Dictionary, a browser widget,
revBrowser) ended the IDE or the standalone where TMPDIR had more than 62
characters: "FATAL:chrome/browser/process_singleton_posix.cc Socket path too
long". CEF 156 has a socket in a folder of its own among the temporary files,
and the path of a socket has 107 characters at the most.

libbrowser_cef_temp_lnx.h gives Chromium /tmp there for the length of
CefInitialize, for the widget and for revBrowser, and puts TMPDIR back. The
Linux build runs both with such a folder (tools/ci/browser_calls_check.py),
where a script must still see TMPDIR as it was.

    python3 -m unittest discover -s tools/ci/tests -p 'test_cef_temp_folder.py'
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, CI)

import browser_calls_check as check  # noqa: E402

REPO = os.path.dirname(os.path.dirname(CI))
HEADER = os.path.join(REPO, 'libbrowser', 'src', 'libbrowser_cef_temp_lnx.h')

PROGRAM = r'''
#include "libbrowser_cef_temp_lnx.h"
#include <stdio.h>
#include <sys/un.h>

static void say(void)
{
	const char *t_value = getenv("TMPDIR");
	printf("%s\n", t_value != nullptr ? t_value : "(unset)");
}

int main(void)
{
	static_assert(sizeof(((sockaddr_un *)nullptr)->sun_path) == OXTCefLinuxShortTempFolder::kMaxSocketPath + 1,
	              "the length of a socket's path");
	say();
	{
		OXTCefLinuxShortTempFolder t_short;
		say();
	}
	say();
	printf("%s\n", OXTCefLinuxShortTempFolder::SocketInFolder());
	return 0;
}
'''


def read(*parts):
    with open(os.path.join(REPO, *parts), encoding='utf-8') as f:
        return f.read()


class Sources(unittest.TestCase):
    def test_both_browsers_start_with_it(self):
        for path in ('libbrowser/src/libbrowser_cef.cpp', 'revbrowser/src/cefbrowser.cpp'):
            text = read(*path.split('/'))
            self.assertRegex(text, r'#if defined\(__linux__\)\n(#include "\w+\.h"\n)*'
                                   r'#include "libbrowser_cef_temp_lnx\.h"\n(#include "\w+\.h"\n)*#endif', path)
            self.assertRegex(text, r'\t\t\tOXTCefLinuxShortTempFolder t_short_temp_folder;\n'
                                   r'\t\t\tt_success = CefInitialize\(t_args, t_settings, t_app, nil\);\n\t\t\}\n#else', path)

    def test_the_profile_s_folder_is_made_before(self):
        # so it is where the program has its temporary files, however long the path
        for path, folder in (('libbrowser/src/libbrowser_cef.cpp', 's_temp_cache.CreateUniqueTempDir()'),
                             ('revbrowser/src/cefbrowser.cpp', '__OXTCefMakeFolder())')):
            text = read(*path.split('/'))
            self.assertLess(text.index(folder), text.index('OXTCefLinuxShortTempFolder t_short_temp_folder;'), path)


@unittest.skipUnless(sys.platform.startswith('linux') and shutil.which('g++'), 'needs Linux and g++')
class Header(unittest.TestCase):
    """The header itself, built and run."""

    @classmethod
    def setUpClass(cls):
        cls.work = tempfile.mkdtemp(prefix='oxt-temp-folder-')
        source = os.path.join(cls.work, 'temp.cpp')
        with open(source, 'w') as f:
            f.write(PROGRAM)
        cls.program = os.path.join(cls.work, 'temp')
        subprocess.run(['g++', '-std=c++11', '-Wall', '-Werror', '-I', os.path.dirname(HEADER), source, '-o', cls.program],
                       check=True)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.work, ignore_errors=True)

    def run_with(self, folder):
        """TMPDIR before, during and after, and what Chromium puts into it."""
        env = {k: v for k, v in os.environ.items() if k != 'TMPDIR'}
        if folder is not None:
            env['TMPDIR'] = folder
        return subprocess.run([self.program], env=env, stdout=subprocess.PIPE, universal_newlines=True,
                              check=True).stdout.splitlines()

    def test_a_folder_that_is_short_enough_stays(self):
        socket = self.run_with(None)[3]
        self.assertTrue(re.match(r'/org\.chromium\.Chromium\.X{6}/SingletonSocket$', socket), socket)
        longest = '/' + 'a' * (107 - len(socket) - 1)
        self.assertEqual(len(longest), 62)
        for folder in ('/tmp', '/var/tmp/', '', longest):
            self.assertEqual(self.run_with(folder)[:3], [folder] * 3)

    def test_a_longer_one_is_tmp_for_that_time(self):
        for length in (63, 100, 3000):
            folder = '/' + 'a' * (length - 1)
            self.assertEqual(self.run_with(folder)[:3], [folder, '/tmp', folder])

    def test_where_there_is_none_none_is_made(self):
        self.assertEqual(self.run_with(None)[:3], ['(unset)'] * 3)


class InTheCheck(unittest.TestCase):
    def test_both_browsers_run_with_a_long_path_and_revbrowser_with_a_short_one_too(self):
        self.assertEqual([(x.browser, x.long_temp) for x in check.programs()],
                         [('widget', True), ('revbrowser', False), ('revbrowser', True)])
        # (where GitHub's machines have their files for a job)
        work = '/home/runner/work/_temp/oxt-calls-12345678'
        for i, program in enumerate(check.programs()):
            length = len(check.temp_folder(work, i, program.long_temp))
            self.assertEqual(length > 62, program.long_temp, length)


if __name__ == '__main__':
    unittest.main()
