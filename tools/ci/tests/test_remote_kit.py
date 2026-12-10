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

"""Beyond Remote (tools/remote, EXPERIMENTAL), the parts that need no
engine: the kit's layout, the try-out server's refusals, the licence of
the JavaScript client, and the rules the server library's source must
keep. The kit served by the engine is tools/ci/remote_check.py's.

  python3 -m unittest discover -s tools/ci/tests
"""

import http.client
import os
import re
import shutil
import sys
import tempfile
import threading
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
sys.path.insert(0, os.path.join(REPO, 'tools', 'remote'))
sys.path.insert(0, os.path.join(REPO, 'tools', 'ci'))
import remote_kit  # noqa: E402
import remote_check  # noqa: E402

REMOTE = os.path.join(REPO, 'tools', 'remote')


def read(*parts):
    with open(os.path.join(REMOTE, *parts), encoding='utf-8') as f:
        return f.read()


def code_lines(script):
    """The lines of an xTalk script without its comments (-- and /* */)."""
    script = re.sub(r'/\*.*?\*/', '', script, flags=re.S)
    out = []
    for line in script.splitlines():
        line = re.sub(r'\s--.*$|^--.*$', '', line).strip()
        if line:
            out.append(line)
    return out


class KitLayout(unittest.TestCase):
    def setUp(self):
        self.work = tempfile.mkdtemp(prefix='remote-kit-test-')
        self.addCleanup(shutil.rmtree, self.work, True)

    def test_scripts_are_laid_out_of_the_site(self):
        kit = remote_kit.make(os.path.join(self.work, 'kit'))
        site = sorted(os.listdir(os.path.join(kit, 'site')))
        self.assertEqual(site, ['.htaccess', 'beyond-remote.LICENSE.txt', 'beyond-remote.js', 'index.html', 'remote.lc'])
        private = sorted(os.listdir(os.path.join(kit, 'private')))
        self.assertEqual(private, ['beyond-remote-server.livecodescript', 'jsoncodec.livecodescript',
                                   'quote-app.livecodescript', 'state'])
        self.assertEqual(sorted(os.listdir(os.path.join(kit, 'webserver'))), ['apache-site.conf', 'nginx-site.conf'])
        if os.name != 'nt':
            # the counts and sessions are for the server's user alone
            self.assertEqual(os.stat(os.path.join(kit, 'private', 'state')).st_mode & 0o777, 0o700)
        for source, place in remote_kit.SAMPLE:
            if source.endswith('.livecodescript'):
                # never in the site; the server's in private/, and in
                # client/ only what a user is given
                self.assertTrue(place.startswith(('private/', 'client/')), place)
                if place.startswith('client/'):
                    self.assertFalse('server' in place or 'app' in place, place)

    def test_a_folder_with_files_is_not_written_over(self):
        out = os.path.join(self.work, 'kit')
        os.makedirs(out)
        with open(os.path.join(out, 'mine.txt'), 'w') as f:
            f.write('mine')
        with self.assertRaises(remote_kit.KitError):
            remote_kit.make(out)
        self.assertEqual(os.listdir(out), ['mine.txt'])

    def test_the_site_holds_nothing_of_the_application_script(self):
        kit = remote_kit.make(os.path.join(self.work, 'kit'))
        site = os.path.join(kit, 'site')
        for name in os.listdir(site):
            with open(os.path.join(site, name), encoding='utf-8') as f:
                text = f.read()
            for secret in remote_check.SECRETS:
                self.assertNotIn(secret, text, '%s in site/%s' % (secret, name))

    def test_the_stack_front_end_comes_with_its_libraries_and_no_secret(self):
        kit = remote_kit.make(os.path.join(self.work, 'kit'))
        client = os.path.join(kit, 'client')
        self.assertEqual(sorted(os.listdir(client)), ['beyond-remote-client.livecodescript',
                                                      'jsoncodec.livecodescript', 'quote-desk.livecodescript'])
        for name in os.listdir(client):
            with open(os.path.join(client, name), encoding='utf-8') as f:
                text = f.read()
            for secret in remote_check.SECRETS:
                self.assertNotIn(secret, text, '%s in client/%s' % (secret, name))

    def test_the_stack_front_end_never_waits_for_the_server(self):
        desk = read('sample', 'quote', 'client', 'quote-desk.livecodescript')
        self.assertTrue(desk.startswith('script "QuoteDesk"\n'))
        self.assertIn('remoteCallAsync', desk)
        for waits in ('remoteCall(', 'remoteHello(', 'remoteCallWith('):
            self.assertNotIn(waits, desk)

    def test_the_secrets_the_checks_look_for_are_in_the_application_script(self):
        app = read('sample', 'quote', 'private', 'quote-app.livecodescript')
        for secret in remote_check.SECRETS:
            self.assertIn(secret, app)


