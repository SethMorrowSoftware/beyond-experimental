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

"""shell() on the Linux server engine (OXTLinuxProcesses::Shell in
engine/src/dsklnxprocess.cpp, its _SERVER branch), from HyperXTalk pull request
#650 (Stam Kapetanakis).

CheckProcesses reaps a child that has ended and sets its slot's pid to 0.
The server's shell() then called waitpid and kill with that 0, which act on
the whole process group:

  - with no other child, waitpid failed and a zeroed status was stored, so
    the result after shell() was always empty, whatever the command's exit
    code (the desktop engines report it, as the dictionary says);
  - with another child still running (an open process), waitpid answered 0
    and kill(0, SIGKILL) killed the whole process group, the server itself
    included.

Both are seen on the 0.2.9 release's Linux server. The tests RUN when
OXT_SERVER_ENGINE names a Linux server engine and skip without one (the
build workflows give it). What stays as it was: the output, an empty result
for a command that succeeds, and a command that closes its output but runs
on is not waited for (LiveCode bug 14441).

  OXT_SERVER_ENGINE=.../server-community \\
    python3 -m unittest discover -s tools/ci/tests -p test_server_shell_exit.py
"""

import os
import subprocess
import sys
import tempfile
import time
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
SOURCE = os.path.join(REPO, 'engine', 'src', 'dsklnxprocess.cpp')
ENGINE = os.environ.get('OXT_SERVER_ENGINE', '')


def server_shell_branch():
    with open(SOURCE, encoding='utf-8') as f:
        text = f.read()
    start = text.index('bool OXTLinuxProcesses::Shell(')
    start = text.index('#ifdef _SERVER', start)
    end = text.index('#else', start)
    return text[start:end]


class TheSource(unittest.TestCase):
    """What the engine tests below need, readable without an engine."""

    def test_no_wait_or_kill_for_a_slot_already_reaped(self):
        branch = server_shell_branch()
        self.assertIn('pid_t t_pid = OXTprocesses[index].pid;', branch)
        self.assertIn('if (t_pid != 0)', branch)
        # every waitpid and kill uses the pid read once, after the check
        self.assertNotIn('waitpid(OXTprocesses[index].pid', branch)
        self.assertNotIn('Kill(OXTprocesses[index].pid', branch)

    def test_the_exit_code_is_stored_only_when_this_wait_reaped_it(self):
        branch = server_shell_branch()
        self.assertIn('if (t_wait_result == t_pid)\n'
                      '            OXTprocesses[index].retcode = WEXITSTATUS(t_wait_stat);',
                      branch)


@unittest.skipUnless(ENGINE and sys.platform.startswith('linux'),
                     'needs OXT_SERVER_ENGINE, a Linux server engine')
class TheServerEngine(unittest.TestCase):
    def run_script(self, body, timeout=60):
        with tempfile.TemporaryDirectory() as tmp:
            path = os.path.join(tmp, 'shell.lc')
            with open(path, 'w', encoding='utf-8') as f:
                f.write('<?lc\n' + body + '\nput "END" & return\n?>\n')
            started = time.monotonic()
            # a session of its own: an engine with the old bug kills its
            # whole process group, which would otherwise be this test's
            proc = subprocess.run([ENGINE, path], capture_output=True, text=True,
                                  timeout=timeout, cwd=tmp, start_new_session=True)
            elapsed = time.monotonic() - started
        self.assertEqual(proc.returncode, 0,
                         'the server ended with %d\n%s%s' % (proc.returncode, proc.stdout, proc.stderr))
        self.assertTrue(proc.stdout.rstrip('\n').endswith('END'),
                        'the script did not finish:\n' + proc.stdout + proc.stderr)
        return proc.stdout, elapsed

    def test_the_result_is_the_exit_code(self):
        out, _ = self.run_script(
            'put shell("echo hi; exit 3") into tOut\n'
            'put "[" & tOut & "][" & the result & "]" & return\n'
            'put shell("false") into tOut\n'
            'put "[" & the result & "]" & return')
        self.assertEqual(out.split('END')[0], '[hi\n][3]\n[1]\n')

    def test_a_command_that_succeeds_still_leaves_an_empty_result(self):
        out, _ = self.run_script(
            'put shell("echo ok") into tOut\n'
            'put "[" & tOut & "][" & the result & "]" & return\n'
            'put shell("exit 0") into tOut\n'
            'put "[" & tOut & "][" & the result & "]" & return')
        self.assertEqual(out.split('END')[0], '[ok\n][]\n[][]\n')

    def test_each_shell_reports_its_own_code(self):
        # a slot's code is never another command's: one that fails, one that
        # succeeds, then one that writes for a while before it fails
        out, _ = self.run_script(
            'repeat with i = 1 to 3\n'
            '  get shell("exit 5")\n'
            '  put the result & ","\n'
            '  get shell("true")\n'
            '  put the result & ","\n'
            'end repeat\n'
            'put shell("sleep 0.3; echo late; exit 7") into tOut\n'
            'put "[" & tOut & "][" & the result & "]" & return')
        self.assertEqual(out.split('END')[0], '5,,5,,5,,[late\n][7]\n')

    def test_shell_beside_an_open_process_does_not_kill_the_server(self):
        out, _ = self.run_script(
            'open process "sleep 2" for neither\n'
            'put shell("echo one; exit 4") into tOut\n'
            'put "[" & tOut & "][" & the result & "]" & return\n'
            'close process "sleep 2"')
        self.assertEqual(out.split('END')[0], '[one\n][4]\n')

    def test_a_command_that_closes_its_output_is_not_waited_for(self):
        # LiveCode bug 14441: once the output is closed the child is not
        # waited for, even though it would run for another ten seconds
        out, elapsed = self.run_script(
            'put shell("echo early; exec >&- 2>&-; sleep 10") into tOut\n'
            'put "[" & tOut & "]" & return')
        self.assertEqual(out.split('END')[0], '[early\n]\n')
        self.assertLess(elapsed, 5)

    def test_a_long_command_can_write_before_it_is_all_read(self):
        # Both are more than a pipe holds: the server waited for the shell to
        # read the rest of its command, and the shell for room for its output
        out, _ = self.run_script(
            'put "echo 0123456789abcdef0123456789abcdef0123456789abcdef0123456" & return into tCommand\n'
            'repeat 12 times\n'
            '  put tCommand after tCommand\n'
            'end repeat\n'
            'put shell(tCommand & "exit 3") into tOut\n'
            'put the result && the number of lines of tOut && the length of tOut & return')
        self.assertEqual(out.split('END')[0], '3 4096 %d\n' % (4096 * 56))


if __name__ == '__main__':
    unittest.main()
