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

"""Check Beyond Remote (tools/remote, EXPERIMENTAL) end to end: the sample
deployment served by the server engine, called over HTTP as its clients
call it, and attacked as a stranger would.

  python3 tools/ci/remote_check.py (--zip SERVER_ZIP | --engine FILE)
      [--standalone FILE] [--node auto|yes|no] [--work DIR] [--log FILE]
      [--repo DIR]

The kit is laid out with tools/remote/remote_kit.py and served on the
loopback by its try-out server, which runs remote.lc with the server
engine (from --zip, a server zip of tools/oxt/package_server.py, or
--engine) as a CGI program. Then:

  protocol   calls and refusals sent by hand: a call answered; a handler
             that is not exposed, a private one, the library's own and the
             engine's commands by name, all "no such call"; GET, a missing
             X-Beyond-Remote header, another content type, a body that is
             not a call, too many parameters and too long a body refused
             each with its status; the same refusals as status 200 when
             the client asks for errors in the body
  privacy    a script error answered with a reference and nothing of the
             script (no handler name, path or line), the reference in the
             server's log; no file under private/ reachable through the
             server by any spelling of its path; no file the server hands
             out holding the application's constants; and a deployment
             with the application script under the document root refusing
             to serve at all
  sessions   a signed-in call refused without a session, with a session id
             the server never made, without the session's token and with
             a wrong one; allowed after sign-in with the token; refused
             again after sign-out; the cookie HttpOnly and SameSite=Lax,
             and Secure when the request came over https
  origins    a page of another site refused, also its preflight; the same
             site allowed
  js         tools/remote/client/beyond-remote.js under node
             (remote-check/client-test.js), when node is there (--node yes
             fails without it)
  xtalk      tools/remote/client/beyond-remote-client.livecodescript in a
             standalone engine run with -ui (remote-check/
             client-test.livecodescript), when --standalone names one

Each result is logged (PASS/FAIL with what was wanted and what came); the
exit status is the number of failed checks (at most 100), or 101 when
nothing could be checked. Under GitHub Actions every failure is an
::error:: annotation.

Only the Python 3 standard library is used.
"""

import argparse
import http.client
import json
import os
import re
import shutil
import stat
import subprocess
import sys
import tempfile
import threading
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, 'tools', 'remote'))
import remote_kit  # noqa: E402

TIMEOUT = 120
# What must never leave the server: pieces of the sample's private script.
SECRETS = ('kMargin', '1.37', 'kSetup', '42.5', 'qaPrice', 'qaUnitCost', 'qaSecretFormula', 'lovelace-1843', '0.81')
ENGINE_NAMES = ('livecode-community-server', 'livecode-community-server.exe')


class Results(object):
    def __init__(self, log):
        self.rows, self._log = [], log

    def add(self, name, ok, detail=''):
        self.rows.append((name, bool(ok), detail))
        self._log('%s  %s%s' % ('PASS' if ok else 'FAIL', name, '' if ok else '  -- ' + detail))
        if not ok and os.environ.get('GITHUB_ACTIONS'):
            print('::error title=Beyond Remote check::%s: %s' % (name, detail.replace('\n', ' ')[:500]))

    @property
    def failed(self):
        return [r for r in self.rows if not r[1]]


class Answer(object):
    def __init__(self, status, headers, body):
        self.status, self.headers, self.body = status, headers, body
        try:
            self.json = json.loads(body.decode('utf-8'))
        except ValueError:
            self.json = None

    def header(self, name):
        return [v for k, v in self.headers if k.lower() == name.lower()]

    @property
    def code(self):
        return ((self.json or {}).get('error') or {}).get('code')

    def __str__(self):
        return '%s %s' % (self.status, self.body[:300].decode('utf-8', 'replace'))


def send(port, method='POST', path='/remote.lc', body=None, headers=None, call=None, params=None,
         cookie=None, token=None, plain=False):
    """One request. With call, a Beyond Remote call as a client sends it;
    plain leaves the X-Beyond-Remote header and the content type out."""
    h = {}
    if call is not None:
        request = {'v': 1, 'call': call}
        if params is not None:
            request['params'] = params
        body = json.dumps(request).encode('utf-8')
    if body is not None and not plain:
        h.update({'Content-Type': 'application/json', 'X-Beyond-Remote': '1'})
    if cookie:
        h['Cookie'] = cookie
    if token:
        h['X-Beyond-CSRF'] = token
    h.update(headers or {})
    conn = http.client.HTTPConnection('127.0.0.1', port, timeout=TIMEOUT)
    try:
        conn.putrequest(method, path, skip_accept_encoding=True)
        for k, v in h.items():
            conn.putheader(k, v)
        if body is not None:
            conn.putheader('Content-Length', str(len(body)))
        conn.endheaders(body)
        r = conn.getresponse()
        return Answer(r.status, r.getheaders(), r.read())
    finally:
        conn.close()


