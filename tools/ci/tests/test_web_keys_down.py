"""The keysDown in a page (engine/src/em-event.js).

A key's keycode there is its character's, and Shift changes that: "w" goes
down as 119 and, let go of with Shift held, comes up as 87. Until the key
that went down was remembered, 119 stayed in the keysDown until w was
pressed and let go of again: a game's player walked on with no hand on the
keyboard.

Tested here: the engine's own functions under node (skipped without it).
The check in a browser is web_check.py's ("the keysDown let go of w").
"""

import json
import os
import shutil
import subprocess
import unittest

REPO = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))
NODE = shutil.which('node')
EVENT_JS = os.path.join(REPO, 'engine', 'src', 'em-event.js')

HARNESS = r'''
var fs = require('fs');
var given = process.argv.slice(-2);
var source = fs.readFileSync(given[0], 'utf8');
var LiveCodeAsync = {delay: function() {}, resume: function() {}};
var Module = {ccall: function() { return 0; }};
var LiveCodeClipboard = {beginKey: function() {}};
var library = null;
var LibraryManager = {library: {}};
var mergeInto = function(to, from) { library = from; };
eval(source);
var E = library.$LiveCodeEvents;
eval('var LiveCodeEvents = E');
E._cancelMenu = function() {};
var posted = [];
E._postKeyPress = function(stack, mods, char_code, key_code, state) { posted.push([key_code, state]); };
E._getStackForCanvas = function() { return 1; };
E._inputelement = {value: ''};
LiveCodeAsync.delay = function(f) { f(); };
var out = [];
JSON.parse(given[1]).forEach(function(step) {
  if (step[0] == 'blur') {
    E._handleWindowBlur();
  } else if (step[0] == 'mac') {
    E._isMac = true;
  } else {
    var mods = step[3] || '';
    E._handleKeyboardEvent({type: step[0], key: step[1], code: step[2], location: 0, keyCode: 0,
      isComposing: false, repeat: mods.indexOf('r') >= 0, shiftKey: mods.indexOf('s') >= 0,
      altKey: false, ctrlKey: false, metaKey: mods.indexOf('m') >= 0,
      preventDefault: function() {}});
  }
  out.push(Object.keys(E._keysDown).map(Number));
});
console.log(JSON.stringify([out, posted]));
'''


@unittest.skipUnless(NODE, 'node is not installed')
class KeysDown(unittest.TestCase):

    def run_keys(self, *steps):
        done = subprocess.run([NODE, '-e', HARNESS, EVENT_JS, json.dumps(steps)], capture_output=True,
                              text=True, timeout=60)
        self.assertEqual(done.returncode, 0, done.stderr)
        return json.loads(done.stdout)

    def down(self, *steps):
        return self.run_keys(*steps)[0]

    def test_a_key_and_its_release(self):
        self.assertEqual(self.down(('keydown', 'w', 'KeyW'), ('keyup', 'w', 'KeyW')), [[119], []])

    def test_let_go_of_with_shift_held(self):
        self.assertEqual(self.down(('keydown', 'w', 'KeyW'), ('keydown', 'Shift', 'ShiftLeft', 's'),
                                   ('keyup', 'W', 'KeyW', 's'), ('keyup', 'Shift', 'ShiftLeft')),
                         [[119], [119, 65505], [65505], []])

    def test_pressed_with_shift_and_let_go_of_without(self):
        self.assertEqual(self.down(('keydown', 'W', 'KeyW', 's'), ('keyup', 'w', 'KeyW')), [[87], []])

    def test_a_digit(self):
        self.assertEqual(self.down(('keydown', '1', 'Digit1'), ('keyup', '!', 'Digit1', 's')), [[49], []])

    def test_other_keys_stay_down(self):
        self.assertEqual(self.down(('keydown', 'w', 'KeyW'), ('keydown', 'd', 'KeyD'),
                                   ('keyup', 'W', 'KeyW', 's'))[-1], [100])

    def test_a_repeat_after_shift_is_one_key(self):
        self.assertEqual(self.down(('keydown', 'w', 'KeyW'), ('keydown', 'W', 'KeyW', 'sr'),
                                   ('keyup', 'W', 'KeyW', 's')), [[119], [87], []])

    def test_the_keypad(self):
        # Windows lets Shift go for the moment, and the 4 is an arrow
        self.assertEqual(self.down(('keydown', '4', 'Numpad4'), ('keyup', 'ArrowLeft', 'Numpad4')), [[52], []])

    def test_two_keys_of_one_character(self):
        one, two = ('keydown', '1', 'Numpad1'), ('keydown', '1', 'Digit1')
        # one of them repeats with Shift: the other is still down
        self.assertEqual(self.down(one, two, ('keydown', '!', 'Digit1', 'sr'), ('keyup', '!', 'Digit1', 's'),
                                   ('keyup', '1', 'Numpad1')), [[49], [49], [33, 49], [49], []])
        self.assertEqual(self.down(one, two, ('keyup', '1', 'Digit1'), ('keyup', '1', 'Numpad1')),
                         [[49], [49], [49], []])

    def test_after_cmd_another_key_comes_up(self):
        # KeyB's own release is never heard; the next press and release of a b are
        self.assertEqual(self.down(('mac',), ('keydown', 'b', 'KeyB', 'm'), ('keyup', 'Meta', 'MetaLeft'),
                                   ('keydown', 'b', 'Other'), ('keyup', 'b', 'Other'))[-1], [])

    def test_one_that_comes_up_as_no_key_at_all(self):
        self.assertEqual(self.down(('keydown', 'e', 'KeyE'), ('keyup', 'Dead', 'KeyE')), [[101], []])

    def test_with_no_code_as_before(self):
        # an on-screen keyboard says none, and a key of it is its character
        for none in ('', None, 'Unidentified'):
            self.assertEqual(self.down(('keydown', 'w', none), ('keydown', 'd', none), ('keyup', 'w', none)),
                             [[119], [100, 119], [100]])

    def test_leaving_the_page(self):
        self.assertEqual(self.down(('keydown', 'w', 'KeyW'), ('blur',), ('keydown', 'd', 'KeyD'),
                                   ('keyup', 'W', 'KeyW', 's')), [[119], [], [100], [100]])

    def test_cmd_takes_its_keys_up(self):
        self.assertEqual(self.down(('mac',), ('keydown', 'Meta', 'MetaLeft', 'm'), ('keydown', 'b', 'KeyB', 'm'),
                                   ('keyup', 'Meta', 'MetaLeft'))[-1], [])

    def test_the_messages_are_as_they_were(self):
        # rawKeyDown 119, then rawKeyUp 87: the stack's messages name the
        # character that each event had
        self.assertEqual(self.run_keys(('keydown', 'w', 'KeyW'), ('keyup', 'W', 'KeyW', 's'))[1],
                         [[119, 0], [87, 1]])


if __name__ == '__main__':
    unittest.main()
