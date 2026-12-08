"""The Dictionary's kept history (dictionary_functions.js, history_state):
the last 50 entries, the one shown last, and the one shown kept even when
Back went to an entry older than those 50."""
import json
import os
import shutil
import subprocess
import unittest
import urllib.parse

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
SCRIPT = os.path.join(REPO, 'ide', 'Documentation', 'html_viewer', 'js',
                      'dictionary_functions.js')

RUN = r'''
const s = require('fs').readFileSync(process.argv[1], 'utf8');
const i = s.indexOf('function history_state()');
const j = s.indexOf('function history_report()');
if (i < 0 || j < i) { console.log('missing'); process.exit(0); }
const kHistoryKept = Number(/kHistoryKept\s*=\s*(\d+)/.exec(s)[1]);
const dictionary_data = {docs: {a: {name: "L'x"}}};
const tState = {selected_api_id: 'a', history: {list: [], selected_index: 0}};
for (let k = 0; k < Number(process.argv[2]); k++)
    tState.history.list.push({name: 'e' + k, type: 'command'});
tState.history.selected_index = Number(process.argv[3]);
eval(s.slice(i, j));
console.log(history_state());
'''


def state(count, selected):
    out = subprocess.run(['node', '-e', RUN, SCRIPT, str(count), str(selected)],
                         capture_output=True, text=True, check=True).stdout.strip()
    return out


@unittest.skipUnless(shutil.which('node'), 'needs node')
class TestDictionaryHistory(unittest.TestCase):
    def names(self, count, selected):
        text = state(count, selected)
        self.assertNotEqual(text, 'missing')
        # what the IDE takes as safe to hand back to the page in quotes
        self.assertRegex(text, r'^[A-Za-z0-9%._~!*()-]+$')
        saved = json.loads(urllib.parse.unquote(text))
        self.assertEqual(saved['library'], "L'x")
        return [e['name'] for e in saved['entries']]

    def test_a_short_history_is_kept_whole_with_the_newest_last(self):
        self.assertEqual(self.names(3, 2), ['e0', 'e1', 'e2'])

    def test_the_entry_back_went_to_is_the_last(self):
        self.assertEqual(self.names(3, 0), ['e1', 'e2', 'e0'])

    def test_only_the_newest_fifty_are_kept(self):
        names = self.names(51, 50)
        self.assertEqual(len(names), 50)
        self.assertEqual((names[0], names[-1]), ('e1', 'e50'))

    def test_an_entry_shown_that_is_older_than_the_fifty_is_kept(self):
        names = self.names(51, 0)
        self.assertEqual(len(names), 50)
        self.assertEqual((names[0], names[-1]), ('e2', 'e0'))



class TestDictionaryHistoryCall(unittest.TestCase):
    """Every script the Dictionary's behaviour runs in its page ends in a
    string or gives none: the web IDE's browser widget stops with "Value is
    not of correct type ... browserEvaluateJavaScript" on a script whose
    value is not a string, and in the web IDE outside the caller's try (the
    Web IDE screenshots job of pull request 707): the call catches what the
    page throws and answers 'ok'."""

    def test_the_restore_call_ends_in_a_string(self):
        path = os.path.join(REPO, 'ide', 'Toolset', 'palettes', 'dictionary',
                            'behaviors', 'revdictionarybehavior.livecodescript')
        with open(path, encoding='utf-8', errors='replace') as handle:
            lines = [line for line in handle if 'history_restore(' in line and ' in widget ' in line]
        self.assertEqual(len(lines), 1)
        self.assertIn('do "try { history_restore(', lines[0])
        self.assertIn('''& "); } catch (e) {} 'ok'" in widget''', lines[0])


if __name__ == '__main__':
    unittest.main()