def session_cookie(answer):
    for value in answer.header('Set-Cookie'):
        m = re.match(r'(LCSESSION=[^;]+)', value)
        if m:
            return m.group(1), value
    return None, ''


def refused(results, name, answer, status, code):
    results.add(name, answer.status == status and answer.code == code and answer.json.get('ok') is False,
                'wanted %s %s, got %s' % (status, code, answer))


def check_protocol(port, results):
    a = send(port, call='quoteFor', params=[250, 'gold'])
    want = {'quantity': 250, 'finish': 'gold', 'total': 2374.24, 'each': 9.5}
    results.add('protocol: a call answered', a.status == 200 and a.json == {'v': 1, 'ok': True, 'result': want}, str(a))
    results.add('protocol: the answer is JSON that is not kept or sniffed',
                a.header('Content-Type') == ['application/json; charset=utf-8']
                and a.header('Cache-Control') == ['no-store'] and a.header('X-Content-Type-Options') == ['nosniff'],
                str(a.headers))
    results.add('protocol: a call that needs no session sets no cookie', not a.header('Set-Cookie'), str(a.headers))

    for name in ('qaSecretFormula', 'qaPrice', 'remoteSignIn', 'remoteServe', 'remoteExpose', 'brHandle',
                 'do', 'quit', 'shell', 'put', 'send', 'value', 'delete', 'openStack', 'QUOTEFOR ',
                 'quoteFor;quit', 'quoteFor\nquit', '', 'remote.nothing', 'a' * 200, '../quoteFor'):
        refused(results, 'protocol: %r is no call' % name[:20], send(port, call=name, params=['put 1']), 404, 'no_such_call')
    a = send(port, call='QUOTEFOR', params=[1, 'plain'])
    results.add('protocol: a handler name in another case is the same handler', a.status == 200, str(a))

    refused(results, 'protocol: GET refused', send(port, method='GET'), 405, 'method')
    refused(results, 'protocol: no X-Beyond-Remote header', send(
        port, body=b'{"call":"quoteFor","params":[1,"gold"]}', plain=True,
        headers={'Content-Type': 'application/json'}), 400, 'not_a_call')
    refused(results, 'protocol: a form refused', send(
        port, body=b'call=quoteFor', plain=True,
        headers={'Content-Type': 'application/x-www-form-urlencoded', 'X-Beyond-Remote': '1'}), 415, 'content_type')
    for label, body in (('not JSON', b'{call'), ('an array', b'[1,2]'), ('no call', b'{"params":[1]}'),
                        ('a call that is a number', b'{"call":7}'), ('a call that is an object', b'{"call":{"a":1}}'),
                        ('empty', b'')):
        refused(results, 'protocol: a body that is %s' % label, send(port, body=body), 400, 'bad_request')
    a = send(port, body=b'{"call":"\xff\xfe"}')
    results.add('protocol: a body that is not UTF-8 calls nothing', a.status in (400, 404) and a.json.get('ok') is False, str(a))
    refused(results, 'protocol: nine parameters', send(port, call='quoteFor', params=list(range(9))), 400, 'bad_request')
    refused(results, 'protocol: a body over the limit',
            send(port, call='quoteFor', params=['x' * (1024 * 1024 + 10)]), 413, 'too_large')
    refused(results, 'protocol: an application error', send(port, call='quoteFor', params=[0, 'gold']), 422, 'bad_quantity')
    a = send(port, call='quoteFor', params={'quantity': 2})
    refused(results, 'protocol: an object is one parameter', a, 422, 'bad_quantity')

    a = send(port, call='nothing', headers={'X-Beyond-Remote-Errors': 'body'})
    results.add('protocol: errors in the body on request',
                a.status == 200 and a.code == 'no_such_call' and a.json['error'].get('status') == 404, str(a))


