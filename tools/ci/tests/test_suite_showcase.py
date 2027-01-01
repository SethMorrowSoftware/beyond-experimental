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
"""The xTalk Suite Showcase (tools/web-player/stacks/xTalk Suite
Showcase.oxtstack) held to the files it is made from, without a browser or
an engine:

- the committed stack is built from suite-showcase-stack.livecodescript:
  the stack file holds the script, as it is (a change there that was
  never built fails here), and the builder reads that file
- it shows every library the web engine links, and no other: its demos
  are the names of tools/web-ide/xtalk_web_libraries.py's KNOWN, so a
  fourteenth library fails here until it has a demo
- every demo has its line of the table, its code, its version and the
  handlers the stack dispatches to it, and a button for each label
- every suite handler it calls is one the suite has, when the suite is
  beside this checkout (XTALK_SUITE, or ../xtalk-suite)
- a demo whose library is missing says so and leaves the others alone:
  every library call that opens a demo is inside a try
- the stack carries no file and fetches nothing
- the page's handlers are the ones the builder gives the page, and the
  browser check calls no other
- it is offered: in the Stack Player's samples with its picture, in the
  player's README, and build_player.py --check runs its browser check
- no statement is too long for an iPhone's Safari

  python3 -m unittest discover -s tools/ci/tests
"""

import glob
import os
import re
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
CI = os.path.dirname(HERE)
REPO = os.path.dirname(os.path.dirname(CI))
PLAYER = os.path.join(REPO, 'tools', 'web-player')
TITLE = 'xTalk Suite Showcase'
STACK = os.path.join(PLAYER, 'stacks', TITLE + '.oxtstack')

sys.path.insert(0, CI)
sys.path.insert(0, PLAYER)
sys.path.insert(0, os.path.join(REPO, 'tools', 'web-ide'))
import suite_showcase_check  # noqa: E402

# A demo's name in the stack, and the library of the web engine it shows
LIBRARY_OF = {
    'box2d': 'box2dxt', 'box3d': 'box3dxt', 'render3d': 'render3dxt', 'audio': 'audioxt', 'midi': 'midixt',
    'gamepad': 'gamepadxt', 'datachannel': 'datachannelxt', 'sodium': 'sodiumxt', 'coin': 'coinxt',
    'barcode': 'barcodext', 'webp': 'webpxt', 'xlsx': 'xlsxt', 'spell': 'spellxt',
}
# The first letters of each library's handlers
PREFIXES = ('b2', 'b3', 'r3', 'au', 'midi', 'gp', 'dc', 'sx', 'cx', 'bc', 'wp', 'xl', 'spell')


def read(*parts):
    with open(os.path.join(REPO, *parts), encoding='utf-8') as f:
        return f.read()


def script():
    return read('tools', 'web-player', 'suite-showcase-stack.livecodescript')


def builder():
    return read('tools', 'web-player', 'suite-showcase.livecodescript')


def demos(text=None):
    m = re.search(r'^constant kDemos = "([a-z0-9,]+)"$', text or script(), re.M)
    assert m, 'kDemos'
    return m.group(1).split(',')


def handlers(text):
    return set(re.findall(r'^(?:private )?(?:on|command|function) (\w+)', text, re.M))


def strip_comments(text):
    """The script without its comments and its string literals"""
    out = []
    for line in text.split('\n'):
        line = re.sub(r'"[^"\n]*"', '""', line)
        out.append(line.split('--', 1)[0])
    return '\n'.join(out)


def body(text, kind, name):
    """A handler's lines, between its first and its end"""
    m = re.search(r'^(?:private )?%s %s\b.*?^end %s$' % (kind, name, name), text, re.M | re.S)
    assert m, name
    return m.group(0)


def info(demo, text=None):
    """A demo's line of ssInfo's table, as its eight items"""
    m = re.search(r'case "%s"\n\s+return "([^"\n]+)"' % demo, body(text or script(), 'function', 'ssInfo'))
    assert m, demo
    return m.group(1).split('|')