class TryOutServer(unittest.TestCase):
    """The try-out server with no engine to run: what it hands out as a
    file, and what it never does."""

    def setUp(self):
        self.work = tempfile.mkdtemp(prefix='remote-kit-test-')
        self.addCleanup(shutil.rmtree, self.work, True)
        kit = remote_kit.make(os.path.join(self.work, 'kit'))
        site = os.path.join(kit, 'site')
        shutil.copyfile(os.path.join(kit, 'private', 'quote-app.livecodescript'), os.path.join(site, 'left.livecodescript'))
        with open(os.path.join(site, 'left.sqlite'), 'w') as f:
            f.write('data')
        os.makedirs(os.path.join(site, 'sub'))
        with open(os.path.join(site, 'sub', 'index.html'), 'w') as f:
            f.write('sub')
        self.httpd = remote_kit.server(kit, sys.executable, 0)
        threading.Thread(target=self.httpd.serve_forever, daemon=True).start()
        self.addCleanup(self.httpd.server_close)
        self.addCleanup(self.httpd.shutdown)

    def get(self, path, method='GET'):
        conn = http.client.HTTPConnection('127.0.0.1', self.httpd.server_address[1], timeout=30)
        try:
            conn.request(method, path)
            r = conn.getresponse()
            return r.status, r.read(), dict(r.getheaders())
        finally:
            conn.close()

    def test_pages_and_the_client_are_served(self):
        status, body, headers = self.get('/')
        self.assertEqual(status, 200)
        self.assertIn(b'beyond-remote.js', body)
        self.assertEqual(self.get('/beyond-remote.js')[0], 200)
        self.assertEqual(self.get('/sub/')[1], b'sub')
        self.assertEqual(self.get('/index.html?x=1')[0], 200)

    def test_a_script_is_never_a_download(self):
        status, body, _ = self.get('/left.livecodescript')
        self.assertEqual(status, 403)
        self.assertNotIn(b'kMargin', body)
        self.assertEqual(self.get('/left.sqlite')[0], 403)

    def test_nothing_outside_the_site(self):
        for path in ('/../private/quote-app.livecodescript', '/..%2fprivate/quote-app.livecodescript',
                     '/%2e%2e/private/quote-app.livecodescript', '/private/quote-app.livecodescript',
                     '/..\\private\\quote-app.livecodescript', '/.htaccess', '/sub/../../private/quote-app.livecodescript'):
            status, body, _ = self.get(path)
            self.assertIn(status, (400, 404), path)
            self.assertNotIn(b'kMargin', body, path)

    def test_only_get_for_files(self):
        self.assertEqual(self.get('/index.html', 'POST')[0], 405)

    def test_it_listens_on_the_loopback_only(self):
        self.assertEqual(self.httpd.server_address[0], '127.0.0.1')


class ParseCgi(unittest.TestCase):
    def test_status_headers_and_body(self):
        status, headers, body = remote_kit.parse_cgi(
            b'Set-Cookie: a=1\r\nStatus: 404 Not Found\r\nContent-Type: application/json\r\n\r\n{"a":\n\n1}')
        self.assertEqual(status, 404)
        self.assertEqual(headers, [('Set-Cookie', 'a=1'), ('Content-Type', 'application/json')])
        self.assertEqual(body, b'{"a":\n\n1}')

    def test_no_status_is_200_and_a_bad_one_500(self):
        self.assertEqual(remote_kit.parse_cgi(b'Content-Type: text/html\n\nhi')[0], 200)
        self.assertEqual(remote_kit.parse_cgi(b'Status: what\n\nhi')[0], 500)