def check_privacy(port, results, kit, log_text):
    a = send(port, call='brokenCall')
    ref = ((a.json or {}).get('error') or {}).get('ref', '')
    text = a.body.decode('utf-8', 'replace')
    results.add('privacy: a script error answered with a reference',
                a.status == 500 and a.code == 'internal' and re.match(r'^[0-9a-f]{12}$', ref or '') is not None, str(a))
    leaks = [w for w in ('brokenCall', 'quote-app', 'livecodescript', 'private', 'tNothing', '241,', '353,') if w in text]
    results.add('privacy: and with nothing of the script', not leaks, 'the answer holds %s: %s' % (leaks, text))
    logged = log_text()
    results.add('privacy: the error is in the server\'s log under that reference',
                bool(ref) and ref in logged and 'brokenCall' in logged, logged[-600:])

    for path in ('/../private/quote-app.livecodescript', '/..%2fprivate/quote-app.livecodescript',
                 '/%2e%2e/private/quote-app.livecodescript', '/private/quote-app.livecodescript',
                 '//private/quote-app.livecodescript', '/remote.lc/../../private/quote-app.livecodescript',
                 '/..\\private\\quote-app.livecodescript', '/.htaccess'):
        a = send(port, method='GET', path=path)
        held = [s for s in SECRETS if s.encode() in a.body]
        results.add('privacy: GET %s gives nothing' % path, a.status in (400, 403, 404) and not held,
                    '%s, holds %s' % (a.status, held))

    site = os.path.join(kit, 'site')
    for name in sorted(os.listdir(site)):
        with open(os.path.join(site, name), 'rb') as f:
            data = f.read()
        held = [s for s in SECRETS if s.encode() in data]
        if name == 'index.html':
            # the sample page tells its visitor the sample user's password
            held = [s for s in held if s != 'lovelace-1843']
        results.add('privacy: site/%s holds nothing of the application script' % name, not held, str(held))
    scripts = [n for n in os.listdir(site) if n.endswith(('.livecodescript', '.livecode', '.rev', '.oxtstack'))]
    results.add('privacy: no script file in site/', not scripts, str(scripts))

    a = send(port, method='GET', path='/remote.lc')
    held = [s for s in SECRETS + ('remoteExpose', 'quote-app') if s.encode() in a.body]
    results.add('privacy: the page itself is run, not shown', a.status == 405 and not held, '%s, holds %s' % (a.status, held))


def check_sessions(port, results):
    refused(results, 'sessions: a signed-in call without a session', send(port, call='loyaltyQuote', params=[10, 'plain']),
            401, 'sign_in')
    forged = 'LCSESSION=' + 'A' * 32
    refused(results, 'sessions: with a session id the server never made',
            send(port, call='loyaltyQuote', params=[10, 'plain'], cookie=forged, token='0' * 64), 401, 'sign_in')
    a = send(port, call='remote.hello', cookie=forged)
    made, _ = session_cookie(a)
    results.add('sessions: a session id a request chose is not taken (the sessionStrictMode)',
                a.status == 200 and made is not None and made != forged, '%s, cookie %s' % (a, made))

    refused(results, 'sessions: a wrong password', send(port, call='signIn', params=['ada', 'no']), 422, 'sign_in_failed')
    a = send(port, call='signIn', params=['ada', 'lovelace-1843'])
    cookie, raw = session_cookie(a)
    token = (a.json or {}).get('csrf')
    results.add('sessions: sign-in starts a session and gives its token',
                a.status == 200 and a.json.get('result') == 'ada' and cookie is not None
                and re.match(r'^[0-9a-f]{64}$', token or '') is not None, str(a))
    attrs = [p.strip().lower() for p in raw.split(';')[1:]]
    results.add('sessions: the cookie is HttpOnly and SameSite=Lax, and not Secure over http',
                'httponly' in attrs and 'samesite=lax' in attrs and 'secure' not in attrs, raw)
    if not cookie:
        return

    refused(results, 'sessions: signed in but without the token',
            send(port, call='loyaltyQuote', params=[10, 'plain'], cookie=cookie), 403, 'csrf')
    refused(results, 'sessions: with a wrong token',
            send(port, call='loyaltyQuote', params=[10, 'plain'], cookie=cookie, token='0' * 64), 403, 'csrf')
    refused(results, 'sessions: with the token and another session',
            send(port, call='loyaltyQuote', params=[10, 'plain'], cookie=made, token=token), 401, 'sign_in')
    a = send(port, call='loyaltyQuote', params=[10, 'plain'], cookie=cookie, token=token)
    results.add('sessions: signed in with the token',
                a.status == 200 and a.json['result'].get('customer') == 'ada' and a.json['result'].get('total') == 51.81, str(a))
    a = send(port, call='remote.hello', cookie=cookie)
    results.add('sessions: hello says who is signed in',
                a.status == 200 and a.json['result'] == {'protocol': 1, 'user': 'ada'} and a.json.get('csrf') == token, str(a))

    a = send(port, call='signOut', cookie=cookie, token=token)
    results.add('sessions: sign-out, and a new token', a.status == 200 and a.json.get('csrf') not in (None, token), str(a))
    refused(results, 'sessions: a signed-in call after sign-out',
            send(port, call='loyaltyQuote', params=[10, 'plain'], cookie=cookie, token=token), 401, 'sign_in')

    a = send(port, call='remote.hello', headers={'X-Forwarded-Proto': 'https'})
    _, raw = session_cookie(a)
    results.add('sessions: the cookie is Secure when the request came over https',
                'secure' in [p.strip().lower() for p in raw.split(';')[1:]], raw)


