"""Beyond Remote: the Python client against a running server
(tools/ci/remote_check.py runs it; the address is argv[1], the client's
file argv[2]). Each check prints "PASS name" or "FAIL name: why"; the
last line is DONE. The checks are client-test.js's, said of
beyond_remote.py, which speaks the same protocol from a program.

Where client-test.js gives its client a fetch of its own to watch or
spoil a request, this one puts a server of its own between the client
and the real one (Between): it says what each request carried, and can
lose an answer, answer for the server, or not be there at all.
"""

import base64
import hashlib
import http.client
import http.cookiejar
import http.server
import importlib.util
import io
import json
import os
import re
import sys
import tempfile
import threading
import time
import traceback
import urllib.error
import urllib.parse
import urllib.request

URL = sys.argv[1]
spec = importlib.util.spec_from_file_location('beyond_remote', os.path.abspath(sys.argv[2]))
br = importlib.util.module_from_spec(spec)
spec.loader.exec_module(br)

PAGE_DIR = URL[:URL.rindex('/') + 1]
HEX64 = re.compile(r'^[0-9a-f]{64}\Z')


def check(name, ok, why=''):
    print(('PASS ' + name) if ok else ('FAIL %s: %s' % (name, why)), flush=True)


def failure(fn, *args, **kwargs):
    """The exception fn raises, or None."""
    try:
        fn(*args, **kwargs)
    except Exception as e:  # noqa: BLE001 - what was raised is the answer
        return e
    return None


def code_of(error):
    return getattr(error, 'code', repr(error))


def refused(error):
    """An argument the client refused before it sent anything."""
    return isinstance(error, (TypeError, ValueError)) and not isinstance(error, br.RemoteError)


def sha1(data):
    return hashlib.sha1(bytes(data)).hexdigest()


class Between(object):
    """A server of the test's own in front of the real one. Every request
    is kept in .seen (path, headers, body); then, in this order:
    down       the connection is closed with no answer and nothing goes on
    script     a function of the request that answers for the server:
               (status, body, headers), or None to send it on
    lose       how many answers to lose: the request goes on to the
               server, which carries it out, and the answer is dropped
    """

    def __init__(self, target=URL):
        parts = urllib.parse.urlsplit(target)
        self.host, self.port_to = parts.hostname, parts.port or 80
        self.seen = []
        self.down = False
        self.script = None
        self.lose = 0
        self.lock = threading.Lock()
        outer = self

        class Handler(http.server.BaseHTTPRequestHandler):
            protocol_version = 'HTTP/1.1'

            def log_message(self, *args):
                pass

            def do_GET(self):
                self.do_POST()

            def do_POST(self):
                size = int(self.headers.get('Content-Length') or 0)
                body = self.rfile.read(size) if size else b''
                record = {'method': self.command, 'path': self.path, 'headers': dict(self.headers.items()), 'body': body}
                with outer.lock:
                    outer.seen.append(record)
                if outer.down:
                    self.close_connection = True
                    return
                if outer.script is not None:
                    made = outer.script(record)
                    if made is not None:
                        status, answer, headers = (tuple(made) + ({},))[:3]
                        data = answer if isinstance(answer, bytes) else json.dumps(answer).encode('utf-8')
                        self.send_response(status)
                        for k, v in headers.items():
                            self.send_header(k, v)
                        self.send_header('Content-Type', 'application/json')
                        self.send_header('Content-Length', str(len(data)))
                        self.end_headers()
                        self.wfile.write(data)
                        return
                conn = http.client.HTTPConnection(outer.host, outer.port_to, timeout=60)
                try:
                    headers = {k: v for k, v in self.headers.items() if k.lower() not in ('host', 'connection')}
                    conn.request(self.command, self.path, body=body if self.command == 'POST' else None, headers=headers)
                    response = conn.getresponse()
                    data = response.read()
                    with outer.lock:
                        losing = outer.lose > 0
                        if losing:
                            outer.lose -= 1
                    if losing:
                        self.close_connection = True
                        return
                    self.send_response(response.status)
                    for k, v in response.getheaders():
                        if k.lower() not in ('transfer-encoding', 'connection', 'content-length'):
                            self.send_header(k, v)
                    self.send_header('Content-Length', str(len(data)))
                    self.end_headers()
                    self.wfile.write(data)
                finally:
                    conn.close()

        self.server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
        self.server.daemon_threads = True
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        self.base = 'http://127.0.0.1:%d' % self.server.server_address[1]

    def url(self, page='remote.lc'):
        return self.base + urllib.parse.urlsplit(URL).path.rsplit('/', 1)[0] + '/' + page

    def bodies(self):
        """The calls sent as JSON, as the server read them."""
        out = []
        for r in self.seen:
            if r['headers'].get('Content-Type') == 'application/json':
                out.append(json.loads(r['body'].decode('utf-8')))
        return out

    def close(self):
        self.server.shutdown()
        self.server.server_close()


def ok_answer(result, **more):
    return dict({'v': 1, 'ok': True, 'result': result}, **more)


def refusal(status, code, message):
    return {'v': 1, 'ok': False, 'error': {'status': status, 'code': code, 'message': message}}


# ---------------------------------------------------------------------------

