#!/usr/bin/env python3
# Copyright (C) 2026 OXT-Beyond contributors.
#
# This file is part of OXT-Beyond.
#
# OXT-Beyond is free software; you can redistribute it and/or modify it
# under the terms of the GNU General Public License v3 as published by the
# Free Software Foundation.
#
# OXT-Beyond is distributed in the hope that it will be useful, but
# WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General
# Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

"""How the web engine tries how much of the browser's stack is left
(OXTEmscriptenAsyncTryStack in engine/src/em-async.js, for
engine/src/em-callstack.cpp). Run in Node with a stand-in for the engine's
function:

- a function that calls itself until the stack is full comes back to the
  engine as any other does, with Chrome's and Safari's error and with
  Firefox's;
- it gets the number of calls that it is asked for;
- any other error still goes to the page: it would be a fault of the engine.

And what the engine makes of it (engine/src/em-callstack.cpp), compiled with a
stand-in for the browser, whose stack is as large as the test says: how much it
keeps free for the last handler in a computer's browser and on an iPhone.

The web engine itself is tested by tools/ci/web_tests.py
(tests/lcs/core/execution/recursion-depth.livecodescript) and, with a phone's
stack, by tools/ci/mobile_web_check.py (mwcCalls). Skipped where Node, or the
compiler, is missing."""

import json
import os
import shutil
import subprocess
import tempfile
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
LIBRARY = os.path.join(REPO, 'engine', 'src', 'em-async.js')

NODE_HARNESS = r'''
const fs = require('fs');
const lib = {};
global.LibraryManager = { library: lib };
global.mergeInto = (target, obj) => Object.assign(target, obj);
eval(fs.readFileSync(process.argv[2], 'utf8'));
const out = {};
const tryWith = (engine, calls) => {
    let called = null;
    global.Module = { ccall: (name, type, types, args) => {
        called = [name, args];
        return engine(...args);
    } };
    try {
        lib.OXTEmscriptenAsyncTryStack(calls);
        return { called, thrown: null };
    } catch (e) {
        return { called, thrown: e.name };
    }
};
let deep = 0;
const fill = (calls) => { deep++; if (deep < calls) fill(calls); return deep; };
out.enough = tryWith(fill, 100);
out.enough.deep = deep;
deep = 0;
out.full = tryWith(fill, 1e9);
out.full.deep = deep > 1000 && deep < 1e9;
class InternalError extends Error {}
InternalError.prototype.name = 'InternalError';
out.firefox = tryWith(() => { throw new InternalError('too much recursion'); }, 100);
out.other = tryWith(() => { throw new TypeError('not a function'); }, 100);
out.trap = tryWith(() => { throw new WebAssembly.RuntimeError('unreachable'); }, 100);
console.log(JSON.stringify(out));
'''


