"""beyond_remote.py: calls the handlers a Beyond Remote server exposes,
from Python.

SPDX-License-Identifier: MIT
Copyright (c) 2026 OXT-Beyond contributors

This one file is under the MIT licence (the LICENSE file beside it), not
the GPL of OXT-Beyond, so that it can go into a program under any
licence. It holds no code of the OXT-Beyond engine or its IDE; keep it
so. Python 3.8 or later, and nothing outside its standard library.

    import beyond_remote

    remote = beyond_remote.connect('https://quotes.example.org/remote.lc')
    quote = remote.call('quoteFor', 250, 'gold')

A call returns the handler's value. It raises a beyond_remote.RemoteError
whose code says what went wrong ("sign_in", "no_such_call", a code of
the application's own, "network"...), with the message, the HTTP status
and, for a server error, the reference the server wrote in its log.

    remote = beyond_remote.connect(url, mode='token')          # a sign-in kept as a token
    remote = beyond_remote.connect(url, key=os.environ['KEY'])  # a key for programs
    order = remote.call_once(beyond_remote.new_key(), 'placeOrder', basket)
    quote, ladder = remote.batch([('quoteFor', 250, 'gold'), ('priceLadder',)])
    remote.upload('addPhoto', ['holiday', open('beach.jpg', 'rb')])

It speaks the protocol of tools/remote/README.md ("The protocol"), as
beyond-remote.js does in a page; what that client's README says of a
call, a sign-in, a key and a batch holds here too.
"""

import base64
import http.client
import http.cookiejar
import io
import json
import re
import secrets
import socket
import ssl
import time
import urllib.error
import urllib.parse
import urllib.request

__all__ = ['connect', 'Remote', 'RemoteError', 'new_key', 'file_param', 'file_bytes', 'PROTOCOL']

PROTOCOL = 1
# A sign-in token as the server makes one: it goes out again as a
# header's value, so nothing else is taken for one.
SIGN_IN_TOKEN = re.compile(r'^[0-9a-f]{64}\Z')
# A key for programs, which a user makes on the server
PROGRAM_KEY = re.compile(r'^brk_k[0-9a-f]{63}\Z')
# A call's key as the server takes one
CALL_KEY = re.compile(r'^[A-Za-z0-9_-]{16,128}\Z')
# A link to a file as the server makes one (remoteFileLink): the name of
# its page and a signed text, and nothing that leads elsewhere
FILE_LINK = re.compile(r'^[A-Za-z0-9][A-Za-z0-9._-]{0,99}\?l=[A-Za-z0-9._-]{1,700}\Z')
# An attribute with no value. Server engines before December 2026 send the
# session cookie with "Path=; Domain=;": a browser takes an empty one for
# none, as RFC 6265 says, while http.cookiejar drops the whole cookie.
EMPTY_ATTRIBUTE = re.compile(r';[ \t]*(?:path|domain)[ \t]*=[ \t]*(?=;|\Z)', re.I)
KEY_WORDS = "a call's key is 16 to 128 letters, digits, - or _ (beyond_remote.new_key() makes one)"
# How much of a file goes at a time, and is then told of
CHUNK = 64 * 1024


class RemoteError(Exception):
    """A call that failed: code, message, status (0 when there was no
    answer), ref (the server's reference for an error it logged) and
    retry_after (seconds, when the server said)."""

    def __init__(self, code, message=None, status=0, ref=None, retry_after=None):
        Exception.__init__(self, message or code)
        self.code = code
        self.message = message or code
        self.status = status
        self.ref = ref
        self.retry_after = retry_after

    def __repr__(self):
        return 'RemoteError(%r, %r, status=%r)' % (self.code, self.message, self.status)


class _NoRedirect(urllib.request.HTTPRedirectHandler):
    # A call is never sent on to where a redirect leads: its body and its
    # headers, a sign-in token among them, would go there too.
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        raise RemoteError('redirect', "The server's address answers with a redirect. Connect to the address "
                          'it leads to.', code)


class _Cookies(urllib.request.HTTPCookieProcessor):
    # The session cookie read as a browser reads it (EMPTY_ATTRIBUTE)
    def http_response(self, request, response):
        headers = response.info()
        lines = headers.get_all('Set-Cookie') or []
        if any(EMPTY_ATTRIBUTE.search(line) for line in lines):
            del headers['Set-Cookie']
            for line in lines:
                headers['Set-Cookie'] = EMPTY_ATTRIBUTE.sub('', line)
        return urllib.request.HTTPCookieProcessor.http_response(self, request, response)

    https_response = http_response