def calls():
    remote = br.connect(URL)
    quote = remote.call('quoteFor', 250, 'gold')
    check('py call', isinstance(quote, dict) and quote.get('total') == 2374.24 and quote.get('finish') == 'gold', quote)

    error = failure(remote.call, 'qaSecretFormula')
    check('py unexposed', isinstance(error, br.RemoteError) and error.code == 'no_such_call' and error.status == 404, code_of(error))
    error = failure(remote.call, 'quoteFor', 0, 'gold')
    check('py application error', code_of(error) == 'bad_quantity' and error.status == 422
          and 'whole number' in error.message, code_of(error))
    error = failure(remote.call, 'brokenCall')
    check('py script error', code_of(error) == 'internal' and error.status == 500 and re.match(r'^[0-9a-f]{12}\Z', error.ref or '')
          and not re.search(r'quote-app|brokenCall|livecodescript', error.message), repr(error))
    check('py the error is an Exception whose text is the message', isinstance(error, Exception) and str(error) == error.message,
          str(error))

    error = failure(remote.call, 'loyaltyQuote', 10, 'plain')
    check('py signed-in call before sign-in', code_of(error) == 'sign_in' and error.status == 401, code_of(error))
    error = failure(remote.call, 'signIn', 'ada', 'wrong')
    check('py wrong password', code_of(error) == 'sign_in_failed', code_of(error))
    who = remote.call('signIn', 'ada', 'lovelace-1843')
    check('py sign in', who == 'ada', who)
    loyal = remote.call('loyaltyQuote', 10, 'plain')
    check('py signed-in call', isinstance(loyal, dict) and loyal.get('customer') == 'ada' and loyal.get('total') == 51.81, loyal)
    hello = remote.hello()
    check('py hello', hello.get('user') == 'ada' and hello.get('protocol') == 1 and 'csrf' not in hello, hello)
    names = sorted(c.name for c in remote.cookies)
    check('py the session is a cookie kept in the connection', len(names) >= 1, names)

    # another connection of the same cookies has no token yet: its first
    # signed-in call is refused, and tried again by itself
    second = br.connect(URL, cookies=remote.cookies)
    again = second.call('loyaltyQuote', 10, 'plain')
    check('py token fetched after a refusal', isinstance(again, dict) and again.get('customer') == 'ada', again)
    # kept in a file between runs, as a program would keep it
    with tempfile.TemporaryDirectory() as folder:
        where = os.path.join(folder, 'cookies.txt')
        jar = http.cookiejar.MozillaCookieJar(where)
        for cookie in remote.cookies:
            jar.set_cookie(cookie)
        jar.save(ignore_discard=True, ignore_expires=True)
        later = http.cookiejar.MozillaCookieJar(where)
        later.load(ignore_discard=True, ignore_expires=True)
        check('py a sign-in kept in a cookie file signs a later run in',
              br.connect(URL, cookies=later).call('loyaltyQuote', 10, 'plain').get('customer') == 'ada', '')

    error = failure(remote.call_with, 'quoteFor', 3)
    check('py call_with a value', code_of(error) == 'bad_finish', code_of(error))
    error = failure(remote.call_with, 'quoteFor', {'quantity': 3})
    check('py call_with a dict', code_of(error) == 'bad_quantity', code_of(error))
    error = failure(remote.call_with, 'quoteFor', [250, 'gold'])
    check('py call_with a list goes as one parameter', code_of(error) != 'ok' and isinstance(error, br.RemoteError), code_of(error))

    check('py sign out', remote.call('signOut') is True, 'not True')
    error = failure(remote.call, 'loyaltyQuote', 10, 'plain')
    check('py signed-in call after sign-out', code_of(error) == 'sign_in', code_of(error))

    dead = br.connect('http://127.0.0.1:9/remote.lc')
    error = failure(dead.call, 'quoteFor', 1, 'gold')
    check('py no server', code_of(error) == 'network' and error.status == 0, code_of(error))

    wrong = []
    for args, options in [(('ftp://example.org/remote.lc',), {}), (('remote.lc',), {}), ((URL,), {'mode': 'tokens'}),
                          ((URL,), {'key': 'brk_nope'}), ((URL,), {'retries': -1}), ((URL,), {'retries': 11}),
                          ((URL,), {'retries': 1.5}), ((URL,), {'retries': '2'}), ((URL,), {'retries': True}),
                          ((URL,), {'retry_wait': -1}), ((URL,), {'retry_wait': 61}), ((URL,), {'retry_wait': 'soon'}),
                          ((URL,), {'retry_calls': 5}), ((URL,), {'on_token': 'yes'}), ((URL,), {'cookies': {}}),
                          ((URL,), {'mode': 'token', 'cookies': http.cookiejar.CookieJar()})]:
        wrong.append(refused(failure(br.connect, *args, **options)))
    check('py what is no setting is refused', all(wrong), wrong)

    # the file helpers: what goes for a file inside a call, and what a
    # handler's remoteFileAnswer is read back as
    data = bytes((i * 7) % 256 for i in range(300))
    sent = br.file_param(data)
    check('py file_param of bytes', sent == base64.b64encode(data).decode('ascii') and not re.search(r'\s', sent), sent[:40])
    check('py file_param of a bytearray, a memoryview, a file',
          br.file_param(bytearray(data)) == sent and br.file_param(memoryview(data)) == sent
          and br.file_param(io.BytesIO(data)) == sent, 'differs')
    check('py file_param of nothing', br.file_param(b'') == '', 'not empty')
    check('py file_param refuses text', refused(failure(br.file_param, 'some text')), '')
    answer = {'beyondRemoteFile': True, 'base64': sent, 'name': 'a.bin', 'type': 'image/png', 'size': 300}
    check('py file_bytes', br.file_bytes(answer) == data, '')
    check('py file_bytes refuses what is not a file', refused(failure(br.file_bytes, {'base64': sent})), '')


