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

"""Check in a browser the Dictionary that tools/pages/build_dictionary.py
made, as a reader of the GitHub Pages site meets it (Help > Dictionary
Online in the IDE opens it):

  python3 tools/pages/check_dictionary.py --site DIR [--out DIR]
      [--browser chromium|firefox|webkit] [--timeout S]

It serves DIR (the Dictionary's folder) over HTTP, opens its page and
checks that:
  - the page is titled "OXT-Beyond Dictionary" and nothing calls it
    LiveCode's: its title, its API menu and the APIs' names;
  - the API menu offers xTalk Script and xTalk Builder, and each lists as
    many entries as built_api.js has for it;
  - a search for "answer" lists the entries that have it in their name, in
    a syntax or in a synonym, and no other, "answer" itself first, and
    that one opens with its syntax;
  - the page asks for no file it does not have and throws no error;
  - it follows the reader's light or dark setting: light, the page is
    white and not dark; dark, it is dark (the class oxt-dark, a dark
    page); ?appearance=light in the address wins over a dark setting; and
    a page left open turns light when the setting does.

Screenshots go to --out (dictionary-script.png, dictionary-builder.png,
dictionary-dark.png).
Exit status 0 when every check passes, 1 when one fails, 2 when the check
cannot run. It needs Playwright (pip install playwright, then playwright
install chromium).
"""

import argparse
import functools
import html
import http.server
import json
import os
import sys
import threading

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import build_dictionary  # noqa: E402

SEARCH = 'answer'

# What the page's look is: whether the class oxt-dark is on it, and the
# colour of its page
LOOK = """() => ({dark: document.documentElement.classList.contains('oxt-dark'),
                 page: getComputedStyle(document.body).backgroundColor})"""


def is_dark(colour):
    """Whether a computed rgb()/rgba() colour is a dark one."""
    parts = [float(x) for x in colour[colour.index('(') + 1:colour.index(')')].split(',')[:3]]
    return sum(parts) / 3 < 64


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass


def serve(folder):
    server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), functools.partial(Quiet, directory=folder))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server


def expected_counts(site):
    with open(os.path.join(site, 'built_api.js'), encoding='utf-8') as f:
        return build_dictionary.check_data(f.read())


def listed(site, api, word):
    """The names, sorted, of the entries that a search for word lists in
    that API, found in built_api.js as the page finds them (collectSyntax
    in dictionary_functions.js): the word is in the entry's name, in one
    of its syntaxes or in a synonym, in capitals or not. So a search for
    "answer" lists the function remoteFileData(pAnswer) too."""
    with open(os.path.join(site, 'built_api.js'), encoding='utf-8') as f:
        docs = json.loads(f.read().split('=', 1)[1])['docs']
    found = []
    for entry in (e for a in docs if a.get('display name') == api for e in a.get('doc', [])):
        if not isinstance(entry, dict) or not entry.get('name'):
            continue
        said = [entry.get('display name', '')]
        for part in (entry.get('display syntax'), entry.get('synonyms')):
            said += part.values() if isinstance(part, dict) else part or []
        if word.lower() in html.unescape(' '.join(said)).lower():
            found.append(html.unescape(said[0]).strip())
    return sorted(found)


