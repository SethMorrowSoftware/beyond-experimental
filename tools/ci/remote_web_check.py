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

"""Beyond Remote's stack client in a web standalone (EXPERIMENTAL).

  python3 tools/ci/remote_web_check.py --runtime DIR --engine FILE
      (--server-zip FILE | --server-engine FILE) [--browser B]
      [--work DIR] [--timeout SECONDS]

A stack front end built for the web is the case Beyond Remote is for: the
page and the stack are given to anyone, and what the application does
stays on the server. This builds a web standalone of
tools/ci/remote-check/web-probe.livecodescript with the JSON Codec and
Beyond Remote client libraries, as tools/ci/web_check.py builds its probe
without the IDE (--runtime: the web runtime folder; --engine: a
development engine, which writes the standalone's startup data), puts it
in the site folder of a kit (tools/remote/remote_kit.py make) and serves
the kit with the kit's try-out server and the server engine, so the
standalone and remote.lc come from one address, as they would on a real
site. A headless browser opens the page and the probe calls the server
from inside the web engine: calls, the errors, a sign-in kept by the
browser's cookie (which the page's script cannot read), calls that do
not wait, and a call made during another.

Then, from outside: the cookie the browser holds is HttpOnly, and
nothing the standalone is made of (its page, its .js, standalone.zip
with the stack and the libraries in it) holds a line of the private
application script.

The exit status is 1 when anything is wrong. Needs the Python package
playwright and its browser, as web_check.py does.
"""

import argparse
import os
import shutil
import sys
import tempfile
import threading
import time
import zipfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(REPO, 'tools', 'remote'))

import remote_check  # noqa: E402
import remote_kit  # noqa: E402
import web_check  # noqa: E402
from web_check import CheckError, annotate, log, summary  # noqa: E402

PROBE_SCRIPT = os.path.join(HERE, 'remote-check', 'web-probe.livecodescript')
LIBRARIES = (os.path.join(REPO, 'extensions', 'script-libraries', 'jsoncodec', 'jsoncodec.livecodescript'),
             os.path.join(REPO, 'extensions', 'script-libraries', 'remoteclient', 'remoteclient.livecodescript'))

# The probe's cases, in the order it runs them
CASES = ('where', 'libraries', 'call', 'headers-put-back', 'unexposed', 'application-error', 'script-error',
         'before-sign-in', 'wrong-password', 'sign-in', 'cookie-not-readable', 'signed-in-call', 'hello',
         'async-queued', 'async-in-order', 'first-call-answered', 'second-call-refused-or-after', 'sign-out',
         'after-sign-out', 'no-such-page')


# The screen player as the stack of a second web standalone: its own
# script as it is, with a driver for a script library
PLAYER_SCRIPT = os.path.join(REPO, 'tools', 'remote', 'player', 'remote-player.livecodescript')
PLAYER_DRIVER = os.path.join(HERE, 'remote-check', 'web-player-driver.livecodescript')
PLAYER_HOSTILE = ('script-key', 'behavior-key', 'html-key', 'kind', 'name-quote', 'name-own', 'call-words', 'many',
                  'set-stranger', 'not-a-screen', 'image-not-picture', 'table-tab', 'errors-on-label')
PLAYER_CASES = (('where', 'opens', 'libraries', 'first-screen', 'quote', 'bad-value', 'next-screen', 'back',
                 'hostile-plain') + tuple('refused-' + name for name in PLAYER_HOSTILE)
                + ('markup', 'press-sends-values', 'kinds', 'kinds-press', 'errors', 'no-scripts'))
# Names that only the screens sample's private script has
PLAYER_SECRETS = ('kGoldExtra', 'kSatinExtra', 'saTotal', 'saProblem', 'ScreensApp')
PLAYER_CONTROL = 'The server sent a screen this player will not show'


def cases_problems(probes, done, cases=None):
    """What is wrong with what the probe reported: {case: [(word, detail)]}
    and the "done" lines."""
    problems = []
    if not done:
        problems.append('the probe did not finish')
    elif done[0] != '0':
        problems.append('the probe counted %s failures' % done[0])
    cases = CASES if cases is None else cases
    for case in cases:
        seen = probes.get(case)
        if not seen:
            problems.append('%s: the probe did not report it' % case)
        elif len(seen) > 1:
            problems.append('%s: reported %d times: %s' % (case, len(seen), seen))
        elif seen[0][0] != 'ok':
            problems.append('%s: %s %s' % (case, seen[0][0], seen[0][1]))
    for case, seen in sorted(probes.items()):
        if case not in cases:
            problems.append('%s: a case this check does not know: %s' % (case, seen))
    return problems


# Names that only the private application script has. (remote_check.SECRETS
# also has its numbers, which are too short to look for in an engine of
# tens of megabytes.)
SECRET_NAMES = tuple(x for x in remote_check.SECRETS if x[:1].isalpha() and len(x) >= 6)
# Words of the probe's own script, which the standalone does hold: finding
# them shows that the look below can see into the standalone at all
CONTROL = 'second-call-refused-or-after'