def suite_handlers():
    """Every handler of the twelve libraries in a checkout of the xTalk
    Suite, or None"""
    for root in (os.environ.get('XTALK_SUITE'), os.path.join(os.path.dirname(REPO), 'xtalk-suite')):
        if not root or not os.path.isdir(os.path.join(root, 'sodiumxt', 'src')):
            continue
        found = set()
        for member in LIBRARY_OF.values():
            sources = glob.glob(os.path.join(glob.escape(root), member, 'src', '*.lcb')) + \
                glob.glob(os.path.join(glob.escape(root), member, 'src', '*.livecodescript'))
            for path in sources:
                with open(path, encoding='utf-8', errors='replace') as f:
                    text = f.read()
                found |= set(re.findall(r'^public (?:foreign )?handler (\w+)', text, re.M))
                found |= set(re.findall(r'^(?:on|command|function) (\w+)', text, re.M))
        return found
    return None


def suite_calls(text):
    """The suite handlers a script calls: the names with a library's
    first letters that are not the script's own"""
    names = re.findall(r'\b((?:%s)[A-Z]\w+)' % '|'.join(PREFIXES), strip_comments(text))
    return set(names) - handlers(text)


class BuiltFromItsScript(unittest.TestCase):

    def test_the_stack_holds_the_script(self):
        with open(STACK, 'rb') as f:
            data = f.read()
        self.assertTrue(data.startswith(b'REVO'))
        text = script().split('\n', 1)[1].rstrip('\n')
        self.assertIn(text.encode('utf-8'), data,
                      'the committed stack is not built from suite-showcase-stack.livecodescript: '
                      'build it again (<engine> -ui tools/web-player/suite-showcase.livecodescript)')

    def test_the_measure_sees_a_stale_stack(self):
        with open(STACK, 'rb') as f:
            data = f.read()
        text = script().split('\n', 1)[1].rstrip('\n')
        self.assertNotIn((text + '\n-- changed').encode('utf-8'), data)

    def test_the_builder_reads_the_script_and_saves_the_stack(self):
        text = builder()
        self.assertIn('"suite-showcase-stack.livecodescript"', text)
        self.assertIn('"stacks/%s.oxtstack"' % TITLE, text)
        self.assertIn('$OXT_SUITE_SHOWCASE', text)
        self.assertEqual(script().split('\n', 1)[0], 'script "%s"' % TITLE)
        # a script that does not compile is a failed build, not a saved stack
        self.assertIn('does not compile', text)

    def test_the_stack_is_ascii(self):
        # the stack file holds the script as it is only if every character
        # is one byte in the engine's text and in UTF-8
        self.assertTrue(script().isascii())

    def test_the_stack_carries_no_file_and_fetches_nothing(self):
        text = strip_comments(script())
        for word in ('url', 'shell', 'launch', 'open socket', 'load'):
            self.assertNotRegex(text, r'(?<![\w.])%s\b' % word, word)
        # the two files it writes are the downloads a visitor asked for
        self.assertFalse(os.path.isdir(os.path.join(PLAYER, 'suite-showcase')))


class EveryWebLibrary(unittest.TestCase):

    def test_the_demos_are_the_web_engines_libraries(self):
        import xtalk_web_libraries
        self.assertEqual(sorted(LIBRARY_OF), sorted(demos()))
        self.assertEqual(sorted(LIBRARY_OF.values()), sorted(xtalk_web_libraries.KNOWN),
                         'the web engine links a library the showcase has no demo of (or the other way)')
        self.assertEqual(len(demos()), len(set(demos())))

    def test_the_measure_sees_a_library_without_a_demo(self):
        import xtalk_web_libraries
        self.assertNotEqual(sorted(LIBRARY_OF.values()), sorted(xtalk_web_libraries.KNOWN + ('newxt',)))
        self.assertEqual(demos('constant kDemos = "a,b"\n'), ['a', 'b'])

    def test_each_demo_calls_its_own_library(self):
        text = script()
        for demo, prefix in zip(demos(), PREFIXES):
            opened = strip_comments(body(text, 'command', 'ssOpen_' + demo))
            version = strip_comments(body(text, 'function', 'ssVersion'))
            self.assertRegex(opened + version, r'\b%s[A-Z]\w+' % prefix, demo)

    def test_every_suite_handler_it_calls_is_in_the_suite(self):
        have = suite_handlers()
        if have is None:
            self.skipTest('no xTalk Suite checkout beside this one (XTALK_SUITE)')
        called = suite_calls(script())
        self.assertGreater(len(called), 150)
        self.assertTrue(called <= have, sorted(called - have))

    def test_the_measure_sees_a_handler_the_suite_has_not(self):
        self.assertEqual(suite_calls('command a\n   get sxNoSuchThing(1) -- sxComment\n   put "sxText" into t\nend a\n'),
                         {'sxNoSuchThing'})
        self.assertEqual(suite_calls('command b2Mine\nend b2Mine\ncommand a\n   b2Mine\nend a\n'), set())


