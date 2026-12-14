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

"""What Simon met on the web (openxtalk.org, 2026-12-14): answer folder
in a web standalone, run in Chrome on a Mac, returned empty.

After a folder is picked Chrome asks "Upload 8 files to this site?" and
sends the input's "change" only when Upload is clicked. The file picker
(engine/src/em-dialog.js, LiveCodeDialog.pickFiles) took the page getting
its focus back, with no files a second later, for a cancel: a user who
read the question for more than a second got nothing, and the files that
came after were dropped. Now the focus only shows the dialog of the page
(Cancel and Choose Folder...), and "change" or "cancel" settle it.

The library runs in node in a page of plain objects, as
test_web_download_ios.py runs it. Skipped where Node is missing.

  python3 -m unittest discover -s tools/ci/tests
"""

import json
import os
import shutil
import subprocess
import tempfile
import unittest

CI = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = os.path.dirname(os.path.dirname(CI))
LIBRARY = os.path.join(REPO, 'engine', 'src', 'em-dialog.js')

# setup: active (a click the engine is answering), steps: what the user
# and the browser do, in order: "focus" (the picker closed and the page
# has its focus back), "wait" (1.5 s), "change" (the files came, as when
# Upload is clicked), "cancel" (the browser's cancel event), "choose"
# (Choose on the dialog of the page), "dialogcancel" (its Cancel)
NODE_HARNESS = r'''
const fs = require('fs');
const lib = {};
global.LibraryManager = { library: lib };
global.mergeInto = (target, obj) => Object.assign(target, obj);
const setup = JSON.parse(process.argv[3]);
const out = { resumed: 0, pickerOpened: 0, written: [], seen: [] };

function element(tag) {
    const listeners = {};
    return {
        tagName: tag, style: {}, parentNode: null, files: null,
        addEventListener: (type, f) => { (listeners[type] = listeners[type] || []).push(f); },
        fire: (type) => (listeners[type] || []).slice().forEach((f) => f({ type: type })),
        click: function () { if (this.tagName == 'INPUT') out.pickerOpened++; },
        removeChild: function (child) { child.parentNode = null; },
    };
}
const windowListeners = {};
global.window = {
    addEventListener: (type, f) => { (windowListeners[type] = windowListeners[type] || []).push(f); },
    removeEventListener: (type, f) => {
        windowListeners[type] = (windowListeners[type] || []).filter((g) => g !== f);
    },
};
const body = element('BODY');
let input = null;
body.appendChild = (child) => { child.parentNode = body; if (child.tagName == 'INPUT') input = child; };
global.document = {
    body: body, activeElement: body,
    createElement: (tag) => element(tag.toUpperCase()),
    contains: () => true,
};
Object.defineProperty(global, 'navigator', { value: {
    userActivation: { isActive: setup.active }
}, configurable: true });
global.FS = {
    mkdirTree: () => {},
    writeFile: (path, data) => out.written.push(path),
    utime: () => {},
};
global.LiveCodeAsync = { resume: () => { out.resumed++; } };
global.LiveCodeEvents = { givePointerBack: () => {} };

eval(fs.readFileSync(process.argv[2], 'utf8'));
const LCD = lib.$LiveCodeDialog;
global.LiveCodeDialog = LCD;
LCD._dialogs = {};

// The dialog of the page, as plain objects: its buttons call what the
// real one's do (Choose calls onChoose and stays open, Cancel closes it)
let dialog = null;
LCD.open = function (kind, type, title, message, buttons, text, onChoose, chooseButton) {
    const id = 1;
    const backdrop = element('DIV');
    backdrop.contains = () => false;
    backdrop.querySelectorAll = () => [];
    LCD._dialogs[id] = { open: true, button: -1, text: '', element: backdrop, focus: body };
    dialog = { title: title, message: message, buttons: buttons,
               click: (index) => {
                   if (onChoose && index == chooseButton) { onChoose(); return; }
                   const state = LCD._dialogs[id];
                   state.button = index;
                   LCD._close(id);
                   LiveCodeAsync.resume();
               } };
    return id;
};
LCD._close = function (id) { LCD._dialogs[id].open = false; };

function file(name) {
    return { name: name, webkitRelativePath: 'LaidBackCyclist/' + name, lastModified: 0,
             arrayBuffer: () => Promise.resolve(new ArrayBuffer(4)) };
}
function look(step) {
    const state = LCD._dialogs[id];
    out.seen.push({ step: step, open: state.open, resumed: out.resumed,
                    visible: state.element.style.visibility != 'hidden' });
}

const id = LCD.pickFiles('Pick a folder to list', '', false, true, '', 'Choose Folder…', 'Cancel');
out.dialog = { title: dialog.title, buttons: dialog.buttons };
if (!setup.active) dialog.click(1);
(async () => {
    for (const step of setup.steps) {
        if (step == 'focus') (windowListeners.focus || []).slice().forEach((f) => f({}));
        if (step == 'wait') await new Promise((r) => setTimeout(r, 1500));
        if (step == 'change') { input.files = [file('a.txt'), file('b.png')]; input.fire('change'); }
        if (step == 'cancel') input.fire('cancel');
        if (step == 'choose') dialog.click(1);
        if (step == 'dialogcancel') dialog.click(0);
        await new Promise((r) => setTimeout(r, 20));
        look(step);
    }
    const state = LCD._dialogs[id];
    out.button = state.button;
    out.text = state.text;
    console.log(JSON.stringify(out));
    process.exit(0);
})();
'''