def check_origins(port, results):
    host = '127.0.0.1:%d' % port
    refused(results, 'origins: a page of another site',
            send(port, call='quoteFor', params=[1, 'gold'], headers={'Origin': 'https://evil.example'}), 403, 'origin_refused')
    refused(results, 'origins: a site whose name starts with ours',
            send(port, call='quoteFor', params=[1, 'gold'], headers={'Origin': 'http://%s.evil.example' % host}),
            403, 'origin_refused')
    refused(results, 'origins: the null origin',
            send(port, call='quoteFor', params=[1, 'gold'], headers={'Origin': 'null'}), 403, 'origin_refused')
    a = send(port, method='OPTIONS', headers={'Origin': 'https://evil.example', 'Access-Control-Request-Method': 'POST'})
    results.add('origins: its preflight gets no permission',
                a.status == 403 and not a.header('Access-Control-Allow-Origin'), '%s %s' % (a.status, a.headers))
    a = send(port, call='quoteFor', params=[1, 'gold'], headers={'Origin': 'http://' + host})
    results.add('origins: the same site', a.status == 200 and not a.header('Access-Control-Allow-Origin'), str(a))


def check_served_app(engine, work, results):
    """A deployment whose application script is under the document root
    must not serve, and one that lists an origin must let it in."""
    kit = remote_kit.make(os.path.join(work, 'kit-served'))
    shutil.copyfile(os.path.join(kit, 'private', 'quote-app.livecodescript'),
                    os.path.join(kit, 'site', 'quote-app.livecodescript'))
    page = os.path.join(kit, 'site', 'remote.lc')
    with open(page, encoding='utf-8') as f:
        text = f.read()
    with open(page, 'w', encoding='utf-8') as f:
        f.write(text.replace('remoteApp "../private/quote-app.livecodescript"', 'remoteApp "quote-app.livecodescript"'))
    with open(os.path.join(kit, 'site', 'allowed.lc'), 'w', encoding='utf-8') as f:
        f.write(text.replace('remoteServe', 'remoteSetOption "allowedOrigins", "https://app.example"\nremoteServe'))
    lines = []
    httpd = remote_kit.server(kit, engine, 0, log=lines.append)
    threading.Thread(target=httpd.serve_forever, daemon=True).start()
    port = httpd.server_address[1]
    try:
        a = send(port, call='quoteFor', params=[1, 'gold'])
        results.add('privacy: an application script under the document root is not served from',
                    a.status == 500 and a.code == 'internal', str(a))
        results.add('privacy: and the log says why', any('under the document root' in line for line in lines), str(lines[-3:]))
        a = send(port, method='GET', path='/quote-app.livecodescript')
        results.add('privacy: the try-out server hands out no script file', a.status == 403 and b'kMargin' not in a.body, str(a))

        a = send(port, path='/allowed.lc', call='quoteFor', params=[1, 'gold'], headers={'Origin': 'https://app.example'})
        results.add('origins: a listed origin is let in, by name',
                    a.status == 200 and a.header('Access-Control-Allow-Origin') == ['https://app.example']
                    and a.header('Access-Control-Allow-Credentials') == ['true'], '%s %s' % (a, a.headers))
        a = send(port, method='OPTIONS', path='/allowed.lc',
                 headers={'Origin': 'https://app.example', 'Access-Control-Request-Method': 'POST'})
        results.add('origins: and its preflight answered',
                    a.status == 204 and a.header('Access-Control-Allow-Origin') == ['https://app.example']
                    and 'X-Beyond-CSRF' in ''.join(a.header('Access-Control-Allow-Headers')), '%s %s' % (a.status, a.headers))
        refused(results, 'origins: an origin that is not listed stays out',
                send(port, path='/allowed.lc', call='quoteFor', params=[1, 'gold'], headers={'Origin': 'https://other.example'}),
                403, 'origin_refused')
    finally:
        httpd.shutdown()
        httpd.server_close()