class EveryDemoIsWhole(unittest.TestCase):

    def test_a_line_of_the_table(self):
        for demo in demos():
            row = info(demo)
            self.assertEqual(len(row), 8, demo)
            name, what, colour, letters, buttons, hint, moves, sentence = row
            self.assertTrue(name and what and sentence, demo)
            self.assertRegex(colour, r'^#[0-9A-F]{6}$', demo)
            self.assertEqual(len(letters), 2, demo)
            self.assertIn(moves, ('true', 'false'), demo)
            self.assertTrue(1 <= len(buttons.split(',')) <= 4, demo)
            # the list's second line has room for about this much on a phone
            self.assertLessEqual(len(what), 20, demo)

    def test_no_two_demos_look_the_same(self):
        rows = [info(d) for d in demos()]
        for item in (0, 2, 3):
            self.assertEqual(len(set(r[item] for r in rows)), len(rows), item)

    def test_its_handlers(self):
        have = handlers(script())
        for demo in demos():
            for kind in ('ssOpen_', 'ssClose_', 'ssAct_'):
                self.assertIn(kind + demo, have)
            if info(demo)[6] == 'true':
                self.assertIn('ssTick_' + demo, have, 'a demo that moves has a tick')
            if not info(demo)[5]:
                self.assertNotIn('ssInput_' + demo, have, 'a demo with no field has nothing typed into it')

    def test_no_handler_of_a_demo_that_is_not_one(self):
        for name in handlers(script()):
            m = re.match(r'ss(?:Open|Close|Act|Tick|Press|Release|Input|Resize)_(\w+)$', name)
            if m:
                self.assertIn(m.group(1), demos(), name)

    def test_a_button_for_each_label(self):
        text = script()
        for demo in demos():
            count = len(info(demo)[4].split(','))
            acts = body(text, 'command', 'ssAct_' + demo)
            for n in range(1, count + 1):
                self.assertRegex(acts, r'(?m)^\s+case %d$|pNumber (?:is|=) %d\b|item pNumber of' % (n, n), '%s %d' % (demo, n))

    def test_its_code_and_its_version(self):
        text = script()
        code = body(text, 'function', 'ssCode')
        version = body(text, 'function', 'ssVersion')
        for demo in demos():
            self.assertIn('case "%s"' % demo, code)
            self.assertIn('case "%s"' % demo, version)

    def test_a_missing_library_is_said_not_thrown(self):
        text = script()
        opens = [m.start() for m in re.finditer(re.escape('dispatch ("ssOpen_" & sDemo) to me'), text)]
        self.assertEqual(len(opens), 2)
        for at in opens:
            # inside a try, whose catch says what is missing
            self.assertGreater(text.rindex('\n   try\n', 0, at), text.rfind('end try', 0, at))
            caught = text[at:text.index('end try', at)]
            self.assertIn('catch tError', caught)
            self.assertIn('ssMissing tError', caught)
        self.assertIn('did not start here', body(text, 'command', 'ssMissing'))
        version = body(text, 'function', 'ssVersion')
        self.assertLess(version.index('try'), version.index('switch'))
        # the engine has no handler to call, and no library to say so, until
        # the stack is open: nothing of the suite is called as it opens
        opening = strip_comments(body(text, 'on', 'preOpenStack'))
        self.assertNotRegex(opening, r'\b(?:%s)[A-Z]\w+' % '|'.join(PREFIXES))