def token_mode():
    between = Between()
    try:
        page = between.url()
        tokens = []
        remote = br.connect(page, mode='token', on_token=tokens.append)
        check('py token: the connection says its mode', remote.mode == 'token' and remote.token() is None
              and br.connect(URL).mode == 'cookie' and remote.cookies is None, remote.mode)
        error = failure(remote.call, 'loyaltyQuote', 10, 'plain')
        check('py token: a signed-in call before sign-in', code_of(error) == 'sign_in' and error.status == 401 and not tokens,
              code_of(error))
        check('py token: nobody is signed in', remote.hello().get('user') == '', '')

        who = remote.call('signIn', 'ada', 'lovelace-1843')
        token = remote.token()
        check('py token: a sign-in gives a token', who == 'ada' and HEX64.match(token or ''), '%s %s' % (who, token))
        check('py token: on_token is told of it, once', tokens == [token], tokens)
        loyal = remote.call('loyaltyQuote', 10, 'plain')
        check('py token: a signed-in call', loyal.get('customer') == 'ada' and loyal.get('total') == 51.81, loyal)
        check('py token: hello says who', remote.hello().get('user') == 'ada', '')
        heads = [r['headers'] for r in between.seen]
        check('py token: every call says token mode, and sends no cookie and no csrf',
              len(heads) > 4 and all(h.get('X-Beyond-Remote-Auth') == 'token' and 'Cookie' not in h and 'X-Beyond-CSRF' not in h
                                     for h in heads), heads[-1])
        check('py token: the token goes in its header', heads[-1].get('X-Beyond-Token') == token and 'X-Beyond-Token' not in heads[0],
              heads[-1])

        later = br.connect(page, mode='token', token=token)
        check('py token: a token kept from before signs its connection in', later.hello().get('user') == 'ada'
              and later.token() == token, '')
        third = br.connect(page, mode='token')
        third.set_token(token)
        check('py token: set_token gives one back', third.call('loyaltyQuote', 10, 'plain').get('customer') == 'ada', '')

        remote.call('signIn', 'ada', 'lovelace-1843')
        second = remote.token()
        check('py token: a sign-in again gives another token', HEX64.match(second or '') and second != token
              and tokens == [token, second], [t and t[:6] for t in tokens])
        later_tokens = []
        stale = br.connect(page, mode='token', token=token, on_token=later_tokens.append)
        error = failure(stale.call, 'loyaltyQuote', 10, 'plain')
        check('py token: the token it came with is over, and is forgotten', code_of(error) == 'sign_in' and stale.token() is None
              and later_tokens == [None], '%s %s' % (code_of(error), later_tokens))

        check('py token: sign out', remote.call('signOut') is True, '')
        error = failure(remote.call, 'loyaltyQuote', 10, 'plain')
        check('py token: after sign-out the token is refused and forgotten', code_of(error) == 'sign_in' and remote.token() is None
              and tokens[-1] is None, code_of(error))
        count = len(tokens)
        error = failure(remote.call, 'loyaltyQuote', 10, 'plain')
        check('py token: with no token there is nothing to forget', code_of(error) == 'sign_in' and len(tokens) == count, '')
        check('py token: a call for anyone still works', remote.call('quoteFor', 250, 'gold').get('total') == 2374.24, '')

        threw = []
        for bad in ['nope', 'A' * 64, 'a' * 63, 12, {}, 'a' * 64 + '\r\nX-Other: 1', 'a' * 64 + '\n']:
            threw.append(refused(failure(remote.set_token, bad)))
            threw.append(refused(failure(br.connect, page, mode='token', token=bad)))
        check('py token: a text that is no token is refused', all(threw) and remote.token() is None, threw)
        remote.set_token('')
        remote.set_token(None)
        check('py token: None and "" forget it', remote.token() is None, '')
        error = failure(br.connect(page).set_token, token)
        check('py token: set_token is refused in cookie mode', refused(error) and "mode='token'" in str(error), str(error))

        def loud(value):
            raise RuntimeError('mine')
        noisy = br.connect(page, mode='token', on_token=loud)
        check('py token: an on_token that raises does not fail the call',
              noisy.call('signIn', 'ada', 'lovelace-1843') == 'ada' and HEX64.match(noisy.token() or ''), '')
        noisy.call('signOut')
    finally:
        between.close()

    # answers out of order (two threads): a refusal of the old token must
    # not forget the one a sign-in brought meanwhile
    old, fresh = 'a' * 64, 'b' * 64
    hold = threading.Event()
    arrived = threading.Event()

    def scripted(record):
        call = json.loads(record['body'].decode('utf-8')).get('call')
        if call == 'loyaltyQuote':
            arrived.set()
            hold.wait(10)
            return 401, refusal(401, 'sign_in', 'Sign in first.')
        if call == 'signIn':
            return 200, ok_answer('ada', token=fresh)
        if call == 'own':
            return 422, refusal(422, 'sign_in', 'Its own.')
        return 200, ok_answer(1, token='not-a-token\r\nX-Injected: 1')

    between = Between()
    between.script = scripted
    try:
        seen = []
        racing = br.connect(between.url(), mode='token', token=old, on_token=seen.append)
        late = {}
        slow = threading.Thread(target=lambda: late.update(error=failure(racing.call, 'loyaltyQuote', 10, 'plain')))
        slow.start()
        arrived.wait(10)
        racing.call('signIn', 'ada', 'x')
        hold.set()
        slow.join(20)
        check('py token: a late refusal of the old token leaves the new one', code_of(late.get('error')) == 'sign_in'
              and racing.token() == fresh and seen == [fresh], '%s %s' % (racing.token(), seen))
        error = failure(racing.call, 'own')
        check("py token: an error of the application's own forgets nothing", getattr(error, 'status', 0) == 422
              and racing.token() == fresh, racing.token())
        racing.call('anything')
        check("py token: an answer's token of another form is not kept", racing.token() == fresh, racing.token())
    finally:
        between.close()

    # a redirect: never followed, in either mode, and said so
    between = Between()
    between.script = lambda r: ((int(r['path'][-3:]), b'', {'Location': '/caught'})
                                if re.search(r'/r30[12378]\Z', r['path']) else (200, ok_answer('caught')))
    try:
        codes = []
        for status in (301, 302, 303, 307, 308):
            led = br.connect(between.base + '/r%d' % status, mode='token', token=fresh)
            error = failure(led.call, 'quoteFor', 1, 'gold')
            codes.append(code_of(error) == 'redirect' and error.status == status and 'redirect' in error.message
                         and led.token() == fresh)
        check('py token: a call is not led on by a redirect, and says so', all(codes), codes)
        error = failure(br.connect(between.base + '/r307').call, 'quoteFor', 1, 'gold')
        check('py: in cookie mode neither (a program has no page to go on to)', code_of(error) == 'redirect', code_of(error))
        check('py: nothing went on to where the redirects led', len(between.seen) == 6
              and all(r['path'] != '/caught' for r in between.seen)
              and all(r['headers'].get('X-Beyond-Token') == fresh for r in between.seen[:5]), [r['path'] for r in between.seen])
    finally:
        between.close()

    # a key for programs: a user's calls, with nobody signed in
    key = 'brk_k' + 'c' * 63
    between = Between()
    between.script = lambda r: (200, ok_answer({'key': r['headers'].get('X-Beyond-Token'),
                                                'auth': r['headers'].get('X-Beyond-Remote-Auth')}, token='d' * 64))
    try:
        told = []
        program = br.connect(between.url(), key=key)
        got = program.call('anything')
        check('py key: a key for programs goes as the token, in token mode', program.mode == 'token'
              and got == {'key': key, 'auth': 'token'}, got)
        check('py key: and no sign-in token takes its place', program.token() is None
              and program.call('anything').get('key') == key and not told, program.token())
        check('py key: set_token is refused for it', refused(failure(program.set_token, 'e' * 64)), '')
        check('py key: and a key with a token beside it', refused(failure(br.connect, URL, key=key, token='e' * 64)), '')
    finally:
        between.close()