class JavaScriptClient(unittest.TestCase):
    """beyond-remote.js goes into web pages under any licence, so it is
    MIT and holds nothing of the GPL sources."""

    def test_it_is_mit(self):
        js = read('client', 'beyond-remote.js')
        self.assertIn('SPDX-License-Identifier: MIT', js)
        self.assertNotIn('General Public License', js)
        self.assertNotIn('LiveCode', js)
        licence = read('client', 'LICENSE')
        self.assertTrue(licence.startswith('MIT License'))
        self.assertNotIn('General Public License', licence)

    def test_it_asks_for_nothing_but_fetch(self):
        js = read('client', 'beyond-remote.js')
        for word in ('require(', 'import ', 'eval(', 'Function(', 'document.', 'localStorage', 'innerHTML'):
            self.assertNotIn(word, js, word)

    def test_the_token_is_not_kept_past_the_page(self):
        js = read('client', 'beyond-remote.js')
        self.assertNotIn('sessionStorage', js)
        self.assertNotIn('document.cookie', js)


class ServerLibrarySource(unittest.TestCase):
    """What the server library's source must keep, whatever is added."""

    def setUp(self):
        self.lines = code_lines(read('server', 'beyond-remote-server.livecodescript'))

    def test_nothing_of_a_request_is_run_as_script(self):
        for line in self.lines:
            first = line.split()[0].lower()
            if line.startswith('open file tFile for '):
                continue    # the log and the counts, never a name from a request
            self.assertNotIn(first, ('do', 'send', 'call', 'insert', 'include', 'require', 'launch', 'open', 'load'), line)
            for word in ('value(', 'shell(', 'the value of', 'execute '):
                self.assertNotIn(word, line.lower(), line)
            if 'url ' in line.lower():
                # only the token files, named by a digest under the state folder
                self.assertRegex(line, r'url \("binfile:" & (tFile|tFolder & "/" & tName)\)', line)

    def test_the_only_dispatches_go_to_the_application_stack_after_the_list(self):
        dispatches = [line for line in self.lines if line.lower().startswith('dispatch')]
        self.assertEqual(len(dispatches), 2)
        for line in dispatches:
            self.assertRegex(line, r'^dispatch (function|command) tCall to stack sAppStack with ')
        text = '\n'.join(self.lines)
        listed = text.index('tCall is not among the keys of sExposed')
        self.assertLess(listed, text.index('dispatch function tCall'))

    def test_sessions_start_strict_with_the_cookie_attributes(self):
        text = '\n'.join(self.lines)
        start = text.index('start session')
        for line in ('set the sessionStrictMode to true', 'set the sessionCookieSecure to tSecure',
                     'set the sessionCookieSameSite to tSameSite'):
            self.assertIn(line, text)
            self.assertLess(text.index(line), start, line)
        self.assertEqual(text.count('start session'), 1)

    def test_an_error_stack_goes_to_the_log_only(self):
        # every answer for a caught script error is the same fixed text
        for line in self.lines:
            if 'brAnswerError 500' in line:
                self.assertIn('"internal", "The server could not complete the call."', line)
                self.assertNotRegex(line.split('brLog(')[0], r'\btError\b')


class SignInTokens(unittest.TestCase):
    def setUp(self):
        self.text = '\n'.join(code_lines(read('server', 'beyond-remote-server.livecodescript')))

    def test_a_token_file_is_named_by_the_tokens_digest(self):
        self.assertIn('messageDigest(pToken, "sha-256")', self.text)
        self.assertIn('if not matchText(pToken, "^[0-9a-f]{64}$") then exit brReadSignInToken', self.text)
        # the check of its shape comes before any file is looked for
        self.assertLess(self.text.index('if not matchText(pToken, "^[0-9a-f]{64}$")'),
                        self.text.index('put brTokenFile(pToken) into tFile'))

    def test_the_password_in_the_sample_is_a_hash(self):
        app = read('sample', 'quote', 'private', 'quote-app.livecodescript')
        self.assertNotIn('lovelace', app)
        self.assertRegex(app, r'constant kAdaPassword = "pbkdf2-sha256\$600000\$[0-9a-f]{32}\$[0-9a-f]{64}"')
        self.assertIn('remotePasswordMatches(pPassword, kAdaPassword)', app)


