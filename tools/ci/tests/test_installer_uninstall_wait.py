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

"""The installer test's wait for the uninstaller (tools/ci/test-installer.ps1).

  python3 -m unittest discover -s tools/ci/tests -v

The uninstaller hands its work to a copy of itself in TEMP and returns;
the test then waits until unins000.exe and the uninstall key are gone.
Windows keeps a deleted file's name until its last handle is closed and
answers "access denied" for it meanwhile, and Test-Path, under the
script's $ErrorActionPreference = 'Stop', then throws: in run 50422229562
(main, 6517b54) that ended the test, "Test ran to completion (Access to
the path '...\\unins000.exe' is denied.)", right after "Uninstaller exit
code is 0", with every other check passed. A file that answers so is
still there (Test-PathThere): the wait goes on, and what is left when it
ends is found by the checks after it.

PowerShell is not on every machine that runs these tests, so they read
the script; where pwsh is there, the function is also run.
"""

import os
import re
import shutil
import subprocess
import tempfile
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
SCRIPT = os.path.join(REPO, 'tools', 'ci', 'test-installer.ps1')


def read():
    with open(SCRIPT, encoding='utf-8') as f:
        return f.read()


def function(text, name):
    """the text of the script's function `name`, to its closing brace in
    the first column"""
    m = re.search(r'^function %s\b.*?^\}' % re.escape(name), text, re.S | re.M)
    return m.group(0) if m else ''


class UninstallWait(unittest.TestCase):

    def setUp(self):
        self.text = read()
        self.uninstall = self.text.split('# --- Uninstall ---', 1)[1]

    def test_a_file_being_deleted_is_still_there(self):
        body = function(self.text, 'Test-PathThere')
        self.assertIn('try { return (Test-Path -LiteralPath $Path) }', body)
        # access denied alone: any other failure is still the test's
        self.assertRegex(body, r'catch \{\s*if \(\$_\.Exception -is \[System\.UnauthorizedAccessException\]\) '
                               r'\{ return \$true \}\s*throw\s*\}')

    def test_the_wait_for_the_uninstaller_uses_it(self):
        self.assertIn('while ((Get-Date) -lt $deadline -and ((Test-PathThere $uninstaller) -or '
                      '(Test-RegKey $HKCU $UninstallKey))) {', self.uninstall)

    def test_nothing_after_the_uninstaller_asks_test_path_about_what_it_deletes(self):
        # the uninstaller's own program and the folder it is in
        for line in self.uninstall.splitlines():
            if 'Test-Path -LiteralPath' in line:
                self.assertNotRegex(line, r'Test-Path -LiteralPath \$(uninstaller|InstallDir)\b', line)

    def test_what_is_left_is_still_checked(self):
        # the wait decides nothing: the files, the key, the shortcuts and
        # the associations left are checks of their own after it
        after = self.uninstall.split('Uninstall finished in', 1)[1]
        for check in ("Add-Check 'Uninstall key removed'", "Add-Check 'Installed files removed'",
                      "Add-Check 'Shortcuts removed'", "Add-Check 'File associations removed'"):
            self.assertIn(check, after)
        self.assertIn('if (Test-PathThere $InstallDir) { $left = @(Get-RelativeFiles $InstallDir', after)

    @unittest.skipUnless(shutil.which('pwsh'), 'PowerShell 7 (pwsh) is not installed')
    def test_the_function_runs(self):
        body = function(self.text, 'Test-PathThere')
        with tempfile.TemporaryDirectory() as d:
            there = os.path.join(d, 'there.txt')
            with open(there, 'w') as f:
                f.write('x')
            script = ("$ErrorActionPreference = 'Stop'\n%s\n"
                      "Write-Output (Test-PathThere '%s')\nWrite-Output (Test-PathThere '%s')\n"
                      % (body, there.replace("'", "''"), os.path.join(d, 'gone.txt').replace("'", "''")))
            out = subprocess.run(['pwsh', '-NoProfile', '-NonInteractive', '-Command', script],
                                 stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120)
        self.assertEqual(out.stdout.decode('utf-8', 'replace').split(), ['True', 'False'], out.stdout)


if __name__ == '__main__':
    unittest.main()
