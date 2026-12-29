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

"""Check the IDE stack patch tool itself, on a small stack made for it.

  python3 tools/ci/ide_stack_patch_check.py <development engine>

tools/oxt/ide-stack-patch.sh --check says whether the patches of
tools/oxt/ide-stack-patches are applied to the IDE's stacks. It says
nothing of what the tool does with patches those stacks do not have, above
all with two patches that change the same line one after the other. Until
December 2026 the second one could be applied once, and from then on every
run failed on the first, whose text was gone (forum, bwmilby).

The check makes a stack with two buttons, runs the tool on it with patch
files of its own, and reads what the tool prints, its exit code and the
stack's scripts and labels afterwards:

  - a patch, and a later file that changes the same line and the same
    property again: applied one after the other, applied in one run, left
    alone by the next run, and passed by --check;
  - a later file that puts the first text back, and one that writes an
    earlier patch's text again: left alone by the next run;
  - the second change in a file that comes before the first one's: not
    applied, the stack left as it was, and the message says which file to
    rename;
  - a text that neither patch wrote: still a failure.

Needs no display. Exit status 0 when every check passed, 1 otherwise;
under GitHub Actions a failure is an annotation.
"""

import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
TOOL = os.path.join(REPO, 'tools', 'oxt', 'ide-stack-patch.livecodescript')

# Makes the stack, or writes its scripts and labels to stdout
HELPER = '''script "patchCheckHelper"
on startup
   local tFile, tScript, tMain
   set the lockMessages to true
   put $PATCH_CHECK_STACK into tFile
   try
      if $PATCH_CHECK_MAKE is "1" then
         put "on mouseUp" & return & "   send " & quote & "first" & quote & " to me" & return & "end mouseUp" & return into tScript
         create invisible stack "patchCheck"
         set the defaultStack to "patchCheck"
         repeat for each item tName in "one,two"
            create button tName
            set the label of button tName to "old"
            set the script of button tName to tScript
         end repeat
         save stack "patchCheck" as tFile
         if the result is not empty then
            throw the result
         end if
      else
         put the short name of stack tFile into tMain
         repeat for each item tName in "one,two"
            put the script of button tName of card 1 of stack tMain into tScript
            write tName & "=" & the label of button tName of card 1 of stack tMain & "/" & word 2 of line 2 of tScript & return to stdout
         end repeat
      end if
   catch tError
      write "FATAL " & line 1 of tError & return to stdout
      quit 2
   end try
   quit 0
end startup
'''


def change(before, after, button='button "one" of card 1'):
    """A script patch and the text of a property patch: the line and the
    label of the button, from `before` to `after`"""
    script = ('file: Toolset/x.rev\nobject: %s\nreplace:\n|   send "%s" to me|\nwith:\n|   send "%s" to me|\n'
              % (button, before[0], after[0]))
    label = 'file: Toolset/x.rev\nobject: %s\nproperty: label\nfrom: %s\nto: %s\n' % (button, before[1], after[1])
    return script, label


