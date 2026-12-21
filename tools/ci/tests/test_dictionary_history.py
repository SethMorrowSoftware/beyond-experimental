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


ASK = r'''
const s = require('fs').readFileSync(process.argv[1], 'utf8');
const i = s.indexOf('var kHistoryKept');
const j = s.indexOf('function history_restore_saved(');
if (i < 0 || j < i) { console.log(JSON.stringify('missing')); process.exit(0); }
const scenario = process.argv[2];
let now = 0;
let timers = [];
const Date = {now: () => now};
function setTimeout(f, ms) { timers.push({at: now + ms, f: f}); return timers.length; }
function advance(ms) {
    const end = now + ms;
    for (;;) {
        timers.sort((a, b) => a.at - b.at);
        if (!timers.length || timers[0].at > end) break;
        const t = timers.shift();
        now = t.at;
        t.f();
    }
    now = end;
}
var liveCode;
let asks = [];
let restored = 0;
function isRunningInLiveCodeBrowser() { return typeof liveCode !== 'undefined'; }
function history_restore_saved() { restored++; return true; }
const dictionary_data = {docs: {a: {name: 'x'}}};
const tState = {selected_api_id: 'a', history: {list: [{name: '$', type: 'keyword'}], selected_index: 0}};
eval(s.slice(i, j));
function handlers() {
    liveCode = {dictionaryHistoryWanted: function() { asks.push(now); },
                dictionaryHistory: function() {}};
}
if (scenario === 'late') {
    // the page shows its first entry before it has liveCode
    history_report();
    advance(700);
    handlers();
    advance(300);
    const before = asks.slice();
    history_restore('x', true);   // the IDE gives it
    advance(30000);
    console.log(JSON.stringify({before: before, asks: asks, restored: restored, timers: timers.length}));
} else if (scenario === 'lost') {
    // liveCode is there, but no ask is answered
    handlers();
    history_report();
    advance(60000);
    console.log(JSON.stringify({asks: asks, restored: restored, timers: timers.length}));
} else if (scenario === 'twice') {
    // asked twice and given twice: the first is kept
    handlers();
    history_report();
    advance(2500);
    history_restore('x', true);
    history_restore('y', true);
    advance(1000);
    console.log(JSON.stringify({asks: asks, restored: restored, timers: timers.length}));
} else if (scenario === 'slow') {
    // given its history before it has shown its first entry, which a
    // slow machine shows only after 15 s
    handlers();
    tState.history.selected_index = -1;
    history_restore('x', true);
    advance(15000);
    const before = restored;
    tState.history.selected_index = 0;
    advance(300);
    console.log(JSON.stringify({before: before, restored: restored, timers: timers.length}));
} else if (scenario === 'never') {
    // a page that never shows an entry is given it after a minute
    handlers();
    tState.history.selected_index = -1;
    history_restore('x', true);
    advance(59000);
    const before = restored;
    advance(1500);
    console.log(JSON.stringify({before: before, restored: restored, timers: timers.length}));
} else if (scenario === 'web') {
    // a page outside the IDE's browser: no liveCode, ever
    history_report();
    advance(60000);
    console.log(JSON.stringify({asks: asks, restored: restored, timers: timers.length}));
}
'''


def ask(scenario):
    out = subprocess.run(['node', '-e', ASK, SCRIPT, scenario],
                         capture_output=True, text=True, check=True).stdout.strip()
    return json.loads(out)