def run_client(results, label, argv, env=None):
    try:
        p = subprocess.run(argv, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=TIMEOUT, env=env)
    except (OSError, subprocess.TimeoutExpired) as e:
        results.add('%s: the client test ran' % label, False, str(e))
        return
    out = p.stdout.decode('utf-8', 'replace')
    lines = [line.strip() for line in out.splitlines()]
    seen = 0
    for line in lines:
        if line.startswith('PASS '):
            results.add(line[5:], True)
            seen += 1
        elif line.startswith('FAIL '):
            name, _, why = line[5:].partition(':')
            results.add(name, False, why.strip())
            seen += 1
    results.add('%s: the client test ran to its end' % label, 'DONE' in lines and seen >= 10,
                'exit %s, %d checks, output: %s %s' % (p.returncode, seen, out[-400:], p.stderr.decode('utf-8', 'replace')[-400:]))


def find_engine(args, work):
    if args.engine:
        return os.path.abspath(args.engine)
    dest = os.path.join(work, 'server')
    with zipfile.ZipFile(args.zip) as z:
        for info in z.infolist():
            path = z.extract(info, dest)
            mode = (info.external_attr >> 16) & 0o7777
            if mode and not info.is_dir():
                os.chmod(path, mode)
    for name in ENGINE_NAMES:
        path = os.path.join(dest, name)
        if os.path.isfile(path):
            if os.name != 'nt':
                os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)
            return path
    raise remote_kit.KitError('no engine in %s' % args.zip)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    src = ap.add_mutually_exclusive_group(required=True)
    src.add_argument('--zip', help='a server zip')
    src.add_argument('--engine', help='a server engine')
    ap.add_argument('--standalone', help='a standalone engine, for the xTalk client')
    ap.add_argument('--node', choices=('auto', 'yes', 'no'), default='auto')
    ap.add_argument('--work', help='folder to work in (default: a temporary one, removed after)')
    ap.add_argument('--log', help='write the log here too')
    ap.add_argument('--repo', default=REPO)
    args = ap.parse_args(argv)

    log_file = open(args.log, 'w', encoding='utf-8') if args.log else None

    def log(line):
        print(line)
        sys.stdout.flush()
        if log_file:
            log_file.write(line + '\n')

    work = args.work or tempfile.mkdtemp(prefix='remote-check-')
    os.makedirs(work, exist_ok=True)
    results = Results(log)
    httpd = None
    try:
        engine = find_engine(args, work)
        kit = remote_kit.make(os.path.join(work, 'kit'), args.repo)
        server_lines = []
        httpd = remote_kit.server(kit, engine, 0, log=server_lines.append)
        threading.Thread(target=httpd.serve_forever, daemon=True).start()
        port = httpd.server_address[1]
        url = 'http://127.0.0.1:%d/remote.lc' % port
        log('engine %s, kit %s, %s' % (engine, kit, url))

        a = send(port, call='quoteFor', params=[1, 'plain'])
        if a.status != 200:
            log('the sample does not answer at all: %s\n%s' % (a, '\n'.join(server_lines[-5:])))
            return 101

        check_protocol(port, results)
        check_privacy(port, results, kit, lambda: '\n'.join(server_lines))
        check_sessions(port, results)
        check_origins(port, results)
        check_served_app(engine, work, results)

        node = shutil.which('node') if args.node != 'no' else None
        if node:
            run_client(results, 'js', [node, os.path.join(HERE, 'remote-check', 'client-test.js'), url,
                                       os.path.join(args.repo, 'tools', 'remote', 'client', 'beyond-remote.js')])
        elif args.node == 'yes':
            results.add('js: node is installed', False, 'no node on the PATH')
        else:
            log('SKIP  js: no node (not a pass)')

        if args.standalone:
            env = dict(os.environ, REMOTE_CHECK_URL=url, REMOTE_CHECK_REPO=os.path.abspath(args.repo))
            run_client(results, 'xtalk', [os.path.abspath(args.standalone), '-ui',
                                          os.path.join(HERE, 'remote-check', 'client-test.livecodescript')], env)
        else:
            log('SKIP  xtalk: no --standalone engine (not a pass)')
    except remote_kit.KitError as e:
        log('remote_check: %s' % e)
        return 101
    finally:
        if httpd:
            httpd.shutdown()
            httpd.server_close()
        if not args.work:
            shutil.rmtree(work, ignore_errors=True)

    failed = results.failed
    log('%d checks, %d failed' % (len(results.rows), len(failed)))
    if log_file:
        log_file.close()
    return min(len(failed), 100)


if __name__ == '__main__':
    sys.exit(main())