def inflated(data):
    """data as the engine reads a standalone's startup data: its length in
    four bytes, then the stack and its libraries deflated without a header
    (engine/src/deploy_capsule.cpp). Empty when data is not that."""
    for start in (4, 0):
        try:
            out = zlib.decompressobj(-15).decompress(data[start:])
        except zlib.error:
            continue
        if out:
            return out
    return b''


def given_out_problems(site, secrets=SECRET_NAMES, control=CONTROL):
    """Nothing a browser is given holds the application script's secrets:
    every file of the site, and every file inside standalone.zip (the
    stack and its libraries are in its startup data), as it is and
    inflated. control must be found, or this could not see the stack."""
    problems, saw_control = [], []

    def look(name, data):
        for text in (data, inflated(data)):
            for secret in secrets:
                if secret.encode('utf-8') in text or secret.encode('utf-16-le') in text:
                    what = '%s holds %s of the application script' % (name, secret)
                    if what not in problems:
                        problems.append(what)
            if control.encode('utf-8') in text or control.encode('utf-16-le') in text:
                saw_control.append(name)

    for where, _, names in os.walk(site):
        for name in sorted(names):
            path = os.path.join(where, name)
            shown = os.path.relpath(path, site).replace(os.sep, '/')
            with open(path, 'rb') as f:
                data = f.read()
            look(shown, data)
            if name.lower().endswith('.zip'):
                with zipfile.ZipFile(path) as z:
                    for inner in z.namelist():
                        look('%s:%s' % (shown, inner), z.read(inner))
    if not saw_control:
        problems.append('the probe\'s own script was not found in the files a browser is given, so this '
                        'check cannot see what a standalone holds')
    return problems


