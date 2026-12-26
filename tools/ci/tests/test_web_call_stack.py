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
(MCEmscriptenAsyncTryStack in engine/src/em-async.js, for
engine/src/em-callstack.cpp). Run in Node with a stand-in for the engine's
function:

- a function that calls itself until the stack is full comes back to the
  engine as any other does, with Chrome's and Safari's error and with
  Firefox's;
- it gets the number of calls that it is asked for;
- any other error still goes to the page: it would be a fault of the engine.

What the engine makes of it is tested on the web engine itself
(tests/lcs/core/execution/recursion-depth.livecodescript, by
tools/ci/web_tests.py). Skipped where Node is missing."""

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
        lib.MCEmscriptenAsyncTryStack(calls);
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
            'called': ['MCEmscriptenAsyncFillStack', [100]], 'thrown': None, 'deep': 100})

    def test_a_full_stack_comes_back(self):
        self.assertIsNone(self.result['full']['thrown'])
        self.assertTrue(self.result['full']['deep'])

    def test_a_full_stack_comes_back_in_firefox(self):
        self.assertIsNone(self.result['firefox']['thrown'])

    def test_any_other_error_goes_to_the_page(self):
        self.assertEqual(self.result['other']['thrown'], 'TypeError')
        self.assertEqual(self.result['trap']['thrown'], 'RuntimeError')


if __name__ == '__main__':
    unittest.main()