@unittest.skipUnless(shutil.which('node'), 'needs node')
class TestDictionaryHistoryAsk(unittest.TestCase):
    """The page asks the IDE for its history until it is given it
    (dictionary_functions.js, history_ask). It asked once, and only if
    liveCode was there as it showed its first entry; a page in a browser
    process of its own gets liveCode a moment later (CEF), so on a slow
    Windows machine the Dictionary opened on "$", not on the entry it
    showed last (the IDE tour's dictionary step, the nightly builds of
    2026-12-12)."""

    def test_a_page_that_gets_liveCode_late_still_asks(self):
        got = ask('late')
        self.assertNotEqual(got, 'missing')
        self.assertEqual(got['before'], [750])
        # given it, the page asks no more and leaves no timer behind
        self.assertEqual(got['asks'], [750])
        self.assertEqual(got['timers'], 0)

    def test_an_ask_not_answered_is_asked_again_for_a_while(self):
        got = ask('lost')
        self.assertEqual(got['asks'][0], 0)
        self.assertGreater(len(got['asks']), 1)
        gaps = [b - a for a, b in zip(got['asks'], got['asks'][1:])]
        self.assertTrue(all(gap >= 2000 for gap in gaps), gaps)
        # and then stops
        self.assertLessEqual(got['asks'][-1], 20000)
        self.assertEqual(got['timers'], 0)

    def test_history_given_twice_is_restored_once(self):
        got = ask('twice')
        self.assertEqual(got['restored'], 1)
        self.assertEqual(got['timers'], 0)

    def test_a_page_slow_to_show_its_first_entry_gets_its_history_after_it(self):
        # it waited ten seconds and then put the history back, and the
        # first entry, "$", was drawn over it a moment later
        got = ask('slow')
        self.assertEqual(got['before'], 0)
        self.assertEqual(got['restored'], 1)
        self.assertEqual(got['timers'], 0)

    def test_a_page_that_never_shows_an_entry_gets_it_after_a_minute(self):
        got = ask('never')
        self.assertEqual(got['before'], 0)
        self.assertEqual(got['restored'], 1)
        self.assertEqual(got['timers'], 0)

    def test_a_page_outside_the_ide_asks_nothing_and_stops_looking(self):
        got = ask('web')
        self.assertEqual(got['asks'], [])
        self.assertEqual(got['timers'], 0)


SHOWN = r'''
const s = require('fs').readFileSync(process.argv[1], 'utf8');
const i = s.indexOf('function displayEntryAtIndex(');
const j = s.indexOf('breadcrumb_draw();', i);
if (i < 0 || j < i) { console.log(JSON.stringify('missing')); process.exit(0); }
// the function as far as its first drawing, closed there
const body = s.slice(i, j) + '}';
let reports = 0;
let added = 0;
let tHistoryReady = process.argv[2] === 'ready';
const tState = {selected_api_id: 0, selected_entry_index: {0: 0}, data: [{id: 1}, {id: 2}]};
const $ = {session: {set: function() {}}};
function history_add() { added++; }
function history_report() { reports++; }
eval(body);
const first = displayEntryAtIndex(0);
console.log(JSON.stringify({first: first, reports: reports, added: added}));
'''


@unittest.skipUnless(shutil.which('node'), 'needs node')
class TestDictionaryHistoryFirstEntry(unittest.TestCase):
    """A page just loaded shows the entry that is already the selected
    one (the first library's first), and displayEntryAtIndex left there
    before it reported: a page the IDE's own call had missed never asked
    for its history, and the Dictionary opened on "$" (the IDE tour's
    dictionary step on Windows x64, 2026-12-13, whose page said "asked
    false, asking since never")."""

    def shown(self, state):
        out = subprocess.run(['node', '-e', SHOWN, SCRIPT, state],
                             capture_output=True, text=True, check=True).stdout.strip()
        return json.loads(out)

    def test_the_entry_already_selected_still_asks_for_the_history(self):
        got = self.shown('waiting')
        self.assertNotEqual(got, 'missing')
        self.assertEqual(got, {'first': 1, 'reports': 1, 'added': 1})

    def test_a_page_that_has_its_history_reports_nothing_for_the_same_entry(self):
        # as before: the same entry again changes nothing to report
        self.assertEqual(self.shown('ready'), {'first': 1, 'reports': 0, 'added': 1})

