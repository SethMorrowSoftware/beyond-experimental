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


"""tools/codebase-map/make_dumps.sh and tools/oxt/stack-scripts.sh, with a
shell script in the place of the engine.

make_dumps.sh ran the engine with "timeout", which macOS does not have.
Every stack was "not dumped", with no reason given, and stack_scripts.py
then took all of stack-scripts/ for scripts that are gone and deleted it
(openxtalk.org p=28008). The Linux build runs both with a real engine, but
Linux has a timeout command, so these run without one.

  python3 -m unittest discover -s tools/ci/tests
"""

import os
import shlex
import shutil
import subprocess
import sys
import tempfile
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, os.path.join(REPO, 'tools', 'oxt'))
import stack_scripts  # noqa: E402
TOOLS = ('tools/codebase-map/make_dumps.sh', 'tools/oxt/stack-scripts.sh', 'tools/oxt/stack_scripts.py',
         'tools/ci/stack_inks.py')
# The commands the tools find: no timeout, as on a Mac
SHELLS = ('bash', 'sh')
COMMANDS = ('git', 'python3', 'cat', 'tr', 'grep', 'mktemp', 'mkdir', 'rm', 'dirname', 'basename')
STACKS = ('ide/Toolset/palettes/one.rev', 'ide/Toolset/palettes/two words.livecode', 'ide-support/three.oxtstack')

# Reads its input, as an engine may; ends with an error for a stack whose
# file says "bad"
ENGINE = '''#!/bin/sh
cat >/dev/null
if grep -q bad "$OXT_DUMP_FILE"; then
  echo "INFO starting"
  echo "FATAL cannot read it"
  exit 2
fi
printf '== stack "S"\\n| on openStack\\n| end openStack\\n' > "$OXT_DUMP_OUT"
'''