def run(site, out, browser_name, timeout):
    """The checks' results: a list of (name, passed, detail)."""
    from playwright.sync_api import sync_playwright, Error as PlaywrightError

    counts = expected_counts(site)
    results = []

    def check(name, ok, detail=''):
        results.append((name, bool(ok), detail))
        print('%s  %s%s' % ('PASS' if ok else 'FAIL', name, (': ' + detail) if detail else ''))

    server = serve(site)
    url = 'http://127.0.0.1:%d/index.html' % server.server_address[1]
    problems = []
    try:
        with sync_playwright() as p:
            browser = getattr(p, browser_name).launch()
            page = browser.new_page(viewport={'width': 1280, 'height': 800})
            page.set_default_timeout(timeout * 1000)
            page.on('pageerror', lambda e: problems.append('error: %s' % e))
            page.on('console', lambda m: problems.append('console %s: %s' % (m.type, m.text))
                    if m.type == 'error' else None)
            page.on('response', lambda r: problems.append('HTTP %d for %s' % (r.status, r.url))
                    if r.status >= 400 else None)
            page.on('requestfailed', lambda r: problems.append('no answer for %s' % r.url))
            try:
                page.goto(url)
                page.wait_for_function("() => document.querySelectorAll('#table_list tr').length > 0")
                title = page.title()
                check('the title', title.startswith(build_dictionary.TITLE), title)
                chooser = page.inner_text('#lcdoc_library_chooser_text').strip()
                menu = [a.strip() for a in page.locator('#lcdoc_library_chooser_list a').all_inner_texts()]
                check('the API menu', menu == [t for t, _ in build_dictionary.APIS] and chooser == 'xTalk Script',
                      'shows %r, offers %r' % (chooser, menu))
                said = ' '.join([title, chooser] + menu)
                check('nothing calls it LiveCode\'s', 'livecode' not in said.lower(), said)
                rows = page.locator('#table_list tr').count()
                check('xTalk Script lists its entries', rows == counts['xTalk Script'],
                      '%d rows, %d entries' % (rows, counts['xTalk Script']))
                if out:
                    page.screenshot(path=os.path.join(out, 'dictionary-script.png'))

                # (the list follows the box as a key is let go)
                page.fill('#ui_filer', SEARCH)
                page.press('#ui_filer', 'Enter')
                page.wait_for_function("(n) => { const r = document.querySelectorAll('#table_list tr');"
                                       " return r.length > 0 && r.length < n; }", arg=rows)
                names = [t.split('\t')[0].strip() for t in page.locator('#table_list tr').all_inner_texts()]
                want = listed(site, 'xTalk Script', SEARCH)
                wrong = sorted(set(names) ^ set(want))
                check('a search for "%s"' % SEARCH, names and names[0] == SEARCH and sorted(names) == want,
                      '%d rows, %d entries have it%s: %s' % (len(names), len(want), wrong and ', not in both: %s'
                                                             % ', '.join(wrong[:8]) or '', ', '.join(names[:8])))
                page.locator('#table_list tr').first.click()
                page.wait_for_function("() => document.querySelector('#api_entry') &&"
                                       " document.querySelector('#api_entry').innerText.indexOf('Syntax') >= 0")
                entry = page.inner_text('#api_entry')
                check('the "%s" entry opens' % SEARCH,
                      entry.strip().split('\n')[0].strip() == SEARCH and 'Syntax' in entry,
                      entry.strip().split('\n')[0][:60])

                page.fill('#ui_filer', '')
                page.press('#ui_filer', 'Enter')
                page.click('#dropdownMenu1')
                page.locator('#lcdoc_library_chooser_list a', has_text='xTalk Builder').click()
                page.wait_for_function("() => document.querySelector('#lcdoc_library_chooser_text')"
                                       ".innerText.trim() == 'xTalk Builder'")
                page.wait_for_function("(n) => document.querySelectorAll('#table_list tr').length == n",
                                       arg=counts['xTalk Builder'])
                check('xTalk Builder lists its entries', True,
                      '%d entries' % counts['xTalk Builder'])
                if out:
                    page.screenshot(path=os.path.join(out, 'dictionary-builder.png'))
                look = page.evaluate(LOOK)
                check('light, it is light', not look['dark'] and not is_dark(look['page']), str(look))
            except PlaywrightError as e:
                check('the page answers', False, str(e).split('\n')[0])
            check('no missing file or error', not problems, '; '.join(problems[:6]))

            # The reader's dark setting (prefers-color-scheme)
            dark = browser.new_page(viewport={'width': 1280, 'height': 800}, color_scheme='dark')
            dark.set_default_timeout(timeout * 1000)
            try:
                dark.goto(url)
                dark.wait_for_function("() => document.querySelectorAll('#table_list tr').length > 0")
                look = dark.evaluate(LOOK)
                check('dark, it is dark', look['dark'] and is_dark(look['page']), str(look))
                if out:
                    dark.fill('#ui_filer', SEARCH)
                    dark.press('#ui_filer', 'Enter')
                    dark.wait_for_function("(n) => document.querySelectorAll('#table_list tr').length < n",
                                           arg=counts['xTalk Script'])
                    dark.locator('#table_list tr').first.click()
                    dark.wait_for_function("() => document.querySelector('#api_entry') &&"
                                           " document.querySelector('#api_entry').innerText.indexOf('Syntax') >= 0")
                    dark.screenshot(path=os.path.join(out, 'dictionary-dark.png'))
                # a page left open follows the setting as it changes
                dark.emulate_media(color_scheme='light')
                dark.wait_for_function("() => !document.documentElement.classList.contains('oxt-dark')")
                look = dark.evaluate(LOOK)
                check('it turns light with the setting', not look['dark'] and not is_dark(look['page']), str(look))
                # the address wins over the setting, as in the IDE
                dark.emulate_media(color_scheme='dark')
                dark.goto(url + '?appearance=light')
                dark.wait_for_function("() => document.querySelectorAll('#table_list tr').length > 0")
                look = dark.evaluate(LOOK)
                check('?appearance=light wins over a dark setting', not look['dark'], str(look))
            except PlaywrightError as e:
                check('the dark page answers', False, str(e).split('\n')[0])
            browser.close()
    finally:
        server.shutdown()
    return results


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--site', required=True, help='the Dictionary\'s folder (build_dictionary.py --out)')
    ap.add_argument('--out', help='where to put the screenshots')
    ap.add_argument('--browser', choices=('chromium', 'firefox', 'webkit'), default='chromium')
    ap.add_argument('--timeout', type=int, default=60, help='seconds for each step (default 60)')
    args = ap.parse_args(argv)
    site = os.path.abspath(args.site)
    if not os.path.isfile(os.path.join(site, 'index.html')):
        print('check_dictionary.py: %s has no index.html' % site)
        return 2
    try:
        import playwright  # noqa: F401
    except ImportError:
        print('check_dictionary.py: Playwright is not installed')
        return 2
    if args.out:
        os.makedirs(args.out, exist_ok=True)
    try:
        results = run(site, args.out, args.browser, args.timeout)
    except build_dictionary.DictionaryError as e:
        print('check_dictionary.py: %s' % e)
        return 1
    failed = [r for r in results if not r[1]]
    print('%d check(s), %d failed' % (len(results), len(failed)))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