class KeepsWhatAVisitorMade(unittest.TestCase):
    """The stage is made again when the window changes size or the look
    changes (a phone turned on its side). That closed the demo and opened
    it again: two joined peers were hung up, and rows added to the table
    were gone. And a workbook made before a row was added was the one
    downloaded after it."""

    def keeps(self):
        m = re.search(r'^constant kKeepsState = "([a-z0-9,]+)"$', script(), re.M)
        self.assertIsNotNone(m)
        return m.group(1).split(',')

    def test_a_restage_does_not_close_them(self):
        restage = body(script(), 'command', 'ssRestage')
        guard = restage.index('if sDemo is not among the items of kKeepsState then')
        close = restage.index('dispatch ("ssClose_" & sDemo) to me')
        self.assertLess(guard, close)
        self.assertEqual(restage[guard:close].count('\n'), 1)
        self.assertLess(close, restage.index('dispatch ("ssOpen_" & sDemo) to me'))

    def test_every_demo_but_the_three_worlds(self):
        self.assertEqual(sorted(self.keeps() + ['box2d', 'box3d', 'render3d']), sorted(demos()))

    def test_their_open_starts_nothing_twice(self):
        text = script()
        # each keeps what it has: it reads its state before it sets any
        for demo, state in (('audio', 'sAu["engine"]'), ('midi', 'tWas["out"]'), ('gamepad', 'sGp["virtual"]'),
                            ('datachannel', 'if tWas["a"] is not empty then'), ('sodium', 'if sSx["key"] is empty'),
                            ('coin', 'if sCx["words"] is empty'), ('barcode', 'if sBc["format"] is empty'),
                            ('webp', 'if sWp["quality"] is empty'), ('xlsx', 'if sXl["table"] is empty'),
                            ('spell', 'if sSp["speller"] is empty')):
            self.assertIn(demo, self.keeps())
            self.assertIn(state, body(text, 'command', 'ssOpen_' + demo), demo)

    def test_a_row_added_forgets_the_file(self):
        acts = body(script(), 'command', 'ssAct_xlsx')
        add = acts[acts.index('case 2'):acts.index('case 3')]
        self.assertLess(add.index('after sXl["table"]'), add.index('put empty into sXl["path"]'))
        save = acts[acts.index('case 3'):]
        self.assertLess(save.index('if sXl["path"] is empty then'), save.index('ssSave('))

    def test_the_check_changes_the_window(self):
        check = read('tools', 'ci', 'suite_showcase_check.py')
        for name in ('datachannel-kept-when-the-window-changes', 'xlsx-row-kept-when-the-window-changes',
                     'xlsx-download-has-the-added-row'):
            self.assertIn("ok('%s'" % name, check)


class LaidOutForEveryScreen(unittest.TestCase):

    def test_the_library_lays_it_out(self):
        text = script()
        opening = body(text, 'on', 'preOpenStack')
        self.assertLess(opening.index('try'), opening.index('mwStart'))
        self.assertIn('mwResponsive', opening)
        self.assertIn('mwApplyLayout', body(text, 'on', 'resizeStack'))
        self.assertIn('mwStop', body(text, 'on', 'closeStack'))

    def test_the_builder_gives_rules_for_each_class(self):
        text = builder()
        rules = body(text, 'function', 'threeRules')
        for word in ('phone', 'tablet', 'desktop'):
            self.assertIn('"%s="' % word, rules)
        self.assertGreater(text.count('threeRules('), 10)
        self.assertIn('set the mwLayout[tKey] of pObject to', text)
        for group in ('Nav', 'List', 'Top Bar', 'Demo'):
            self.assertIn('create group "%s"' % group, text)
        self.assertIn('mobileweb.livecodescript', text)

    def test_a_small_window_is_allowed(self):
        text = builder()
        self.assertRegex(text, r'set the minWidth of stack tName to 320\b')
        self.assertRegex(text, r'set the resizable of stack tName to true')

    def test_timers_name_their_stack(self):
        # an unqualified control in a handler a timer runs is looked for in
        # the defaultStack, which is another stack's when one is in front
        tick = body(script(), 'on', 'ssTick')
        self.assertIn('set the defaultStack to', tick)
        self.assertLess(tick.index('set the defaultStack to'), tick.index('dispatch'))