class TryStack(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.result = None
        node = shutil.which('node')
        if not node:
            return
        with tempfile.TemporaryDirectory() as work:
            harness = os.path.join(work, 'harness.js')
            with open(harness, 'w', encoding='utf-8') as f:
                f.write(NODE_HARNESS)
            proc = subprocess.run([node, harness, LIBRARY], capture_output=True, text=True, timeout=60)
        if proc.returncode != 0:
            raise AssertionError(proc.stdout + proc.stderr)
        cls.result = json.loads(proc.stdout.strip().splitlines()[-1])

    def setUp(self):
        if self.result is None:
            self.skipTest('no Node')

    def test_it_asks_the_engine_for_that_many_calls(self):
        self.assertEqual(self.result['enough'], {
            'called': ['OXTEmscriptenAsyncFillStack', [100]], 'thrown': None, 'deep': 100})

    def test_a_full_stack_comes_back(self):
        self.assertIsNone(self.result['full']['thrown'])
        self.assertTrue(self.result['full']['deep'])

    def test_a_full_stack_comes_back_in_firefox(self):
        self.assertIsNone(self.result['firefox']['thrown'])

    def test_any_other_error_goes_to_the_page(self):
        self.assertEqual(self.result['other']['thrown'], 'TypeError')
        self.assertEqual(self.result['trap']['thrown'], 'RuntimeError')


# What em-callstack.cpp takes from the engine's headers
PREFIX = r'''
#include <stdint.h>
#include <stddef.h>
#define OXT_DLLEXPORT_DEF
template <class T, class U> inline T OXTMin(T a, U b) { return a < b ? a : T(b); }
template <class T, class U> inline T OXTMax(T a, U b) { return a > b ? a : T(b); }
extern "C" void OXTEmscriptenAsyncTryStack(uint32_t p_calls);
void OXTEmscriptenAsyncYielded(void);
uint32_t OXTCallStackGetTaken(void *p_here);
bool OXTEmscriptenIsCallStackFull(uint32_t p_taken, bool p_in_a_handler);
'''

# Reads numbers: how much of the engine's stack a handler finds taken, and how
# much of the browser's is left there, and whether it only asks to go on to one
# more thing in a thing. Says for each whether the stack is full,
# and how often the browser was tried so far.
STACK_HARNESS = r'''
#include "prefix.h"
#include <stdio.h>
extern "C" void OXTEmscriptenAsyncFillStack(uint32_t p_calls);
static uint32_t s_left = 0;
static int s_tries = 0;
extern "C" void OXTEmscriptenAsyncTryStack(uint32_t p_calls)
{
	// a call takes 3840 bytes, and one that does not fit is not made
	uint32_t t_fit = s_left / 3840;
	s_tries++;
	if (t_fit > 0)
		OXTEmscriptenAsyncFillStack(t_fit < p_calls ? t_fit : p_calls);
}
uint32_t OXTCallStackGetTaken(void *) { return 0; }
int main(void)
{
	uint32_t t_taken, t_in_a_handler;
	while (scanf("%u %u %u", &t_taken, &s_left, &t_in_a_handler) == 3)
	{
		bool t_full = OXTEmscriptenIsCallStackFull(t_taken, t_in_a_handler != 0);
		printf("%d %d\n", t_full ? 1 : 0, s_tries);
	}
	return 0;
}
'''
KB = 1024


class HowMuchIsKeptFree(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.work = None
        cxx = shutil.which('c++') or shutil.which('g++') or shutil.which('clang++')
        if not cxx:
            return
        cls.work = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.work.cleanup)
        for name, text in (('prefix.h', PREFIX), ('em-async.h', ''), ('globdefs.h', ''), ('callstack.h', ''),
                           ('harness.cpp', STACK_HARNESS)):
            with open(os.path.join(cls.work.name, name), 'w', encoding='utf-8') as f:
                f.write(text)
        # (a copy: the engine's own headers are beside the original)
        shutil.copy(os.path.join(REPO, 'engine', 'src', 'em-callstack.cpp'), cls.work.name)
        cls.program = os.path.join(cls.work.name, 'harness')
        proc = subprocess.run([cxx, '-std=c++17', '-I', cls.work.name, '-o', cls.program,
                               os.path.join(cls.work.name, 'harness.cpp'),
                               os.path.join(cls.work.name, 'em-callstack.cpp')],
                              capture_output=True, text=True, timeout=120)
        if proc.returncode != 0:
            raise AssertionError(proc.stdout + proc.stderr)

    def setUp(self):
        if self.work is None:
            self.skipTest('no C++ compiler')

    def ask(self, *places):
        """For each (taken, left), or (taken, left, True) for one more thing in
        a thing: whether the stack is full; and the tries."""
        proc = subprocess.run([self.program], input='\n'.join('%d %d %d' % (p + (0,))[:3] for p in places),
                              capture_output=True, text=True, timeout=60)
        self.assertEqual(proc.returncode, 0, proc.stderr)
        lines = [line.split() for line in proc.stdout.splitlines()]
        self.assertEqual(len(lines), len(places))
        return [line[0] == '1' for line in lines], [int(line[1]) for line in lines]

    def test_a_computers_browser_keeps_64_kb(self):
        # (what is left where the stack has grown that far since the last try)
        full, _ = self.ask((2000, 984 * KB), (60000, 70 * KB), (70000, 60 * KB))
        self.assertEqual(full, [False, False, True])

    def test_a_phone_keeps_no_more_than_it_has_for(self):
        # An iPhone's page: 150 KB when the first handler is called. Handlers
        # that had less than 64 KB went on before, and do
        full, _ = self.ask((2000, 150 * KB), (12000, 64 * KB), (16000, 40 * KB), (20000, 24 * KB), (24000, 15 * KB))
        self.assertEqual(full, [False, False, False, False, True])

    def test_a_phone_with_less_keeps_what_a_call_takes(self):
        full, _ = self.ask((2000, 70 * KB), (12000, 20 * KB), (16000, 15 * KB))
        self.assertEqual(full, [False, False, True])

    def test_a_thing_in_a_thing_goes_on_where_no_handler_would(self):
        # (so that it is the handler that is one too many, and not what is in
        # its value(): 56 KB of a computer's 64, 14 of a phone's 16)
        full, _ = self.ask((2000, 984 * KB), (60000, 60 * KB, 1), (64000, 60 * KB), (70000, 55 * KB, 1))
        self.assertEqual(full, [False, False, True, True])
        full, _ = self.ask((2000, 70 * KB), (12000, 15 * KB, 1), (16000, 15 * KB), (20000, 13 * KB, 1))
        self.assertEqual(full, [False, False, True, True])

    def test_it_is_tried_again_only_when_the_stack_has_grown(self):
        # 512 KB found less 64 KB, a sixteenth of it: 28 KB
        _, tries = self.ask((2000, 984 * KB), (2000 + 27 * KB, 800 * KB), (1000, 984 * KB), (2000, 984 * KB),
                            (1000 + 29 * KB, 800 * KB))
        self.assertEqual(tries, [1, 1, 1, 1, 2])

    def test_an_empty_stack_is_full(self):
        self.assertEqual(self.ask((2000, 0))[0], [True])


if __name__ == '__main__':
    unittest.main()