class Check:

    def __init__(self, engine, folder):
        self.engine = engine
        self.root = os.path.join(folder, 'ide')
        self.patches = os.path.join(folder, 'patches')
        self.stack = os.path.join(self.root, 'Toolset', 'x.rev')
        self.helper = os.path.join(folder, 'helper.livecodescript')
        os.makedirs(os.path.dirname(self.stack))
        os.makedirs(self.patches)
        with open(self.helper, 'w', encoding='utf-8') as f:
            f.write(HELPER)
        self.failures = 0

    def run(self, script, **env):
        done = subprocess.run([self.engine, '-ui', script], env=dict(os.environ, **env), timeout=60,
                              stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        return done.returncode, done.stdout.decode('utf-8', 'replace')

    def make(self, files):
        """A new stack, and these patch files"""
        if os.path.exists(self.stack):
            os.remove(self.stack)
        code, out = self.run(self.helper, PATCH_CHECK_MAKE='1', PATCH_CHECK_STACK=self.stack)
        if code or not os.path.isfile(self.stack):
            sys.exit('the stack could not be made (exit %s): %s' % (code, out))
        self.write(files)

    def write(self, files):
        for name in os.listdir(self.patches):
            os.remove(os.path.join(self.patches, name))
        for name, (script, label) in files.items():
            for kind, text in (('script', script), ('zlabel', label)):
                with open(os.path.join(self.patches, '%s-%s.txt' % (name, kind)), 'w', encoding='utf-8') as f:
                    f.write(text)

    def expect(self, what, code, says, state, only_check=False, unchanged=False):
        """Runs the tool: its exit code, what it prints of each patch (in
        order) and what the stack has afterwards"""
        with open(self.stack, 'rb') as f:
            before = f.read()
        got, out = self.run(TOOL, OXT_PATCH_ROOT=self.root, OXT_PATCH_DIR=self.patches,
                            OXT_PATCH_CHECK='1' if only_check else '')
        lines = [line for line in out.split('\n') if line.startswith('PATCH ')]
        with open(self.stack, 'rb') as f:
            after = f.read()
        _, has = self.run(self.helper, PATCH_CHECK_STACK=self.stack)
        problems = []
        if got != code:
            problems.append('exit code %s, not %s' % (got, code))
        if len(lines) != len(says):
            problems.append('%d patches, not %d' % (len(lines), len(says)))
        for line, end in zip(lines, says):
            if not (line.endswith('| ' + end) or (end.startswith('...') and line.endswith(end[3:]))):
                problems.append('"%s" does not end in "%s"' % (line, end))
        if has.split() != state.split():
            problems.append('the stack has %s, not %s' % (' '.join(has.split()), state))
        if unchanged and before != after:
            problems.append('the stack file changed')
        print('%s  %s' % ('FAILED' if problems else 'ok    ', what))
        if problems:
            self.failures += 1
            print(out)
            for problem in problems:
                if os.environ.get('GITHUB_ACTIONS') == 'true':
                    print('::error::IDE stack patch tool: %s: %s' % (what, problem))
                else:
                    print('        ' + problem)


def main():
    if len(sys.argv) != 2 or not os.access(sys.argv[1], os.X_OK):
        sys.exit('usage: %s <development engine>' % sys.argv[0])
    engine = os.path.abspath(sys.argv[1])
    # the word the button's script sends, and its label
    old, mid, new = ('first', 'old'), ('second', 'mid'), ('third', 'new')
    first = change(old, mid)
    second = change(mid, new, 'button 1 of card 1')     # the same button by another name
    done = 'already applied'
    with tempfile.TemporaryDirectory(prefix='ide-stack-patch-check-') as folder:
        check = Check(engine, folder)

        # One file after the other
        check.make({'b1': first})
        check.expect('one patch', 0, ['applied'] * 2, 'one=mid/"second" two=old/"first"')
        check.write({'b1': first, 'b2': second})
        again = [done + ', and changed again by b2-script.txt', done + ', and changed again by b2-zlabel.txt #1']
        both = 'one=new/"third" two=old/"first"'
        check.expect('a later patch of the same line and property', 0, [done, done, 'applied', 'applied'], both)
        check.expect('the next run', 0, again + [done, done], both, unchanged=True)
        check.expect('--check', 0, again + [done, done], both, only_check=True, unchanged=True)

        # Both in one run
        check.make({'b1': first, 'b2': second})
        check.expect('both patches in one run', 0, ['applied'] * 4, both)
        check.expect('the run after it', 0, again + [done, done], both, unchanged=True)

        # A later patch that puts the first text back
        check.make({'b1': first})
        check.expect('one patch, to be put back', 0, ['applied'] * 2, 'one=mid/"second" two=old/"first"')
        check.write({'b1': first, 'b2': change(mid, old)})
        both = 'one=old/"first" two=old/"first"'
        check.expect('a later patch that puts it back', 0, [done, done, 'applied', 'applied'], both)
        check.expect('the run after that', 0, again + [done, done], both, unchanged=True)

        # Two later patches, the last of which writes the first one's text again
        check.make({'b1': first, 'b2': second, 'b3': change(new, mid)})
        both = 'one=mid/"second" two=old/"first"'
        # (once b1 is applied, b2 and b3 together change nothing)
        check.expect('there and back in one run', 0,
                     ['applied', 'applied', done + ', and changed again by b3-script.txt',
                      done + ', and changed again by b3-zlabel.txt #1', done, done], both)
        check.expect('the run after there and back', 0,
                     [done, done, done + ', and changed again by b3-script.txt',
                      done + ', and changed again by b3-zlabel.txt #1', done, done], both, unchanged=True)

        # The second change in a file that comes first
        check.make({'b1': first})
        check.expect('one patch, before the wrong order', 0, ['applied'] * 2, 'one=mid/"second" two=old/"first"')
        check.write({'b1': first, 'a2': second})
        advice = '...: a2-%s changes what this patch writes, and comes before it; rename a2-%s to come after b1-%s'
        check.expect('a patch in a file that comes before the one it changes', 1,
                     ['applied', 'applied', advice % ('script.txt', 'script.txt', 'script.txt'),
                      advice % ('zlabel.txt #1', 'zlabel.txt', 'zlabel.txt')],
                     'one=mid/"second" two=old/"first"', unchanged=True)

        # A text that no patch wrote
        check.make({'b1': change(new, mid)})
        check.expect('a text that is not there', 1,
                     ['FAILED the text to replace occurs 0 time(s) and the replacement 0 time(s)',
                      'FAILED the property is neither the from: nor the to: value but: old'],
                     'one=old/"first" two=old/"first"', unchanged=True)
        check.write({'b1': change(new, mid), 'b2': second})
        check.expect('nor does a later patch that is not applied excuse it', 1,
                     ['FAILED the text to replace occurs 0 time(s) and the replacement 0 time(s)',
                      'FAILED the property is neither the from: nor the to: value but: old'] * 2,
                     'one=old/"first" two=old/"first"', unchanged=True)
    print('IDE stack patch tool: %s' % ('FAILED (%d problem(s))' % check.failures if check.failures else 'passed'))
    return 1 if check.failures else 0


if __name__ == '__main__':
    sys.exit(main())
