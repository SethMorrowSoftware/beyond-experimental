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
import subprocess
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
        # and only to a handler the application script itself has: the
        # message path goes on to the libraries in use, this one included
        own = text.index('put brAppHandlerKind(tCall) into tKind')
        self.assertLess(listed, own)
        self.assertLess(own, text.index('dispatch function tCall'))
        self.assertIn('the revAvailableHandlers of stack sAppStack', text)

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

    def test_nginx_runs_the_engine_and_only_for_a_page_that_is_there(self):
        nginx = read('webserver', 'nginx-site.conf')
        page = nginx[nginx.index('location ~ \\.lc$ {'):]
        self.assertLess(page.index('try_files $uri =404;'), page.index('fastcgi_pass'))
        # fcgiwrap runs SCRIPT_FILENAME: the engine, never a file of the site
        self.assertIn('fastcgi_param SCRIPT_FILENAME /opt/oxt-beyond-server/livecode-community-server;', page)
        self.assertNotIn('SCRIPT_FILENAME $document_root', nginx)
        self.assertIn('fastcgi_param PATH_TRANSLATED $document_root$fastcgi_script_name;', page)
        # the denials come before the page rule: the first that matches wins
        self.assertLess(nginx.index('location ~ /\\. { return 403; }'), nginx.index('location ~ \\.lc$ {'))