class RateLimits(unittest.TestCase):
    def setUp(self):
        self.text = '\n'.join(code_lines(read('server', 'beyond-remote-server.livecodescript')))

    def test_a_count_file_is_named_by_a_digest_under_the_state_folder(self):
        # nothing a caller sends is part of a file's name
        self.assertIn('messageDigest(brClientAddress() & return & pScope, "sha-1")', self.text)
        self.assertIn('put tFolder & "/" & char 1 to 24 of tHex & "-" & tSeconds & "-" & tWindow into tFile', self.text)
        self.assertNotIn('tempName', self.text)
        self.assertNotIn('/tmp', self.text)

    def test_all_calls_are_counted_before_the_body_is_read(self):
        self.assertLess(self.text.index('brOverLimit("all"'), self.text.index('$_POST_RAW'))

    def test_a_handlers_own_limit_is_counted_before_its_session_and_call(self):
        own = self.text.index('brOverLimit(the toLower of tCall')
        self.assertLess(self.text.index('tCall is not among the keys of sExposed'), own)
        self.assertLess(own, self.text.index('dispatch function tCall'))
        self.assertLess(own, self.text.index('if tAccess is "signedIn" then'))


class WebServerSettings(unittest.TestCase):
    def setUp(self):
        self.apache = read('webserver', 'apache-site.conf')
        self.rules = [line.strip() for line in self.apache.splitlines() if line.strip() and not line.strip().startswith('#')]

    def test_the_engine_is_reached_through_a_page_only(self):
        # "Require all granted" there lets /oxt-server-cgi/<engine>/<file>
        # print any file of the site (remote_check.py's Apache leg shows it)
        at = self.rules.index('<Directory "${BEYOND_ENGINE}">')
        block = self.rules[at:self.rules.index('</Directory>', at)]
        self.assertIn('Require env REDIRECT_STATUS', block)
        self.assertNotIn('Require all granted', block)

    def test_scripts_and_dot_files_are_denied_and_the_body_limited(self):
        for line in (r'<FilesMatch "\.(livecodescript|livecode|rev|oxtstack)$">', r'<FilesMatch "^\.">',
                     'LimitRequestBody 1048576', 'Options -Indexes', 'AllowOverride None'):
            self.assertIn(line, self.rules)

    def test_private_is_never_named(self):
        for name in ('apache-site.conf', 'nginx-site.conf'):
            rules = [line for line in read('webserver', name).splitlines() if not line.strip().startswith('#')]
            self.assertFalse([line for line in rules if 'private' in line], name)

    def test_nginx_denies_the_same_files(self):
        nginx = read('webserver', 'nginx-site.conf')
        self.assertIn(r'location ~ \.(livecodescript|livecode|rev|oxtstack)$ { return 403; }', nginx)
        self.assertIn(r'location ~ /\. { return 403; }', nginx)
        self.assertIn('client_max_body_size 1m;', nginx)


class BuilderGuard(unittest.TestCase):
    """The Standalone Builder's refusal of a script marked to stay on a
    server. What it does is checked with an engine (remote_check.py,
    guard); here, that it is where it must be and marks nothing itself."""

    MARK = '-- beyond-remote: ' + 'server-only'

    def builder(self):
        with open(os.path.join(REPO, 'ide-support', 'revsaveasstandalone.livecodescript'), encoding='utf-8-sig') as f:
            return f.read()

    def test_the_builder_asks_before_it_touches_anything(self):
        text = self.builder()
        entry = text[text.index('on revSaveAsStandalone pStack'):text.index('end revSaveAsStandalone')]
        guard = entry.index('revSBServerOnlyScripts(pStack, tSettings["files"])')
        for later in ('getBuildFolder(', 'revDoSaveAsStandalone pStack', 'save stack'):
            if later in entry:
                self.assertLess(guard, entry.index(later), later)
        self.assertIn('exit revSaveAsStandalone', entry[guard:guard + 1500])

    def test_the_guard_changes_nothing(self):
        text = self.builder()
        body = text[text.index('function revSBServerOnlyScripts'):text.index('-- OXT-Beyond Experimental: what a build says')]
        for word in ('\n   set the ', 'save stack', 'delete ', 'create ', 'go stack', 'open stack', ' for write', ' for append',
                     ' for update', 'answer ', 'there is a stack', 'there is no stack (', 'url ('):
            if word == 'delete ':
                # only of the function's own variables
                lines = [line.strip() for line in body.splitlines() if line.strip().startswith('delete ')]
                self.assertEqual([line for line in lines if ' of t' not in line], [], lines)
                continue
            self.assertNotIn(word, body.replace('set the itemDelimiter', ''), word)

    def test_only_the_scripts_that_stay_on_a_server_are_marked(self):
        marked = []
        for folder in ('tools/remote', 'tools/ci/remote-check', 'ide-support'):
            for where, _, names in os.walk(os.path.join(REPO, *folder.split('/'))):
                for name in names:
                    if not name.endswith(('.livecodescript', '.lc', '.js', '.html')):
                        continue
                    with open(os.path.join(where, name), encoding='utf-8', errors='replace') as f:
                        if any(line.strip() == self.MARK for line in f):
                            marked.append(name)
        self.assertEqual(marked, ['quote-app.livecodescript'])