def new_key():
    """A key for call_once: 32 letters and digits nobody can guess. Keep
    it with what it stands for (the order, the payment) for as long as
    that may be sent again."""
    return secrets.token_hex(16)


def file_param(data):
    """The parameter to send for a file inside a call, as base64 text
    (a server from before uploads; upload() sends a file as it is)."""
    return base64.b64encode(bytes(_read_all(data))).decode('ascii')


def file_bytes(answer):
    """The bytes of a file a handler gave back with remoteFileAnswer;
    answer['name'] is the name to save it under, answer['type'] its
    type."""
    if not isinstance(answer, dict) or answer.get('beyondRemoteFile') is not True \
            or not isinstance(answer.get('base64'), str):
        raise TypeError('beyond_remote.file_bytes: not a file a handler gave back')
    return base64.b64decode(answer['base64'])


def _read_all(data):
    if isinstance(data, (bytes, bytearray, memoryview)):
        return bytes(data)
    if hasattr(data, 'read'):
        return data.read()
    raise TypeError('a file is bytes or a file opened in binary mode')


def _is_file(value):
    return isinstance(value, (bytes, bytearray, memoryview)) or (hasattr(value, 'read') and hasattr(value, 'seek'))


def _size_of(value):
    if isinstance(value, (bytes, bytearray, memoryview)):
        return len(value)
    here = value.tell()
    value.seek(0, io.SEEK_END)
    size = value.tell() - here
    value.seek(here)
    return size


def connect(url, **options):
    """A connection to the page at url (its remote.lc). See Remote."""
    return Remote(url, **options)