class ThePageAndItsCheck(unittest.TestCase):

    def page_handlers(self):
        m = re.search(r'set the cJavascriptHandlers of stack tName to (.*?)\n\n', builder(), re.S)
        self.assertIsNotNone(m)
        return re.findall(r'"(ss\w+)"', m.group(1))

    def test_the_pages_handlers_are_the_stacks(self):
        given = self.page_handlers()
        self.assertEqual(given, ['ssState', 'ssCheckOpen', 'ssCheckAct', 'ssCheckType', 'ssToggleTheme', 'ssBack',
                                 'ssToggleCode'])
        text = script()
        self.assertTrue(set(given) <= handlers(text))
        for name in given:
            # a private handler is not one the page can call
            self.assertNotRegex(text, r'(?m)^private (?:command|function) %s\b' % name)

    def test_the_check_calls_only_those(self):
        check = read('tools', 'ci', 'suite_showcase_check.py')
        called = set(re.findall(r"call\('(\w+)'", check))
        self.assertTrue(called)
        self.assertTrue(called <= set(self.page_handlers()), called)
        self.assertEqual(suite_showcase_check.NAME, TITLE)
        self.assertEqual(list(suite_showcase_check.DEMOS), demos())

    def test_the_state_says_what_the_check_reads(self):
        state = body(script(), 'function', 'ssState')
        check = read('tools', 'ci', 'suite_showcase_check.py')
        said = set(re.findall(r'"(\w+)="', state))
        self.assertIn('put "act" & tDemo & "="', state)
        said |= {'act1', 'act2', 'act3', 'act4'}
        read_ = set(re.findall(r"\bs(?:\.get\(|\[)'(\w+)'", check))
        self.assertGreater(len(read_), 10)
        self.assertTrue(read_ <= said, sorted(read_ - said))

    def test_the_state_reads_a_line(self):
        self.assertEqual(suite_showcase_check.parse_state('class=phone\nrect=0,0,390,664\nout=a=b\n'),
                         {'class': 'phone', 'rect': '0,0,390,664', 'out': 'a=b'})
        self.assertEqual(suite_showcase_check.rect('1,2,30,40'), [1, 2, 30, 40])


class Offered(unittest.TestCase):

    def test_in_the_stack_players_samples(self):
        import build_player
        sample = [s for s in build_player.SAMPLES if s['title'] == TITLE]
        self.assertEqual(len(sample), 1)
        self.assertEqual(sample[0]['files'], [TITLE + '.oxtstack'])
        self.assertEqual(sample[0]['image'], TITLE + '.webp')
        self.assertEqual(sample[0]['source'], 'stacks')
        self.assertIn('Phones', sample[0]['tags'])
        for name in (TITLE + '.oxtstack', TITLE + '.webp'):
            self.assertTrue(os.path.isfile(os.path.join(PLAYER, 'stacks', name)), name)
        with open(os.path.join(PLAYER, 'stacks', TITLE + '.webp'), 'rb') as f:
            head = f.read(30)
        self.assertEqual((head[:4], head[8:12]), (b'RIFF', b'WEBP'))
        # a lossy WebP's width, which the README holds to 960 at most
        self.assertEqual(head[12:16], b'VP8 ')
        self.assertLessEqual(int.from_bytes(head[26:28], 'little') & 0x3FFF, 960)

    def test_the_player_check_runs_its_check(self):
        text = read('tools', 'web-player', 'build_player.py')
        self.assertIn('import suite_showcase_check', text)
        call = text.index('suite_showcase_check.check_player(p, beats, site,')
        # in the browser that lets a page play sound, before it is closed
        launched = text.index("beats = p.chromium.launch(executable_path=executable, "
                              "args=['--autoplay-policy=no-user-gesture-required'])")
        self.assertLess(launched, call)
        self.assertLess(call, text.index('beats.close()'))
        self.assertIn('tools/ci/suite_showcase_check.py', text)

    def test_in_the_players_readme(self):
        readme = read('tools', 'web-player', 'README.md')
        self.assertIn('**%s**' % TITLE, readme)
        self.assertIn('## The %s' % TITLE, readme)
        self.assertIn('`suite-showcase.livecodescript`, `suite-showcase-stack.livecodescript`', readme)
        section = readme[readme.index('## The %s' % TITLE):readme.index('## The Render3D Tour')]
        for demo in demos():
            self.assertIn('| %s | %s |' % (info(demo)[0], LIBRARY_OF[demo]), section)
        for name in re.findall(r'`(ss\w+)`', section):
            self.assertIn(name, handlers(script()))

    def test_no_statement_is_too_long(self):
        sys.path.insert(0, HERE)
        import test_mobile_web_check
        measure = test_mobile_web_check.FitsAnIPhonesStack().longest_statement
        for text in (script(), builder()):
            self.assertLessEqual(measure(text), 30)


if __name__ == '__main__':
    unittest.main()