def program_keys():
    """A key for programs that a user made on the server (a.lc, the page
    of the keys' own check): the program's calls are that user's."""
    page = PAGE_DIR + 'a.lc'
    person = br.connect(page, mode='token')
    person.call('signUp', 'kay', 'kay-password-2026', '')
    person.call('signIn', 'kay', 'kay-password-2026')
    made = person.call('makeKey', 'python', 'listOrders,addOrder', 30)
    key = made.get('key', '') if isinstance(made, dict) else ''
    check('py key: a user makes one on the server', br.PROGRAM_KEY.match(key), made)
    program = br.connect(page, key=key)
    got = program.call('listOrders')
    check("py key: a program's call with it is the user's", got == {'user': 'kay', 'key': made.get('id')}, got)
    check('py key: and so is the next, with nobody signed in', program.call('addOrder', 'tea') == 'kay ordered tea'
          and program.token() is None, '')
    error = failure(program.call, 'whoAmI')
    check('py key: a call the key was not made for is refused', code_of(error) == 'forbidden' and error.status == 403, code_of(error))
    person.call('endKey', made.get('id'))
    error = failure(program.call, 'listOrders')
    check('py key: once the user ends it, it is nobody\'s', code_of(error) == 'sign_in' and error.status == 401, code_of(error))
    check('py key: and the connection still has it (a key is no sign-in to forget)',
          code_of(failure(program.call, 'listOrders')) == 'sign_in', '')


LINK_PICTURE = 'iVBORw0KGgoAAAANSUhEUgAAAAIAAAADCAIAAAA2iEnWAAAAEElEQVR42mM4YSMHRAwoFABLbwbN7hMTSwAAAABJRU5ErkJggg=='


def fetch(address):
    try:
        with urllib.request.urlopen(address, timeout=30) as response:
            return response.status, response.headers, response.read()
    except urllib.error.HTTPError as e:
        return e.code, e.headers, e.read()


def links():
    page = PAGE_DIR + 'repeat.lc'
    remote = br.connect(page)
    link = remote.call('pictureLink', 60)
    address = remote.link_url(link)
    check("py link: link_url puts the link beside the server's page",
          re.match(r'^repeat\.lc\?l=[0-9]+\.-\.[0-9a-f]{80}\.\.[A-Za-z0-9_-]{43}\Z', link) and address == PAGE_DIR + link,
          '%s %s' % (link, address))
    status, headers, data = fetch(address)
    check("py link: the address gives the file to a plain GET",
          status == 200 and headers.get('Content-Type') == 'image/png' and base64.b64encode(data).decode() == LINK_PICTURE
          and headers.get('Content-Disposition') == 'inline; filename="file.png"', '%s %d' % (status, len(data)))
    status, headers, data = fetch(remote.link_url(remote.call('pictureLink', 60, True)))
    check('py link: one made to be saved says so', headers.get('Content-Disposition') == 'attachment; filename="file.png"',
          headers.get('Content-Disposition'))
    status, headers, data = fetch(remote.link_url(remote.call('pageLink')))
    check('py link: a page a user sent is handed over as a download, not as a page',
          status == 200 and headers.get('Content-Type') == 'application/octet-stream'
          and headers.get('Content-Disposition') == 'attachment; filename="a page.html"'
          and headers.get('Content-Security-Policy') == "sandbox; default-src 'none'" and b'<script>' in data,
          '%s %s' % (status, headers.get('Content-Type')))
    for where in ['https://example.org/app/remote.lc?x=1#y', 'https://example.org/app/remote.lc?next=/a/b',
                  'https://example.org/app/remote.lc#/a/b', 'http://example.org/remote.lc?next=/a/b#/c/d']:
        made = br.connect(where).link_url(link)
        check('py link: beside a server named as ' + where, made == re.sub(r'[?#].*\Z', '', where)[:-len('remote.lc')] + link, made)
    for bad in ['https://elsewhere.example/x?l=1', '//elsewhere.example/x?l=1', '../x.lc?l=1', 'a/remote.lc?l=1',
                'remote.lc?l=1&m=2', 'remote.lc?l=', 'remote.lc', '.hidden?l=1', 'remote.lc?l=1#x', 'remote.lc?l=a b',
                link + '\n', '', 12, None, {'link': link}, [link]]:
        check('py link: no address for what is no link (%r)' % (bad,), refused(failure(remote.link_url, bad)), '')