def run(steps, active=True):
    node = shutil.which('node')
    work = tempfile.mkdtemp()
    try:
        harness = os.path.join(work, 'harness.js')
        with open(harness, 'w', encoding='utf-8') as f:
            f.write(NODE_HARNESS)
        proc = subprocess.run([node, harness, LIBRARY, json.dumps({'active': active, 'steps': steps})],
                              capture_output=True, text=True, encoding='utf-8', timeout=60)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    if proc.returncode != 0:
        raise AssertionError(proc.stdout + proc.stderr)
    return json.loads(proc.stdout.strip().splitlines()[-1])


class AFolderPickedInChrome(unittest.TestCase):

    def setUp(self):
        if not shutil.which('node'):
            self.skipTest('node is not installed')

    def test_upload_clicked_after_a_while_gives_the_folder(self):
        # Simon's: the picker closes, Chrome asks, the user reads, Upload
        out = run(['focus', 'wait', 'change'])
        self.assertEqual(out['seen'][1]['open'], True)
        self.assertEqual(out['seen'][1]['resumed'], 0)
        self.assertEqual(out['button'], 1)
        self.assertEqual(out['text'], '/uploads/LaidBackCyclist')
        self.assertEqual(out['written'], ['/uploads/LaidBackCyclist/a.txt',
                                          '/uploads/LaidBackCyclist/b.png'])
        self.assertEqual(out['resumed'], 1)

    def test_upload_clicked_at_once_is_as_before(self):
        out = run(['focus', 'change'])
        self.assertEqual(out['button'], 1)
        self.assertEqual(out['text'], '/uploads/LaidBackCyclist')
        self.assertEqual(out['resumed'], 1)

    def test_while_chrome_asks_the_dialog_of_the_page_shows_itself(self):
        out = run(['focus', 'wait'])
        self.assertFalse(out['seen'][0]['visible'])
        self.assertTrue(out['seen'][1]['visible'])
        self.assertTrue(out['seen'][1]['open'])
        # with the engine's title and its two buttons
        self.assertEqual(out['dialog'], {'title': 'Pick a folder to list',
                                         'buttons': ['Cancel', 'Choose Folder…']})

    def test_the_browser_s_cancel_is_a_cancel_as_before(self):
        out = run(['focus', 'cancel'])
        self.assertEqual(out['button'], -1)
        self.assertEqual(out['text'], '')
        self.assertEqual(out['resumed'], 1)
        out = run(['focus', 'wait', 'cancel'])
        self.assertEqual(out['button'], -1)
        self.assertEqual(out['resumed'], 1)

    def test_a_browser_that_never_sends_cancel_leaves_a_way_out(self):
        out = run(['focus', 'wait', 'dialogcancel'])
        self.assertEqual(out['button'], 0)
        self.assertEqual(out['text'], '')
        self.assertEqual(out['resumed'], 1)

    def test_choose_again_opens_the_picker_again(self):
        out = run(['focus', 'wait', 'choose', 'change'])
        self.assertEqual(out['pickerOpened'], 2)
        self.assertEqual(out['text'], '/uploads/LaidBackCyclist')
        self.assertEqual(out['resumed'], 1)

    def test_without_a_click_the_dialog_asks_first_and_waits_the_same(self):
        out = run(['focus', 'wait', 'change'], active=False)
        self.assertEqual(out['pickerOpened'], 1)
        self.assertEqual(out['seen'][1]['open'], True)
        self.assertEqual(out['text'], '/uploads/LaidBackCyclist')
        self.assertEqual(out['resumed'], 1)


if __name__ == '__main__':
    unittest.main()