def run_page(url, browser_name, timeout, cases=None, session=True):
    """Open url and gather the probe's lines; (problems, lines)."""
    try:
        from playwright.sync_api import sync_playwright
    except ImportError:
        raise CheckError('the Python package playwright is missing (pip install playwright, then '
                         'python3 -m playwright install chromium)')
    problems, lines = [], []
    probes, done, page_errors = {}, [], []

    def on_console(msg):
        text = msg.text
        if text.startswith('PROBE '):
            log('  %s' % text)
            parts = text[6:].split(' ', 2) + ['', '']
            if parts[0] == 'done':
                done.append(parts[1])
            else:
                probes.setdefault(parts[0], []).append((parts[1], parts[2]))
        else:
            log('  console.%s: %s' % (msg.type, text))

    with sync_playwright() as pw:
        browser = getattr(pw, browser_name).launch()
        try:
            context = browser.new_context()
            page = context.new_page()
            page.on('console', on_console)
            page.on('pageerror', lambda e: (page_errors.append(str(e)), log('  page error: %s' % e)))
            page.goto(url)
            deadline = time.time() + timeout
            # the cookie as it was while a session was open: signing out
            # may take it away again
            cookies = []
            while time.time() < deadline:
                now = [c for c in context.cookies(url) if c['name'] == 'LCSESSION']
                cookies = now or cookies
                if done:
                    break
                page.wait_for_timeout(250)
            if not session:
                # the screens sample signs nobody in
                if cookies:
                    problems.append('a session cookie was set for an application without sign-in: %s' % cookies)
            elif len(cookies) != 1:
                problems.append('the browser held %d session cookies, not one' % len(cookies))
            elif not cookies[0].get('httpOnly') or cookies[0].get('sameSite') != 'Lax':
                problems.append('the session cookie is not HttpOnly and SameSite=Lax: %s' % cookies[0])
            else:
                lines.append('the browser held the session cookie, HttpOnly and SameSite=Lax')
        finally:
            browser.close()
    problems += cases_problems(probes, done, cases)
    for case in (CASES if cases is None else cases):
        if probes.get(case) and probes[case][0][0] == 'ok':
            lines.append('%s: %s' % (case, probes[case][0][1][:120]))
    for text in page_errors:
        problems.append('the page threw: %s' % text)
    return problems, lines


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--runtime', required=True, help='the web runtime folder')
    ap.add_argument('--engine', required=True, help='a development engine, which writes the startup data')
    src = ap.add_mutually_exclusive_group(required=True)
    src.add_argument('--server-zip', help='a server zip')
    src.add_argument('--server-engine', help='a server engine')
    ap.add_argument('--browser', choices=('chromium', 'firefox', 'webkit'), default='chromium')
    ap.add_argument('--work', help='the work folder (default: a temporary folder)')
    ap.add_argument('--timeout', type=int, default=180, help='seconds for each step (default 180)')
    args = ap.parse_args(argv)

    work = os.path.abspath(args.work) if args.work else tempfile.mkdtemp(prefix='oxt-remote-web-')
    os.makedirs(work, exist_ok=True)
    problems, lines = [], []
    server = None
    try:
        runtime = os.path.abspath(args.runtime)
        version, js, wasm, html = web_check.runtime_files(runtime)
        if args.server_engine:
            server_engine = os.path.abspath(args.server_engine)
        else:
            zipped = argparse.Namespace(engine=None, zip=os.path.abspath(args.server_zip))
            server_engine = remote_check.find_engine(zipped, work)
        kit = os.path.join(work, 'kit')
        shutil.rmtree(kit, ignore_errors=True)
        remote_kit.make(kit, REPO)
        log('Deploying with %s' % os.path.abspath(args.engine))
        os.environ['OXT_WEB_LIBRARIES'] = '\n'.join(LIBRARIES)
        # (the "workers" kind of web-deploy.livecodescript: a stack of the
        # script given, with the script libraries named loaded at startup)
        startup = web_check.deploy(os.path.abspath(args.engine), runtime, version, work, args.timeout,
                                   kind='workers', script=PROBE_SCRIPT)
        # the standalone into the kit's site, beside remote.lc
        built = os.path.join(work, 'standalone')
        shutil.rmtree(built, ignore_errors=True)
        web_check.make_standalone(runtime, js, wasm, html, startup, built, title='Beyond Remote Web Probe')
        site = os.path.join(kit, 'site')
        for name in os.listdir(built):
            shutil.copyfile(os.path.join(built, name), os.path.join(site, name))
        p = given_out_problems(site)
        problems += p
        if not p:
            lines.append('nothing of the application script is in the %d files a browser is given, '
                         'standalone.zip looked into' % len(os.listdir(site)))
        tried = []
        server = remote_kit.server(kit, server_engine, 0, log=tried.append)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        url = 'http://127.0.0.1:%d/%s.html' % (server.server_address[1], web_check.STACK_NAME)
        log('Opening %s' % url)
        p, more = run_page(url, args.browser, args.timeout)
        problems += p
        lines += more
        if p:
            for line in tried[-40:]:
                log('  server: %s' % line)

        # the screen player: its script as the stack of a standalone in
        # site/player/, the screens sample and a hostile server beside the
        # quote sample's page
        log('Deploying the screen player')
        shutil.copyfile(os.path.join(remote_check.SCREENS_APP, 'private', 'screens-app.livecodescript'),
                        os.path.join(kit, 'private', 'screens-app.livecodescript'))
        shutil.copyfile(os.path.join(remote_check.SCREENS_APP, 'site', 'remote.lc'), os.path.join(site, 'screens.lc'))
        shutil.copyfile(remote_check.HOSTILE_APP, os.path.join(kit, 'private', 'screens-hostile-app.livecodescript'))
        with open(os.path.join(site, 'hostile.lc'), 'w', encoding='utf-8', newline='\n') as f:
            f.write(remote_check.HOSTILE_PAGE)
        os.environ['OXT_WEB_LIBRARIES'] = '\n'.join(LIBRARIES + (PLAYER_DRIVER,))
        player_work = os.path.join(work, 'player')
        os.makedirs(player_work, exist_ok=True)
        startup = web_check.deploy(os.path.abspath(args.engine), runtime, version, player_work, args.timeout,
                                   kind='workers', script=PLAYER_SCRIPT)
        built = os.path.join(player_work, 'standalone')
        shutil.rmtree(built, ignore_errors=True)
        web_check.make_standalone(runtime, js, wasm, html, startup, built, title='Beyond Remote Player')
        os.makedirs(os.path.join(site, 'player'), exist_ok=True)
        for name in os.listdir(built):
            shutil.copyfile(os.path.join(built, name), os.path.join(site, 'player', name))
        p = given_out_problems(os.path.join(site, 'player'), PLAYER_SECRETS, PLAYER_CONTROL)
        problems += ['player: ' + x for x in p]
        if not p:
            lines.append('player: nothing of the screens sample\'s script is in what a browser is given')
        url = 'http://127.0.0.1:%d/player/%s.html' % (server.server_address[1], web_check.STACK_NAME)
        log('Opening %s' % url)
        before = len(tried)
        p, more = run_page(url, args.browser, args.timeout, PLAYER_CASES, session=False)
        problems += ['player: ' + x for x in p]
        lines += ['player: ' + x for x in more]
        if p:
            for line in tried[before:][-40:]:
                log('  server: %s' % line)
    except (CheckError, remote_kit.KitError) as e:
        problems.append(str(e))
    finally:
        if server:
            server.shutdown()
            server.server_close()
        if not args.work:
            shutil.rmtree(work, ignore_errors=True)

    log()
    for line in lines:
        log('  ' + line)
    if problems:
        log('FAILED:')
        for problem in problems:
            log('  ' + problem)
            annotate('error', 'Beyond Remote web check: ' + problem)
    else:
        log('PASSED')
    summary('### Beyond Remote in a web standalone (%s)\n\n' % args.browser + ''.join('- %s\n' % x for x in lines)
            + ('\n**Failed:**\n\n' + ''.join('- %s\n' % x for x in problems) if problems else '\nAll checks passed.\n')
            + '\n')
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