def uploads():
    between = Between()
    try:
        page = between.url('u.lc')
        remote = br.connect(page)
        runs = lambda: remote.call('runs')  # noqa: E731
        every = bytes(i % 256 for i in range(1000))
        told = []
        said = remote.upload('takeFile', ['býtes ☃', every, 'a note'], on_progress=lambda s, t: told.append((s, t)))
        check('py upload: bytes arrive whole, with the parameters beside them',
              isinstance(said, dict) and said.get('size') == 1000 and said.get('sha1') == sha1(every)
              and said.get('label') == 'býtes ☃' and said.get('note') == 'a note', said)
        asked = [r for r in between.seen if r['headers'].get('Content-Type') == 'application/octet-stream']
        check('py upload: the server was asked once whether it takes uploads, then sent the file as it is',
              len(asked) == 2 and len(asked[0]['body']) < 200 and 1000 < len(asked[1]['body']) < 1200, [len(r['body']) for r in asked])
        head = asked[1]['body']
        line = head.index(b'\n')
        size = int(head[:line])
        call = json.loads(head[line + 1:line + 1 + size].decode('utf-8'))
        check('py upload: as the call, its length in bytes before it, and the file after it, its place left null',
              call.get('call') == 'takeFile' and call.get('file') == 2 and call.get('params') == ['býtes ☃', None, 'a note']
              and head[line + 1 + size:] == every and asked[1]['headers'].get('Content-Length') == str(len(head)), call)
        check('py upload: on_progress is told as the file goes, the last time the whole of it', told and told[-1] == (1000, 1000)
              and all(a[1] == 1000 for a in told), told)

        for label, data in [('a bytearray', bytearray(every)), ('a memoryview', memoryview(every)), ('a BytesIO', io.BytesIO(every))]:
            said = remote.upload('takeFile', [label, data])
            check('py upload: ' + label, isinstance(said, dict) and said.get('sha1') == sha1(every) and said.get('note') == '', said)
        with tempfile.TemporaryDirectory() as folder:
            where = os.path.join(folder, 'every.bin')
            with open(where, 'wb') as f:
                f.write(b'skipped' + every)
            with open(where, 'rb') as f:
                f.read(7)
                said = remote.upload('takeFile', ['a file', f])
            check('py upload: a file opened in binary mode, from where it was read to', isinstance(said, dict)
                  and said.get('sha1') == sha1(every), said)
        check('py upload: the server is asked only the once',
              len([r for r in between.seen if r['headers'].get('Content-Type') == 'application/octet-stream']) == 6, len(between.seen))

        big = os.urandom(2500000)
        told = []
        said = remote.upload('takeFile', ['big', big], on_progress=lambda s, t: told.append(s))
        check('py upload: 2500000 bytes', isinstance(said, dict) and said.get('size') == 2500000 and said.get('sha1') == sha1(big), said)
        check('py upload: told of it piece by piece', len(told) > 10 and told == sorted(told) and told[-1] == 2500000, len(told))
        # what on_progress raises stops the file where it is (straight to
        # the server: the web server runs no page for a body that never
        # came whole)
        class Stop(Exception):
            pass

        def stop(sent, total):
            raise Stop(sent)
        count = runs()
        error = failure(br.connect(PAGE_DIR + 'u.lc').upload, 'takeFile', ['stopped', big], on_progress=stop)
        time.sleep(1)
        check('py upload: what on_progress raises stops the upload, is raised, and nothing runs',
              isinstance(error, Stop) and error.args[0] < 2500000 and runs() == count, '%r %s' % (error, runs() - count))
        error = failure(remote.upload, 'takePicture', [big[:3000]])
        check("py upload: the server's refusal is a RemoteError as for any call", isinstance(error, br.RemoteError)
              and error.code == 'bad_params' and error.status == 422 and 'at most 2000 bytes' in error.message, repr(error))
        error = failure(remote.upload, 'takeFile', [every, 'x'])
        check('py upload: the bytes go only where the page says a file goes', code_of(error) == 'bad_params'
              and 'Parameter 1 is not a file' in error.message, repr(error))

        before = len(between.seen)
        for label, args, options in [('parameters that are no list', ('takeFile', every), {}),
                                     ('no file among them', ('takeFile', ['a', 'b']), {}),
                                     ('two files', ('takeTwo', [every, every]), {}),
                                     ('a key that is none', ('takeFile', ['a', every]), {'once': 'short'}),
                                     ('an on_progress that is no function', ('takeFile', ['a', every]), {'on_progress': 'yes'})]:
            check('py upload: refused, nothing sent: ' + label, refused(failure(remote.upload, *args, **options)), '')
        check('py upload: and none of those sent anything', len(between.seen) == before, len(between.seen) - before)

        key = br.new_key()
        count = runs()
        first = remote.upload('takeOnce', [every, 'once'], once=key)
        second = remote.upload('takeOnce', [every, 'once'], once=key)
        check('py upload: under a key the handler runs once', first == second and first.get('sha1') == sha1(every)
              and runs() == count + 1, [first, second])

        remote.call('signUp', 'grace', 'hopper-1906-files')
        error = failure(remote.upload, 'myUpload', [every])
        check('py upload: for a signed-in user, from nobody', code_of(error) == 'sign_in', code_of(error))
        remote.call('signIn', 'grace', 'hopper-1906-files')
        said = remote.upload('myUpload', [every])
        check('py upload: signed in, the handler knows who sent it', said.get('user') == 'grace' and said.get('sha1') == sha1(every), said)
        said = br.connect(page, cookies=remote.cookies).upload('myUpload', [io.BytesIO(every)])
        check("py upload: a second connection of the same cookies gets the session's token first, and sends the file again whole",
              isinstance(said, dict) and said.get('user') == 'grace' and said.get('sha1') == sha1(every), said)
        tokens = br.connect(page, mode='token')
        tokens.call('signIn', 'grace', 'hopper-1906-files')
        said = tokens.upload('myUpload', [every])
        check('py upload: in token mode', isinstance(said, dict) and said.get('user') == 'grace', said)
    finally:
        between.close()

    # a server from before uploads: it takes JSON alone, and is sent the
    # file the old way, inside the call
    between = Between()
    between.script = lambda r: (None if r['headers'].get('Content-Type') == 'application/json'
                                else (415, refusal(415, 'content_type', 'Calls are sent as application/json.')))
    try:
        older = br.connect(between.url('u.lc'))
        progress = []
        said = older.upload('takeFile', ['older', every], on_progress=lambda s, t: progress.append((s, t)))
        types = [r['headers'].get('Content-Type') for r in between.seen]
        check('py upload: a server from before uploads is sent the file inside the call', isinstance(said, dict)
              and said.get('sha1') == sha1(every) and said.get('label') == 'older'
              and types == ['application/octet-stream', 'application/json'], [said, types])
        check('py upload: and on_progress is still told when it has gone', progress == [(1000, 1000)], progress)
        said = older.upload('takeFile', ['older again', io.BytesIO(every)])
        types = [r['headers'].get('Content-Type') for r in between.seen]
        check('py upload: that server is not asked again', said.get('sha1') == sha1(every)
              and types.count('application/octet-stream') == 1, types)
    finally:
        between.close()

    # a server that could not be asked: the upload fails, and the next one asks again
    between = Between()
    between.down = True
    try:
        flaky = br.connect(between.url('u.lc'))
        error = failure(flaky.upload, 'takeFile', ['flaky', every])
        between.down = False
        said = flaky.upload('takeFile', ['flaky', every])
        check('py upload: a server that could not be asked is asked again the next time', code_of(error) == 'network'
              and isinstance(said, dict) and said.get('sha1') == sha1(every), [code_of(error), said])
    finally:
        between.close()