class StackClient(unittest.TestCase):
    def test_one_request_at_a_time(self):
        # libURL refuses a second request to a server while one runs, and
        # its error would be read as the first call's: the library says
        # "busy" itself, and sends queued calls one a message
        client = read('client', 'beyond-remote-client.livecodescript')
        send = client[client.index('private function brcSend'):client.index('end brcSend')]
        self.assertLess(send.index('if sBusy is true then'), send.index('put empty into sError'))
        self.assertLess(send.index('put true into sBusy'), send.index('post textEncode'))
        self.assertLess(send.index('post textEncode'), send.index('put false into sBusy'))
        pump = client[client.index('on brcPump'):client.index('end brcPump\n')]
        self.assertEqual(pump.count('brcInvoke('), 1)
        self.assertLess(pump.index('if sBusy is true then'), pump.index('brcInvoke('))

    def test_it_handles_no_engine_message(self):
        # a library in use sits in every stack's message path: its only
        # message handler is its own timer's
        client = read('client', 'beyond-remote-client.livecodescript')
        handlers = [line.split()[1] for line in client.splitlines() if line.startswith('on ')]
        self.assertEqual(handlers, ['brcPump'])


class Workflow(unittest.TestCase):
    def test_the_linux_build_runs_the_check(self):
        with open(os.path.join(REPO, '.github', 'workflows', 'build-linux.yml'), encoding='utf-8') as f:
            text = f.read()
        for part in ('tools/ci/remote_check.py --zip "$SERVER_ZIP"', '--node yes', '--apache yes',
                     '--standalone "$standalone"', '--ide-engine "$ide_engine"'):
            self.assertTrue(part in text, 'build-linux.yml has no ' + part)

    def test_the_windows_and_mac_builds_run_the_check(self):
        for name, parts in (
                ('build-windows.yml', ('tools/ci/remote_check.py --zip $env:SERVER_ZIP --node yes --apache no',
                                       'standalone-community.exe', '--ide-engine win-x86_64-bin\\LiveCode-Community.exe',
                                       'remote_check.py failed with exit code')),
                ('build-macos.yml', ('tools/ci/remote_check.py --zip "$RUNNER_TEMP/dist/OXT-Beyond-$VERSION-mac-universal-server.zip"',
                                     '--node yes --apache no --standalone "$standalone" --ide-engine "$ide_engine"',
                                     'test -x "$standalone"', 'test -x "$ide_engine"'))):
            with open(os.path.join(REPO, '.github', 'workflows', name), encoding='utf-8') as f:
                text = f.read()
            for part in parts:
                self.assertTrue(part in text, '%s has no %s' % (name, part))

    def test_the_library_sets_no_umask_on_windows(self):
        # the Windows C library ends the program on a mask with other
        # bits than read and write, so every change goes through the one
        # helper that does nothing there
        with open(os.path.join(REPO, 'tools', 'remote', 'server', 'beyond-remote-server.livecodescript'),
                  encoding='utf-8') as f:
            text = f.read()
        self.assertEqual(text.count('set the umask to 63'), 1)
        helper = text[text.index('private function brPrivateMask'):text.index('end brPrivateMask')]
        self.assertTrue('if the platform is "win32" then return empty' in helper)
        self.assertTrue('set the umask to 63' in helper)

if __name__ == '__main__':
    unittest.main()