@unittest.skipIf(os.name == 'nt', 'the tools are shell scripts for Linux and macOS')
class StackDumps(unittest.TestCase):

    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.top = os.path.realpath(temp.name)
        self.repo = os.path.join(self.top, 'a clone')
        for rel in TOOLS:
            os.makedirs(os.path.dirname(os.path.join(self.repo, rel)), exist_ok=True)
            shutil.copy(os.path.join(REPO, rel), os.path.join(self.repo, rel))
        for rel in STACKS:
            self.write(rel, 'good')
        self.write('engine/engine', ENGINE)
        os.chmod(os.path.join(self.repo, 'engine/engine'), 0o755)
        commands = os.path.join(self.top, 'bin')
        os.mkdir(commands)
        for name in SHELLS:
            os.symlink(shutil.which(name), os.path.join(commands, name))
        for name in COMMANDS:
            # With the usual PATH again: some are scripts that look there
            path = os.path.join(commands, name)
            with open(path, 'w', encoding='utf-8') as f:
                f.write('#!/bin/sh\nPATH=%s exec %s "$@"\n'
                        % (shlex.quote(os.environ['PATH']), shlex.quote(shutil.which(name))))
            os.chmod(path, 0o755)
        self.env = dict(os.environ, PATH=commands)
        self.run_tool('git', 'init', '-q')
        self.run_tool('git', 'add', 'ide', 'ide-support')

    def write(self, rel, text):
        path = os.path.join(self.repo, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'w', encoding='utf-8') as f:
            f.write(text)

    def run_tool(self, *command, cwd=None):
        done = subprocess.run(command, cwd=cwd or self.repo, env=self.env, stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, universal_newlines=True, timeout=120)
        return done.returncode, done.stdout

    def dumps(self, cwd=None, repo='.', engine='engine/engine'):
        return self.run_tool('bash', os.path.join(self.repo, TOOLS[0]), repo, engine, 'dumps', cwd=cwd)

    def script_file(self, stack):
        return os.path.join(self.repo, 'stack-scripts', stack + '.bst', 'scripts', 'stack_S.livecodescript')

    def write_scripts(self):
        """stack-scripts/ as stack_scripts.py makes it"""
        self.assertEqual(self.dumps(), (0, ''))
        status, said = self.run_tool('python3', 'tools/oxt/stack_scripts.py', '--dumps', 'dumps')
        self.assertEqual((status, said), (0, 'stack-scripts/: 3 added, 0 changed, 0 removed\n'))

    def test_there_is_no_timeout_command_here(self):
        self.assertIsNone(shutil.which('timeout', path=self.env['PATH']))

    def test_every_stack_is_dumped_without_a_timeout_command(self):
        self.assertEqual(self.dumps(), (0, ''))
        self.assertEqual(sorted(os.listdir(os.path.join(self.repo, 'dumps'))),
                         ['ide-support_three.oxtstack.txt', 'ide_Toolset_palettes_one.rev.txt',
                          'ide_Toolset_palettes_two_words.livecode.txt'])

    def test_the_engine_is_found_from_the_folder_the_tool_is_run_in(self):
        # As tools/codebase-map/README.md runs it, from beside the clone
        self.assertEqual(self.dumps(self.top, 'a clone', 'a clone/engine/engine'), (0, ''))
        self.assertEqual(len(os.listdir(os.path.join(self.top, 'dumps'))), 3)

    def test_a_stack_that_is_not_dumped_is_named_with_the_reason(self):
        self.write(STACKS[1], 'bad')
        self.assertEqual(self.dumps(), (1, 'not dumped: %s (exit status 2) FATAL cannot read it\n'
                                           '1 of 3 stacks not dumped\n' % STACKS[1]))
        self.assertEqual(len(os.listdir(os.path.join(self.repo, 'dumps'))), 2)

    def test_no_engine_and_no_clone_are_said(self):
        self.assertEqual(self.dumps(engine='no/engine'), (2, 'not an executable engine: no/engine\n'))
        self.run_tool('git', 'rm', '-r', '-q', '--cached', '.')
        status, said = self.dumps()
        self.assertEqual(status, 1)
        self.assertIn('is it a Git clone', said)

    def test_stack_scripts_are_kept_when_no_stack_can_be_read(self):
        self.write_scripts()
        for rel in STACKS:
            self.write(rel, 'bad')
        for check in ((), ('--check',)):
            status, said = self.run_tool('sh', 'tools/oxt/stack-scripts.sh', 'engine/engine', *check)
            self.assertEqual(status, 1)
            self.assertIn('stack-scripts/ is left as it is', said)
            self.assertNotIn('removed', said)
        for rel in STACKS:
            self.assertTrue(os.path.isfile(self.script_file(rel)), rel)

    def test_stack_scripts_are_kept_with_an_empty_folder_of_dumps(self):
        self.write_scripts()
        os.mkdir(os.path.join(self.repo, 'empty'))
        status, said = self.run_tool('python3', 'tools/oxt/stack_scripts.py', '--dumps', 'empty')
        self.assertEqual(status, 1)
        self.assertIn('no dump of ' + STACKS[0], said)
        self.assertIn('stack-scripts/ is left as it is: 3 stack(s)', said)
        for rel in STACKS:
            self.assertTrue(os.path.isfile(self.script_file(rel)), rel)

    def test_the_scripts_of_a_deleted_stack_still_go(self):
        self.write_scripts()
        os.remove(os.path.join(self.repo, STACKS[0]))
        shutil.rmtree(os.path.join(self.repo, 'dumps'))
        self.assertEqual(self.dumps(), (0, ''))
        status, said = self.run_tool('python3', 'tools/oxt/stack_scripts.py', '--dumps', 'dumps')
        self.assertEqual((status, said), (0, 'stack-scripts/: 0 added, 0 changed, 1 removed\n'))
        self.assertFalse(os.path.exists(self.script_file(STACKS[0])))
        self.assertTrue(os.path.isfile(self.script_file(STACKS[1])))

    def test_curly_quotes_are_the_same_from_a_linux_and_a_mac_engine(self):
        # Of the byte 0x92 in an old stack, one makes U+0092, the other U+2019
        texts = [stack_scripts.render('ide/a.rev', 'stack_a', 'stack "a"', ['-- the button%ss script' % char])
                 for char in ('\x92', '\u2019')]
        self.assertEqual(texts[0], texts[1])
        self.assertIn('-- the button\u2019s script\n', texts[0])
        self.assertEqual(stack_scripts.WINDOWS_CHARS[0x93], '\u201c')
        self.assertNotIn(0x81, stack_scripts.WINDOWS_CHARS)


if __name__ == '__main__':
    unittest.main()