def repeat_calls():
    page = PAGE_DIR + 'repeat.lc'
    plain = br.connect(page)
    count = lambda: plain.call('countOrders')  # noqa: E731

    key = br.new_key()
    check('py once: new_key makes a key nobody had', re.match(r'^[0-9a-f]{32}\Z', key) and br.new_key() != key, key)
    base = count()
    first = plain.call_once(key, 'publicOrder', 'tea')
    second = plain.call_once(key, 'publicOrder', 'tea')
    check('py once: a call under a key runs once, and is answered the same again',
          first.get('what') == 'tea' and second == first and count() == base + 1, second)
    error = failure(plain.call_once, key, 'publicOrder', 'coffee')
    check('py once: the key with another call is refused', code_of(error) == 'once_mismatch' and error.status == 422, code_of(error))
    other = plain.call_once(br.new_key(), 'publicOrder', 'tea')
    check('py once: another key is another call', other.get('number') != first.get('number') and count() == base + 2, other)
    bad = [refused(failure(plain.call_once, k, 'publicOrder', 'tea')) for k in
           ['short', 12, None, 'a key with spaces in it', 'k' * 129, 'k' * 16 + '\n']]
    check('py once: what is no key is refused here, and nothing is sent', all(bad) and count() == base + 2, bad)
    error = failure(plain.call_once, br.new_key(), 'failingOrder', 'cake')
    check('py once: a refusal under a key is a refusal', code_of(error) == 'sold_out' and error.status == 422, code_of(error))

    between = Between()
    try:
        lossy = between.url('repeat.lc')
        base = count()
        never = br.connect(lossy)
        between.lose = 1
        error = failure(never.call, 'publicOrder', 'lost')
        bodies = between.bodies()
        check('py retry: without retries a lost answer is the end of the call, and no key is sent',
              code_of(error) == 'network' and len(bodies) == 1 and 'once' not in bodies[0] and count() == base + 1, bodies)

        base = count()
        between.seen.clear()
        sure = br.connect(lossy, retries=2, retry_wait=0.02)
        between.lose = 1
        kept = sure.call('publicOrder', 'kept')
        bodies = between.bodies()
        check('py retry: with retries the call is sent again under the same key, and the handler runs once',
              kept.get('what') == 'kept' and len(bodies) == 2 and re.match(r'^[0-9a-f]{32}\Z', bodies[0].get('once', ''))
              and bodies[1].get('once') == bodies[0]['once'] and count() == base + 1, bodies)
        sure.call('publicOrder', 'kept')
        bodies = between.bodies()
        check('py retry: each call has a key of its own', len(bodies) == 3 and bodies[2].get('once')
              and bodies[2]['once'] != bodies[0]['once'] and count() == base + 2, [b.get('once') for b in bodies])
        between.seen.clear()
        between.lose = 2
        mine = br.new_key()
        own = sure.call_once(mine, 'publicOrder', 'own')
        bodies = between.bodies()
        check("py retry: a key of the program's own is the one sent each time", own.get('what') == 'own' and len(bodies) == 3
              and all(b.get('once') == mine for b in bodies), [b.get('once') for b in bodies])
        between.seen.clear()
        between.lose = 5
        error = failure(sure.call, 'publicOrder', 'never')
        check('py retry: after the retries the call fails as it would have', code_of(error) == 'network'
              and len(between.bodies()) == 3, '%s %d' % (code_of(error), len(between.bodies())))
        between.lose = 0
        base = count()
        between.seen.clear()
        between.lose = 1
        sure.call('plainOrder', 'twice')
        check('py retry: a handler the page did not name with remoteOnce runs each time', count() == base + 2, count() - base)
        error = failure(sure.call, 'failingOrder', 'cake')
        check('py retry: a call the server answered is not sent again', code_of(error) == 'sold_out'
              and len(between.bodies()) == 3, len(between.bodies()))

        between.seen.clear()
        some = br.connect(lossy, retries=2, retry_wait=0.02, retry_calls='countOrders, echo')
        between.lose = 1
        error = failure(some.call, 'publicOrder', 'not named')
        between.lose = 1
        echoed = some.call('echo', 'named')
        bodies = between.bodies()
        check('py retry: only the calls named are sent again', code_of(error) == 'network' and echoed == 'named' and len(bodies) == 3
              and 'once' not in bodies[0] and bodies[1].get('once') == bodies[2].get('once'), bodies)
    finally:
        between.close()

    # the first try still runs on the server when this side gives up
    base = count()
    hasty = br.connect(page, timeout=0.7, retries=4, retry_wait=0.3)
    began = time.time()
    slow = hasty.call('slowOrder', 3)
    check('py retry: a call given up while the server still worked on it is answered by that first run',
          slow.get('what') == 'slow 3' and count() == base + 1 and time.time() - began < 9, slow)

    told = []
    between = Between()
    between.script = lambda r: (told.append(1) or (409, refusal(409, 'once_running', 'This call is still being worked on.'),
                                                   {'Retry-After': '1'})
                                if len(told) < 2 else (200, ok_answer('done at last', again=True)))
    try:
        scripted = br.connect(between.url('repeat.lc'), retries=3, retry_wait=0.01)
        got = scripted.call('anything')
        check('py retry: "still being worked on" is asked again', got == 'done at last' and len(between.seen) == 3, len(between.seen))
        told.clear()
        between.seen.clear()
        error = failure(br.connect(between.url('repeat.lc')).call_once, br.new_key(), 'anything')
        check('py retry: but not without retries, and the wait the server asked for is told', code_of(error) == 'once_running'
              and error.status == 409 and error.retry_after == 1 and len(between.seen) == 1, repr(error))
    finally:
        between.close()

    # several calls in one request
    between = Between()
    try:
        lossy = between.url('repeat.lc')
        base = count()
        batcher = br.connect(lossy)
        got = batcher.batch([('echo', 'one'), ('publicOrder', 'in a batch'), ['failingOrder', 'buns'], ('noSuchCall',),
                             {'call': 'echo', 'params': [{'a': [1, 2]}]}, {'call': 'echo', 'params': 'not a list'}, ('countOrders',)])
        bodies = between.bodies()
        check('py batch: several calls go in one request and come back in their order',
              len(bodies) == 1 and len(bodies[0].get('calls', [])) == 7 and 'call' not in bodies[0] and len(got) == 7
              and got[0] == 'one' and got[1].get('what') == 'in a batch' and got[4] == {'a': [1, 2]} and got[5] == 'not a list'
              and got[6] == base + 2, got)
        check('py batch: a call that was refused is told as a RemoteError, with its error',
              isinstance(got[2], br.RemoteError) and got[2].code == 'sold_out' and got[2].status == 422 and 'buns' in got[2].message
              and isinstance(got[3], br.RemoteError) and got[3].code == 'no_such_call' and got[3].status == 404, got[2:4])
        a, b = batcher.batch([('echo', 1), ('echo', 2)])
        check('py batch: the list unpacks as the calls were given', (a, b) == (1, 2), (a, b))
        bad = [refused(failure(batcher.batch, lst)) for lst in
               [[], 'echo', None, [('echo',), 'echo'], [(5,)], [{'params': [1]}], [{'call': 'echo', 'once': 'short'}], [()]]]
        check('py batch: what is no list of calls is refused here', all(bad), bad)
        error = failure(batcher.batch, [('echo', 1)] * 11)
        check('py batch: a request the server refuses whole raises', code_of(error) == 'bad_request' and error.status == 400,
              code_of(error))
        between.lose = 1
        error = failure(batcher.batch, [('echo', 1)])
        check('py batch: and so does one that got no answer', code_of(error) == 'network', code_of(error))

        base = count()
        between.seen.clear()
        between.lose = 1
        got = br.connect(lossy, retries=1, retry_wait=0.01).batch(
            [('publicOrder', 'a'), ('publicOrder', 'b'), {'call': 'publicOrder', 'params': ['c'], 'once': mine + 'c'}])
        bodies = between.bodies()
        check('py batch: sent again, each call goes under its own key and runs once',
              not any(isinstance(g, br.RemoteError) for g in got) and count() == base + 3 and len(bodies) == 2
              and bodies[0] == bodies[1] and bodies[0]['calls'][2].get('once') == mine + 'c'
              and len(set(c.get('once') for c in bodies[0]['calls'])) == 3, bodies[0])
        between.seen.clear()
        between.lose = 1
        error = failure(br.connect(lossy, retries=1, retry_wait=0.01, retry_calls=['echo']).batch,
                        [('echo', 1), ('publicOrder', 'x')])
        bodies = between.bodies()
        check('py batch: not sent again when one of its calls may not be', code_of(error) == 'network' and len(bodies) == 1
              and 'once' not in bodies[0]['calls'][0], bodies)

        tab = br.connect(page)
        got = tab.batch([('echo', 'before'), ('signInPlain', 'ada'), ('needsUser',), ('publicOrder', 'after')])
        check('py batch: after a sign-in the rest are not run', got[0] == 'before' and got[1] == 'ada'
              and code_of(got[2]) == 'not_run' and got[2].status == 409 and code_of(got[3]) == 'not_run', got)
        check('py batch: and the sign-in holds', tab.call('needsUser') == 'for ada', '')
        between.seen.clear()
        jar = http.cookiejar.CookieJar()
        for cookie in tab.cookies:
            jar.set_cookie(cookie)
        tab2 = br.connect(lossy, cookies=jar)
        base = count()
        got = tab2.batch([('needsUser',), ('plainOrder', 'once only'), ('placeOrder', 'tea', 1)])
        asked = between.bodies()
        check("py batch: calls refused for the session's token are asked once more, and only they",
              not any(isinstance(g, br.RemoteError) for g in got) and got[0] == 'for ada' and len(asked) == 3
              and len(asked[0]['calls']) == 3 and asked[1].get('call') == 'remote.hello'
              and [c['call'] for c in asked[2]['calls']] == ['needsUser', 'placeOrder'] and count() == base + 2, asked)
        got = tab.batch([('needsUser',), ('signOutPlain',), ('needsUser',)])
        check('py batch: a sign-out ends it as well', got[1] is True and code_of(got[2]) == 'not_run'
              and code_of(failure(tab.call, 'needsUser')) == 'sign_in', got)

        tokens = []
        app = br.connect(page, mode='token', on_token=tokens.append)
        got = app.batch([('signInPlain', 'cy'), ('needsUser',)])
        check('py batch: a sign-in among several calls gives its token', got[0] == 'cy' and code_of(got[1]) == 'not_run'
              and HEX64.match(app.token() or '') and len(tokens) == 1, got)
        got = app.batch([('needsUser',), ('whoAmI',), {'call': 'placeOrder', 'params': ['tea', 2], 'once': br.new_key()}])
        check('py batch: and signs the next request in', got[0] == 'for cy' and got[1] == 'cy'
              and isinstance(got[2], dict) and got[2].get('user') == 'cy', got)
        stale = br.connect(page, mode='token', token='f' * 64, on_token=tokens.append)
        got = stale.batch([('echo', 1), ('needsUser',)])
        check('py batch: a token the server does not know is forgotten', got[0] == 1 and code_of(got[1]) == 'sign_in'
              and stale.token() is None and tokens[-1] is None, tokens)
    finally:
        between.close()

    # a server that refuses the token it has just given: told so, not asked for ever
    between = Between()

    def stubborn(record):
        body = json.loads(record['body'].decode('utf-8'))
        if body.get('call') == 'remote.hello':
            return 200, ok_answer({'csrf': 'c' * 64}, csrf='c' * 64)
        return 200, {'v': 1, 'ok': True, 'results': [ok_answer('yes') if one['call'] == 'fine'
                                                     else refusal(403, 'csrf', 'Not this page.') for one in body['calls']]}
    between.script = stubborn
    try:
        got = br.connect(between.url(), retries=2, retry_wait=0.01).batch([('fine',), ('guarded', 1), ('fine',)])
        told2 = between.bodies()
        check('py batch: refused for the token a second time is told so, and not asked a third',
              len(got) == 3 and got[0] == 'yes' and got[2] == 'yes' and code_of(got[1]) == 'csrf' and got[1].status == 403
              and len(told2) == 3 and told2[1].get('call') == 'remote.hello' and len(told2[2]['calls']) == 1, told2)
    finally:
        between.close()

    for what, answer in [('fewer answers than calls', {'v': 1, 'ok': True, 'results': [ok_answer(1)]}),
                         ('no list of answers', ok_answer(5)), ('no answer of the protocol', {'ok': True}),
                         ('no JSON', b'<html>a proxy</html>')]:
        between = Between()
        between.script = lambda r, answer=answer: (200, answer)
        try:
            error = failure(br.connect(between.url()).batch, [('a',), ('b',)])
            check('py batch: %s is no answer' % what, code_of(error) == 'bad_answer', code_of(error))
        finally:
            between.close()


def main():
    try:
        calls()
        token_mode()
        program_keys()
        repeat_calls()
        links()
        uploads()
    except Exception:  # noqa: BLE001 - said, and the run ends
        print('FAIL py run: ' + traceback.format_exc().replace('\n', ' | '), flush=True)
    print('DONE', flush=True)


main()