class DeployAndCheck(unittest.TestCase):
    """remote_kit.py deploy and check: each thing that would give a
    private script out, with a deployment that does it and the sample,
    which does not."""

    MARK = '-- beyond-remote: ' + 'server-only'

    def setUp(self):
        self.work = tempfile.mkdtemp(prefix='remote-deploy-test-')
        self.addCleanup(shutil.rmtree, self.work, True)
        self.app = remote_kit.make(os.path.join(self.work, 'app'))

    def write(self, place, text):
        path = os.path.join(self.app, *place.split('/'))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'w', encoding='utf-8') as f:
            f.write(text)

    def wrong(self, part):
        errors, warnings = remote_kit.check(self.app)
        self.assertEqual(len(errors), 1, errors)
        self.assertIn(part, errors[0])

    def test_the_sample_has_nothing_wrong(self):
        self.assertEqual(remote_kit.check(self.app), ([], []))

    def test_a_script_in_the_site(self):
        self.write('site/helpers.livecodescript', 'script "Helpers"\non help\nend help\n')
        self.wrong('site/helpers.livecodescript is a script or a stack in the site folder')

    def test_a_marked_file_where_clients_get_it(self):
        self.write('client/rules.txt', 'notes\n  ' + self.MARK + '  \n')
        self.wrong('client/rules.txt is marked')
        os.remove(os.path.join(self.app, 'client', 'rules.txt'))
        # the words in a sentence mark nothing
        self.write('client/notes.txt', 'put the line ' + self.MARK + ' in a script that stays on the server\n')
        self.assertEqual(remote_kit.check(self.app)[0], [])

    def test_a_private_line_copied_into_what_is_given_out(self):
        app = read('sample', 'quote', 'private', 'quote-app.livecodescript')
        line = [l for l in app.split('\n') if 'qaRound(tQuote["total"] * 0.9)' in l][0]
        self.write('site/extra.js', '// tidy later\n' + line.strip() + '\n')
        self.wrong('site/extra.js holds 1 line of private/quote-app.livecodescript word for word')
        os.remove(os.path.join(self.app, 'site', 'extra.js'))
        with open(os.path.join(self.app, 'client', 'quote-desk.livecodescript'), 'a', encoding='utf-8') as f:
            f.write('\n' + line + '\n')
        self.wrong('client/quote-desk.livecodescript holds 1 line')

    def test_a_comment_or_a_short_line_in_common_is_not_a_copy(self):
        self.write('site/extra.js', '-- quoteFor: a public call. pQuantity pieces of pFinish.\nend quoteFor\n   return tQuote\n')
        self.assertEqual(remote_kit.check(self.app)[0], [])

    def test_an_editors_leftover_in_the_site(self):
        for name in ('remote.lc~', 'remote.lc.bak', '.remote.lc.swp', '.env'):
            self.write('site/' + name, '<?lc ?>')
            self.wrong('site/%s looks like a file an editor or a tool left behind' % name)
            os.remove(os.path.join(self.app, 'site', name))

    def test_private_inside_the_site(self):
        os.rename(os.path.join(self.app, 'private'), os.path.join(self.app, 'site', 'private'))
        errors, _ = remote_kit.check(self.app)
        self.assertEqual(errors, ['%s has no private folder beside site' % self.app])
        if os.name != 'nt':
            os.symlink(os.path.join(self.app, 'site', 'private'), os.path.join(self.app, 'private'))
            errors, _ = remote_kit.check(self.app)
            self.assertIn('private is inside the site folder: the web server would hand its scripts out', errors)

    def test_a_page_that_names_a_script_that_is_not_there_or_is_in_the_site(self):
        page = os.path.join(self.app, 'site', 'remote.lc')
        with open(page, encoding='utf-8') as f:
            text = f.read()
        with open(page, 'w', encoding='utf-8') as f:
            f.write(text.replace('../private/quote-app.livecodescript', '../private/quotes.livecodescript'))
        self.wrong('site/remote.lc names ../private/quotes.livecodescript, which is not there')
        with open(page, 'w', encoding='utf-8') as f:
            f.write(text.replace('../private/quote-app.livecodescript', 'app.lc'))
        self.write('site/app.lc', '<?lc ?>')
        self.wrong('site/remote.lc loads app.lc from inside the site folder')

    def test_no_page_serves(self):
        os.remove(os.path.join(self.app, 'site', 'remote.lc'))
        self.wrong('no page of the site calls remoteServe')

    @unittest.skipIf(os.name == 'nt', 'file modes')
    def test_a_state_folder_others_can_read(self):
        os.chmod(os.path.join(self.app, 'private', 'state'), 0o755)
        self.wrong('private/state can be read by other users of the server (mode 755)')

    @unittest.skipIf(os.name == 'nt', 'links')
    def test_a_link_out_of_the_site(self):
        os.symlink(os.path.join(self.app, 'private', 'jsoncodec.livecodescript'), os.path.join(self.app, 'site', 'codec.txt'))
        self.wrong('site/codec.txt is a link to')

    def test_warnings_for_protections_that_are_missing(self):
        os.remove(os.path.join(self.app, 'site', '.htaccess'))
        path = os.path.join(self.app, 'private', 'quote-app.livecodescript')
        with open(path, encoding='utf-8') as f:
            text = f.read()
        with open(path, 'w', encoding='utf-8') as f:
            f.write(text.replace(self.MARK, '-- (not marked)'))
        errors, warnings = remote_kit.check(self.app)
        self.assertEqual(errors, [])
        self.assertEqual(len(warnings), 2, warnings)
        self.assertIn('private/quote-app.livecodescript is not marked', warnings[0])
        self.assertIn('site/.htaccess is missing', warnings[1])

    def test_deploy_lays_the_application_out_with_the_kits_libraries(self):
        # an application of the author's own: an old copy of a library,
        # the state of a deployment that ran, no JavaScript client
        self.write('private/beyond-remote-server.livecodescript', 'script "Old"\n')
        self.write('private/state/tokens/abc', 'a sign-in')
        self.write('private/data/prices.csv', 'gold,7.4\n')
        for name in ('beyond-remote.js', 'beyond-remote.LICENSE.txt', 'index.html'):
            os.remove(os.path.join(self.app, 'site', name))
        out = os.path.join(self.work, 'out')
        errors, warnings = remote_kit.deploy(self.app, out, site_path='/srv/shop/site', engine_path='/opt/engine')
        self.assertEqual((errors, warnings), ([], []))
        self.assertEqual(sorted(os.listdir(out)), ['client', 'private', 'site', 'webserver'])
        self.assertEqual(sorted(os.listdir(os.path.join(out, 'site'))), ['.htaccess', 'remote.lc'])
        self.assertEqual(os.listdir(os.path.join(out, 'private', 'state')), [])
        self.assertTrue(os.path.isfile(os.path.join(out, 'private', 'data', 'prices.csv')))
        with open(os.path.join(out, 'private', 'beyond-remote-server.livecodescript'), encoding='utf-8') as f:
            self.assertEqual(f.read(), read('server', 'beyond-remote-server.livecodescript'))
        with open(os.path.join(out, 'webserver', 'apache-site.conf'), encoding='utf-8') as f:
            conf = f.read()
        self.assertIn('Define BEYOND_SITE   /srv/shop/site', conf)
        self.assertIn('Define BEYOND_ENGINE /opt/engine', conf)
        with open(os.path.join(out, 'webserver', 'nginx-site.conf'), encoding='utf-8') as f:
            conf = f.read()
        self.assertIn('root /srv/shop/site;', conf)
        self.assertIn('fastcgi_param SCRIPT_FILENAME /opt/engine/livecode-community-server;', conf)
        if os.name != 'nt':
            self.assertEqual(os.stat(os.path.join(out, 'private', 'state')).st_mode & 0o777, 0o700)

    def test_deploy_leaves_nothing_when_something_is_wrong(self):
        self.write('site/rules.livecodescript', 'script "Rules"\n')
        out = os.path.join(self.work, 'out')
        errors, _ = remote_kit.deploy(self.app, out)
        self.assertEqual(len(errors), 1)
        self.assertFalse(os.path.exists(out))
        os.makedirs(out)
        errors, _ = remote_kit.deploy(self.app, out)
        self.assertEqual(len(errors), 1)
        self.assertEqual(os.listdir(out), [])

    def test_deploy_writes_over_nothing_and_not_into_the_application(self):
        out = os.path.join(self.work, 'out')
        os.makedirs(out)
        with open(os.path.join(out, 'mine.txt'), 'w') as f:
            f.write('keep')
        with self.assertRaises(remote_kit.KitError):
            remote_kit.deploy(self.app, out)
        self.assertEqual(os.listdir(out), ['mine.txt'])
        with self.assertRaises(remote_kit.KitError):
            remote_kit.deploy(self.app, os.path.join(self.app, 'site', 'out'))
        with self.assertRaises(remote_kit.KitError):
            remote_kit.deploy(os.path.join(self.app, 'site'), os.path.join(self.work, 'other'))

    def test_the_command_line_says_what_is_wrong(self):
        self.write('site/rules.livecodescript', 'script "Rules"\n')
        p = subprocess.run([sys.executable, os.path.join(REPO, 'tools', 'remote', 'remote_kit.py'), 'check', '--kit', self.app],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        self.assertEqual(p.returncode, 1)
        self.assertIn(b'WRONG    site/rules.livecodescript is a script', p.stdout)
        os.remove(os.path.join(self.app, 'site', 'rules.livecodescript'))
        p = subprocess.run([sys.executable, os.path.join(REPO, 'tools', 'remote', 'remote_kit.py'), 'check', '--kit', self.app],
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        self.assertEqual((p.returncode, p.stdout.strip()), (0, b'nothing wrong'))


class BrowserLeg(unittest.TestCase):
    def test_the_other_sites_page_uses_the_visitors_cookies(self):
        # an attempt without the cookies would prove nothing
        with open(os.path.join(REPO, 'tools', 'ci', 'remote-check', 'browser-test.js'), encoding='utf-8') as f:
            text = f.read()
        evil = text[text.index('const evil = await context.newPage()'):text.index('await evil.close()')]
        self.assertEqual(evil.count("credentials: 'include'"), 4)
        self.assertIn("mode: 'no-cors'", evil)
        self.assertIn("other + '/index.html'", evil)
        self.assertIn("const other = 'http://localhost:' + port;", text)
        self.assertIn("const site = 'http://127.0.0.1:' + port;", text)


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
        # and an error in the look never stops a build
        self.assertIn('try', entry[guard - 30:guard])
        self.assertIn('catch tServerOnlyError', entry[guard:guard + 200])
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
            # (itemDelimiter and caseSensitive are the handler's own)
            self.assertNotIn(word, body.replace('set the itemDelimiter', '').replace('set the caseSensitive', ''), word)

    def test_a_file_is_looked_through_as_bytes(self):
        # textDecode with "ISO-8859-1" threw in the Windows engine, and
        # every standalone build of the branch's first Windows run
        # stopped without a word (run 48670365288): no decoding at all
        text = self.builder()
        body = text[text.index('private function revSBFileIsServerOnly'):text.index('end revSBFileIsServerOnly')]
        self.assertNotIn('textDecode', body)
        self.assertIn('byteOffset(pMarker, tData, tSkip)', body)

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
                     '--nginx yes', '--standalone "$standalone"', '--ide-engine "$ide_engine"'):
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