class Remote(object):
    """A connection to a Beyond Remote server's page.

    url        the address of the page (https://.../remote.lc)
    mode       'cookie' (the default): a sign-in is kept as the session
               cookie, in this object, with the session's token; or
               'token': a sign-in gives a token, kept here and sent with
               each call, and no cookie is kept. A token is the sign-in:
               keep it as you would a password.
    token      a sign-in token kept from before (token mode)
    on_token   called with the token whenever it changes: the new one
               after a sign-in, None once the server no longer knows it
    key        a key for programs (brk_...), which a user made on the
               server: every call is then that user's, and nobody signs
               in. A key is a password: keep it out of a program's
               text, in its settings or an environment variable.
    timeout    seconds before a call is given up (30)
    retries    how many more times a call that got no answer is sent
               (0 to 10; 0, the default). A call sent again goes under a
               key, the same each time: a handler the page names with
               remoteOnce then runs once however often it arrives. Any
               other may run twice: a call that got no answer may still
               have been carried out.
    retry_wait seconds before the first new try (0.5), doubled after
               each
    retry_calls the names of the calls that may be sent again; every
               call when None
    context    an ssl.SSLContext for https (the default checks the
               server's certificate)
    cookies    an http.cookiejar.CookieJar to keep the session cookie in
               (cookie mode): another connection's .cookies, to share
               its sign-in, or a MozillaCookieJar saved between runs.
               A new one when None.
    """

    def __init__(self, url, mode='cookie', token=None, on_token=None, key=None, timeout=30, retries=0,
                 retry_wait=0.5, retry_calls=None, context=None, cookies=None):
        parts = urllib.parse.urlsplit(url)
        if parts.scheme not in ('http', 'https') or not parts.netloc:
            raise ValueError('beyond_remote: the address of a page, http:// or https://')
        if mode not in ('cookie', 'token'):
            raise ValueError("beyond_remote: mode is 'cookie' or 'token'")
        if key is not None:
            if not isinstance(key, str) or not PROGRAM_KEY.match(key):
                raise ValueError('beyond_remote: not a key for programs of a Beyond Remote server')
            if token is not None:
                raise ValueError('beyond_remote: a key for programs or a sign-in token, not both')
            mode = 'token'
        if not isinstance(retries, int) or isinstance(retries, bool) or not 0 <= retries <= 10:
            raise ValueError('beyond_remote: retries is a whole number from 0 to 10')
        if not isinstance(retry_wait, (int, float)) or not 0 <= retry_wait <= 60:
            raise ValueError('beyond_remote: retry_wait is seconds, from 0 to 60')
        if isinstance(retry_calls, str):
            retry_calls = retry_calls.split(',')
        elif retry_calls is not None and not isinstance(retry_calls, (list, tuple, set, frozenset)):
            raise ValueError('beyond_remote: retry_calls names calls, in a list or a text with commas')
        if on_token is not None and not callable(on_token):
            raise ValueError('beyond_remote: on_token is a function')
        if cookies is not None and (mode != 'cookie' or not isinstance(cookies, http.cookiejar.CookieJar)):
            raise ValueError('beyond_remote: cookies is an http.cookiejar.CookieJar, in cookie mode')
        self.url = url
        self.mode = mode
        self.timeout = timeout
        self.retries = retries
        self.retry_wait = retry_wait
        self.retry_calls = [str(n).strip() for n in (retry_calls or []) if str(n).strip()]
        self._key = key
        self._on_token = on_token
        self._csrf = None
        self._sign_in = self._plain_token(token) if mode == 'token' and key is None else None
        self._takes_uploads = None
        handlers = [_NoRedirect(), urllib.request.HTTPSHandler(context=context or ssl.create_default_context())]
        self.cookies = None
        if mode == 'cookie':
            self.cookies = cookies if cookies is not None else http.cookiejar.CookieJar()
            handlers.append(_Cookies(self.cookies))
        self._opener = urllib.request.build_opener(*handlers)

    # -- the sign-in token (token mode) --------------------------------

    @staticmethod
    def _plain_token(value):
        if value in (None, ''):
            return None
        if not isinstance(value, str) or not SIGN_IN_TOKEN.match(value):
            raise ValueError('beyond_remote: not a sign-in token of a Beyond Remote server')
        return value

    def token(self):
        """The sign-in token (token mode), or None: what to keep for the
        next time, and to give back as token=."""
        return self._sign_in

    def set_token(self, value):
        """Gives a sign-in token back, or forgets it with None (which signs
        nobody out on the server: call your sign-out first)."""
        if self.mode != 'token' or self._key is not None:
            raise ValueError("beyond_remote: set_token is for a connection made with mode='token'")
        self._keep(self._plain_token(value))

    def _keep(self, value):
        if value == self._sign_in:
            return
        self._sign_in = value
        if self._on_token is not None:
            # the application's own: what it raises does not fail the
            # call that brought the token
            try:
                self._on_token(value)
            except Exception:
                pass

    # -- one request ----------------------------------------------------

    def _post(self, request, upload=None, on_progress=None):
        """One request and the answer to it, whatever it says: (answer,
        status, the sign-in token it went with)."""
        call = json.dumps(request, separators=(',', ':'), ensure_ascii=False).encode('utf-8')
        headers = {'X-Beyond-Remote': str(PROTOCOL)}
        sent = None
        if self.mode == 'token':
            headers['X-Beyond-Remote-Auth'] = 'token'
            sent = self._key or self._sign_in
            if sent:
                headers['X-Beyond-Token'] = sent
        elif self._csrf:
            headers['X-Beyond-CSRF'] = self._csrf
        if upload is None:
            headers['Content-Type'] = 'application/json'
            body, size = call, len(call)
        else:
            # the call's length in bytes, a line's end, the call, the file
            headers['Content-Type'] = 'application/octet-stream'
            head = str(len(call)).encode('ascii') + b'\n' + call
            length = _size_of(upload)
            body, size = self._stream(head, upload, length, on_progress), len(head) + length
        headers['Content-Length'] = str(size)
        req = urllib.request.Request(self.url, data=body, headers=headers, method='POST')
        try:
            with self._opener.open(req, timeout=self.timeout) as response:
                status, text, wait = response.status, response.read(), response.headers.get('Retry-After')
        except urllib.error.HTTPError as e:
            status, wait = e.code, e.headers.get('Retry-After') if e.headers else None
            try:
                text = e.read()
            finally:
                e.close()
        except RemoteError:
            raise
        except (urllib.error.URLError, http.client.HTTPException, socket.timeout, OSError) as e:
            raise RemoteError('network', 'The server could not be reached: %s' % getattr(e, 'reason', e), 0)
        try:
            answer = json.loads(text.decode('utf-8'))
        except (UnicodeDecodeError, ValueError):
            answer = None
        if not isinstance(answer, dict) or answer.get('v') != PROTOCOL:
            raise RemoteError('bad_answer', 'The server did not answer as a Beyond Remote server.', status)
        if self.mode == 'token':
            if self._key is None and isinstance(answer.get('token'), str) and SIGN_IN_TOKEN.match(answer['token']):
                self._keep(answer['token'])
        elif isinstance(answer.get('csrf'), str):
            self._csrf = answer['csrf']
        answer['_wait'] = wait
        return answer, status, sent

    @staticmethod
    def _stream(head, upload, length, on_progress):
        def chunks():
            yield head
            done = 0
            if isinstance(upload, (bytes, bytearray, memoryview)):
                view = memoryview(upload)
                while done < length:
                    piece = bytes(view[done:done + CHUNK])
                    done += len(piece)
                    yield piece
                    if on_progress:
                        on_progress(done, length)
            else:
                while done < length:
                    piece = upload.read(min(CHUNK, length - done))
                    if not piece:
                        raise RemoteError('file', 'The file ended before its length.', 0)
                    done += len(piece)
                    yield piece
                    if on_progress:
                        on_progress(done, length)
            if length == 0 and on_progress:
                on_progress(0, 0)
        return chunks()

    def _refusal(self, error, status, sent, wait=None):
        """The error a refusal is raised as. A token the server no longer
        knows is forgotten; not one that took its place meanwhile."""
        error = error if isinstance(error, dict) else {}
        status = error.get('status') or status
        if (self.mode == 'token' and self._key is None and sent and self._sign_in == sent
                and error.get('code') == 'sign_in' and status == 401):
            self._keep(None)
        try:
            wait = int(wait) if wait is not None else None
        except ValueError:
            wait = None
        return RemoteError(error.get('code') or 'failed', error.get('message'), status, error.get('ref'), wait)

    def _send(self, name, params, key=None, upload=None, place=None, on_progress=None):
        if not isinstance(name, str) or not name:
            raise ValueError('beyond_remote: a call is named')
        request = {'v': PROTOCOL, 'call': name}
        if params is not None:
            request['params'] = params
        if key:
            request['once'] = key
        if upload is not None:
            request['file'] = place
        answer, status, sent = self._post(request, upload, on_progress)
        if answer.get('ok') is True:
            return answer.get('result')
        raise self._refusal(answer.get('error'), status, sent, answer.get('_wait'))

    def _send_twice(self, name, params, key=None, upload=None, place=None, on_progress=None):
        # A call refused for the session's token (none yet, or one from
        # before a sign-in elsewhere) is tried once more with a new one.
        start = upload.tell() if upload is not None and hasattr(upload, 'tell') else None
        try:
            return self._send(name, params, key, upload, place, on_progress)
        except RemoteError as e:
            if e.code != 'csrf':
                raise
        self.hello()
        if start is not None:
            upload.seek(start)
        return self._send(name, params, key, upload, place, on_progress)

    def _may_retry(self, name):
        return self.retries > 0 and (not self.retry_calls or name in self.retry_calls)

    def _invoke(self, name, params, key=None, upload=None, place=None, on_progress=None):
        left = self.retries if self._may_retry(name) else 0
        wait = self.retry_wait
        if left and not key:
            key = new_key()
        start = upload.tell() if upload is not None and hasattr(upload, 'tell') else None
        while True:
            try:
                return self._send_twice(name, params, key, upload, place, on_progress)
            except RemoteError as e:
                if left < 1 or e.code not in ('network', 'once_running'):
                    raise
            left -= 1
            time.sleep(wait)
            wait *= 2
            if start is not None:
                upload.seek(start)

    # -- what a program calls -------------------------------------------

    def call(self, name, *params):
        """The handler's value: the parameters in order, eight at most."""
        return self._invoke(name, list(params))

    def call_with(self, name, value):
        """One parameter; a list goes as a list."""
        return self._invoke(name, [value] if isinstance(value, list) else value)

    def call_once(self, key, name, *params):
        """A call under a key of the program's own (new_key() makes one).
        A handler the page names with remoteOnce runs once for a key:
        sent again with the same key, the call is answered with what it
        was answered the first time. One key for one thing the user
        means to do; a new try after a refusal takes a new key."""
        if not isinstance(key, str) or not CALL_KEY.match(key):
            raise ValueError('beyond_remote: ' + KEY_WORDS)
        return self._invoke(name, list(params), key)

    def hello(self):
        """{'protocol': 1, 'user': who is signed in, or ''}"""
        return self._send('remote.hello', None)

    def batch(self, calls):
        """Several calls in one request, run in their order: calls is a
        list of (name, p1, p2...) or {'call', 'params', 'once'}. Returns
        a list with, for each call, its value or the RemoteError it was
        refused with (raised only when the request as a whole got no
        answer or was refused). After a call that signs someone in or out
        the server runs none of the rest ("not_run"): sign in by itself.
        """
        if not isinstance(calls, (list, tuple)) or not calls:
            raise ValueError('beyond_remote: batch takes a list of calls')
        request = []
        for item in calls:
            if isinstance(item, dict) and isinstance(item.get('call'), str):
                one = {'call': item['call']}
                if 'params' in item:
                    one['params'] = item['params']
                if item.get('once') is not None:
                    if not isinstance(item['once'], str) or not CALL_KEY.match(item['once']):
                        raise ValueError('beyond_remote: ' + KEY_WORDS)
                    one['once'] = item['once']
            elif isinstance(item, (list, tuple)) and item and isinstance(item[0], str):
                one = {'call': item[0], 'params': list(item[1:])}
            else:
                raise ValueError("beyond_remote: a call of a batch is ('name', parameter...) or {'call', 'params', 'once'}")
            request.append(one)
        left = self.retries if all(self._may_retry(one['call']) for one in request) else 0
        if left:
            for one in request:
                one.setdefault('once', new_key())
        settled = [None] * len(request)
        said_hello = False
        wait = self.retry_wait
        places = list(range(len(request)))
        while places:
            try:
                answer, status, sent = self._post({'v': PROTOCOL, 'calls': [request[p] for p in places]})
            except RemoteError as e:
                if left < 1 or e.code != 'network':
                    raise
                left -= 1
                time.sleep(wait)
                wait *= 2
                continue
            if answer.get('ok') is not True:
                raise self._refusal(answer.get('error'), status, sent, answer.get('_wait'))
            results = answer.get('results')
            if not isinstance(results, list) or len(results) != len(places):
                raise RemoteError('bad_answer', 'The server did not answer as a Beyond Remote server.', status)
            again = []
            for place, one in zip(places, results):
                if isinstance(one, dict) and one.get('ok') is True:
                    settled[place] = one.get('result')
                    continue
                error = self._refusal(one.get('error') if isinstance(one, dict) else None, 0, sent)
                settled[place] = error
                if error.code == 'csrf' and not said_hello:
                    again.append(place)
                elif error.code == 'once_running' and left > 0:
                    again.append(place)
            if again and any(isinstance(settled[p], RemoteError) and settled[p].code == 'csrf' for p in again):
                said_hello = True
                self.hello()
            elif again:
                left -= 1
                time.sleep(wait)
                wait *= 2
            places = again
        return settled

    def upload(self, name, params, on_progress=None, once=None):
        """A call with a file among its parameters (bytes, or a file opened
        in binary mode), which goes as it is and not as text inside the
        call. on_progress(sent, total) is told as the file goes, after
        each piece; what it raises stops the file where it is, and
        upload() raises it (told of the whole file, the call had gone
        whole). once is a key as call_once takes one. A server from
        before uploads is sent the file the old way, inside the call."""
        if not isinstance(params, (list, tuple)):
            raise ValueError("beyond_remote: upload takes the call's parameters as a list, the file among them")
        params = list(params)
        places = [i for i, value in enumerate(params) if _is_file(value)]
        if len(places) != 1:
            raise ValueError('beyond_remote: upload sends one file among the parameters; give others with file_param')
        if on_progress is not None and not callable(on_progress):
            raise ValueError('beyond_remote: on_progress is a function')
        if once is not None and (not isinstance(once, str) or not CALL_KEY.match(once)):
            raise ValueError('beyond_remote: ' + KEY_WORDS)
        place = places[0]
        data = params[place]
        params[place] = None
        if self._takes_uploads is None:
            answer, status, sent = self._post({'v': PROTOCOL, 'call': 'remote.hello', 'params': [None], 'file': 1},
                                              upload=b'')
            error = answer.get('error') if isinstance(answer.get('error'), dict) else {}
            if answer.get('ok') is True:
                self._takes_uploads = True
            elif error.get('code') == 'content_type':
                self._takes_uploads = False
            else:
                raise self._refusal(error, status, sent, answer.get('_wait'))
        if self._takes_uploads:
            return self._invoke(name, params, once, data, place + 1, on_progress)
        size = _size_of(data)
        params[place] = file_param(data)
        value = self._invoke(name, params, once)
        if on_progress:
            on_progress(size, size)
        return value

    def link_url(self, link):
        """The address of a link to a file that a handler made with
        remoteFileLink: beside the server's own page, never elsewhere."""
        if not isinstance(link, str) or not FILE_LINK.match(link):
            raise ValueError('beyond_remote: not a link to a file that a handler made with remoteFileLink')
        page = re.sub(r'[?#].*\Z', '', self.url, flags=re.S)
        return page[:page.rindex('/') + 1] + link
