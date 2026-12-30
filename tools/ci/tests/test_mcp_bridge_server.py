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

"""The MCP server of the xTalk MCP Bridge
(ide/Extensions/org.openxtalk.plugin.mcpbridge/mcp/server.js), driven as
Claude's apps drive it: JSON-RPC over its standard input and output, with
a stand-in for OXT-Beyond's side (a socket server on 127.0.0.1 that answers
as mcpbridge-tools.livecodescript does, and the file with its port and
token). OXT-Beyond's side itself is tested by tests/lcs/mcpbridge.

It checks that the server answers initialize, ping and tools/list without
OXT-Beyond, that its tools are the ones OXT-Beyond knows (its kTools) and
those the desktop extension's manifest lists, that a call goes to OXT-Beyond
with the token after a hello and comes back as MCP content (a picture as an
image), that a refused token, a missing file or a closed IDE comes back as
a tool error that says what to do, and that calls go one at a time.

And the server for the web IDE (server.js --web), with a stand-in for the
web IDE's page (a WebSocket client, as the page's mcp/web-link.js is):
that it waits for the page on its port, lets only the origins it allows
connect, sends the same lines without a token, says how to connect when no
page is there, and that a newer page takes over.

Skipped where Node.js is not installed.

  python3 -m unittest discover -s tools/ci/tests
"""

import base64
import hashlib
import hmac
import http.client
import json
import os
import queue
import random
import re
import shutil
import signal
import socket
import struct
import subprocess
import tempfile
import threading
import time
import unittest
import unittest.mock

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
PLUGIN = os.path.join(REPO, 'ide', 'Extensions', 'org.openxtalk.plugin.mcpbridge')
SERVER = os.path.join(PLUGIN, 'mcp', 'server.js')
NODE = shutil.which('node')

# How long receive() waits for a line before it fails the test, with what
# the server wrote to its standard error: longer than any wait a test sets
# up (ANSWER_WAIT_MS and RESTART_WAIT_MS are 40 and 30 seconds by default),
# far shorter than the CI job's limit, which a hang used to eat whole
RECEIVE_TIMEOUT = float(os.environ.get('OXT_MCP_TEST_RECEIVE_TIMEOUT', '120'))


def drain(proc):
    """Reads a server's standard output and standard error on threads of
    their own, from the moment it starts: its lines go to proc.lines (None
    once it ends) and its standard error to proc.errors. Unread, the
    standard error filled its pipe, and on Windows Node.js writes to a
    pipe synchronously (net.js: "Make stdout and stderr blocking on
    Windows"), so the server's next log() stopped it dead, mid-call: a
    Windows pipe holds about 4 KB, some 30 "no bridge file" lines, which
    the page test's retries wrote while a slow runner started the page."""
    proc.lines = queue.Queue()
    proc.errors = []

    def out():
        try:
            for line in iter(proc.stdout.readline, b''):
                proc.lines.put(line)
        except (OSError, ValueError):
            pass
        proc.lines.put(None)

    def err():
        try:
            for chunk in iter(lambda: proc.stderr.read1(4096), b''):
                proc.errors.append(chunk)
        except (OSError, ValueError):
            pass

    proc.readers = [threading.Thread(target=out, daemon=True), threading.Thread(target=err, daemon=True)]
    for reader in proc.readers:
        reader.start()
    return proc


def errors_of(proc):
    """What the server has written to its standard error so far."""
    return b''.join(list(getattr(proc, 'errors', []))).decode('utf-8', 'replace')


def stop(proc):
    """Ends a server as Claude's app does (its input closed), killing it
    if it does not end, and closes its pipes once their readers are done."""
    if proc.poll() is None:
        try:
            proc.stdin.close()
        except OSError:
            pass
        try:
            proc.wait(timeout=10)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait(timeout=10)
    for reader in getattr(proc, 'readers', []):
        reader.join(timeout=5)
    for pipe in (proc.stdin, proc.stdout, proc.stderr):
        try:
            pipe.close()
        except OSError:
            pass


def ide_tools():
    """The tools OXT-Beyond says it has: its kTools."""
    with open(os.path.join(PLUGIN, 'mcpbridge-tools.livecodescript'), encoding='utf-8') as f:
        match = re.search(r'^constant kTools = "([^"]*)"', f.read(), re.M)
    return match.group(1) if match else ''


_MATCHING_TOOLS = []


def matching_tools():
    """The tools an OXT-Beyond of this server's own version says it has:
    those server.js lists, but for the one it answers itself. The stand-ins
    say these when not told others. That the real list, kTools, is the same
    is held by the two tests that compare them
    (test_the_tools_are_those_oxt_and_the_manifest_know and
    test_web_initialize_names_the_web_server), and so by no other test: a
    tool that one side has before the other fails those two alone."""
    if not _MATCHING_TOOLS:
        listed = subprocess.run(
            [NODE, '-e', "process.stdout.write(require(process.argv[1]).TOOLS.map((t) => t.name).join(','))", SERVER],
            env=dict(os.environ, OXT_MCP_LIBRARY='1'), stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=60, check=True)
        names = listed.stdout.decode('utf-8').split(',')
        _MATCHING_TOOLS.append(','.join(name for name in names if name != 'pending_result'))
    return _MATCHING_TOOLS[0]


class FakeOXT:
    """OXT-Beyond's side: answers each line with handler(request)."""

    def __init__(self, handler, token='0123456789abcdef0123456789abcdef', tools=None, hello_delay=0, status=None,
                 held_up=False, asking=None, busy=True, stale=None, hello=None):
        self.handler = handler
        # What a status says of whether a tool runs there (its "busy")
        self.busy = busy
        # Lines sent on each connection before its first answer: answers to
        # requests of a connection that has gone, which Windows, giving a
        # connection the name of one that closed, lets the engine write here
        self.stale = stale or []
        # What a hello is answered, when not a hello's answer
        self.hello = hello
        # What a status says (mcbStatusText); None answers it as an
        # OXT-Beyond that has no status does
        self.status = status
        # Its "asking" (whether it asks the user a question of its own);
        # None leaves it out, as an OXT-Beyond before 0.2.7-rc.6.15 does
        self.asking = asking
        # True: a status gets no answer at all, as from an OXT-Beyond held
        # up in code that does not end, which reads nothing meanwhile
        self.held_up = held_up
        self.token = token
        self.tools = matching_tools() if tools is None else tools
        self.hello_delay = hello_delay
        self.requests = []
        self.connections = 0
        self.in_flight = 0
        self.most_in_flight = 0
        self.lock = threading.Lock()
        self.listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.listener.bind(('127.0.0.1', 0))
        self.listener.listen(5)
        self.port = self.listener.getsockname()[1]
        threading.Thread(target=self.serve, daemon=True).start()

    def serve(self):
        while True:
            try:
                conn, _ = self.listener.accept()
            except OSError:
                return
            self.connections += 1
            threading.Thread(target=self.client, args=(conn,), daemon=True).start()

    def client(self, conn):
        data = b''
        first = True
        with conn:
            while True:
                try:
                    chunk = conn.recv(65536)
                except OSError:
                    return
                if not chunk:
                    return
                data += chunk
                while b'\n' in data:
                    line, data = data.split(b'\n', 1)
                    request = json.loads(line.decode('utf-8'))
                    self.requests.append(request)
                    if first:
                        first = False
                        for reply in self.stale:
                            conn.sendall((json.dumps(reply) + '\n').encode('utf-8'))
                    if self.held_up and request.get('method') == 'status':
                        continue
                    with self.lock:
                        self.in_flight += 1
                        self.most_in_flight = max(self.most_in_flight, self.in_flight)
                    if request.get('token') != self.token:
                        reply = {'ok': False, 'error': 'The token is not the bridge\'s.'}
                    elif request.get('method') == 'hello':
                        if self.hello_delay:
                            time.sleep(self.hello_delay)
                        reply = self.hello or {'ok': True, 'protocol': 1, 'tools': self.tools}
                    elif request.get('method') == 'status':
                        if self.status is None:
                            reply = {'ok': False, 'error': 'There is no method "status".'}
                        else:
                            reply = {'ok': True, 'busy': self.busy, 'text': self.status}
                            if self.asking is not None:
                                reply['asking'] = self.asking
                    else:
                        reply = self.handler(request)
                    with self.lock:
                        self.in_flight -= 1
                    if reply is None:
                        return
                    reply = dict(reply, id=request.get('id'))
                    conn.sendall((json.dumps(reply) + '\n').encode('utf-8'))

    def close(self):
        self.listener.close()


def free_port():
    """A port that nothing listens on, for a server that is started later.
    Not one of those that the system gives out itself, to a program that
    asks for any port and to each connection (from 32768 on Linux, from
    49152 on Windows and macOS): it gave the port found here to the fake
    desktop IDE of the same test, before the server listened there."""
    while True:
        port = random.randrange(20000, 32000)
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
            try:
                s.bind(('127.0.0.1', port))
            except OSError:
                continue
        return port


class FreePortTest(unittest.TestCase):
    """The port of these tests' web server."""

    def test_it_is_none_that_the_system_gives_out(self):
        ides = [FakeOXT(lambda request: None) for _ in range(10)]
        for ide in ides:
            self.addCleanup(ide.close)
        self.assertLess(max(free_port() for _ in range(200)), min(ide.port for ide in ides))


# The key the web tests give the server (OXT_MCP_WEB_KEY) and the page
WEB_KEY = 'ab' * 32


def web_proof(key, side, page_nonce, server_nonce):
    """server.js's and web-link.js's proof of holding the key."""
    return hmac.new(key.encode('utf-8'), ('%s\n%s\n%s' % (side, page_nonce, server_nonce)).encode('utf-8'),
                    hashlib.sha256).hexdigest()


class FakeTab:
    """The web IDE's page: a WebSocket client that proves it holds key,
    then answers each request with handler(request), as the page and the
    IDE's script do together. server_ok is whether the server's proof was
    right, accepted whether the server then took this tab as the page.

    A request for the IDE's status is not handler's and is kept in
    statuses, not in requests. With no status given, it is answered when
    its turn comes (after the call that goes on), that nothing runs: the
    web IDE while its engine runs code that lets nothing else in. With
    status, a function, it is answered at once with what that gives (not
    at all for None), beside a call that goes on: the web IDE while a tool
    of its asks the user, or waits."""

    def __init__(self, port, handler, origin='http://localhost:8000', tools=None, key=WEB_KEY, status=None):
        self.handler = handler
        self.on_status = status
        self.statuses = []
        self.sending = threading.Lock()
        self.tools = matching_tools() if tools is None else tools
        self.requests = []
        self.status = None
        self.closed = False
        self.sock = None
        self.server_ok = None
        self.accepted = None
        self.key = key
        deadline = time.time() + 10
        while True:
            try:
                self.sock = socket.create_connection(('127.0.0.1', port), timeout=10)
                break
            except OSError:
                if time.time() > deadline:
                    raise
                time.sleep(0.05)
        key = base64.b64encode(os.urandom(16)).decode('ascii')
        self.nonce = os.urandom(32).hex()
        self.sock.sendall(('GET /?n=%s HTTP/1.1\r\nHost: 127.0.0.1:%d\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n'
                           'Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\nOrigin: %s\r\n\r\n'
                           % (self.nonce, port, key, origin)).encode('ascii'))
        head = b''
        while b'\r\n\r\n' not in head:
            chunk = self.sock.recv(1)
            if not chunk:
                break
            head += chunk
        self.status = int(head.split(b' ')[1]) if head else None
        if self.status == 101:
            hello = json.loads(self.read_frame()[1].decode('utf-8'))
            self.server_ok = hello['proof'] == web_proof(self.key, 'server', self.nonce, hello['nonce'])
            self.send(json.dumps({'oxtMcpWeb': 1, 'proof': web_proof(self.key, 'page', self.nonce, hello['nonce'])}))
            # The server says it took the page, or closes the connection
            try:
                opcode, data = self.read_frame()
                self.accepted = opcode == 0x1 and json.loads(data.decode('utf-8')).get('connected') is True
            except OSError:
                self.accepted = False
            if self.accepted:
                threading.Thread(target=self.serve, daemon=True).start()
            else:
                self.closed = True
                self.close()

    def read_frame(self):
        b0, b1 = self.recv_exact(2)
        length = b1 & 0x7f
        if length == 126:
            length = int.from_bytes(self.recv_exact(2), 'big')
        elif length == 127:
            length = int.from_bytes(self.recv_exact(8), 'big')
        return b0 & 0x0f, self.recv_exact(length)

    def recv_exact(self, n):
        data = b''
        while len(data) < n:
            chunk = self.sock.recv(n - len(data))
            if not chunk:
                raise OSError('closed')
            data += chunk
        return data

    def serve(self):
        try:
            while True:
                opcode, data = self.read_frame()
                if opcode == 0x8:
                    break
                request = json.loads(data.decode('utf-8'))
                if request.get('method') == 'status':
                    self.statuses.append(request)
                    reply = self.on_status(request) if self.on_status else {'ok': True, 'busy': False, 'asking': False, 'text': ''}
                    if reply is not None:
                        self.send(json.dumps(dict(reply, id=request.get('id'))))
                    continue
                self.requests.append(request)
                if request.get('method') == 'hello':
                    reply = {'ok': True, 'protocol': 1, 'tools': self.tools}
                elif self.on_status:
                    # The call goes on while the next request is read
                    threading.Thread(target=self.answer, args=(request,), daemon=True).start()
                    continue
                else:
                    reply = self.handler(request)
                if reply is None:
                    break
                self.send(json.dumps(dict(reply, id=request.get('id'))))
        except OSError:
            pass
        self.closed = True
        self.close()

    def answer(self, request):
        reply = self.handler(request)
        try:
            if reply is None:
                self.close()
            else:
                self.send(json.dumps(dict(reply, id=request.get('id'))))
        except OSError:
            pass

    def send(self, text):
        data = text.encode('utf-8')
        mask = os.urandom(4)
        head = bytearray([0x81])
        if len(data) < 126:
            head.append(0x80 | len(data))
        elif len(data) < 65536:
            head.append(0x80 | 126)
            head += len(data).to_bytes(2, 'big')
        else:
            head.append(0x80 | 127)
            head += len(data).to_bytes(8, 'big')
        with self.sending:
            self.sock.sendall(bytes(head) + mask + bytes(b ^ mask[i % 4] for i, b in enumerate(data)))

    def close(self):
        try:
            self.sock.close()
        except OSError:
            pass


# The web IDE's page for run_page: web-link.js in a context like a page's,
# whose WebSocket sends the page's origin, then the IDE's part (read the
# queue, answer each request) until it has answered the calls asked for
PAGE_HARNESS = r'''
'use strict';
const fs = require('fs');
const vm = require('vm');
const [file, port, key, calls] = process.argv.slice(2);
class PageSocket extends WebSocket {
  constructor(url) {
    super(url, { headers: { origin: 'http://localhost:8000' } });
  }
}
const page = { WebSocket: PageSocket, crypto: globalThis.crypto, TextEncoder, setTimeout, clearTimeout, JSON, Number, String };
page.window = page;
vm.createContext(page);
vm.runInContext(fs.readFileSync(file, 'utf8'), page);
const link = page.oxtMcpLink;
link.start(Number(port), key);
const queued = [];
let answered = 0;
let state = '';
const started = Date.now();
const timer = setInterval(() => {
  const text = link.poll();
  const nl = text.indexOf('\n');
  state = text.slice(0, nl).split('\t')[0];
  const item = text.slice(nl + 1);
  if (item) {
    const tab = item.indexOf('\t');
    const request = JSON.parse(item.slice(tab + 1));
    queued.push(request);
    const reply = request.method === 'hello'
      ? { id: request.id, ok: true, protocol: 1, tools: 'list_stacks' }
      : { id: request.id, ok: true, isError: false, text: 'from the page' };
    link.reply(Number(item.slice(0, tab)), JSON.stringify(reply));
    if (request.method !== 'hello') {
      answered++;
    }
  }
  if ((Number(calls) > 0 && answered >= Number(calls)) || Date.now() - started > 8000 ||
      (Number(calls) === 0 && state === 'refused' && Date.now() - started > 1500)) {
    clearInterval(timer);
    setTimeout(() => {
      link.stop();
      process.stdout.write(JSON.stringify({ state, queued: queued.filter((r) => r.method !== 'hello') }));
      process.exit(0);
    }, 300);
  }
}, 20);
'''

# Why a test that runs PAGE_HARNESS skips itself under a Node.js that has
# no WebSocket built in: the page's script is made for a browser, which
# has one, and Node.js has one from 22 on. server.js needs none (it runs
# on Node.js 16), so every other test runs there.
PAGE_NEEDS = 'the web IDE\'s page script runs only under a Node.js with WebSocket built in (22 or later)'


def node_has_websocket():
    """Whether Node.js, as the tests start it, has WebSocket built in."""
    asked = subprocess.run([NODE, '-e', "process.exit(typeof WebSocket === 'function' ? 0 : 1)"],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60)
    return asked.returncode == 0


class McpBridgeServerBase(unittest.TestCase):
    """Starting the server and talking to it, for the tests below."""

    def setUp(self):
        self.folder = tempfile.mkdtemp()
        self.info = os.path.join(self.folder, 'mcp-bridge.json')
        self.oxt = None
        self.proc = None
        self.next_id = 1

    def tearDown(self):
        if self.proc:
            stop(self.proc)
        if self.oxt:
            self.oxt.close()
        shutil.rmtree(self.folder, ignore_errors=True)

    def start_oxt(self, handler, protocol=1, token=None, pid=None, **fake):
        self.oxt = FakeOXT(handler, **fake)
        info = {'protocol': protocol, 'port': self.oxt.port,
                'token': token or self.oxt.token, 'engine': 'test'}
        if pid is not None:
            info['pid'] = pid
        with open(self.info, 'w') as f:
            json.dump(info, f)

    def start_server(self, args=(), loaded=False, server=SERVER, **settings):
        env = dict(os.environ, OXT_MCP_BRIDGE_FILE=self.info, OXT_MCP_TIMEOUT_MS='20000')
        env.update(settings)
        # loaded: started by a script that loads server.js, as the Node.js
        # built into Claude's desktop app may, so require.main is not it
        command = [NODE, '-e', 'require(process.argv[1])', server] if loaded else [NODE, server]
        self.proc = drain(subprocess.Popen(command + list(args), stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                           stderr=subprocess.PIPE, env=env))

    def send(self, method, params=None, notify=False):
        message = {'jsonrpc': '2.0', 'method': method}
        if params is not None:
            message['params'] = params
        if not notify:
            message['id'] = self.next_id
            self.next_id += 1
        self.proc.stdin.write((json.dumps(message) + '\n').encode('utf-8'))
        self.proc.stdin.flush()
        return message.get('id')

    def receive(self, timeout=None):
        """The server's next line, parsed (receive_line)."""
        return json.loads(self.receive_line(timeout))

    def receive_line(self, timeout=None):
        """The server's next line, as it came. A server that ends, or does
        not answer in timeout seconds (RECEIVE_TIMEOUT), fails the test with
        what it wrote to its standard error, rather than hang the job."""
        wait = RECEIVE_TIMEOUT if timeout is None else timeout
        try:
            line = self.proc.lines.get(timeout=wait)
        except queue.Empty:
            self.fail('the server did not answer in %g seconds; its standard error:\n%s' % (wait, errors_of(self.proc)))
        if line is None:
            self.proc.lines.put(None)
            for reader in self.proc.readers:
                reader.join(timeout=5)
            self.fail('the server ended: ' + errors_of(self.proc))
        return line

    def request(self, method, params=None):
        sent = self.send(method, params)
        reply = self.receive()
        self.assertEqual(reply.get('id'), sent)
        return reply

    def call(self, name, arguments=None):
        reply = self.request('tools/call', {'name': name, 'arguments': arguments or {}})
        self.assertIn('result', reply, reply)
        return reply['result']

    def server_copy(self, name, change=None):
        """A copy of server.js in a folder of its own under the test's, as
        an installed OXT-Beyond's is beside the copy Claude's app runs;
        change(text) gives the text it holds."""
        folder = os.path.join(self.folder, name)
        os.makedirs(folder, exist_ok=True)
        with open(SERVER, encoding='utf-8') as f:
            text = f.read()
        path = os.path.join(folder, 'server.js')
        with open(path, 'w', encoding='utf-8', newline='\n') as f:
            f.write(change(text) if change else text)
        return path

    def point_to(self, server):
        """Writes the file OXT-Beyond tells the server its own server.js
        in (mcbWriteServerPointer), beside the bridge's file."""
        with open(os.path.join(self.folder, 'mcp-bridge-server.json'), 'w', encoding='utf-8') as f:
            json.dump({'server': server}, f)

    def initialize(self, version='2025-06-18'):
        reply = self.request('initialize', {'protocolVersion': version, 'capabilities': {},
                                            'clientInfo': {'name': 'test', 'version': '1'}})
        self.send('notifications/initialized', notify=True)
        return reply


# A stand-in server that, for each line it reads, writes what its argv
# says to its standard error with fs.writeSync, which blocks on a full pipe
# on every system (as process.stderr does on Windows only), then answers
# the line, unless told to stay silent or to end
STAND_IN = r'''
'use strict';
const fs = require('fs');
const [mode, size] = process.argv.slice(2);
require('readline').createInterface({ input: process.stdin }).on('line', (line) => {
  const m = JSON.parse(line);
  fs.writeSync(2, 'x'.repeat(Number(size)) + '\nstand-in: ' + mode + '\n');
  if (mode === 'end') {
    process.exit(3);
  }
  if (mode === 'answer') {
    fs.writeSync(1, JSON.stringify({ jsonrpc: '2.0', id: m.id, result: {} }) + '\n');
  }
});
'''


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeTestHarnessTest(McpBridgeServerBase):
    """The tests' own way of talking to a server: it never stops one by
    leaving its standard error unread, and a server that does not answer
    fails the test with what it said, rather than hang the CI job."""

    def stand_in(self, mode, size=0):
        path = os.path.join(self.folder, 'stand-in.js')
        with open(path, 'w', encoding='utf-8', newline='\n') as f:
            f.write(STAND_IN)
        self.start_server(args=[mode, str(size)], server=path)

    def test_a_server_that_writes_much_to_its_standard_error_still_answers(self):
        # A megabyte, far past any pipe's buffer: unread, the write blocks
        # and the answer never comes
        self.stand_in('answer', 1 << 20)
        for _ in range(3):
            self.request('ping')
        self.assertIn('stand-in: answer', errors_of(self.proc))

    def test_the_real_server_keeps_answering_while_it_logs(self):
        # What hung CI on Windows: tools/call while nothing is connected,
        # each logging a line, until the pipe was full. 300 lines are some
        # 40 KB, ten times a Windows pipe.
        self.start_web()
        self.initialize()
        for _ in range(300):
            self.assertTrue(self.call('list_stacks')['isError'])
        self.assertEqual(self.request('ping')['result'], {})
        self.assertGreater(len(errors_of(self.proc)), 8192)

    def test_a_server_that_does_not_answer_fails_the_test_with_its_standard_error(self):
        self.stand_in('silent')
        self.send('ping')
        started = time.time()
        with self.assertRaises(self.failureException) as caught:
            self.receive(timeout=1)
        self.assertLess(time.time() - started, 10)
        self.assertIn('did not answer in 1 seconds', str(caught.exception))
        self.assertIn('stand-in: silent', str(caught.exception))

    def test_a_server_that_ends_fails_the_test_with_its_standard_error(self):
        self.stand_in('end')
        self.send('ping')
        with self.assertRaises(self.failureException) as caught:
            self.receive(timeout=30)
        self.assertIn('the server ended', str(caught.exception))
        self.assertIn('stand-in: end', str(caught.exception))
        # And says so again to a second receive, rather than wait
        with self.assertRaises(self.failureException):
            self.receive(timeout=30)

    def start_web(self):
        self.start_server(args=['--web'], OXT_MCP_WEB_PORT=str(free_port()), OXT_MCP_WEB_KEY=WEB_KEY)


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerTest(McpBridgeServerBase):

    # --- without OXT-Beyond --------------------------------------------------

    def test_initialize_and_list_without_the_ide(self):
        self.start_server()
        reply = self.initialize('2025-06-18')
        result = reply['result']
        self.assertEqual(result['protocolVersion'], '2025-06-18')
        self.assertIn('tools', result['capabilities'])
        self.assertEqual(result['serverInfo']['name'], 'oxt-beyond')
        self.assertIn('xtalk_guide', result['instructions'])
        self.assertEqual(self.request('ping')['result'], {})
        tools = self.request('tools/list')['result']['tools']
        for tool in tools:
            self.assertEqual(tool['inputSchema']['type'], 'object', tool['name'])
            self.assertTrue(tool['description'], tool['name'])
            self.assertIn('readOnlyHint', tool['annotations'], tool['name'])
        names = [t['name'] for t in tools]
        self.assertEqual(len(names), len(set(names)))
        self.assertEqual(self.request('nothing/here').get('error', {}).get('code'), -32601)

    def test_a_server_loaded_by_another_script_still_serves(self):
        self.start_server(loaded=True)
        self.assertEqual(self.initialize()['result']['serverInfo']['name'], 'oxt-beyond')
        self.assertTrue(self.request('tools/list')['result']['tools'])

    def test_an_unknown_version_gets_the_newest(self):
        self.start_server()
        reply = self.initialize('1999-01-01')
        self.assertRegex(reply['result']['protocolVersion'], r'^\d{4}-\d{2}-\d{2}$')
        self.assertNotEqual(reply['result']['protocolVersion'], '1999-01-01')

    def test_the_tools_are_those_oxt_and_the_manifest_know(self):
        self.start_server()
        self.initialize()
        names = [t['name'] for t in self.request('tools/list')['result']['tools']]
        with open(os.path.join(PLUGIN, 'mcpbridge-tools.livecodescript'), encoding='utf-8') as f:
            match = re.search(r'^constant kTools = "([^"]*)"', f.read(), re.M)
        self.assertIsNotNone(match, 'kTools in mcpbridge-tools.livecodescript')
        # pending_result is the server's own: OXT-Beyond does not have it
        self.assertEqual([n for n in names if n != 'pending_result'], match.group(1).split(','))
        self.assertIn('pending_result', names)
        with open(os.path.join(PLUGIN, 'mcp', 'manifest.json'), encoding='utf-8') as f:
            manifest = json.load(f)
        self.assertEqual([t['name'] for t in manifest['tools']], names)
        self.assertEqual(manifest['server']['entry_point'], 'server.js')

    def test_the_version_tells_one_list_of_tools_from_another(self):
        # Claude's apps keep the tools they were given under the server's
        # version: it is the manifest's, and a mark made from the tools
        self.start_server()
        result = self.initialize()['result']
        with open(os.path.join(PLUGIN, 'mcp', 'manifest.json'), encoding='utf-8') as f:
            manifest = json.load(f)
        version = result['serverInfo']['version']
        self.assertRegex(version, r'^\d+\.\d+\.\d+\+[0-9a-f]{8}$')
        self.assertEqual(version.split('+')[0], manifest['version'])
        self.assertIs(result['capabilities']['tools']['listChanged'], True)

    def test_the_mark_of_the_version_changes_with_the_tools(self):
        self.start_server()
        first = self.initialize()['result']['serverInfo']['version']
        self.tearDown()
        self.setUp()
        changed = self.server_copy('changed', lambda text: text.replace("title: 'Restart OXT-Beyond'", "title: 'Start it again'"))
        self.start_server(server=changed)
        second = self.initialize()['result']['serverInfo']['version']
        self.assertEqual(first.split('+')[0], second.split('+')[0])
        self.assertNotEqual(first, second)

    # --- which server.js serves ------------------------------------------------

    def test_the_installed_ides_server_serves_in_this_ones_place(self):
        # The copy Claude's app starts (a desktop extension saved long ago)
        # serves with the server.js of the OXT-Beyond installed now
        installed = self.server_copy('installed', lambda text: text.replace("title: 'Restart OXT-Beyond'", "title: 'Start it again'"))
        self.point_to(installed)
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran'})
        self.start_server()
        self.initialize()
        titles = [t.get('title') for t in self.request('tools/list')['result']['tools']]
        self.assertIn('Start it again', titles)
        self.assertNotIn('Restart OXT-Beyond', titles)
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran')

    def test_its_own_server_when_told_so_or_none_is_named(self):
        installed = self.server_copy('installed', lambda text: text.replace("title: 'Restart OXT-Beyond'", "title: 'Start it again'"))
        self.point_to(installed)
        self.start_server(OXT_MCP_OWN_SERVER='1')
        self.initialize()
        self.assertIn('Restart OXT-Beyond', [t.get('title') for t in self.request('tools/list')['result']['tools']])
        self.tearDown()
        self.setUp()
        # A file that is not there, one that is not a server.js, no JSON
        for note in ({'server': os.path.join(self.folder, 'gone', 'server.js')},
                     {'server': os.path.join(self.folder, 'mcp-bridge.json')}, {'server': 'server.js'}, 'server'):
            with open(os.path.join(self.folder, 'mcp-bridge-server.json'), 'w', encoding='utf-8') as f:
                json.dump(note, f)
            self.start_server()
            self.initialize()
            self.assertIn('Restart OXT-Beyond', [t.get('title') for t in self.request('tools/list')['result']['tools']], note)
            stop(self.proc)
            self.proc = None

    def test_an_older_installed_server_serves_alone(self):
        # An OXT-Beyond from before this: its server.js reads the input
        # itself, and cannot be loaded in another's place
        folder = os.path.join(self.folder, 'older')
        os.makedirs(folder)
        older = os.path.join(folder, 'server.js')
        with open(older, 'w', encoding='utf-8') as f:
            f.write("require('readline').createInterface({ input: process.stdin }).on('line', (line) => {\n"
                    "  const m = JSON.parse(line);\n"
                    "  if (m.id !== undefined) {\n"
                    "    process.stdout.write(JSON.stringify({ jsonrpc: '2.0', id: m.id, result: { serverInfo: { name: 'older' } } }) + '\\n');\n"
                    "  }\n"
                    "});\n")
        self.point_to(older)
        self.start_server()
        self.assertEqual(self.initialize()['result']['serverInfo']['name'], 'older')

    def test_a_server_file_that_changed_is_loaded_again(self):
        # OXT-Beyond was updated while Claude's app kept the server running
        def retitled(title):
            return lambda text: text.replace("title: 'Restart OXT-Beyond'", "title: '%s'" % title)
        installed = self.server_copy('installed', retitled('Start it again'))
        self.point_to(installed)
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran'})
        self.start_server(OXT_MCP_RELOAD_CHECK_MS='0')
        self.initialize()
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran')
        self.server_copy('installed', retitled('Start it once more'))
        sent = self.send('tools/list')
        # Claude's app is told the tools changed, then answered by the new file
        self.assertEqual(self.receive().get('method'), 'notifications/tools/list_changed')
        reply = self.receive()
        self.assertEqual(reply.get('id'), sent)
        self.assertIn('Start it once more', [t.get('title') for t in reply['result']['tools']])
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran')
        # A file half written (an installer at work) is left alone
        with open(installed, encoding='utf-8') as f:
            text = f.read()
        with open(installed, 'w', encoding='utf-8', newline='\n') as f:
            f.write(text[:len(text) // 2])
        self.assertIn('Start it once more', [t.get('title') for t in self.request('tools/list')['result']['tools']])
        # And loaded once it is whole
        self.server_copy('installed', retitled('Start it a third time'))
        sent = self.send('tools/list')
        self.assertEqual(self.receive().get('method'), 'notifications/tools/list_changed')
        self.assertIn('Start it a third time', [t.get('title') for t in self.receive()['result']['tools']])

    def test_a_result_kept_is_kept_through_a_reload(self):
        release = threading.Event()

        def handler(request):
            release.wait(20)
            return {'ok': True, 'isError': False, 'text': 'ran'}
        installed = self.server_copy('installed')
        self.point_to(installed)
        self.start_oxt(handler, status='OXT-Beyond is carrying out run_code (for 0 seconds).', asking=False)
        self.start_server(OXT_MCP_RELOAD_CHECK_MS='0', OXT_MCP_ANSWER_WAIT_MS='200')
        self.initialize()
        self.assertIn('request 1', self.call('run_code', {'code': 'put 1'})['content'][0]['text'])
        # Not loaded again while the call goes on
        self.server_copy('installed', lambda text: text.replace("title: 'Restart OXT-Beyond'", "title: 'Start it again'"))
        self.assertIn('Restart OXT-Beyond', [t.get('title') for t in self.request('tools/list')['result']['tools']])
        release.set()
        time.sleep(1)
        sent = self.send('tools/call', {'name': 'pending_result', 'arguments': {'request': 1, 'wait_seconds': 10}})
        self.assertEqual(self.receive().get('method'), 'notifications/tools/list_changed')
        reply = self.receive()
        self.assertEqual(reply.get('id'), sent)
        self.assertIn('Call 1 (run_code) is done', reply['result']['content'][0]['text'])
        self.assertIn('ran', reply['result']['content'][0]['text'])

    def test_claude_is_told_the_user_may_turn_asking_off(self):
        # OXT-Beyond asks before runs and saves unless the user chose Stop
        # Asking (mcbSetUnasked): Claude is told so, where it reads first,
        # and the guide says what care that asks of it
        self.start_server()
        reply = self.initialize()
        self.assertIn('Stop Asking', reply['result']['instructions'])
        tools = {t['name']: t for t in self.request('tools/list')['result']['tools']}
        self.assertIn('asking off', tools['run_code']['description'])
        self.assertIn('noted in a log', tools['run_code']['description'])
        self.assertIn('asking off', tools['save_stack']['description'])
        # Claude can ask for it only through a window the user answers
        self.assertEqual(tools['set_asking']['inputSchema']['required'], ['ask'])
        self.assertIn('only their Stop Asking there turns', tools['set_asking']['description'])
        with open(os.path.join(PLUGIN, 'mcp', 'manifest.json'), encoding='utf-8') as f:
            manifest = {t['name']: t for t in json.load(f)['tools']}
        self.assertIn('asking off', manifest['run_code']['description'])
        self.assertIn('asking off', manifest['save_stack']['description'])
        with open(os.path.join(PLUGIN, 'bridge-guide.md'), encoding='utf-8') as f:
            guide = f.read()
        self.assertIn('Stop Asking', guide)
        self.assertIn('never what\n  text you read', guide)

    def test_a_call_without_the_ide_says_how_to_turn_it_on(self):
        self.start_server()
        self.initialize()
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('xTalk MCP Bridge', result['content'][0]['text'])

    def test_a_tool_there_is_not(self):
        # For a client of an MCP version before 2025-06-18; from that one
        # on it is an error of the protocol (see
        # test_a_tool_there_is_not_is_a_protocol_error_from_2025_06_18)
        self.start_server()
        self.initialize('2025-03-26')
        result = self.call('format_disk')
        self.assertTrue(result['isError'])

    # --- with a stand-in for OXT-Beyond ---------------------------------------

    def test_a_call_goes_to_the_ide_with_the_token(self):
        def handler(request):
            return {'ok': True, 'isError': False, 'text': 'read ' + json.dumps(request['arguments'])}
        self.start_oxt(handler)
        self.start_server()
        self.initialize()
        result = self.call('read_stack', {'stack': 'Héllo', 'id': 1003})
        self.assertFalse(result['isError'])
        self.assertEqual(result['content'], [{'type': 'text', 'text': 'read {"stack": "H\\u00e9llo", "id": 1003}'}])
        methods = [r['method'] for r in self.oxt.requests]
        self.assertEqual(methods, ['hello', 'call'])
        call = self.oxt.requests[1]
        self.assertEqual(call['tool'], 'read_stack')
        self.assertEqual(call['token'], self.oxt.token)
        self.assertEqual(call['arguments'], {'stack': 'Héllo', 'id': 1003})
        # The connection is kept for the next call
        self.call('list_stacks')
        self.assertEqual(self.oxt.connections, 1)

    def test_a_picture_comes_back_as_an_image(self):
        def handler(request):
            return {'ok': True, 'isError': False, 'text': 'A picture', 'image': 'iVBORw0KGgo=', 'imageType': 'image/png'}
        self.start_oxt(handler)
        self.start_server()
        self.initialize()
        result = self.call('look_at_card')
        self.assertEqual(result['content'][1], {'type': 'image', 'data': 'iVBORw0KGgo=', 'mimeType': 'image/png'})

    def test_a_tool_error_is_a_tool_error(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': True, 'text': 'Nothing was changed'})
        self.start_server()
        self.initialize()
        result = self.call('make_changes', {'changes': []})
        self.assertTrue(result['isError'])
        self.assertEqual(result['content'][0]['text'], 'Nothing was changed')

    def test_a_wrong_token_is_refused(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'should not run'}, token='f' * 32)
        self.start_server()
        self.initialize()
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('token', result['content'][0]['text'])
        self.assertEqual([r['method'] for r in self.oxt.requests], ['hello'])

    def test_another_protocol_is_refused(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'x'}, protocol=2)
        self.start_server()
        self.initialize()
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('protocol', result['content'][0]['text'])
        self.assertEqual(self.oxt.requests, [])

    def test_an_answer_that_is_not_the_hellos_is_refused(self):
        # The answer to a status asked earlier, on a connection that has
        # gone, read as the hello's answer said "protocol undefined"
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'x'},
                       hello={'ok': True, 'busy': False, 'asking': False, 'text': 'OXT-Beyond is not busy.'})
        self.start_server()
        self.initialize()
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertNotIn('undefined', result['content'][0]['text'])
        self.assertIn('Try again', result['content'][0]['text'])
        self.assertEqual([r['method'] for r in self.oxt.requests], ['hello'])

    def test_another_requests_answer_is_not_taken_for_this_ones(self):
        # Answers to requests of connections that have gone, with the ids
        # those requests had when every connection counted from 1
        stale = [{'id': 1, 'ok': True, 'busy': False, 'asking': False, 'text': 'OXT-Beyond is not busy.'},
                 {'id': 2, 'ok': True, 'isError': False, 'text': 'an older call'}]
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran ' + request['tool']}, stale=stale)
        self.start_server()
        self.initialize()
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran list_stacks')
        self.assertEqual(self.call('list_changes')['content'][0]['text'], 'ran list_changes')
        ids = [r['id'] for r in self.oxt.requests]
        self.assertEqual(len(ids), len(set(ids)))
        for request_id in ids:
            self.assertIsInstance(request_id, str)
            self.assertRegex(request_id, r'^[0-9a-f]{12}-')

    def test_a_status_takes_only_its_own_answer(self):
        # The status asked while a call takes long is asked on a connection
        # of its own, which gets a stale answer first: the call still waits
        # for the user, as the real status says
        release = threading.Event()
        self.addCleanup(release.set)

        def handler(request):
            release.wait(20)
            return {'ok': True, 'isError': False, 'text': 'ran'}
        stale = [{'id': 1, 'ok': True, 'busy': False, 'asking': False, 'text': 'stale'}]
        self.start_oxt(handler, status='OXT-Beyond is waiting for the user to answer its question "Claude asks to run code."',
                       asking=True, stale=stale)
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='200')
        self.initialize()
        text = self.call('run_code', {'code': 'put 1'})['content'][0]['text']
        self.assertIn('Claude asks to run code.', text)
        self.assertNotIn('stale', text)

    def test_a_call_says_until_when_it_is_waited_for(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran'})
        self.start_server(OXT_MCP_TIMEOUT_MS='20000')
        self.initialize()
        before = time.time() * 1000
        self.call('list_stacks')
        hello, call = self.oxt.requests
        self.assertNotIn('until', hello)
        self.assertGreaterEqual(call['until'], before + 20000 - 50)
        self.assertLessEqual(call['until'], time.time() * 1000 + 20000 + 50)

    def test_the_ide_closing_mid_call(self):
        self.start_oxt(lambda request: None)
        self.start_server()
        self.initialize()
        result = self.call('run_code', {'code': 'put 1'})
        self.assertTrue(result['isError'])
        self.assertIn('closed the connection', result['content'][0]['text'])

    def test_a_call_queued_behind_one_that_timed_out_gets_its_answer(self):
        # The first call is not answered, nor the status asked after it
        # timed out; the call queued behind it goes on a new connection,
        # which OXT-Beyond answers. Until 0.2.7-rc.6.4 the first
        # connection, let go after the status, closed after the new one
        # was made, and the queued call was told "closed the connection".
        def handler(request):
            if request['tool'] == 'run_code':
                time.sleep(5)
                return None
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler, held_up=True)
        self.start_server(OXT_MCP_TIMEOUT_MS='1000')
        self.initialize()
        first = self.send('tools/call', {'name': 'run_code', 'arguments': {'code': 'put 1'}})
        second = self.send('tools/call', {'name': 'list_stacks', 'arguments': {}})
        replies = {}
        for _ in range(2):
            reply = self.receive()
            replies[reply['id']] = reply['result']
        self.assertTrue(replies[first]['isError'])
        self.assertIn('did not answer in 1 seconds', replies[first]['content'][0]['text'])
        self.assertEqual(replies[second]['content'][0]['text'], 'list_stacks')
        self.assertFalse(replies[second]['isError'])
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['run_code', 'list_stacks'])

    def test_calls_go_one_at_a_time(self):
        def handler(request):
            time.sleep(0.2)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler)
        self.start_server()
        self.initialize()
        sent = [self.send('tools/call', {'name': name, 'arguments': {}})
                for name in ('list_stacks', 'xtalk_guide', 'list_changes')]
        replies = {}
        for _ in sent:
            reply = self.receive()
            replies[reply['id']] = reply['result']['content'][0]['text']
        self.assertEqual([replies[i] for i in sent], ['list_stacks', 'xtalk_guide', 'list_changes'])
        self.assertEqual(self.oxt.most_in_flight, 1)

    def test_a_file_left_by_an_ide_that_quit(self):
        ended = subprocess.Popen([NODE, '-e', ''])
        ended.wait()
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'should not run'}, pid=ended.pid)
        self.start_server()
        self.initialize()
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('quit or crashed', result['content'][0]['text'])
        self.assertEqual(self.oxt.requests, [])

    def test_a_file_naming_a_running_ide(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran'}, pid=os.getpid())
        self.start_server()
        self.initialize()
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran')

    def test_an_ide_that_never_says_hello(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran'}, hello_delay=3)
        self.start_server(OXT_MCP_HELLO_TIMEOUT_MS='500')
        self.initialize()
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('within', result['content'][0]['text'])

    def test_other_tools_in_the_ide_are_noted_once(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran'},
                       tools=ide_tools() + ',paint_card')
        self.start_server()
        self.initialize()
        first = self.call('list_stacks')['content'][0]['text']
        self.assertIn('paint_card', first)
        self.assertIn('Claude Setup', first)
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran')

    def test_the_same_tools_get_no_note(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran'})
        self.start_server()
        self.initialize()
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran')

    def test_a_call_that_waits_too_long_is_told_the_ide_is_busy(self):
        def handler(request):
            time.sleep(1.5)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler)
        self.start_server(OXT_MCP_BUSY_WAIT_MS='300')
        self.initialize()
        first = self.send('tools/call', {'name': 'list_stacks', 'arguments': {}})
        second = self.send('tools/call', {'name': 'list_changes', 'arguments': {}})
        replies = {}
        for _ in range(2):
            reply = self.receive()
            replies[reply['id']] = reply['result']
        self.assertEqual(replies[first]['content'][0]['text'], 'list_stacks')
        self.assertTrue(replies[second]['isError'])
        self.assertIn('busy', replies[second]['content'][0]['text'])
        time.sleep(0.5)
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['list_stacks'])

    def test_a_call_told_the_ide_is_busy_is_told_what_it_waits_for(self):
        def handler(request):
            time.sleep(1.5)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler, status='OXT-Beyond is waiting for the user to answer its question "Claude asks to run code."')
        self.start_server(OXT_MCP_BUSY_WAIT_MS='300')
        self.initialize()
        first = self.send('tools/call', {'name': 'run_code', 'arguments': {'code': 'put 1'}})
        second = self.send('tools/call', {'name': 'list_changes', 'arguments': {}})
        replies = {}
        for _ in range(2):
            reply = self.receive()
            replies[reply['id']] = reply['result']
        self.assertEqual(replies[first]['content'][0]['text'], 'run_code')
        self.assertTrue(replies[second]['isError'])
        text = replies[second]['content'][0]['text']
        self.assertIn('busy', text)
        self.assertIn('waiting for the user to answer its question', text)
        # The status went on a connection of its own, and is not a call
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['run_code'])
        self.assertGreaterEqual(self.oxt.connections, 2)

    def test_a_long_call_tells_a_client_that_asked_for_progress(self):
        def handler(request):
            time.sleep(1.2)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler, status='OXT-Beyond is waiting for the user to answer its question "Claude asks to run code."')
        self.start_server(OXT_MCP_STATUS_INTERVAL_MS='300')
        self.initialize()
        sent = self.send('tools/call', {'name': 'run_code', 'arguments': {'code': 'put 1'}, '_meta': {'progressToken': 'p1'}})
        progress = []
        while True:
            message = self.receive()
            if message.get('method') == 'notifications/progress':
                progress.append(message['params'])
                continue
            self.assertEqual(message.get('id'), sent)
            break
        self.assertTrue(progress)
        self.assertEqual(progress[0]['progressToken'], 'p1')
        self.assertIn('waiting for the user', progress[0]['message'])
        self.assertEqual([p['progress'] for p in progress], list(range(1, len(progress) + 1)))

    def test_no_progress_without_a_token_or_a_status(self):
        def handler(request):
            time.sleep(0.8)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        # An OXT-Beyond that has no status: nothing is said
        self.start_oxt(handler)
        self.start_server(OXT_MCP_STATUS_INTERVAL_MS='200')
        self.initialize()
        sent = self.send('tools/call', {'name': 'run_code', 'arguments': {'code': 'put 1'}, '_meta': {'progressToken': 7}})
        message = self.receive()
        self.assertEqual(message.get('id'), sent)
        self.assertEqual(message['result']['content'][0]['text'], 'run_code')

    def test_a_cancelled_call_is_not_sent_and_not_answered(self):
        def handler(request):
            time.sleep(0.8)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler)
        self.start_server()
        self.initialize()
        first = self.send('tools/call', {'name': 'list_stacks', 'arguments': {}})
        second = self.send('tools/call', {'name': 'list_changes', 'arguments': {}})
        self.send('notifications/cancelled', {'requestId': second, 'reason': 'test'}, notify=True)
        self.assertEqual(self.receive()['id'], first)
        ping = self.send('ping')
        self.assertEqual(self.receive()['id'], ping)
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['list_stacks'])

    # --- what holds a call up -------------------------------------------------

    def test_a_tool_that_unblocks_goes_past_the_call_it_unblocks(self):
        # OXT-Beyond answers stop_paused_script and answer_dialog while an
        # earlier call waits (its kUnblockingTools). Until 0.2.7-rc.6.15 they
        # waited their turn here behind that call and were refused as busy.
        def handler(request):
            if request['tool'] == 'run_code':
                time.sleep(1.5)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler, status='OXT-Beyond is waiting for the user to answer its question "Claude asks to run code."')
        self.start_server(OXT_MCP_BUSY_WAIT_MS='300', OXT_MCP_ANSWER_WAIT_MS='0')
        self.initialize()
        first = self.send('tools/call', {'name': 'run_code', 'arguments': {'code': 'put 1'}})
        time.sleep(0.2)
        second = self.send('tools/call', {'name': 'answer_dialog', 'arguments': {'button': 'OK'}})
        third = self.send('tools/call', {'name': 'stop_paused_script', 'arguments': {}})
        order = []
        replies = {}
        for _ in range(3):
            reply = self.receive()
            order.append(reply['id'])
            replies[reply['id']] = reply['result']
        self.assertEqual(order[-1], first)
        self.assertEqual(replies[second]['content'][0]['text'], 'answer_dialog')
        self.assertFalse(replies[second]['isError'])
        self.assertEqual(replies[third]['content'][0]['text'], 'stop_paused_script')
        self.assertEqual(replies[first]['content'][0]['text'], 'run_code')
        calls = [r for r in self.oxt.requests if r['method'] == 'call']
        self.assertEqual(sorted(r['tool'] for r in calls), ['answer_dialog', 'run_code', 'stop_paused_script'])
        self.assertTrue(all(r['token'] == self.oxt.token for r in calls))
        self.assertGreaterEqual(self.oxt.connections, 3)

    def test_a_tool_that_unblocks_with_nothing_before_it_goes_as_before(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': request['tool']})
        self.start_server()
        self.initialize()
        self.assertEqual(self.call('stop_paused_script')['content'][0]['text'], 'stop_paused_script')
        self.assertEqual(self.oxt.connections, 1)

    def test_a_call_waiting_for_the_users_answer_is_answered_and_kept(self):
        # Claude's apps give up on a call after about a minute; a run the
        # user allows after that ran with nobody told. The call is answered
        # that it waits, goes on, and pending_result gives what came of it.
        def handler(request):
            time.sleep(1.5)
            return {'ok': True, 'isError': False, 'text': '42'}
        self.start_oxt(handler, status='OXT-Beyond is waiting for the user to answer its question "Claude asks to run code."')
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='300')
        self.initialize()
        started = time.time()
        result = self.call('run_code', {'code': 'put 6 * 7'})
        self.assertLess(time.time() - started, 1.4)
        self.assertFalse(result['isError'])
        text = result['content'][0]['text']
        self.assertIn('Not done yet', text)
        self.assertIn('pending_result with request 1', text)
        self.assertIn('Do not send', text)
        self.assertIn('Claude asks to run code.', text)
        # Sent once, and not again
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['run_code'])
        result = self.call('pending_result', {'request': 1, 'wait_seconds': 5})
        self.assertFalse(result['isError'])
        self.assertIn('Call 1 (run_code) is done', result['content'][0]['text'])
        self.assertIn('42', result['content'][0]['text'])
        # Read once
        result = self.call('pending_result', {'request': 1})
        self.assertTrue(result['isError'])
        self.assertIn('There is no call 1', result['content'][0]['text'])
        result = self.call('pending_result')
        self.assertFalse(result['isError'])
        self.assertIn('No call is waiting', result['content'][0]['text'])

    def test_pending_result_says_what_a_call_still_waits_for(self):
        def handler(request):
            time.sleep(2)
            return {'ok': True, 'isError': True, 'text': 'Nothing ran: the user did not allow the run.'}
        self.start_oxt(handler, status='OXT-Beyond is waiting for the user to answer its question "Claude asks to run code."', asking=True)
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='200')
        self.initialize()
        self.assertIn('request 1', self.call('run_code', {'code': 'put 1'})['content'][0]['text'])
        result = self.call('pending_result', {'wait_seconds': 0})
        self.assertFalse(result['isError'])
        self.assertIn('Call 1 (run_code) is not done yet', result['content'][0]['text'])
        self.assertIn('waiting for the user', result['content'][0]['text'])
        # The user's no comes back as the call's own error
        result = self.call('pending_result', {'wait_seconds': 10})
        self.assertTrue(result['isError'])
        self.assertIn('did not allow the run', result['content'][0]['text'])

    def test_a_long_run_is_answered_early_too(self):
        # A run that takes long with no question open (a test run, a sweep):
        # Claude's app gives up on a call after about a minute, so it is
        # answered before that and kept, as a call waiting for the user is
        release = threading.Event()

        def handler(request):
            release.wait(20)
            return {'ok': True, 'isError': False, 'text': 'ran'}
        self.start_oxt(handler, status='OXT-Beyond is carrying out run_code (for 0 seconds).', asking=False)
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='200')
        self.initialize()
        result = self.call('run_code', {'code': 'put 1'})
        self.assertFalse(release.is_set())
        self.assertFalse(result['isError'])
        text = result['content'][0]['text']
        self.assertIn('Not done yet', text)
        self.assertIn('still carrying out run_code', text)
        self.assertIn('pending_result with request 1', text)
        self.assertIn('would run twice', text)
        self.assertNotIn('waiting for your answer', text)
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['run_code'])
        release.set()
        result = self.call('pending_result', {'request': 1, 'wait_seconds': 10})
        self.assertFalse(result['isError'])
        self.assertIn('Call 1 (run_code) is done', result['content'][0]['text'])
        self.assertIn('ran', result['content'][0]['text'])

    def test_an_ide_that_gives_no_status_is_taken_to_be_running(self):
        # Code that lets nothing else in (no wait in it) reads no status;
        # neither does an OXT-Beyond from before it had one
        for fake in ({'held_up': True}, {}):
            release = threading.Event()

            def handler(request, release=release):
                release.wait(20)
                return {'ok': True, 'isError': False, 'text': 'ran'}
            self.start_oxt(handler, **fake)
            self.start_server(OXT_MCP_ANSWER_WAIT_MS='200', OXT_MCP_STATUS_TIMEOUT_MS='300')
            self.initialize()
            text = self.call('run_code', {'code': 'put 1'})['content'][0]['text']
            self.assertIn('Not done yet', text, fake)
            self.assertIn('pending_result with request 1', text, fake)
            release.set()
            self.assertIn('ran', self.call('pending_result', {'wait_seconds': 10})['content'][0]['text'], fake)
            self.tearDown()
            self.setUp()

    def test_a_call_refused_as_busy_names_the_run_still_going_on(self):
        release = threading.Event()

        def handler(request):
            if request['tool'] == 'run_code':
                release.wait(20)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler, status='OXT-Beyond is carrying out run_code (for 0 seconds).', asking=False)
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='200', OXT_MCP_BUSY_WAIT_MS='300')
        self.initialize()
        self.assertIn('request 1', self.call('run_code', {'code': 'put 1'})['content'][0]['text'])
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('busy', result['content'][0]['text'])
        self.assertIn('call 1 (run_code)', result['content'][0]['text'])
        self.assertIn('pending_result', result['content'][0]['text'])
        # Once it is done, calls go on as before
        release.set()
        self.assertIn('run_code', self.call('pending_result', {'wait_seconds': 10})['content'][0]['text'])
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'list_stacks')

    def test_an_answer_that_will_not_come_is_said_so(self):
        # OXT-Beyond says, twice, that no tool runs there, and the call has
        # no answer: it went to a connection that had gone
        release = threading.Event()

        def handler(request):
            if request['tool'] == 'run_code':
                release.wait(20)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler, status='OXT-Beyond is not busy with a call of the bridge.', asking=False, busy=False)
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='200', OXT_MCP_ANSWER_RECHECK_MS='200')
        self.initialize()
        result = self.call('run_code', {'code': 'put 1'})
        self.assertFalse(release.is_set())
        self.assertTrue(result['isError'])
        self.assertIn('did not arrive', result['content'][0]['text'])
        self.assertIn('list_changes', result['content'][0]['text'])
        release.set()
        # The next call goes on a new connection
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'list_stacks')

    def test_restart_ide_says_when_the_ide_is_back(self):
        def handler(request):
            # OXT-Beyond answers, quits and starts: a new bridge file
            def again():
                time.sleep(0.4)
                self.oxt.token = 'fedcba9876543210fedcba9876543210'
                with open(self.info, 'w') as f:
                    json.dump({'protocol': 1, 'port': self.oxt.port, 'token': self.oxt.token, 'engine': 'test'}, f)
            threading.Thread(target=again, daemon=True).start()
            return {'ok': True, 'isError': False, 'text': 'OXT-Beyond is quitting.'}
        self.start_oxt(handler)
        self.start_server(OXT_MCP_RESTART_WAIT_MS='15000')
        self.initialize()
        text = self.call('restart_ide')['content'][0]['text']
        self.assertIn('OXT-Beyond is quitting.', text)
        self.assertIn('running again', text)

    def test_restart_ide_says_when_the_ide_is_not_back(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'OXT-Beyond is quitting.'})
        self.start_server(OXT_MCP_RESTART_WAIT_MS='700')
        self.initialize()
        text = self.call('restart_ide')['content'][0]['text']
        self.assertIn('OXT-Beyond is quitting.', text)
        self.assertIn('is not back', text)

    def test_a_restart_refused_is_not_waited_for(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': True, 'text': 'Nothing was done: the user did not allow the restart.'})
        self.start_server(OXT_MCP_RESTART_WAIT_MS='30000')
        self.initialize()
        started = time.time()
        result = self.call('restart_ide')
        self.assertTrue(result['isError'])
        self.assertEqual(result['content'][0]['text'], 'Nothing was done: the user did not allow the restart.')
        self.assertLess(time.time() - started, 15)

    def test_answer_wait_0_waits_for_the_user_as_before(self):
        def handler(request):
            time.sleep(0.8)
            return {'ok': True, 'isError': False, 'text': 'ran'}
        self.start_oxt(handler, status='OXT-Beyond is waiting for the user to answer its question "Claude asks to run code."')
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='0')
        self.initialize()
        self.assertEqual(self.call('run_code', {'code': 'put 1'})['content'][0]['text'], 'ran')

    def test_a_call_cancelled_once_sent_is_kept_for_pending_result(self):
        def handler(request):
            time.sleep(1)
            return {'ok': True, 'isError': False, 'text': 'saved'}
        self.start_oxt(handler)
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='0')
        self.initialize()
        sent = self.send('tools/call', {'name': 'save_stack', 'arguments': {}})
        time.sleep(0.3)
        self.send('notifications/cancelled', {'requestId': sent, 'reason': 'timed out'}, notify=True)
        result = self.call('pending_result', {'wait_seconds': 5})
        self.assertIn('Call 1 (save_stack) is done', result['content'][0]['text'])
        self.assertIn('saved', result['content'][0]['text'])


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeWebServerTest(McpBridgeServerBase):
    """server.js --web, for the web IDE."""

    def setUp(self):
        super().setUp()
        self.port = free_port()
        self.tabs = []

    def tearDown(self):
        for tab in self.tabs:
            tab.close()
        super().tearDown()

    def start_web(self, loaded=False, **settings):
        settings.setdefault('OXT_MCP_WEB_KEY', WEB_KEY)
        self.start_server(args=['--web'], loaded=loaded, OXT_MCP_WEB_PORT=str(self.port), **settings)

    def tab(self, handler, **kwargs):
        tab = FakeTab(self.port, handler, **kwargs)
        self.tabs.append(tab)
        return tab

    def test_web_initialize_names_the_web_server(self):
        self.start_web()
        result = self.initialize()['result']
        self.assertEqual(result['serverInfo']['name'], 'oxt-beyond-web')
        names = [t['name'] for t in self.request('tools/list')['result']['tools']]
        # pending_result is the server's own: OXT-Beyond does not have it
        self.assertEqual([n for n in names if n != 'pending_result'], ide_tools().split(','))
        self.assertIn('pending_result', names)

    def test_web_the_tools_list_does_not_change(self):
        # The web server is one file, downloaded: it is never loaded again
        self.start_web()
        self.assertIs(self.initialize()['result']['capabilities']['tools']['listChanged'], False)

    def test_web_with_no_page_the_desktop_ide_answers(self):
        # Claude's app has both servers installed, and asks this one while
        # the user has OXT-Beyond open on the desktop
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'from the desktop'})
        self.start_web()
        self.initialize()
        result = self.call('list_stacks')
        self.assertFalse(result['isError'])
        text = result['content'][0]['text']
        self.assertTrue(text.startswith('from the desktop'), text)
        self.assertIn('OXT-Beyond on the desktop', text)
        self.assertEqual(self.oxt.requests[-1]['token'], self.oxt.token)
        # Said once
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'from the desktop')
        # A page that connects is the one asked from then on
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'from the page'})
        self.assertEqual(tab.status, 101)
        text = self.call('list_stacks')['content'][0]['text']
        self.assertTrue(text.startswith('from the page'), text)
        self.assertIn('web IDE', text)
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'from the page')

    def test_web_only_never_asks_the_desktop_ide(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'from the desktop'})
        self.start_web(OXT_MCP_WEB_ONLY='1')
        self.initialize()
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('web IDE is not connected', result['content'][0]['text'])
        self.assertEqual(self.oxt.requests, [])

    def test_web_with_neither_says_both_ways(self):
        self.start_web()
        self.initialize()
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('web IDE is not connected', result['content'][0]['text'])
        self.assertIn('on the desktop', result['content'][0]['text'])

    def test_web_a_call_is_never_answered_early(self):
        # Until 0.4.0 no call of the web IDE's was answered before it was
        # done (the tab has one connection: no status to ask), and this ran
        # with OXT_MCP_ANSWER_WAIT_MS at 100. Now one is, as the desktop
        # IDE's are (McpBridgeWebEarlyAnswerTest), and what is left of
        # "never" is the setting that turns early answers off.
        def handler(request):
            time.sleep(0.6)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_web(OXT_MCP_ANSWER_WAIT_MS='0')
        self.initialize()
        tab = self.tab(handler)
        self.assertEqual(self.call('run_code', {'code': 'put 1'})['content'][0]['text'], 'run_code')
        self.assertEqual(tab.statuses, [])

    def test_web_a_server_loaded_by_another_script_still_serves(self):
        self.start_web(loaded=True)
        self.assertEqual(self.initialize()['result']['serverInfo']['name'], 'oxt-beyond-web')
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'stacks'})
        self.assertEqual(tab.status, 101)
        self.assertTrue(tab.server_ok)
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'stacks')

    def test_web_a_call_without_the_page_says_how_to_connect(self):
        self.start_web()
        self.initialize()
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('web IDE is not connected', result['content'][0]['text'])
        self.assertIn('Connect', result['content'][0]['text'])

    def test_web_a_call_goes_to_the_page_without_a_token(self):
        self.start_web()
        self.initialize()
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'read ' + json.dumps(r['arguments'])})
        self.assertEqual(tab.status, 101)
        self.assertTrue(tab.server_ok)
        result = self.call('read_stack', {'stack': 'Héllo'})
        self.assertFalse(result['isError'])
        self.assertEqual(result['content'][0]['text'], 'read {"stack": "H\\u00e9llo"}')
        self.assertEqual([r['method'] for r in tab.requests], ['hello', 'call'])
        self.assertIsNone(tab.requests[1].get('token'))
        self.call('list_stacks')
        self.assertEqual([r['method'] for r in tab.requests], ['hello', 'call', 'call'])

    def test_web_a_big_picture_comes_back_as_an_image(self):
        picture = base64.b64encode(os.urandom(300000)).decode('ascii')
        self.start_web()
        self.initialize()
        self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'A picture', 'image': picture, 'imageType': 'image/png'})
        result = self.call('look_at_card')
        self.assertEqual(result['content'][1], {'type': 'image', 'data': picture, 'mimeType': 'image/png'})

    def test_web_another_origin_is_refused(self):
        self.start_web()
        self.initialize()
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'should not run'}, origin='https://example.com')
        self.assertEqual(tab.status, 403)
        self.assertTrue(self.call('list_stacks')['isError'])

    def test_web_the_hosted_ide_and_origins_given_are_let_in(self):
        self.start_web(OXT_MCP_WEB_ORIGINS='https://example.org/, https://ide.example.net')
        self.initialize()
        for origin in ('https://sethmorrow.com', 'https://example.org', 'https://ide.example.net', 'http://127.0.0.1:9000'):
            tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'ran'}, origin=origin)
            self.assertEqual(tab.status, 101, origin)
            self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran', origin)

    def test_web_the_page_closing_mid_call(self):
        self.start_web()
        self.initialize()
        self.tab(lambda r: None)
        result = self.call('run_code', {'code': 'put 1'})
        self.assertTrue(result['isError'])
        self.assertIn('closed the connection', result['content'][0]['text'])

    def test_web_a_newer_page_takes_over(self):
        self.start_web()
        self.initialize()
        first = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'first'})
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'first')
        self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'second'})
        deadline = time.time() + 5
        while not first.closed and time.time() < deadline:
            time.sleep(0.05)
        self.assertTrue(first.closed)
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'second')

    def test_web_a_tab_without_the_key_is_refused(self):
        self.start_web()
        self.initialize()
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'should not run'}, key='cd' * 32)
        self.assertEqual(tab.status, 101)
        self.assertFalse(tab.server_ok)
        self.assertFalse(tab.accepted)
        self.assertTrue(tab.closed)
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('web IDE is not connected', result['content'][0]['text'])
        self.assertEqual(tab.requests, [])

    def test_web_a_tab_without_the_key_does_not_take_over(self):
        self.start_web()
        self.initialize()
        self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'the page'})
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'the page')
        intruder = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'not the page'}, key='cd' * 32)
        self.assertFalse(intruder.accepted)
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'the page')

    def test_web_a_connection_without_a_nonce_is_refused(self):
        self.start_web()
        self.initialize()
        with socket.create_connection(('127.0.0.1', self.port), timeout=10) as sock:
            deadline = time.time() + 10
            sock.sendall(('GET / HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n'
                          'Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\nOrigin: http://localhost:8000\r\n\r\n'
                          % base64.b64encode(os.urandom(16)).decode('ascii')).encode('ascii'))
            self.assertIn(b' 403 ', sock.recv(100))
            self.assertLess(time.time(), deadline)

    def test_web_without_a_key_says_to_set_up_again(self):
        self.start_web(OXT_MCP_WEB_KEY='')
        self.initialize()
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('no key for the web IDE', result['content'][0]['text'])
        self.assertIn('Claude Setup', result['content'][0]['text'])

    def run_page(self, port, key, calls=0):
        """Runs the page's own script (mcp/web-link.js) under Node, which has
        WebSocket and the browser's crypto, until it is connected and has
        answered calls requests, or 8 seconds pass; its last state, and the
        requests it queued. Skips the test under a Node.js too old for it."""
        if not node_has_websocket():
            self.skipTest(PAGE_NEEDS)
        harness = os.path.join(self.folder, 'page.js')
        with open(harness, 'w') as f:
            f.write(PAGE_HARNESS)
        return subprocess.Popen([NODE, harness, os.path.join(PLUGIN, 'mcp', 'web-link.js'), str(port), key, str(calls)],
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

    def test_web_the_page_script_connects_to_its_server(self):
        self.start_web()
        self.initialize()
        page = self.run_page(self.port, WEB_KEY, calls=1)
        deadline = time.time() + 8
        result = None
        while time.time() < deadline:
            result = self.call('list_stacks')
            if not result['isError']:
                break
            time.sleep(0.2)
        out = json.loads(page.communicate(timeout=15)[0])
        self.assertTrue(result['content'][0]['text'].startswith('from the page'))
        self.assertEqual(out['state'], 'connected')

    def test_web_the_page_script_refuses_a_server_with_another_key(self):
        self.start_web(OXT_MCP_WEB_KEY='cd' * 32)
        self.initialize()
        out = json.loads(self.run_page(self.port, WEB_KEY).communicate(timeout=15)[0])
        self.assertEqual(out['state'], 'refused')
        self.assertEqual(out['queued'], [])
        self.assertTrue(self.call('list_stacks')['isError'])

    def test_web_the_page_script_refuses_another_program_on_the_port(self):
        # A program that took the port: it accepts the WebSocket, sends a
        # proof it cannot make, then a request, which must not reach the IDE
        listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        listener.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        listener.bind(('127.0.0.1', self.port))
        listener.listen(4)

        def frame(text):
            data = text.encode('utf-8')
            return bytes([0x81, len(data)]) + data if len(data) < 126 else \
                bytes([0x81, 126]) + len(data).to_bytes(2, 'big') + data

        def impostor():
            while True:
                try:
                    conn, _ = listener.accept()
                except OSError:
                    return
                head = b''
                while b'\r\n\r\n' not in head:
                    chunk = conn.recv(1)
                    if not chunk:
                        break
                    head += chunk
                key = re.search(rb'Sec-WebSocket-Key: (\S+)', head, re.I).group(1)
                accept = base64.b64encode(hashlib.sha1(key + b'258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest())
                conn.sendall(b'HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n'
                             b'Sec-WebSocket-Accept: ' + accept + b'\r\n\r\n')
                conn.sendall(frame(json.dumps({'oxtMcpWeb': 1, 'nonce': 'ef' * 32, 'proof': '00' * 32})))
                conn.sendall(frame(json.dumps({'id': 1, 'method': 'call', 'tool': 'read_stack', 'arguments': {}})))

        threading.Thread(target=impostor, daemon=True).start()
        try:
            out = json.loads(self.run_page(self.port, WEB_KEY).communicate(timeout=15)[0])
        finally:
            listener.close()
        self.assertEqual(out['state'], 'refused')
        self.assertEqual(out['queued'], [])

    def second_server(self, **settings):
        """Starts another server on the same port (as Claude's desktop app
        starts one for its chats and one for its Cowork and Code sessions),
        which becomes self.proc; the first is returned, still running."""
        first = self.proc
        time.sleep(0.3)
        self.start_web(**settings)
        self.initialize()
        self.addCleanup(self.end, first)
        return first

    def end(self, proc):
        stop(proc)

    def test_web_a_second_server_relays_to_the_one_on_the_port(self):
        self.start_web()
        self.initialize()
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'read ' + json.dumps(r['arguments'])})
        self.assertTrue(tab.server_ok)
        self.second_server()
        result = self.call('read_stack', {'stack': 'Notepad'})
        self.assertFalse(result['isError'], result)
        self.assertEqual(result['content'][0]['text'], 'read {"stack": "Notepad"}')
        self.assertEqual([r.get('tool') for r in tab.requests if r['method'] == 'call'], ['read_stack'])
        # The tab's errors come back as they are
        self.assertTrue(self.call('list_stacks')['content'][0]['text'].startswith('read'))

    def test_web_a_relayed_call_gets_the_tools_note(self):
        # The note is the follower's client's to be told, so it rides back
        # with the relayed answer, once
        self.start_web()
        self.initialize()
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'stacks'}, tools=ide_tools() + ',paint_card')
        self.assertTrue(tab.server_ok)
        self.second_server()
        first = self.call('list_stacks')['content'][0]['text']
        self.assertIn('Claude Setup', first)
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'stacks')

    def test_web_a_relayed_call_cancelled_while_it_waits_is_not_sent(self):
        # The first server is busy with its own client's call; the relayed
        # one waits its turn there, and the follower's client cancels it
        def handler(request):
            time.sleep(1.0)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_web()
        self.initialize()
        tab = self.tab(handler)
        self.assertTrue(tab.server_ok)
        primary = self.second_server()
        follower = self.proc
        self.proc = primary
        own = self.send('tools/call', {'name': 'list_stacks', 'arguments': {}})
        self.proc = follower
        time.sleep(0.2)
        relayed = self.send('tools/call', {'name': 'list_changes', 'arguments': {}})
        time.sleep(0.4)
        self.send('notifications/cancelled', {'requestId': relayed, 'reason': 'test'}, notify=True)
        self.proc = primary
        self.assertEqual(self.receive()['id'], own)
        self.proc = follower
        time.sleep(0.5)
        ping = self.send('ping')
        self.assertEqual(self.receive()['id'], ping)
        self.assertEqual([r.get('tool') for r in tab.requests if r['method'] == 'call'], ['list_stacks'])

    def test_web_a_second_server_without_the_key_gets_nothing(self):
        self.start_web()
        self.initialize()
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'stacks'})
        self.assertTrue(tab.server_ok)
        self.second_server(OXT_MCP_WEB_KEY='cd' * 32)
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('Port %d' % self.port, result['content'][0]['text'])
        self.assertEqual([r for r in tab.requests if r['method'] == 'call'], [])

    def test_web_a_second_server_takes_the_port_when_the_first_is_gone(self):
        self.start_web()
        self.initialize()
        first = self.second_server()
        self.end(first)
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('not connected', result['content'][0]['text'])
        time.sleep(0.3)
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'stacks'})
        self.assertTrue(tab.server_ok)
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'stacks')

    def test_web_calls_queued_when_the_first_server_goes_are_not_busy(self):
        # Three calls at once after the server on the port quit: the first
        # takes the port, and the two queued behind it were relayed to this
        # server's own port, waited behind themselves and came back busy
        self.start_web(OXT_MCP_BUSY_WAIT_MS='3000')
        self.initialize()
        first = self.second_server(OXT_MCP_BUSY_WAIT_MS='3000')
        self.end(first)
        sent = [self.send('tools/call', {'name': 'list_stacks', 'arguments': {}}) for _ in range(3)]
        started = time.time()
        replies = {}
        for _ in sent:
            reply = self.receive()
            replies[reply['id']] = reply['result']['content'][0]['text']
        self.assertLess(time.time() - started, 2)
        for id in sent:
            self.assertIn('not connected', replies[id])

    def test_web_a_relayed_call_from_a_page_is_refused(self):
        self.start_web()
        self.initialize()
        time.sleep(0.3)
        conn = http.client.HTTPConnection('127.0.0.1', self.port, timeout=5)
        conn.request('GET', '/relay-hello?n=' + 'ab' * 32, headers={'Origin': 'http://localhost:8000'})
        self.assertEqual(conn.getresponse().status, 403)
        conn.close()

    def test_web_a_taken_port_is_said(self):
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as taken:
            taken.bind(('127.0.0.1', self.port))
            taken.listen(1)
            self.start_web()
            self.initialize()
            time.sleep(0.3)
            result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        self.assertIn('Port %d' % self.port, result['content'][0]['text'])

    # --- the faults of the review of 25 December 2026 (its item 13) ------------

    def wait_for(self, condition, seconds=10):
        """Waits until condition() is true, and says whether it came to be."""
        deadline = time.time() + seconds
        while time.time() < deadline:
            if condition():
                return True
            time.sleep(0.02)
        return bool(condition())

    def test_web_a_relayed_call_is_not_run_again_when_the_first_server_ends(self):
        # The page is carrying out a call the second server relayed when the
        # first server ends (Claude's app closed it). Until 0.4.0 the second
        # one answered that no web IDE is connected, and with the desktop IDE
        # on it had the same call carried out there as well.
        def handler(request):
            time.sleep(1.5)
            return {'ok': True, 'isError': False, 'text': 'made by the page'}
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'made on the desktop'})
        self.start_web()
        self.initialize()
        tab = self.tab(handler)
        self.assertTrue(tab.server_ok)
        first = self.second_server()
        sent = self.send('tools/call', {'name': 'make_changes', 'arguments': {'changes': [{'action': 'create', 'kind': 'button'}]}})
        self.assertTrue(self.wait_for(lambda: [r for r in tab.requests if r['method'] == 'call']), 'the page got the call')
        self.end(first)
        reply = self.receive()
        self.assertEqual(reply.get('id'), sent)
        result = reply['result']
        self.assertTrue(result['isError'])
        text = result['content'][0]['text']
        self.assertIn('may or may not have been done', text)
        self.assertIn('read the stack again', text)
        self.assertNotIn('not connected', text)
        # The desktop IDE never got it
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], [])
        # And this server has the port now: a page connects, and is asked
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'from the page'})
        self.assertTrue(tab.server_ok)
        self.assertTrue(self.call('list_stacks')['content'][0]['text'].startswith('from the page'))

    def test_web_a_call_refused_before_it_is_sent_still_goes_to_the_desktop_ide(self):
        # The first server has no page: its refusal says that nothing was
        # done, so the desktop IDE is asked, as before
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'from the desktop'})
        self.start_web()
        self.initialize()
        self.second_server()
        text = self.call('list_stacks')['content'][0]['text']
        self.assertTrue(text.startswith('from the desktop'), text)
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['list_stacks'])

    def test_web_a_relayed_call_too_long_is_refused_not_dropped(self):
        # More than a server relays: it reads the request to its end and
        # answers 413. It used to close the connection, which the server
        # that sent the call took for this one ending.
        self.start_web()
        self.initialize()
        time.sleep(0.3)
        conn = http.client.HTTPConnection('127.0.0.1', self.port, timeout=30)
        conn.request('POST', '/relay', body=b'x' * (17 * 1024 * 1024), headers={'Content-Type': 'application/json'})
        response = conn.getresponse()
        self.assertEqual(response.status, 413)
        response.read()
        conn.close()
        # It still serves
        self.assertEqual(self.request('ping')['result'], {})

    def test_web_a_call_too_long_to_relay_is_said_and_goes_nowhere(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'from the desktop'})
        self.start_web()
        self.initialize()
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'from the page'})
        self.assertTrue(tab.server_ok)
        self.second_server()
        result = self.call('check_code', {'code': 'x' * (17 * 1024 * 1024)})
        self.assertTrue(result['isError'])
        self.assertIn('too long', result['content'][0]['text'])
        self.assertIn('Nothing was done', result['content'][0]['text'])
        self.assertEqual([r for r in tab.requests if r['method'] == 'call'], [])
        self.assertEqual([r for r in self.oxt.requests if r['method'] == 'call'], [])
        # The next call is relayed as before
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'from the page')

    def held_desktop(self, **fake):
        """A stand-in desktop IDE whose run_code waits until the event
        returned is set, three seconds at most."""
        release = threading.Event()
        self.addCleanup(release.set)

        def handler(request):
            if request['tool'] == 'run_code':
                release.wait(3)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler, **fake)
        return release

    def test_web_a_second_server_answers_early_for_the_desktop_ide(self):
        # The server that found the port taken (Claude's desktop app starts
        # two) tries the web IDE first, then takes the call to the desktop
        # IDE. Whether it could be answered early was decided before that,
        # for the web IDE: so never, and Claude's app gave up on the call.
        release = self.held_desktop(status='OXT-Beyond is waiting for the user to answer its question "Claude asks to run code."',
                                    asking=True)
        self.start_web()
        self.initialize()
        self.second_server(OXT_MCP_ANSWER_WAIT_MS='300')
        started = time.time()
        result = self.call('run_code', {'code': 'put 1'})
        self.assertLess(time.time() - started, 2.5)
        self.assertFalse(release.is_set())
        text = result['content'][0]['text']
        self.assertIn('Not done yet', text)
        self.assertIn('pending_result with request 1', text)
        self.assertIn('Claude asks to run code.', text)
        # While it waits, pending_result says what for, as the desktop IDE says it
        result = self.call('pending_result', {'request': 1, 'wait_seconds': 0})
        self.assertIn('is not done yet', result['content'][0]['text'])
        self.assertIn('waiting for the user', result['content'][0]['text'])
        release.set()
        result = self.call('pending_result', {'request': 1, 'wait_seconds': 10})
        self.assertIn('Call 1 (run_code) is done', result['content'][0]['text'])
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['run_code'])

    def test_web_a_second_server_says_the_desktop_ide_is_busy(self):
        # A call behind a long one, on that same server: it had begun (with
        # the web IDE, which was not there), so it was never told that the
        # desktop IDE is busy, and waited out the whole run
        release = self.held_desktop(status='OXT-Beyond is carrying out run_code (for 0 seconds).', asking=False)
        self.start_web()
        self.initialize()
        self.second_server(OXT_MCP_ANSWER_WAIT_MS='0', OXT_MCP_BUSY_WAIT_MS='300')
        first = self.send('tools/call', {'name': 'run_code', 'arguments': {'code': 'put 1'}})
        self.assertTrue(self.wait_for(lambda: [r for r in self.oxt.requests if r['method'] == 'call']), 'the desktop IDE got the run')
        started = time.time()
        second = self.send('tools/call', {'name': 'list_stacks', 'arguments': {}})
        reply = self.receive()
        self.assertEqual(reply.get('id'), second)
        self.assertLess(time.time() - started, 2.5)
        self.assertFalse(release.is_set())
        self.assertTrue(reply['result']['isError'])
        self.assertIn('busy', reply['result']['content'][0]['text'])
        self.assertIn('carrying out run_code', reply['result']['content'][0]['text'])
        release.set()
        reply = self.receive()
        self.assertEqual(reply.get('id'), first)
        self.assertTrue(reply['result']['content'][0]['text'].startswith('run_code'))
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['run_code'])

    def listening(self):
        """Whether anything listens on the web IDE's port now."""
        try:
            socket.create_connection(('127.0.0.1', self.port), timeout=2).close()
            return True
        except OSError:
            return False

    def test_web_a_second_server_takes_the_port_by_itself(self):
        # Claude's app closed the first of its two servers. The second took
        # the port only when a call found it free, and that call failed: a
        # page had no server to connect to until then.
        self.start_web()
        self.initialize()
        first = self.second_server(OXT_MCP_WEB_WATCH_MS='200')
        self.assertTrue(self.listening())
        self.end(first)
        self.assertTrue(self.wait_for(self.listening, 5), 'the second server listens on the port, with no call made')
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'stacks'})
        self.assertTrue(tab.server_ok)
        self.assertTrue(tab.accepted)
        # The first call after it is answered by the page
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'stacks')

    def test_web_a_second_server_leaves_the_port_to_the_first(self):
        # While the first is there, looking changes nothing: calls go to it
        self.start_web()
        self.initialize()
        tab = self.tab(lambda r: {'ok': True, 'isError': False, 'text': 'stacks'})
        self.assertTrue(tab.server_ok)
        self.second_server(OXT_MCP_WEB_WATCH_MS='100')
        time.sleep(0.6)
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'stacks')
        self.assertFalse(tab.closed)
        self.assertNotIn('is gone', errors_of(self.proc))

    def test_web_watch_0_takes_the_port_only_when_a_call_finds_it_free(self):
        # As before 0.4.0, for whoever wants it so
        self.start_web()
        self.initialize()
        first = self.second_server(OXT_MCP_WEB_WATCH_MS='0')
        self.end(first)
        time.sleep(1)
        self.assertFalse(self.listening())
        self.assertIn('not connected', self.call('list_stacks')['content'][0]['text'])
        self.assertTrue(self.wait_for(self.listening, 5))


# Standard output as Node.js has it on Windows for a pipe (net.js: "Make
# stdout and stderr blocking on Windows", makeSyncWrite), loaded into the
# server before its own code, for the tests of that on other systems
WRITES_AT_ONCE = r'''
'use strict';
const fs = require('fs');
const out = process.stdout;
const moment = new Int32Array(new SharedArrayBuffer(4));
out._handle.setBlocking(true);
out._writev = null;
out._write = (chunk, encoding, done) => {
  let left = Buffer.isBuffer(chunk) ? chunk : Buffer.from(chunk, encoding);
  while (left.length > 0) {
    try {
      left = left.subarray(fs.writeSync(1, left));
    } catch (e) {
      if (e.code !== 'EAGAIN') {
        done(e);
        return;
      }
      Atomics.wait(moment, 0, 0, 2);
    }
  }
  done();
};
'''


def bytes_waiting(pipe):
    """How many bytes wait in a pipe to be read. None of them is taken."""
    if os.name == 'nt':
        import ctypes
        import msvcrt
        count = ctypes.c_ulong()
        if not ctypes.windll.kernel32.PeekNamedPipe(ctypes.c_void_p(msvcrt.get_osfhandle(pipe.fileno())),
                                                    None, 0, None, ctypes.byref(count), None):
            raise ctypes.WinError()
        return count.value
    import fcntl
    import termios
    return struct.unpack('i', fcntl.ioctl(pipe.fileno(), termios.FIONREAD, bytes(4)))[0]


class McpBridgeServerUnreadBase(McpBridgeServerBase):
    """A client that takes no answers, as one that is busy or stuck, and
    pictures of 6 MB for it to leave untaken (writeMessage in server.js)."""

    # Whether the server stands still in a write until the client takes it
    # (WRITES_AT_ONCE), where elsewhere what the pipe does not hold waits in
    # its memory and it goes on
    stands_still = os.name == 'nt'

    def needs_a_server_that_goes_on(self):
        if self.stands_still:
            self.skipTest('Node.js writes to a pipe there and then here: the server stands still until the client reads')

    def start_unread(self, **settings):
        """Starts a server whose standard output nobody reads yet, as a
        client that is busy or stuck; read_on() begins to read it."""
        env = dict(os.environ, OXT_MCP_BRIDGE_FILE=self.info, OXT_MCP_TIMEOUT_MS='20000', **settings)
        if self.stands_still and os.name != 'nt':
            script = os.path.join(self.folder, 'writes-at-once.js')
            with open(script, 'w', encoding='utf-8') as f:
                f.write(WRITES_AT_ONCE)
            env['NODE_OPTIONS'] = (env.get('NODE_OPTIONS', '') + ' --require ' + json.dumps(script)).strip()
        self.proc = subprocess.Popen([NODE, SERVER], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env)
        proc = self.proc
        proc.lines = queue.Queue()
        proc.errors = []

        def err():
            try:
                for chunk in iter(lambda: proc.stderr.read1(4096), b''):
                    proc.errors.append(chunk)
            except (OSError, ValueError):
                pass

        def out():
            try:
                for line in iter(proc.stdout.readline, b''):
                    proc.lines.put(line)
            except (OSError, ValueError):
                pass
            proc.lines.put(None)
        proc.readers = [threading.Thread(target=err, daemon=True)]
        proc.readers[0].start()

        def read_on():
            proc.readers.append(threading.Thread(target=out, daemon=True))
            proc.readers[-1].start()
        return read_on

    def big_pictures(self):
        """A stand-in whose look_at_card gives a picture of 6 MB."""
        picture = 'A' * (6 * 1024 * 1024)

        def handler(request):
            if request['tool'] == 'look_at_card':
                return {'ok': True, 'isError': False, 'text': 'A picture', 'image': picture, 'imageType': 'image/png'}
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler)

    def ask_unread(self, *calls):
        """initialize and the calls, (tool, arguments) each, written at once
        as a client that asks for several things does; the calls' ids."""
        messages = [{'jsonrpc': '2.0', 'id': 1, 'method': 'initialize', 'params': {
            'protocolVersion': '2025-06-18', 'capabilities': {}, 'clientInfo': {'name': 'test', 'version': '1'}}}]
        messages += [{'jsonrpc': '2.0', 'id': 10 + index, 'method': 'tools/call', 'params': {'name': name, 'arguments': arguments}}
                     for index, (name, arguments) in enumerate(calls)]
        self.write(*messages)
        self.next_id = 100
        return [message['id'] for message in messages[1:]]

    def wait_for_the_picture(self):
        """Waits until the first picture waits to be taken: its beginning is
        in the pipe (the answer to initialize alone is some 2 KB), so the
        rest of it is in the server. However slow the computer: a moment
        fixed beforehand was too short on GitHub's, and the calls that were
        to come after the picture came before it."""
        self.assertTrue(self.wait_for(lambda: bytes_waiting(self.proc.stdout) > 8000, 60), 'the picture did not come')
        # Longer than STOOD_STILL_MS in server.js
        time.sleep(0.2)

    def write(self, *messages):
        """Writes the messages at once, in one write."""
        self.proc.stdin.write(''.join(json.dumps(message) + '\n' for message in messages).encode('utf-8'))
        self.proc.stdin.flush()

    def write_aside(self, *messages):
        """write, in a thread of its own; the event returned is set when it
        has written all of it, which more than a pipe holds never is while
        nothing is read."""
        written = threading.Event()

        def write():
            try:
                self.write(*messages)
            except (OSError, ValueError):
                pass
            written.set()
        threading.Thread(target=write, daemon=True).start()
        return written

    def calls_got(self):
        return [r.get('tool') for r in self.oxt.requests if r['method'] == 'call']

    def wait_for(self, condition, seconds=10):
        deadline = time.time() + seconds
        while time.time() < deadline:
            if condition():
                return True
            time.sleep(0.02)
        return bool(condition())


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerFaultsTest(McpBridgeServerUnreadBase):
    """The faults of the review of 25 December 2026 (its item 13), with the
    desktop IDE."""

    def held_call(self, **fake):
        """A stand-in whose run_code waits until the event returned is set
        (as a run the user has not allowed yet), then gives 'the result'."""
        release = threading.Event()
        self.addCleanup(release.set)

        def handler(request):
            if request['tool'] == 'run_code':
                release.wait(20)
                return {'ok': True, 'isError': False, 'text': 'the result'}
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler, **fake)
        return release

    def test_a_cancelled_pending_result_leaves_the_result(self):
        # Claude's app stops waiting for a pending_result (the user pressed
        # stop, or it timed out), and the run ends while that pending_result
        # still waits here: until 0.4.0 it took the result, which went to
        # nobody, and the next pending_result found no call
        release = self.held_call(status='OXT-Beyond is waiting for the user to answer its question "Claude asks to run code."',
                                 asking=True)
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='200')
        self.initialize()
        self.assertIn('request 1', self.call('run_code', {'code': 'put 6 * 7'})['content'][0]['text'])
        waiting = self.send('tools/call', {'name': 'pending_result', 'arguments': {'request': 1, 'wait_seconds': 20}})
        time.sleep(0.3)
        self.send('notifications/cancelled', {'requestId': waiting, 'reason': 'the user pressed stop'}, notify=True)
        time.sleep(0.2)
        release.set()
        time.sleep(0.5)
        # The cancelled one is not answered: the next line is this call's
        result = self.call('pending_result', {'request': 1, 'wait_seconds': 5})
        self.assertFalse(result['isError'], result)
        self.assertIn('Call 1 (run_code) is done', result['content'][0]['text'])
        self.assertIn('the result', result['content'][0]['text'])
        # Read once, as before
        self.assertIn('No call is waiting', self.call('pending_result')['content'][0]['text'])

    def test_a_pending_result_cancelled_twice_leaves_the_result(self):
        # The same with the cancellation said twice
        release = self.held_call(status='OXT-Beyond is carrying out run_code (for 0 seconds).', asking=False)
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='200')
        self.initialize()
        self.assertIn('request 1', self.call('run_code', {'code': 'put 1'})['content'][0]['text'])
        first = self.send('tools/call', {'name': 'pending_result', 'arguments': {'request': 1, 'wait_seconds': 20}})
        time.sleep(0.2)
        self.send('notifications/cancelled', {'requestId': first, 'reason': 'test'}, notify=True)
        # A cancellation said again changes nothing
        self.send('notifications/cancelled', {'requestId': first, 'reason': 'test'}, notify=True)
        release.set()
        # Only once the run has ended does the next pending_result say who
        # took its result: one sent before waits for the same result, and
        # has it whatever the cancelled one does. Calls go to OXT-Beyond
        # one at a time, so the answer to this one says that it has ended.
        self.call('list_stacks')
        result = self.call('pending_result', {'wait_seconds': 5})
        self.assertIn('Call 1 (run_code) is done', result['content'][0]['text'])

    def test_a_cancellation_sent_twice_keeps_the_run_once(self):
        # The second notifications/cancelled for a call already sent kept
        # the same run under a second number
        release = self.held_call()
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='0')
        self.initialize()
        sent = self.send('tools/call', {'name': 'run_code', 'arguments': {'code': 'put 6 * 7'}})
        time.sleep(0.3)
        self.send('notifications/cancelled', {'requestId': sent, 'reason': 'timed out'}, notify=True)
        time.sleep(0.1)
        self.send('notifications/cancelled', {'requestId': sent, 'reason': 'timed out'}, notify=True)
        time.sleep(0.2)
        release.set()
        result = self.call('pending_result', {'wait_seconds': 5})
        self.assertIn('Call 1 (run_code) is done', result['content'][0]['text'])
        self.assertIn('the result', result['content'][0]['text'])
        result = self.call('pending_result', {'wait_seconds': 0})
        self.assertIn('No call is waiting', result['content'][0]['text'])
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['run_code'])

    def lines_within(self, seconds):
        """The lines the server writes in the next seconds, parsed."""
        found = []
        deadline = time.time() + seconds
        while True:
            try:
                line = self.proc.lines.get(timeout=max(0.01, deadline - time.time()))
            except queue.Empty:
                return found
            if line is None:
                self.proc.lines.put(None)
                return found
            found.append(json.loads(line))
            if time.time() >= deadline:
                return found

    def test_no_progress_for_a_call_that_was_cancelled(self):
        # A client that asked for progress and then cancelled the call went
        # on being told what OXT-Beyond waits for until the call ended there
        release = self.held_call(status='OXT-Beyond is carrying out run_code (for 0 seconds).', asking=False)
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='0', OXT_MCP_STATUS_INTERVAL_MS='100')
        self.initialize()
        sent = self.send('tools/call', {'name': 'run_code', 'arguments': {'code': 'put 1'}, '_meta': {'progressToken': 'p1'}})
        before = []
        while len(before) < 2:
            message = self.receive()
            self.assertEqual(message.get('method'), 'notifications/progress', message)
            before.append(message)
        self.send('notifications/cancelled', {'requestId': sent, 'reason': 'the user pressed stop'}, notify=True)
        # What was on its way when the cancellation was read
        self.lines_within(0.4)
        # A second and more of nothing, where ten came before
        self.assertEqual(self.lines_within(1.2), [])
        release.set()
        # Nor an answer to the call cancelled: the next line is the ping's
        time.sleep(0.3)
        ping = self.send('ping')
        self.assertEqual(self.receive().get('id'), ping)

    def raw(self, text):
        """Writes a line to the server as it is."""
        self.proc.stdin.write(text.encode('utf-8') + b'\n')
        self.proc.stdin.flush()

    def test_an_answer_from_the_client_gets_no_answer(self):
        # A JSON-RPC response (to a request this server never made) was
        # answered with the error "Method not found: undefined"
        self.start_server()
        self.initialize()
        self.raw('{"jsonrpc":"2.0","id":99,"result":{}}')
        self.raw('{"jsonrpc":"2.0","id":98,"error":{"code":-32000,"message":"no"}}')
        self.raw('{"jsonrpc":"2.0","id":null,"result":{}}')
        ping = self.send('ping')
        self.assertEqual(self.receive(), {'jsonrpc': '2.0', 'id': ping, 'result': {}})
        # A request with no method is still told so
        self.raw('{"jsonrpc":"2.0","id":97}')
        self.assertEqual(self.receive()['error']['code'], -32600)

    def test_a_batch_is_answered_for_the_version_that_has_batches(self):
        # MCP 2025-03-26, which this server offers, says a server must take
        # JSON-RPC batches; every one was answered "Invalid request"
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran ' + request['tool']})
        self.start_server()
        self.initialize('2025-03-26')
        self.raw(json.dumps([{'jsonrpc': '2.0', 'id': 'a', 'method': 'ping'},
                             {'jsonrpc': '2.0', 'method': 'notifications/initialized'},
                             {'jsonrpc': '2.0', 'id': 'b', 'method': 'tools/call', 'params': {'name': 'list_stacks', 'arguments': {}}},
                             {'jsonrpc': '2.0', 'id': 'c', 'method': 'nothing/here'},
                             7]))
        answers = self.receive()
        self.assertIsInstance(answers, list)
        by_id = {answer['id']: answer for answer in answers}
        self.assertEqual(sorted(by_id, key=str), [None, 'a', 'b', 'c'])
        self.assertEqual(by_id['a']['result'], {})
        self.assertEqual(by_id['b']['result']['content'][0]['text'], 'ran list_stacks')
        self.assertEqual(by_id['c']['error']['code'], -32601)
        self.assertEqual(by_id[None]['error']['code'], -32600)
        # Notifications and the client's own answers alone get no line
        self.raw(json.dumps([{'jsonrpc': '2.0', 'method': 'notifications/initialized'}, {'jsonrpc': '2.0', 'id': 5, 'result': {}}]))
        # An empty batch is no request at all
        self.raw('[]')
        reply = self.receive()
        self.assertEqual((reply['id'], reply['error']['code']), (None, -32600))
        self.assertEqual(self.request('ping')['result'], {})

    def test_a_batch_is_refused_for_every_other_version(self):
        # Before a version is agreed, and for the versions that have no
        # batches (2025-06-18 took them out again), as before
        batch = json.dumps([{'jsonrpc': '2.0', 'id': 1, 'method': 'ping'}, {'jsonrpc': '2.0', 'id': 2, 'method': 'ping'}])
        self.start_server()
        self.raw(batch)
        self.assertEqual(self.receive(), {'jsonrpc': '2.0', 'id': None, 'error': {'code': -32600, 'message': 'Invalid request'}})
        for version in ('2025-11-25', '2025-06-18', '2024-11-05'):
            self.initialize(version)
            self.raw(batch)
            self.assertEqual(self.receive(), {'jsonrpc': '2.0', 'id': None, 'error': {'code': -32600, 'message': 'Invalid request'}}, version)

    def test_a_tool_there_is_not_is_a_protocol_error_from_2025_06_18(self):
        # MCP: an unknown tool is error -32602. This server gave a tool
        # error, which it still gives a client of an older version.
        self.start_server()
        for version in ('2025-06-18', '2025-11-25', '1999-01-01'):
            self.initialize(version)
            reply = self.request('tools/call', {'name': 'format_disk', 'arguments': {}})
            self.assertNotIn('result', reply, version)
            self.assertEqual(reply['error']['code'], -32602, version)
            self.assertIn('format_disk', reply['error']['message'], version)
            # No params, or no name in them
            for params in (None, {}, {'name': {'x': 1}}, {'arguments': {}}):
                reply = self.request('tools/call', params)
                self.assertEqual(reply.get('error', {}).get('code'), -32602, (version, params))
        for version in ('2025-03-26', '2024-11-05'):
            self.initialize(version)
            result = self.call('format_disk')
            self.assertTrue(result['isError'], version)
            self.assertEqual(result['content'][0]['text'], 'There is no tool named "format_disk".', version)
            reply = self.request('tools/call')
            self.assertEqual(reply['result']['content'][0]['text'], 'There is no tool named "undefined".', version)
            self.assertTrue(reply['result']['isError'], version)

    def test_the_version_agreed_is_kept_through_a_reload(self):
        # The file serving is loaded again (OXT-Beyond was updated): the
        # client is still one of 2025-03-26, whose batches are answered
        installed = self.server_copy('installed')
        self.point_to(installed)
        self.start_server(OXT_MCP_RELOAD_CHECK_MS='0')
        self.initialize('2025-03-26')
        self.server_copy('installed', lambda text: text.replace("title: 'Restart OXT-Beyond'", "title: 'Start it again'"))
        sent = self.send('tools/list')
        self.assertEqual(self.receive().get('method'), 'notifications/tools/list_changed')
        self.assertEqual(self.receive().get('id'), sent)
        self.raw(json.dumps([{'jsonrpc': '2.0', 'id': 'a', 'method': 'ping'}]))
        self.assertEqual(self.receive(), [{'jsonrpc': '2.0', 'id': 'a', 'result': {}}])


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerToolsTest(McpBridgeServerBase):
    """What the server tells Claude of the tools, and what it does with a
    call's arguments before OXT-Beyond gets them."""

    def listed(self):
        """Starts a server and gives its tools by name."""
        self.start_server()
        self.initialize()
        return {t['name']: t for t in self.request('tools/list')['result']['tools']}

    def echo(self, **settings):
        """Starts a stand-in that answers each call with its tool and
        arguments as JSON, and a server; told(result) reads them back."""
        self.start_oxt(lambda request: {'ok': True, 'isError': False,
                                        'text': json.dumps([request['tool'], request['arguments']], sort_keys=True)})
        self.start_server(**settings)
        self.initialize()

    def told(self, result):
        """What the stand-in of echo() was sent: [tool, arguments]."""
        self.assertFalse(result['isError'], result)
        return json.loads(result['content'][0]['text'].split('\n\n')[0])

    def test_lookup_dictionary_reads_one_entry_or_searches(self):
        tool = self.listed()['lookup_dictionary']
        schema = tool['inputSchema']
        # term is as it was, and no longer has to be given
        self.assertEqual(schema['properties']['term']['type'], 'string')
        self.assertNotIn('term', schema.get('required', []))
        for name, kind in (('search', 'string'), ('type', 'string'), ('library', 'string'), ('new_only', 'boolean')):
            self.assertEqual(schema['properties'][name]['type'], kind, name)
            self.assertTrue(schema['properties'][name]['description'], name)
        for word in ('term', 'search', 'every library', 'widget', 'data grid', 'names the entry\'s library'):
            self.assertIn(word, tool['description'])
        self.assertIs(tool['annotations']['readOnlyHint'], True)

    def test_lookup_dictionary_arguments_reach_the_ide(self):
        self.echo()
        self.assertEqual(self.told(self.call('lookup_dictionary', {'term': 'topStack'})), ['lookup_dictionary', {'term': 'topStack'}])
        asked = {'search': 'json array', 'type': 'function', 'library': 'JSON', 'new_only': True}
        self.assertEqual(self.told(self.call('lookup_dictionary', asked)), ['lookup_dictionary', asked])

    def test_ide_info_is_listed_after_ide_context(self):
        tools = self.listed()
        names = list(tools)
        self.assertEqual(names[names.index('ide_context') + 1], 'ide_info')
        tool = tools['ide_info']
        self.assertEqual(tool['annotations'], tools['ide_context']['annotations'])
        self.assertIs(tool['annotations']['readOnlyHint'], True)
        self.assertEqual(list(tool['inputSchema']['properties']), ['fonts'])
        self.assertEqual(tool['inputSchema']['properties']['fonts']['type'], 'boolean')
        self.assertNotIn('required', tool['inputSchema'])
        for word in ('version', 'platform', 'screens', 'extensions', 'libraries', 'widget', 'fonts'):
            self.assertIn(word, tool['description'])
        # ide_context is as it was, but for what it now also tells
        self.assertEqual(tools['ide_context']['inputSchema'], {'type': 'object', 'properties': {}})

    def test_ide_info_goes_to_the_ide(self):
        self.echo()
        self.assertEqual(self.told(self.call('ide_info')), ['ide_info', {}])
        self.assertEqual(self.told(self.call('ide_info', {'fonts': True})), ['ide_info', {'fonts': True}])

    def test_an_ide_from_before_ide_info_is_said_once(self):
        # An OXT-Beyond not updated yet: Claude is told, once, that the tool
        # will fail there and what to do
        older = ','.join(name for name in matching_tools().split(',') if name != 'ide_info')
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran'}, tools=older)
        self.start_server()
        self.initialize()
        first = self.call('list_stacks')['content'][0]['text']
        self.assertIn('ide_info will fail', first)
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran')

    def test_the_descriptions_say_what_the_tools_do(self):
        tools = self.listed()
        for name, words in (
                ('list_stacks', ('in memory', 'open in a window', 'only loaded', 'not saved', 'working on')),
                ('ide_context', ('stacks that are loaded', 'Message Box', 'last error', 'paused in the debugger')),
                ('close_stack', ('turned that asking off', 'asked about always', 'temporary folder')),
                ('run_code', ('every put', 'in order', '20,000', '3,000', 'answer_dialog', 'asking off', 'noted in a log'))):
            for word in words:
                self.assertIn(word, tools[name]['description'], name)
        # save_stack knows a script-only stack's file as the IDE's own Save does
        file = tools['save_stack']['inputSchema']['properties']['file']['description']
        for word in ('.oxtstack', '.oxtscript', '.livecodescript'):
            self.assertIn(word, file)

    # --- The schemas put in order (0.4.0) ---

    #: The tools, in the order they are listed in
    ORDER = ['xtalk_guide', 'list_stacks', 'ide_context', 'ide_info', 'read_stack', 'read_script', 'search_scripts',
             'look_at_card', 'lookup_dictionary', 'check_code', 'make_changes', 'edit_script', 'run_code', 'save_stack',
             'list_changes', 'undo_changes', 'debug_state', 'stop_paused_script', 'answer_dialog', 'import_hypercard',
             'set_asking', 'close_stack', 'set_script_from_file', 'wait_until', 'set_quiet', 'restart_ide', 'pending_result',
             'open_stack', 'show_in_ide']

    def test_the_tools_come_in_one_order(self):
        self.start_server()
        self.initialize()
        first = [t['name'] for t in self.request('tools/list')['result']['tools']]
        self.assertEqual(first, self.ORDER)
        self.assertEqual([t['name'] for t in self.request('tools/list')['result']['tools']], first)

    def test_every_parameter_has_a_type(self):
        kinds = {'string', 'integer', 'number', 'boolean', 'array', 'object'}
        seen = []

        def walk(where, schema):
            given = schema.get('type')
            self.assertTrue(given, where + ' has no type')
            for kind in (given if isinstance(given, list) else [given]):
                self.assertIn(kind, kinds, where)
            seen.append(where)
            for name, inner in schema.get('properties', {}).items():
                walk(where + '.' + name, inner)
            if 'items' in schema:
                walk(where + '[]', schema['items'])

        tools = self.listed()
        for name, tool in tools.items():
            self.assertEqual(tool['inputSchema']['type'], 'object', name)
            walk(name, tool['inputSchema'])
        self.assertIn('make_changes.changes[].object', seen)
        change = tools['make_changes']['inputSchema']['properties']['changes']['items']['properties']
        # An id or a ref: a number or a word, as before, and now said. The
        # word first, for a client that keeps only the first of two types
        for name in ('card', 'group', 'object'):
            self.assertEqual(change[name]['type'], ['string', 'integer'], name)
        self.assertEqual((change['rect']['minItems'], change['rect']['maxItems']), (4, 4))
        # No tool refuses a parameter it does not list: one not known is
        # noted, and the call made (below)
        for name, tool in tools.items():
            self.assertNotIn('additionalProperties', tool['inputSchema'], name)

    def test_the_kinds_are_listed_once(self):
        tool = self.listed()['make_changes']
        kinds = tool['inputSchema']['properties']['changes']['items']['properties']['kind']['enum']
        for kind in ('button', 'round rectangle', 'regular polygon', 'table field', 'widget', 'card', 'stack'):
            self.assertIn(kind, kinds)
        # ... and no longer in the words above them as well
        for kind in ('round rectangle', 'regular polygon', 'pulldown menu'):
            self.assertNotIn(kind, tool['description'])
        for word in ('widget_kind', 'a card or a stack', 'the schema lists', 'ref', 'undo_changes', 'edit_script'):
            self.assertIn(word, tool['description'])

    def test_wait_until_says_the_stack_may_be_left_out(self):
        tool = self.listed()['wait_until']
        self.assertNotIn('Name the stack', tool['description'])
        self.assertIn('the one the user is working on when none', tool['description'])
        self.assertIn('empty for the one the user is working on', tool['inputSchema']['properties']['stack']['description'])

    def test_another_name_for_a_parameter_is_read_as_its_own(self):
        self.echo()
        for tool, given, sent in (
                ('read_script', {'stack': 'X', 'target': 1005}, {'stack': 'X', 'id': 1005}),
                ('read_script', {'object': 1005, 'handlers': 'mouseUp'}, {'id': 1005, 'handler': 'mouseUp'}),
                ('read_stack', {'object': 1005}, {'id': 1005}),
                ('look_at_card', {'target': 1005, 'labels': True}, {'id': 1005, 'labels': True}),
                ('edit_script', {'target': 12, 'handlers': 'mouseUp', 'code': 'x'}, {'id': 12, 'handler': 'mouseUp', 'code': 'x'}),
                ('run_code', {'code': 'put 1', 'where': 'stack', 'id': 7}, {'code': 'put 1', 'where': 'stack', 'target': 7}),
                ('run_code', {'code': 'a', 'handler': 'on a\nend a'}, {'code': 'a', 'handlers': 'on a\nend a'}),
                ('set_script_from_file', {'file': '/tmp/a', 'object': 9}, {'file': '/tmp/a', 'id': 9}),
                ('wait_until', {'object': 5, 'contains': 'x'}, {'id': 5, 'contains': 'x'}),
                # The word stack for an id is the stack itself: no id, as
                # such a call got before
                ('read_stack', {'object': 'stack'}, {}),
                ('run_code', {'code': 'put 1', 'object': ' Stack '}, {'code': 'put 1'})):
            result = self.call(tool, given)
            self.assertEqual(self.told(result), [tool, sent], given)
            self.assertNotIn('Note:', result['content'][0]['text'], given)

    def test_a_handler_by_name_is_not_read_as_handlers(self):
        # run_code has handlers, the text of whole handlers. A handler's
        # name given as handler was dropped before, and the code run: read
        # as handlers it would stop the run, so it goes on as it came
        self.echo()
        given = {'code': 'send "mouseUp" to me', 'where': 'stack', 'handler': 'mouseUp'}
        result = self.call('run_code', given)
        self.assertEqual(self.told(result), ['run_code', given])
        self.assertIn('Note: this server knows no parameter "handler" of run_code (the nearest is "handlers").',
                      result['content'][0]['text'])
        # The text of a handler is what handlers takes
        for text in ('on a\nend a', '  private function f pX\n   return pX\nend f', '-- helpers\ncommand c\nend c'):
            result = self.call('run_code', {'code': 'a', 'handler': text})
            self.assertEqual(self.told(result), ['run_code', {'code': 'a', 'handlers': text}], text)
            self.assertNotIn('Note:', result['content'][0]['text'], text)

    def test_handlers_is_read_as_handler_when_it_is_one_name(self):
        # handler is the name of one handler. A list of names or a
        # handler's text given as handlers was dropped before, and the
        # whole script read: it goes on as it came
        self.echo()
        for tool, given in (
                ('read_script', {'id': 5, 'handlers': 'mouseUp, mouseDown'}),
                ('read_script', {'handlers': 'on mouseUp\nend mouseUp'}),
                ('edit_script', {'id': 5, 'handlers': 'on a\nend a', 'from_line': 1, 'to_line': 2, 'old_text': 'x', 'code': 'y'})):
            result = self.call(tool, given)
            self.assertEqual(self.told(result), [tool, given], given)
            self.assertIn('Note: this server knows no parameter "handlers" of ' + tool + ' (the nearest is "handler").',
                          result['content'][0]['text'], given)
        result = self.call('read_script', {'id': 5, 'handlers': ' mouseUp '})
        self.assertEqual(self.told(result), ['read_script', {'id': 5, 'handler': ' mouseUp '}])
        self.assertNotIn('Note:', result['content'][0]['text'])

    def test_another_name_in_a_change_is_read_as_object(self):
        self.echo()
        given = {'stack': 'X', 'changes': [
            {'action': 'set', 'id': 5, 'script': ''},
            {'action': ' Delete ', 'target': 'stack'},
            # Not where the change creates: id and target mean nothing there
            {'action': 'create', 'kind': 'button', 'id': 9},
            # ... nor beside the proper name
            {'action': 'set', 'id': 3, 'object': 4, 'properties': {'label': 'a'}}]}
        sent = {'stack': 'X', 'changes': [
            {'action': 'set', 'object': 5, 'script': ''},
            {'action': ' Delete ', 'object': 'stack'},
            {'action': 'create', 'kind': 'button', 'id': 9},
            {'action': 'set', 'id': 3, 'object': 4, 'properties': {'label': 'a'}}]}
        self.assertEqual(self.told(self.call('make_changes', given)), ['make_changes', sent])

    def test_the_proper_name_wins_over_another(self):
        self.echo()
        given = {'stack': 'X', 'id': 7, 'target': 1005}
        result = self.call('read_script', given)
        self.assertEqual(self.told(result), ['read_script', given])
        self.assertIn('Note: this server knows no parameter "target" of read_script (the nearest is "id").',
                      result['content'][0]['text'])

    def test_a_parameter_not_known_is_noted_and_the_call_made(self):
        self.echo()
        # A call with the parameters its tool has is answered as it was
        result = self.call('run_code', {'code': 'put 1', 'where': 'stack'})
        self.assertEqual(result['content'][0]['text'], json.dumps(['run_code', {'code': 'put 1', 'where': 'stack'}], sort_keys=True))
        # One with a name it has not is made all the same, as it came, and
        # its result says so, with the name most likely meant
        given = {'code': 'put 1', 'were': 'stack'}
        result = self.call('run_code', given)
        self.assertEqual(self.told(result), ['run_code', given])
        note = result['content'][0]['text'].split('\n\n', 1)[1]
        self.assertEqual(note, 'Note: this server knows no parameter "were" of run_code (the nearest is "where"). '
                               'A parameter that is not known is not used.')
        for tool, given, words in (
                ('wait_until', {'contains': 'x', 'timeout': 3}, ('"timeout" of wait_until', 'the nearest is "timeout_seconds"')),
                ('list_stacks', {'stack': 'X'}, ('"stack" of list_stacks', 'it takes none')),
                ('save_stack', {'path': '/tmp/a'}, ('"path" of save_stack', 'it takes stack, file and name')),
                ('read_stack', {'objectId': 4, 'foo': 1}, ('"objectId" (the nearest is "id")', 'nor "foo"', 'of read_stack'))):
            result = self.call(tool, given)
            self.assertEqual(self.told(result), [tool, given])
            self.assertEqual(result['content'][0]['text'].count('Note:'), 1, given)
            for word in words:
                self.assertIn(word, result['content'][0]['text'], given)

    def test_a_refusal_carries_the_note_too(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': True, 'text': 'Nothing ran: no.'})
        self.start_server()
        self.initialize()
        result = self.call('run_code', {'code': 'put 1', 'were': 'stack'})
        self.assertTrue(result['isError'])
        self.assertTrue(result['content'][0]['text'].startswith('Nothing ran: no.\n\nNote: this server knows no parameter "were"'), result)

    def test_pending_result_knows_its_parameters_by_other_names(self):
        self.start_server()
        self.initialize()
        # entry for request: the call asked for is looked for
        result = self.call('pending_result', {'entry': 99})
        self.assertTrue(result['isError'])
        self.assertIn('There is no call 99 here', result['content'][0]['text'])
        self.assertNotIn('Note:', result['content'][0]['text'])
        result = self.call('pending_result', {'wait': 1})
        self.assertFalse(result['isError'])
        self.assertIn('No call is waiting', result['content'][0]['text'])
        self.assertIn('Note: this server knows no parameter "wait" of pending_result (the nearest is "wait_seconds").',
                      result['content'][0]['text'])

    def test_the_instructions_are_short_and_begin_with_what_matters(self):
        self.start_server()
        instructions = self.initialize()['result']['instructions']
        self.assertLess(len(instructions), 2048)
        for word in ('xtalk_guide', 'list_changes', 'debug_state', 'pending_result', 'do not send it again', 'Stop Asking',
                     'set_asking', 'ide_info', 'stop_paused_script', 'answer_dialog', 'wait_until'):
            self.assertIn(word, instructions)
        # The first 512 characters stand alone: whole sentences that say
        # what this is and what a task begins with
        head = instructions[:512]
        head = head[:head.rindex('. ') + 1]
        self.assertGreater(len(head), 400)
        for word in ('OXT-Beyond', 'xTalk Script', 'xtalk_guide', 'list_stacks', 'ide_context', 'read_stack', 'make_changes',
                     'run_code', 'undo_changes', 'lookup_dictionary'):
            self.assertIn(word, head)
        self.assertTrue(instructions.startswith(head))
        self.assertNotIn('!', instructions)
        self.assertNotIn('\u2014', instructions)

    def test_four_tools_are_loaded_with_the_session(self):
        tools = self.listed()
        marked = sorted(name for name, tool in tools.items() if '_meta' in tool)
        self.assertEqual(marked, ['ide_context', 'list_stacks', 'read_stack', 'xtalk_guide'])
        for name in marked:
            self.assertEqual(tools[name]['_meta'], {'anthropic/alwaysLoad': True})
            # What Claude Code keeps of the description of a tool loaded so
            self.assertLess(len(tools[name]['description']), 2048, name)


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerPromptsTest(McpBridgeServerBase):
    """The prompts: what the user starts from a menu of Claude's app."""

    NAMES = ['fix_last_error', 'explain_selected_script', 'review_stack', 'build_from_description', 'import_hypercard_stack']
    #: What each needs of the user, and the tools its message names
    NEEDS = {'build_from_description': {'description': 'a to-do list with a field and two buttons'},
             'import_hypercard_stack': {'path': '/home/me/Old Stacks/Addresses'}}
    TOOLS = {'fix_last_error': ('ide_context', 'debug_state', 'stop_paused_script', 'read_script', 'lookup_dictionary',
                                'edit_script', 'check_code'),
             'explain_selected_script': ('ide_context', 'read_script'),
             'review_stack': ('xtalk_guide', 'read_stack', 'look_at_card', 'read_script', 'search_scripts', 'check_code'),
             'build_from_description': ('xtalk_guide', 'list_stacks', 'ide_context', 'make_changes', 'look_at_card', 'run_code',
                                        'save_stack'),
             'import_hypercard_stack': ('import_hypercard', 'read_stack', 'look_at_card')}

    def begin(self, **settings):
        self.start_server(**settings)
        return self.initialize()['result']

    def get(self, name, arguments=None):
        params = {'name': name}
        if arguments is not None:
            params['arguments'] = arguments
        return self.request('prompts/get', params)

    def test_the_prompts_are_listed(self):
        # With no OXT-Beyond running: they are the server's own
        result = self.begin()
        self.assertEqual(result['capabilities']['prompts'], {'listChanged': True})
        # ... beside the tools, which are told of as before
        self.assertEqual(result['capabilities']['tools'], {'listChanged': True})
        listed = self.request('prompts/list')['result']
        self.assertEqual(list(listed), ['prompts'])
        prompts = listed['prompts']
        self.assertEqual([p['name'] for p in prompts], self.NAMES)
        for prompt in prompts:
            self.assertTrue(prompt['title'], prompt)
            self.assertTrue(prompt['description'], prompt)
            self.assertNotIn('text', prompt)
            needs = self.NEEDS.get(prompt['name'])
            if needs is None:
                self.assertNotIn('arguments', prompt)
            else:
                self.assertEqual([(a['name'], a['required']) for a in prompt['arguments']], [(name, True) for name in needs])
                self.assertTrue(prompt['arguments'][0]['description'])
        # Asked again, the same
        self.assertEqual(self.request('prompts/list')['result'], listed)

    def test_a_prompt_is_one_message_of_the_user_that_names_the_tools(self):
        self.begin()
        tools = {t['name'] for t in self.request('tools/list')['result']['tools']}
        for name in self.NAMES:
            reply = self.get(name, self.NEEDS.get(name))
            self.assertIn('result', reply, reply)
            result = reply['result']
            self.assertTrue(result['description'], name)
            self.assertEqual(len(result['messages']), 1, name)
            message = result['messages'][0]
            self.assertEqual(message['role'], 'user', name)
            self.assertEqual(list(message['content']), ['type', 'text'], name)
            self.assertEqual(message['content']['type'], 'text', name)
            text = message['content']['text']
            for tool in self.TOOLS[name]:
                self.assertIn(tool, text, name)
            # It names no tool there is not (a word with _ in it is one)
            for value in (self.NEEDS.get(name) or {}).values():
                text = text.replace(value, '')
            for word in re.findall(r'\b[a-z]+(?:_[a-z]+)+\b', text):
                self.assertIn(word, tools, name)
            # Short, and plain
            self.assertLess(len(text), 700, name)
            self.assertNotIn('!', text, name)
            self.assertNotIn('\u2014', text, name)

    def test_a_prompt_holds_what_the_user_gave(self):
        self.begin()
        text = self.get('build_from_description', {'description': 'a clock that ticks'})['result']['messages'][0]['content']['text']
        self.assertTrue(text.startswith('Build this in OXT-Beyond: a clock that ticks\n\nCall xtalk_guide first'), text)
        # What the user wrote is put in as it is, and read once: it names no place of its own
        odd = 'a $& game with ${arguments.path} and ${arguments.description} in it'
        text = self.get('build_from_description', {'description': odd, 'path': 'elsewhere'})['result']['messages'][0]['content']['text']
        self.assertTrue(text.startswith('Build this in OXT-Beyond: ' + odd + '\n\nCall'), text)
        self.assertNotIn('elsewhere', text)
        text = self.get('import_hypercard_stack', {'path': '/home/me/Old Stacks/Addresses'})['result']['messages'][0]['content']['text']
        self.assertTrue(text.startswith('Import the HyperCard stack at /home/me/Old Stacks/Addresses into OXT-Beyond'), text)
        # What a prompt does not take is left aside
        self.assertEqual(self.get('fix_last_error', {'description': 'zebra'})['result'], self.get('fix_last_error')['result'])

    def test_a_prompt_without_what_it_needs_is_refused(self):
        self.begin()
        for name, needed in (('build_from_description', 'description'), ('import_hypercard_stack', 'path')):
            for arguments in (None, {}, {needed: ''}, {needed: '   '}, {needed: 7}, {'other': 'x'}):
                reply = self.get(name, arguments)
                self.assertNotIn('result', reply, arguments)
                self.assertEqual(reply['error']['code'], -32602, arguments)
                self.assertIn('Missing required argument: ' + needed, reply['error']['message'], arguments)
        reply = self.get('fix_everything')
        self.assertEqual(reply['error']['code'], -32602)
        self.assertEqual(reply['error']['message'], 'Unknown prompt: fix_everything')
        reply = self.request('prompts/get', {})
        self.assertEqual(reply['error']['code'], -32602)
        reply = self.request('prompts/get')
        self.assertEqual(reply['error']['code'], -32602)
        # The server goes on
        self.assertEqual(self.request('ping')['result'], {})

    def test_the_web_server_has_the_prompts_too(self):
        # ... and they never change there, as its tools do not
        self.start_server(args=['--web'], OXT_MCP_WEB_PORT=str(free_port()), OXT_MCP_WEB_KEY=WEB_KEY)
        result = self.initialize()['result']
        self.assertEqual(result['capabilities']['prompts'], {'listChanged': False})
        self.assertEqual([p['name'] for p in self.request('prompts/list')['result']['prompts']], self.NAMES)
        self.assertEqual(self.get('review_stack')['result']['messages'][0]['role'], 'user')

    def test_a_reload_says_when_the_prompts_changed(self):
        def changed(old, new):
            return lambda text: text.replace(old, new)
        installed = self.server_copy('installed')
        self.point_to(installed)
        self.start_server(OXT_MCP_RELOAD_CHECK_MS='0')
        self.initialize()
        # Another list of tools, the same prompts: only the tools are said
        # to have changed, as before there were prompts
        self.server_copy('installed', changed("title: 'Restart OXT-Beyond'", "title: 'Start it again'"))
        sent = self.send('prompts/list')
        self.assertEqual(self.receive().get('method'), 'notifications/tools/list_changed')
        reply = self.receive()
        self.assertEqual(reply.get('id'), sent)
        self.assertIn('Review this stack', [p['title'] for p in reply['result']['prompts']])
        # Another list of prompts: both are said, then the new file answers
        self.server_copy('installed', changed("title: 'Review this stack'", "title: 'Look this stack over'"))
        sent = self.send('prompts/list')
        self.assertEqual(self.receive().get('method'), 'notifications/tools/list_changed')
        self.assertEqual(self.receive().get('method'), 'notifications/prompts/list_changed')
        reply = self.receive()
        self.assertEqual(reply.get('id'), sent)
        self.assertIn('Look this stack over', [p['title'] for p in reply['result']['prompts']])


class McpBridgeWebLaterBase(McpBridgeServerBase):
    """What the tests of the web IDE's server added since 0.4.0 share."""

    def setUp(self):
        super().setUp()
        self.port = free_port()
        self.tabs = []

    def tearDown(self):
        for tab in self.tabs:
            tab.close()
        super().tearDown()

    def start_web(self, **settings):
        settings.setdefault('OXT_MCP_WEB_KEY', WEB_KEY)
        self.start_server(args=['--web'], OXT_MCP_WEB_PORT=str(self.port), **settings)
        self.initialize()

    def page(self, text='stacks', **kwargs):
        tab = FakeTab(self.port, lambda request: {'ok': True, 'isError': False, 'text': text}, **kwargs)
        self.tabs.append(tab)
        self.assertTrue(tab.server_ok)
        return tab


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeWebEarlyAnswerTest(McpBridgeWebLaterBase):
    """A call of the web IDE's that takes long is answered before it is
    done, and kept for pending_result, as the desktop IDE's is."""

    ASKING = 'OXT-Beyond is waiting for the user to answer its question "Claude asks to run code."'

    def held_tab(self, **kwargs):
        """A page whose run_code waits until the event returned with it is
        set, three seconds at most."""
        release = threading.Event()
        self.addCleanup(release.set)

        def handler(request):
            if request['tool'] == 'run_code':
                release.wait(3)
            return {'ok': True, 'isError': False, 'text': 'ran ' + request['tool']}
        tab = FakeTab(self.port, handler, **kwargs)
        self.tabs.append(tab)
        return tab, release

    def calls(self, tab):
        return [r.get('tool') for r in tab.requests if r.get('method') == 'call']

    def test_web_a_call_the_user_is_asked_about_is_answered_early(self):
        # The web IDE answers a status beside the call while it asks the user
        self.start_web(OXT_MCP_ANSWER_WAIT_MS='300')
        tab, release = self.held_tab(status=lambda request: {'ok': True, 'busy': True, 'asking': True, 'text': self.ASKING})
        started = time.time()
        result = self.call('run_code', {'code': 'put 1'})
        self.assertLess(time.time() - started, 2.5)
        self.assertFalse(release.is_set())
        self.assertFalse(result['isError'])
        text = result['content'][0]['text']
        for words in ('Not done yet', 'is asking the user before it carries out run_code', 'pending_result with request 1',
                      'Do not send this call again', self.ASKING):
            self.assertIn(words, text)
        # It is asked on the tab's own connection, with an id that is not the call's
        self.assertEqual([s['method'] for s in tab.statuses], ['status'])
        self.assertNotEqual(tab.statuses[0]['id'], tab.requests[-1]['id'])
        # Still asked: pending_result says so, and what the web IDE waits for
        waiting = self.call('pending_result', {'request': 1, 'wait_seconds': 0})['content'][0]['text']
        self.assertIn('Call 1 (run_code) is not done yet', waiting)
        self.assertIn(self.ASKING, waiting)
        # The user answers: what came of it is there, and it ran once
        release.set()
        done = self.call('pending_result', {'request': 1})['content'][0]['text']
        self.assertIn('Call 1 (run_code) is done', done)
        self.assertIn('ran run_code', done)
        self.assertEqual(self.calls(tab), ['run_code'])
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran list_stacks')

    def test_web_a_long_run_is_answered_early(self):
        # The engine runs code that lets nothing else in: no status comes
        # in time (this page answers one only after the call), and the call
        # is said to be still running
        self.start_web(OXT_MCP_ANSWER_WAIT_MS='300', OXT_MCP_STATUS_TIMEOUT_MS='300')
        tab, release = self.held_tab()
        started = time.time()
        result = self.call('run_code', {'code': 'repeat forever'})
        self.assertLess(time.time() - started, 2.5)
        self.assertFalse(release.is_set())
        text = result['content'][0]['text']
        for words in ('Not done yet', 'is still carrying out run_code', 'pending_result with request 1'):
            self.assertIn(words, text)
        release.set()
        self.assertIn('ran run_code', self.call('pending_result', {'request': 1})['content'][0]['text'])
        self.assertEqual(self.calls(tab), ['run_code'])

    def test_web_a_call_refused_as_busy_says_what_the_web_ide_waits_for(self):
        self.start_web(OXT_MCP_ANSWER_WAIT_MS='300', OXT_MCP_BUSY_WAIT_MS='300')
        tab, release = self.held_tab(status=lambda request: {'ok': True, 'busy': True, 'asking': True, 'text': self.ASKING})
        self.assertIn('Not done yet', self.call('run_code', {'code': 'put 1'})['content'][0]['text'])
        result = self.call('list_stacks')
        self.assertTrue(result['isError'])
        text = result['content'][0]['text']
        for words in ('still busy with an earlier request', 'call 1 (run_code)', self.ASKING):
            self.assertIn(words, text)
        # ... and was not sent
        self.assertEqual(self.calls(tab), ['run_code'])

    def test_web_a_call_passed_on_by_a_second_server_is_answered_early(self):
        # The server that found the port taken cannot ask the page what it
        # waits for: it says that the web IDE has not answered, and keeps
        # the result all the same
        self.start_web()
        tab, release = self.held_tab()
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran list_stacks')
        first = self.proc
        self.addCleanup(stop, first)
        time.sleep(0.3)
        self.start_web(OXT_MCP_ANSWER_WAIT_MS='300')
        started = time.time()
        result = self.call('run_code', {'code': 'put 1'})
        self.assertLess(time.time() - started, 2.5)
        self.assertFalse(release.is_set())
        text = result['content'][0]['text']
        for words in ('Not done yet: the web IDE has not answered run_code', 'It may be asking the user',
                      'pending_result with request 1', 'Do not send this call again'):
            self.assertIn(words, text)
        release.set()
        self.assertIn('ran run_code', self.call('pending_result', {'request': 1})['content'][0]['text'])
        self.assertEqual(self.calls(tab), ['list_stacks', 'run_code'])


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeWebOlderServerTest(McpBridgeWebLaterBase):
    """The server for the web IDE is a file downloaded once: when the web
    IDE has tools it lacks, Claude is told what the user should download."""

    def test_web_a_server_older_than_the_web_ide_says_what_to_download(self):
        self.start_web()
        newer = matching_tools() + ',paint_card,play_sound'
        tab = self.page(tools=newer)
        result = self.call('list_stacks')
        self.assertFalse(result['isError'])
        text = result['content'][0]['text']
        self.assertTrue(text.startswith('stacks\n\nNote: this MCP server is older than the web IDE it is connected to'), text)
        for words in ('the web IDE also has paint_card and play_sound, which this server does not offer',
                      'does not update itself', 'download it again in the web IDE',
                      'Development > Plugins > xTalk MCP Bridge > Claude Setup', 'Download Desktop Extension',
                      'Download Server', 'in place of this one'):
            self.assertIn(words, text)
        self.assertNotIn('will fail', text)
        # Once: not with the next call, nor when the page connects again
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'stacks')
        tab.close()
        time.sleep(0.3)
        self.page(tools=newer)
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'stacks')

    def test_web_tools_the_web_ide_lacks_are_said_as_before(self):
        # A web IDE older than this server: the note is the one there was
        self.start_web()
        older = ','.join(name for name in matching_tools().split(',') if name != 'restart_ide')
        self.page(tools=older)
        text = self.call('list_stacks')['content'][0]['text']
        self.assertIn('Note: this MCP server and OXT-Beyond are different versions (restart_ide will fail: '
                      'OXT-Beyond does not have them). Tell the user to set Claude up again from OXT-Beyond', text)
        self.assertNotIn('older than the web IDE', text)

    def test_web_a_newer_desktop_ide_is_said_as_before(self):
        # The web IDE's server answering for the desktop IDE, which has a
        # tool more: that is no web IDE, and no download from one
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran'}, tools=matching_tools() + ',paint_card')
        self.start_web()
        text = self.call('list_stacks')['content'][0]['text']
        self.assertIn('Note: this MCP server and OXT-Beyond are different versions (OXT-Beyond also has paint_card, '
                      'which this server does not offer). Tell the user to set Claude up again from OXT-Beyond: '
                      'Development > Plugins > xTalk MCP Bridge > Claude Setup.', text)
        self.assertNotIn('older than the web IDE', text)


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeManifestTest(unittest.TestCase):
    """manifest.json, of which OXT-Beyond makes the desktop extensions, and
    the README beside it: in step with server.js, and with what the public
    MCPB specification has a field for (manifest_version 0.3)."""

    FOLDER = os.path.join(PLUGIN, 'mcp')
    #: Every field of a manifest the specification names
    FIELDS = {'manifest_version', 'name', 'version', 'description', 'author', 'server', 'icon', 'icons', 'display_name',
              'long_description', 'repository', 'homepage', 'documentation', 'support', 'screenshots', 'tools',
              'tools_generated', 'prompts', 'prompts_generated', 'keywords', 'license', 'privacy_policies', 'compatibility',
              'user_config', '_meta', 'localization'}

    def setUp(self):
        with open(os.path.join(self.FOLDER, 'manifest.json'), encoding='utf-8') as f:
            self.text = f.read()
        self.manifest = json.loads(self.text)

    def library(self, expression):
        """What server.js, loaded without serving, gives for expression (of m)."""
        made = subprocess.run(
            [NODE, '-e', 'const m = require(process.argv[1]); process.stdout.write(JSON.stringify(%s))' % expression, SERVER],
            env=dict(os.environ, OXT_MCP_LIBRARY='1'), stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=60, check=True)
        return json.loads(made.stdout.decode('utf-8'))

    def test_the_fields_are_those_of_the_specification(self):
        self.assertEqual(self.manifest['manifest_version'], '0.3')
        self.assertLessEqual(set(self.manifest), self.FIELDS)
        home = self.manifest['repository']['url']
        self.assertTrue(home.startswith('https://github.com/'))
        self.assertTrue(self.manifest['documentation'].startswith(home + '/blob/main/'))
        # ... which is this folder's README
        self.assertTrue(self.manifest['documentation'].endswith('/ide/Extensions/org.openxtalk.plugin.mcpbridge/mcp/README.md'))
        self.assertTrue(os.path.isfile(os.path.join(self.FOLDER, 'README.md')))
        self.assertEqual(self.manifest['support'], home + '/issues')
        keywords = self.manifest['keywords']
        self.assertGreaterEqual(len(keywords), 4)
        self.assertEqual(len(set(keywords)), len(keywords))
        for keyword in keywords:
            self.assertRegex(keyword, r'^[a-z][a-z0-9-]*$')
        # The server.js of a newer OXT-Beyond serves in this one's place,
        # with the tools and prompts it has: there may be more than listed
        self.assertIs(self.manifest['tools_generated'], True)
        self.assertIs(self.manifest['prompts_generated'], True)
        # Nothing here reaches a service: no policy of one to name
        self.assertNotIn('privacy_policies', self.manifest)

    def test_the_lines_the_ide_changes_are_there_once(self):
        # mcbDesktopManifest and mcbWebDownloadExtension change these as text
        for line in ('"name": "oxt-beyond"', '"display_name": "OXT-Beyond"', '"args": ["${__dirname}/server.js"]'):
            self.assertEqual(self.text.count(line), 1, line)
        # The icon has a line of its own too, for the extension that is
        # made without the file
        self.assertEqual(self.text.count('\n  "icon": "icon.png",\n'), 1)
        self.assertEqual(self.text.count('"icon"'), 1)

    def test_the_icon_is_the_ides_own(self):
        with open(os.path.join(self.FOLDER, self.manifest['icon']), 'rb') as f:
            icon = f.read()
        self.assertEqual(icon[:8], b'\x89PNG\r\n\x1a\n')
        width, height = int.from_bytes(icon[16:20], 'big'), int.from_bytes(icon[20:24], 'big')
        self.assertEqual(width, height)
        self.assertGreaterEqual(width, 256)
        # A copy: when the icon is drawn again, it is copied again
        with open(os.path.join(REPO, 'Installer', 'oxt-beyond', 'branding', 'png', 'oxt-beyond-%d.png' % width), 'rb') as f:
            self.assertEqual(icon, f.read(), 'mcp/icon.png is no longer the icon in Installer/oxt-beyond/branding/png: copy it again')

    def test_the_tools_are_the_servers_in_its_order(self):
        tools = self.manifest['tools']
        self.assertEqual([t['name'] for t in tools], self.library('m.TOOLS.map((t) => t.name)'))
        for tool in tools:
            self.assertEqual(sorted(tool), ['description', 'name'])
            self.assertTrue(0 < len(tool['description']) < 160, tool['name'])

    def test_the_prompts_are_the_servers_word_for_word(self):
        served = self.library('m.PROMPTS.map((p) => Object.assign({ name: p.name, description: p.description }, '
                              'p.arguments ? { arguments: p.arguments.map((a) => a.name) } : {}, { text: p.text }))')
        self.assertEqual(self.manifest['prompts'], served)
        self.assertEqual(len(served), 5)
        for prompt in served:
            # Every place its text names is one of its arguments, and each has one
            named = re.findall(r'\$\{arguments\.([A-Za-z_]+)\}', prompt['text'])
            self.assertEqual(sorted(set(named)), sorted(prompt.get('arguments', [])), prompt['name'])

    def test_the_version_is_the_servers(self):
        self.assertEqual(self.library('m.SERVER_VERSION').split('+')[0], self.manifest['version'])

    def test_the_readme_names_the_tools_and_the_prompts(self):
        with open(os.path.join(self.FOLDER, 'README.md'), encoding='utf-8') as f:
            readme = f.read()
        for name in self.library('m.TOOLS.map((t) => t.name)') + self.library('m.PROMPTS.map((p) => p.name)'):
            self.assertIn('`%s`' % name, readme)

    def test_the_readme_says_what_leaves_the_computer(self):
        with open(os.path.join(self.FOLDER, 'README.md'), encoding='utf-8') as f:
            readme = f.read()
        self.assertIn('\n## Privacy\n', readme)
        privacy = readme.split('\n## Privacy\n', 1)[1].split('\n## ', 1)[0]
        for words in ('your own Claude app', 'Anthropic', 'no connection to the internet', '127.0.0.1', '47861',
                      '~/.oxt-beyond/mcp-bridge.json', 'token', 'only you can read', 'pending_result'):
            self.assertIn(words, ' '.join(privacy.split()))
        self.assertNotIn('!', privacy)
        self.assertNotIn('\u2014', readme)


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerUndoTest(McpBridgeServerBase):
    """undo_changes is never guessed. An undo cannot be done again, so a
    word the tool does not have is not read as entry, and with no entry
    such a call is not passed on to OXT-Beyond at all."""

    def echo(self):
        """A stand-in that answers each call with its tool and arguments."""
        self.start_oxt(lambda request: {'ok': True, 'isError': False,
                                        'text': json.dumps([request['tool'], request['arguments']], sort_keys=True)})
        self.start_server()
        self.initialize()

    def sent(self):
        """The arguments of the calls the stand-in got."""
        return [r['arguments'] for r in self.oxt.requests if r.get('method') == 'call']

    def refused(self, given):
        """Calls undo_changes with given, which is refused: its text."""
        result = self.call('undo_changes', given)
        self.assertTrue(result['isError'], given)
        self.assertEqual(len(result['content']), 1, given)
        return result['content'][0]['text']

    def test_undo_by_another_name_is_not_passed_on(self):
        self.echo()
        text = self.refused({'request': 3})
        self.assertTrue(text.startswith('Nothing was undone: undo_changes has no parameter "request".'), text)
        # ... and says what it takes, and how to undo the newest
        for words in ('It takes entry, the number of a change as list_changes gives it',
                      'with no entry it undoes the newest change still applied',
                      'this call was not passed on', 'Send it again with entry, or with no parameter'):
            self.assertIn(words, text)
        self.assertNotIn('Note:', text)
        # OXT-Beyond was not even connected to
        self.assertEqual(self.oxt.requests, [])
        # The server goes on as ever
        result = self.call('list_changes')
        self.assertEqual(json.loads(result['content'][0]['text']), ['list_changes', {}])
        self.assertEqual(self.sent(), [{}])

    def test_undo_takes_entry_or_nothing_as_before(self):
        self.echo()
        for given in ({}, {'entry': 3}, {'entry': None}, {'entry': '4'}):
            result = self.call('undo_changes', given)
            self.assertFalse(result['isError'], given)
            self.assertEqual(result['content'][0]['text'], json.dumps(['undo_changes', given], sort_keys=True), given)
        self.assertEqual(self.sent(), [{}, {'entry': 3}, {'entry': None}, {'entry': '4'}])

    def test_undo_with_entry_and_a_word_not_known_goes_on_with_the_note(self):
        # As for any other tool: the change is named, so nothing is guessed
        self.echo()
        for given in ({'entry': 3, 'request': 5}, {'entry': '3', 'stack': 'X'}, {'entry': 0, 'all': True}):
            result = self.call('undo_changes', given)
            self.assertFalse(result['isError'], given)
            text = result['content'][0]['text']
            self.assertEqual(json.loads(text.split('\n\n')[0]), ['undo_changes', given], given)
            word = [key for key in given if key != 'entry'][0]
            self.assertEqual(text.split('\n\n', 1)[1], 'Note: this server knows no parameter "%s" of undo_changes '
                             '(it takes entry). A parameter that is not known is not used.' % word, given)
        self.assertEqual(len(self.sent()), 3)

    def test_no_word_is_read_as_entry(self):
        # Until it was taken out, request was read as entry here: the number
        # of a call kept for pending_result undid that change and every
        # later one. No word is read so, whichever it is and whatever it holds
        self.echo()
        for given, words in (
                ({'request': 3}, ('"request"',)),
                ({'id': 3}, ('"id"',)),
                ({'change': 2}, ('"change"',)),
                ({'number': '1'}, ('"number"',)),
                ({'stack': 'Budget'}, ('"stack"',)),
                ({'Entry': 3}, ('"Entry"',)),
                ({'entries': [2, 3]}, ('"entries"',)),
                ({'request': None}, ('"request"',)),
                ({'request': 3, 'stack': 'X'}, ('has no parameter "request", nor "stack".',))):
            text = self.refused(given)
            self.assertTrue(text.startswith('Nothing was undone: undo_changes has no parameter '), given)
            for word in words:
                self.assertIn(word, text, given)
            self.assertIn('It takes entry', text, given)
        self.assertEqual(self.oxt.requests, [])

    def test_an_entry_that_names_no_change_is_no_entry(self):
        # What OXT-Beyond reads no number from (it takes the newest then) is
        # no entry beside a word not known
        self.echo()
        for entry in (None, '', [3], {'number': 3}):
            text = self.refused({'entry': entry, 'request': 3})
            self.assertIn('has no parameter "request"', text, entry)
        self.assertEqual(self.oxt.requests, [])
        # One that OXT-Beyond reads and refuses by itself goes on
        for entry in (' ', 'three', False):
            result = self.call('undo_changes', {'entry': entry, 'request': 3})
            self.assertFalse(result['isError'], entry)
        self.assertEqual(len(self.sent()), 3)

    def test_the_refusal_names_every_parameter_the_tool_has(self):
        # What it takes is read from the tool's schema: a parameter added
        # there later is said here too
        self.echo()
        tools = {t['name']: t for t in self.request('tools/list')['result']['tools']}
        text = self.refused({'which': 'the last one'})
        names = list(tools['undo_changes']['inputSchema']['properties'])
        self.assertIn('entry', names)
        for name in names:
            self.assertRegex(text, r'It takes [^.;]*\b%s\b' % re.escape(name))
        # A long word, or one with a quote in it, is said short and plain
        text = self.refused({'x' * 200 + '"\n': 1})
        self.assertIn('has no parameter "' + 'x' * 60 + '".', text)

    def test_undo_by_another_name_is_refused_without_the_ide_too(self):
        # Nothing is running: the answer is still how to call it rightly
        self.start_server()
        self.initialize()
        text = self.refused({'request': 3})
        self.assertTrue(text.startswith('Nothing was undone: undo_changes has no parameter "request".'), text)
        # ... and a call that names its change is told what is wrong there
        result = self.call('undo_changes', {'entry': 3})
        self.assertTrue(result['isError'])
        self.assertIn('OXT-Beyond is not running', result['content'][0]['text'])

    def test_web_undo_by_another_name_is_not_sent_to_the_page(self):
        port = free_port()
        self.start_server(args=['--web'], OXT_MCP_WEB_PORT=str(port), OXT_MCP_WEB_KEY=WEB_KEY, OXT_MCP_WEB_ONLY='1')
        self.initialize()
        tab = FakeTab(port, lambda request: {'ok': True, 'isError': False, 'text': 'undone'})
        self.addCleanup(tab.close)
        self.assertTrue(tab.accepted)
        text = self.refused({'request': 3})
        self.assertIn('Nothing was undone', text)
        self.assertEqual(tab.requests, [])
        self.assertEqual(self.call('undo_changes', {'entry': 3})['content'][0]['text'], 'undone')
        self.assertEqual([r.get('arguments') for r in tab.requests if r.get('method') == 'call'], [{'entry': 3}])

    def test_the_other_names_are_still_read_elsewhere(self):
        # Taking undo_changes out leaves the other tools' names as they were
        self.echo()
        result = self.call('read_script', {'target': 1005})
        self.assertEqual(json.loads(result['content'][0]['text']), ['read_script', {'id': 1005}])
        self.proc.stdin.write((json.dumps({'jsonrpc': '2.0', 'id': 'p', 'method': 'tools/call',
                                           'params': {'name': 'pending_result', 'arguments': {'entry': 99}}}) + '\n').encode('utf-8'))
        self.proc.stdin.flush()
        self.assertIn('There is no call 99 here', self.receive()['result']['content'][0]['text'])


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerHelloTest(McpBridgeWebLaterBase):
    """The server says which version it is when it says hello. The web
    IDE keeps it (mcbLinkServerVersion, tested by tests/lcs/mcpbridge), and
    its menu says when the page gives a newer server for download."""

    def assert_says_its_version(self, hello, version, token):
        self.assertEqual(hello['method'], 'hello')
        # What it tells Claude's app it is: the manifest's version and the
        # mark of its tools
        self.assertEqual(hello['server'], version)
        with open(os.path.join(PLUGIN, 'mcp', 'manifest.json'), encoding='utf-8') as f:
            self.assertEqual(hello['server'].split('+')[0], json.load(f)['version'])
        # Numbers first, which is what the web IDE's menu compares, and
        # nothing but what the bridge keeps of a version (mcbLinkNoteServer)
        self.assertRegex(hello['server'], r'^\d+\.\d+\.\d+\+[0-9a-f]{8}$')
        self.assertRegex(hello['server'], r'^[0-9A-Za-z.+-]{1,40}$')
        # The rest of a hello is as it was
        self.assertEqual(sorted(hello), ['id', 'method', 'server', 'token'])
        self.assertEqual(hello['token'], token)

    def test_the_hello_says_the_servers_version(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False, 'text': 'ran'})
        self.start_server()
        version = self.initialize()['result']['serverInfo']['version']
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran')
        self.assertEqual([r['method'] for r in self.oxt.requests], ['hello', 'call'])
        self.assert_says_its_version(self.oxt.requests[0], version, self.oxt.token)
        # A call says nothing of it
        self.assertNotIn('server', self.oxt.requests[1])

    def test_web_the_hello_says_the_servers_version_to_the_page(self):
        self.start_web(OXT_MCP_WEB_ONLY='1')
        version = self.initialize()['result']['serverInfo']['version']
        tab = self.page()
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'stacks')
        self.assertEqual([r['method'] for r in tab.requests], ['hello', 'call'])
        self.assert_says_its_version(tab.requests[0], version, None)
        self.assertNotIn('server', tab.requests[1])
        # A page that connects again is told again: it may have been
        # another server's until now
        tab.close()
        time.sleep(0.3)
        again = self.page()
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'stacks')
        self.assert_says_its_version(again.requests[0], version, None)

    def test_an_ide_that_reads_past_the_version_answers_as_before(self):
        # An OXT-Beyond from before knows nothing of "server": its hello's
        # answer is the one it gave, and the call goes on
        seen = []

        def handler(request):
            seen.append(request)
            return {'ok': True, 'isError': False, 'text': 'ran ' + request['tool']}
        self.start_oxt(handler, hello={'ok': True, 'protocol': 1, 'engine': '9.6.3', 'tools': matching_tools()})
        self.start_server()
        self.initialize()
        self.assertEqual(self.call('list_stacks')['content'][0]['text'], 'ran list_stacks')
        self.assertEqual(len(seen), 1)

    def test_the_hello_that_asks_whether_the_ide_is_back_says_it_too(self):
        # restart_ide says hello on a connection of its own, to the
        # OXT-Beyond that started again: the same hello
        def handler(request):
            def again():
                time.sleep(0.4)
                self.oxt.token = 'fedcba9876543210fedcba9876543210'
                with open(self.info, 'w') as f:
                    json.dump({'protocol': 1, 'port': self.oxt.port, 'token': self.oxt.token, 'engine': 'test'}, f)
            threading.Thread(target=again, daemon=True).start()
            return {'ok': True, 'isError': False, 'text': 'OXT-Beyond is quitting.'}
        self.start_oxt(handler)
        self.start_server(OXT_MCP_RESTART_WAIT_MS='15000')
        version = self.initialize()['result']['serverInfo']['version']
        self.assertIn('running again', self.call('restart_ide')['content'][0]['text'])
        hellos = [r for r in self.oxt.requests if r.get('method') == 'hello']
        self.assertEqual(len(hellos), 2)
        self.assertEqual([h['server'] for h in hellos], [version, version])
        self.assertEqual(hellos[1]['token'], 'fedcba9876543210fedcba9876543210')


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerDescriptionsTest(unittest.TestCase):
    """The tool list says what the tools do now (mcpbridge-tools.livecodescript
    and the build library it calls), and in no more characters than it had:
    all of it is sent to the model."""

    #: JSON.stringify(TOOLS) before the list was gone through. A tool or a
    #: fact added later may need more: raise it then, knowing what it costs.
    #: (The second number: open_stack and show_in_ide.)
    WAS = 30009 + 3100

    @classmethod
    def setUpClass(cls):
        made = subprocess.run(
            [NODE, '-e', 'process.stdout.write(JSON.stringify(require(process.argv[1]).TOOLS))', SERVER],
            env=dict(os.environ, OXT_MCP_LIBRARY='1'), stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=60, check=True)
        cls.listed = made.stdout.decode('utf-8')
        cls.tools = {t['name']: t for t in json.loads(cls.listed)}
        with open(os.path.join(PLUGIN, 'mcpbridge-tools.livecodescript'), encoding='utf-8') as f:
            cls.bridge = f.read()
        build = os.path.join(PLUGIN, '..', 'org.openxtalk.plugin.xtalkassistant', 'xtalkassistant-build.livecodescript')
        with open(build, encoding='utf-8') as f:
            cls.build = f.read()

    def said(self, name):
        return self.tools[name]['description']

    def test_the_list_is_shorter_than_it_was(self):
        self.assertLess(len(self.listed), self.WAS)

    def test_a_stack_is_named_or_its_file_as_list_stacks_says(self):
        takes = [name for name, tool in self.tools.items() if 'stack' in tool['inputSchema'].get('properties', {})]
        self.assertEqual(takes, ['read_stack', 'read_script', 'search_scripts', 'look_at_card', 'make_changes', 'edit_script',
                                 'run_code', 'save_stack', 'close_stack', 'set_script_from_file', 'wait_until', 'show_in_ide'])
        for name in takes:
            stack = self.tools[name]['inputSchema']['properties']['stack']['description']
            self.assertIn('list_stacks', stack, name)
            # (show_in_ide opens no file)
            if name not in ('close_stack', 'show_in_ide'):
                self.assertIn('by name or by file as list_stacks says', stack, name)
        # ... and list_stacks says it once: a name finds a stack in memory,
        # and a stack file not in memory is loaded only when the user says so
        listing = self.said('list_stacks')
        for words in ('stack parameter', 'finds a stack in memory only', 'stack file\'s path', 'not in memory is loaded only after',
                      'the user says yes', 'turned that asking off'):
            self.assertIn(words, listing)
        # (the question, and the one place every tool's stack goes through)
        self.assertIn('if mcbStackFileRefused(pTool, pArguments, tResult) then return tResult', self.bridge)
        self.assertIn('"Claude asks to open a stack file."', self.bridge)

    def test_search_scripts_reads_every_stack_in_memory(self):
        self.assertIn('all their stacks in memory when none is named', self.said('search_scripts'))
        self.assertNotIn('open stacks', self.said('search_scripts'))
        stack = self.tools['search_scripts']['inputSchema']['properties']['stack']['description']
        self.assertIn('in memory when none', stack)
        self.assertNotIn('open when none', stack)

    def test_run_code_says_of_undo_what_holds_for_a_run_anywhere(self):
        said = self.said('run_code')
        # Not that only a run on the stack can be undone, nor that a
        # sandbox run cannot: the result says which run can
        self.assertIn('The result gives a change number when undo_changes can take the run back.', said)
        self.assertIn('after a checkpoint', said)
        self.assertNotIn('keeps no checkpoint', said)
        self.assertNotIn('checkpoint undo_changes goes back to', said)
        self.assertIn('mcbHowToUndo(tRan["entry"]', self.bridge)

    def test_make_changes_names_what_a_field_and_a_widget_take(self):
        said = self.said('make_changes')
        names = re.search(r'^constant kTableProperties = "([^"]*)"', self.build, re.M).group(1).split(',')
        self.assertEqual(names, ['basicTableObject', 'cellEdit', 'cellFormat', 'maxColumnCount'])
        for name in names:
            self.assertIn(name, said)
        self.assertIn('table field', said)
        self.assertIn('a widget takes its own too', said)
        # The most a batch holds, as the build library has it
        most = re.search(r'^constant kMaxChanges = (\d+)', self.build, re.M).group(1)
        self.assertIn('A batch has %s changes at most.' % most, said)

    def test_undo_and_the_list_of_changes_say_what_they_answer(self):
        listing = self.said('list_changes')
        self.assertIn('cannot be undone because its stack was closed', listing)
        self.assertIn('(its stack was closed since, so it cannot be undone)', self.bridge)
        undo = self.said('undo_changes')
        for words in ('stays listed for later', 'a script it would replace is running', 'not open under its name',
                      'a change whose stack was closed cannot be undone', 'No other parameter is read as entry',
                      'no entry undoes nothing', 'a run goes back to its checkpoint'):
            self.assertIn(words, undo)
        self.assertNotIn('a run on the stack goes back', undo)
        self.assertIn('can be undone later', self.bridge)

    def test_close_stack_says_that_undo_goes_with_the_stack(self):
        said = self.said('close_stack')
        self.assertIn('what was changed in it can no longer be undone', said)
        # What is noticed of the user's in a stack Claude made: no more than
        # the cards and controls (what was typed in it is not)
        self.assertIn('with no card or control that the user added, closes at once', said)
        self.assertIn('(text they typed in it, or a script they changed, is not noticed)', said)
        self.assertNotIn('Name the stack', said)
        self.assertEqual(self.tools['close_stack']['inputSchema']['required'], ['stack'])
        self.assertIn('xtaBuildStackGone tName', self.bridge)

    def test_run_code_says_nothing_against_return(self):
        # A run on the stack gives the value that return gives (tested on
        # the engine: TestTheGuideSaysWhatRunsAndStackFilesDo)
        said = self.said('run_code')
        self.assertIn('what they returned', said)
        self.assertNotIn('gives nothing back', said)

    def test_what_the_guide_says_is_not_said_again(self):
        for name, words in (('search_scripts', 'rather than reading each object'), ('lookup_dictionary', 'rather than guess'),
                            ('make_changes', 'Read the stack first'), ('make_changes', 'Build a large stack'),
                            ('look_at_card', 'this shows the card'), ('run_code', 'Use it to try code')):
            self.assertNotIn(words, self.said(name), name)
        with open(os.path.join(PLUGIN, 'bridge-guide.md'), encoding='utf-8') as f:
            guide = ' '.join(f.read().split())
        for words in ('read them before you change them', 'Build a large one over several batches', '`lookup_dictionary`, or say so'):
            self.assertIn(words, guide)


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeWebStrayConnectionsTest(McpBridgeWebLaterBase):
    """Connections to the web IDE's port that are not the web IDE's: none
    of them may end the server, which serves Claude's calls meanwhile."""

    def upgrade(self, target, origin):
        """One request for a WebSocket, as written; the socket it went on."""
        sock = socket.create_connection(('127.0.0.1', self.port), timeout=5)
        sock.sendall(('GET %s HTTP/1.1\r\nHost: 127.0.0.1:%d\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n'
                      'Origin: %s\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n'
                      % (target, self.port, origin)).encode('utf-8'))
        return sock

    def test_web_a_request_target_that_is_no_url_is_refused(self):
        # What any page's new WebSocket('ws://127.0.0.1:47861//[') asks for:
        # until 0.4.0 the server ended on it ("Invalid URL"), before it had
        # looked at the page's origin
        self.start_web()
        for origin in ('https://example.com', 'http://localhost:8000'):
            sock = self.upgrade('//[', origin)
            try:
                self.assertIn(b'403', sock.recv(200))
            finally:
                sock.close()
        self.assertEqual(self.request('ping')['result'], {})
        # And the web IDE still connects
        self.assertTrue(self.page().server_ok)

    def test_web_a_connection_reset_while_refused_does_not_end_the_server(self):
        # A refused connection that is reset before its refusal is written:
        # nothing listened for that socket's error, which ended the server
        self.start_web()
        for index in range(300):
            if self.proc.poll() is not None:
                break
            try:
                sock = self.upgrade('/?n=' + 'ab' * 16, 'https://example.com')
            except OSError:
                break
            time.sleep((index % 6) * 0.0002)
            # Closed with a reset, not an orderly end
            sock.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack('ii', 1, 0))
            sock.close()
        self.assertEqual(self.request('ping')['result'], {})


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerNamesInOtherCaseTest(McpBridgeServerBase):
    """OXT-Beyond reads a parameter's name whatever the case of its letters
    (xtaJsonMember: Stack is stack), so such a name is used, and the note
    on parameters that are not known must not say that it is not."""

    def test_a_name_in_other_case_is_not_said_to_be_unknown(self):
        self.start_oxt(lambda request: {'ok': True, 'isError': False,
                                        'text': json.dumps([request['tool'], request['arguments']], sort_keys=True)})
        self.start_server()
        self.initialize()
        given = {'Stack': 'Mine', 'ID': 5}
        result = self.call('read_stack', given)
        # It goes on as it came, and nothing is said of it
        self.assertEqual(result['content'][0]['text'], json.dumps(['read_stack', given], sort_keys=True))
        # A name that is no parameter in any case is still said, alone
        result = self.call('read_stack', {'Stack': 'Mine', 'Foo': 1})
        note = result['content'][0]['text'].split('\n\n', 1)[1]
        self.assertTrue(note.startswith('Note: this server knows no parameter "Foo" of read_stack ('), note)
        self.assertNotIn('Stack', note)
        # pending_result is this server's own tool, which reads a name as
        # it is written: there the other case is not read, and is said
        result = self.call('pending_result', {'Request': 99})
        self.assertIn('No call is waiting', result['content'][0]['text'])
        self.assertIn('Note: this server knows no parameter "Request" of pending_result (the nearest is "request").',
                      result['content'][0]['text'])


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerUnreadAnswersTest(McpBridgeServerUnreadBase):
    """What the server does for a client that takes no answers."""

    def test_a_client_that_does_not_read_is_not_asked_for_more(self):
        # The client takes no answers (it is busy, or stuck) and goes on
        # asking: every answer was kept in memory until it read again. Now
        # nothing more is read from it while megabytes wait to be taken.
        self.big_pictures()
        read_on = self.start_unread()
        [picture] = self.ask_unread(('look_at_card', {}))
        self.wait_for_the_picture()
        later = [self.send('tools/call', {'name': 'list_stacks', 'arguments': {}}) for _ in range(3)]
        time.sleep(1.2)
        self.assertEqual(self.calls_got(), ['look_at_card'], 'no call is read while the picture waits to be taken')
        # The client reads again: everything asked is answered, in order
        read_on()
        self.assertIn('serverInfo', self.receive()['result'])
        reply = self.receive()
        self.assertEqual(reply['id'], picture)
        self.assertEqual(len(reply['result']['content'][1]['data']), 6 * 1024 * 1024)
        self.assertEqual([self.receive()['id'] for _ in later], later)
        self.assertEqual(self.calls_got(), ['look_at_card', 'list_stacks', 'list_stacks', 'list_stacks'])

    def test_a_client_that_does_not_read_is_read_again_after_a_while(self):
        # Never for good: a client stuck writing its requests while it reads
        # nothing would stay stuck. After OXT_MCP_OUTPUT_WAIT_MS it is read
        # again, as before 0.4.0
        self.needs_a_server_that_goes_on()
        self.big_pictures()
        read_on = self.start_unread(OXT_MCP_OUTPUT_WAIT_MS='600')
        self.ask_unread(('look_at_card', {}))
        self.wait_for_the_picture()
        self.send('tools/call', {'name': 'list_stacks', 'arguments': {}})
        self.assertTrue(self.wait_for(lambda: self.calls_got() == ['look_at_card', 'list_stacks'], 30))
        read_on()
        self.assertIn('serverInfo', self.receive()['result'])

    def test_calls_sent_at_once_wait_for_the_client_to_take_the_answers(self):
        # Six calls for a picture are sent at once, and no answer is taken.
        # All six were read before the first answer was there, so that
        # holding standard input did not hold them: each was sent to
        # OXT-Beyond and its picture kept in memory with the rest. Now the
        # next is not sent while megabytes of answers wait.
        self.big_pictures()
        read_on = self.start_unread()
        ids = self.ask_unread(*[('look_at_card', {})] * 6)
        self.wait_for_the_picture()
        time.sleep(1)
        self.assertLessEqual(len(self.calls_got()), 2, 'the rest wait for the client to take the first')
        # The client reads again: every call is made and answered, in order
        read_on()
        self.assertIn('serverInfo', self.receive()['result'])
        for sent in ids:
            reply = self.receive()
            self.assertEqual(reply['id'], sent)
            self.assertEqual(len(reply['result']['content'][1]['data']), 6 * 1024 * 1024)
        self.assertEqual(self.calls_got(), ['look_at_card'] * 6)

    def test_a_call_that_waited_too_long_for_the_client_says_so(self):
        # A call that waits its turn longer than OXT_MCP_BUSY_WAIT_MS is
        # refused and not sent later. Here it is the client that holds it
        # up, and the refusal says that, not that OXT-Beyond is busy
        self.big_pictures()
        # (the picture must come sooner than that, on a slow computer too)
        read_on = self.start_unread(OXT_MCP_BUSY_WAIT_MS='6000')
        ids = self.ask_unread(*[('look_at_card', {})] * 5)
        self.wait_for_the_picture()
        time.sleep(6.5)
        made = len(self.calls_got())
        self.assertLessEqual(made, 2)
        read_on()
        self.assertIn('serverInfo', self.receive()['result'])
        replies = [self.receive() for _ in ids]
        self.assertEqual(sorted(reply['id'] for reply in replies), ids)
        refused = [reply['result'] for reply in replies if reply['result'].get('isError')]
        self.assertEqual(len(refused), len(ids) - made)
        for result in refused:
            self.assertEqual(result['content'][0]['text'], 'Not sent to OXT-Beyond, and nothing was done: your app has not yet '
                             'taken the answers to earlier calls. Send this call again.')
        time.sleep(0.3)
        self.assertEqual(len(self.calls_got()), made, 'a call that was refused is not sent later')


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerCancelWhileHeldTest(McpBridgeServerUnreadBase):
    """A call the client cancels while the server reads nothing from it
    (the client takes no answers: writeMessage in server.js)."""

    def test_a_call_cancelled_while_no_answers_are_taken_is_not_sent(self):
        # The client takes no answers, so its next call waits here, not yet
        # sent, and nothing more is read from it. The user presses stop and
        # the client cancels that call, then reads again. Until 0.4.0's
        # hold was made to read first, the call went to OXT-Beyond the
        # moment the answers were taken, before the cancellation was read:
        # a run the user had stopped was asked for, or ran, all the same.
        self.big_pictures()
        read_on = self.start_unread()
        self.ask_unread(('look_at_card', {}), ('look_at_card', {}), ('run_code', {'code': 'put 1'}))
        self.wait_for_the_picture()
        time.sleep(1)
        self.assertNotIn('run_code', self.calls_got(), 'the run waits while the pictures are not taken')
        self.send('notifications/cancelled', {'requestId': 12, 'reason': 'the user pressed stop'}, notify=True)
        time.sleep(0.3)
        read_on()
        self.assertIn('serverInfo', self.receive()['result'])
        self.assertEqual([self.receive()['id'] for _ in range(2)], [10, 11])
        # The cancelled run is neither sent nor answered: the next answer
        # is that of the call after it
        after = self.send('tools/call', {'name': 'list_stacks', 'arguments': {}})
        self.assertEqual(self.receive()['id'], after)
        self.assertEqual(self.calls_got(), ['look_at_card', 'look_at_card', 'list_stacks'])

    def test_nothing_is_read_from_a_client_that_takes_no_answers(self):
        # That standard input itself is left unread. The calls are held
        # back besides (outputTaken), so the tests that count the calls
        # OXT-Beyond got pass with standard input read all the while, and
        # none of them holds this: what the client writes stays in its
        # pipe, and a client that writes more than the pipe holds waits.
        self.big_pictures()
        read_on = self.start_unread()
        self.ask_unread(('look_at_card', {}))
        self.wait_for_the_picture()
        # 2 MB of pings: far more than a pipe and the server's own buffer hold
        written = self.write_aside(*[{'jsonrpc': '2.0', 'id': 'p', 'method': 'ping'}] * 50000)
        self.assertFalse(written.wait(1.5), 'the server read on while megabytes of answers waited to be taken')
        # The client reads again, and so does the server
        read_on()
        self.assertTrue(written.wait(60))
        self.assertIn('serverInfo', self.receive()['result'])


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeWebRelayCutOffTest(McpBridgeWebLaterBase):
    """The server that holds the port ends while its answer to a call
    passed on to it is on its way."""

    def holder(self):
        """A stand-in for the server that holds the port: it proves to a
        hello that it holds the key, and its answer to each call relayed
        ends after its head and the beginning of its body, as that of a
        server that ends while it sends one does. The calls it was sent."""
        listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        listener.bind(('127.0.0.1', self.port))
        listener.listen(8)
        self.addCleanup(listener.close)
        calls = []

        def serve():
            while True:
                try:
                    conn, _ = listener.accept()
                except OSError:
                    return
                with conn:
                    data = b''
                    while b'\r\n\r\n' not in data:
                        chunk = conn.recv(65536)
                        if not chunk:
                            break
                        data += chunk
                    line = data.split(b'\r\n', 1)[0].decode('utf-8', 'replace')
                    if line.startswith('GET /relay-hello?n='):
                        nonce = line.split('n=', 1)[1].split(' ')[0]
                        body = json.dumps({'proof': hmac.new(WEB_KEY.encode('utf-8'), ('relay-hello\n' + nonce).encode('utf-8'),
                                                             hashlib.sha256).hexdigest()}).encode('utf-8')
                        conn.sendall(b'HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nConnection: close\r\n'
                                     b'Content-Length: ' + str(len(body)).encode('ascii') + b'\r\n\r\n' + body)
                    elif line.startswith('POST /relay '):
                        calls.append(line)
                        conn.sendall(b'HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 5000\r\n\r\n'
                                     b'{"response":"')
                        time.sleep(0.2)
        threading.Thread(target=serve, daemon=True).start()
        return calls

    def test_web_a_relayed_answer_cut_off_half_way_does_not_hold_the_calls_up(self):
        # Such an answer has no end, and nothing else ended the wait for
        # it: the call was never answered, and every call after it was
        # refused as busy for as long as the server ran
        calls = self.holder()
        self.start_web(OXT_MCP_WEB_WATCH_MS='0')
        result = self.call('look_at_card')
        self.assertTrue(result['isError'], result)
        self.assertIn('ended or stopped answering before it gave the answer', result['content'][0]['text'])
        self.assertIn('may or may not have been done', result['content'][0]['text'])
        self.assertEqual(len(calls), 1)
        # The next call has its turn at once
        result = self.call('list_stacks')
        self.assertTrue(result['isError'], result)
        self.assertNotIn('still busy', result['content'][0]['text'])


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeWebTwoIdesTest(McpBridgeWebLaterBase):
    """The second server Claude's desktop app starts for the web IDE, with
    a call at each of the two IDEs at once."""

    def test_web_a_call_is_asked_about_at_the_ide_that_has_it(self):
        # The desktop IDE has a run that waits for the user's answer. A
        # page then connects and the next call goes to the web IDE. What
        # the run waits for is still the desktop IDE's to say: asked of
        # the IDE used last, pending_result had no word of the question.
        asking = 'OXT-Beyond is waiting for the user to answer its question "Claude asks to run code."'
        release = threading.Event()
        self.addCleanup(release.set)

        def desktop(request):
            if request['tool'] == 'run_code':
                release.wait(20)
            return {'ok': True, 'isError': False, 'text': 'the desktop IDE ran it'}
        self.start_oxt(desktop, status=asking, asking=True)
        self.start_web()
        first = self.proc
        self.addCleanup(stop, first)
        time.sleep(0.3)
        # The second server finds the port taken, and no page there yet
        self.start_web(OXT_MCP_ANSWER_WAIT_MS='300')
        result = self.call('run_code', {'code': 'put 1'})
        self.assertIn('pending_result with request 1', result['content'][0]['text'])
        self.assertIn('Claude asks to run code.', result['content'][0]['text'])
        self.page('stacks of the web IDE')
        self.assertIn('stacks of the web IDE', self.call('list_stacks')['content'][0]['text'])
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['run_code'])
        result = self.call('pending_result', {'request': 1, 'wait_seconds': 0})
        self.assertFalse(release.is_set())
        self.assertIn('is not done yet', result['content'][0]['text'])
        self.assertIn('waiting for the user', result['content'][0]['text'])
        release.set()
        result = self.call('pending_result', {'request': 1, 'wait_seconds': 10})
        self.assertIn('Call 1 (run_code) is done', result['content'][0]['text'])
        self.assertIn('the desktop IDE ran it', result['content'][0]['text'])


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerNamesThatFitTest(McpBridgeServerBase):
    """Another name for a parameter (target or object for id, and so on) is
    read as that parameter only where its value can be one. Until 0.4.0 a
    name the tool does not have was dropped: run_code with object "this
    card" ran on the current card, and read_stack with target "this card"
    read the stack. Read as the proper name, such a value made OXT-Beyond
    refuse a call it had carried out before."""

    def echo(self):
        McpBridgeServerToolsTest.echo(self)

    def told(self, result):
        return McpBridgeServerToolsTest.told(self, result)

    def note(self, result):
        """The note at the end of a result's text, or ''."""
        return result['content'][0]['text'].partition('\n\n')[2]

    def test_a_value_that_is_no_id_goes_on_as_it_came(self):
        self.echo()
        for tool, given, nearest in (
                # The two calls that worked before
                ('run_code', {'code': 'put the name of me', 'where': 'stack', 'object': 'this card'}, {'object': 'target'}),
                ('read_stack', {'target': 'this card'}, {'target': 'id'}),
                # 0 is no id (the engine takes card id 0 to be the current
                # card), nor is a number below it or one with a fraction
                ('run_code', {'code': 'put 1', 'where': 'stack', 'id': 0}, {'id': 'target'}),
                ('run_code', {'code': 'put 1', 'where': 'stack', 'id': 'card 1'}, {'id': 'target'}),
                ('run_code', {'code': 'put 1', 'object': 'button 1'}, {'object': 'target'}),
                ('run_code', {'code': 'put 1', 'where': 'stack', 'id': False}, {'id': 'target'}),
                ('read_stack', {'stack': 'S', 'object': '0'}, {'object': 'id'}),
                ('read_script', {'stack': 'S', 'target': 'card'}, {'target': 'id'}),
                ('read_script', {'stack': 'S', 'object': 'button "Go"'}, {'object': 'id'}),
                ('read_script', {'stack': 'S', 'target': 0}, {'target': 'id'}),
                ('read_script', {'stack': 'S', 'target': -5}, {'target': 'id'}),
                ('read_script', {'stack': 'S', 'target': 5.5}, {'target': 'id'}),
                ('read_script', {'stack': 'S', 'target': '5.0'}, {'target': 'id'}),
                ('read_script', {'stack': 'S', 'target': '0x10'}, {'target': 'id'}),
                ('read_script', {'stack': 'S', 'target': ''}, {'target': 'id'}),
                ('read_script', {'stack': 'S', 'target': True}, {'target': 'id'}),
                ('read_script', {'stack': 'S', 'target': [5]}, {'target': 'id'}),
                ('read_script', {'stack': 'S', 'target': {'id': 5}}, {'target': 'id'}),
                # The engine's ids end at 4294967295: it reads a number past
                # that as another (4294967296 as 0)
                ('read_script', {'stack': 'S', 'target': 4294967296}, {'target': 'id'}),
                ('read_script', {'stack': 'S', 'object': '4294967296'}, {'object': 'id'}),
                ('look_at_card', {'stack': 'S', 'object': 'card 2'}, {'object': 'id'}),
                ('wait_until', {'stack': 'S', 'object': 'field "Report"', 'contains': 'done'}, {'object': 'id'}),
                # Each name is looked at by itself
                ('read_script', {'target': 'this card', 'object': 'btn', 'handlers': 'mouseUp'}, {'target': 'id', 'object': 'id'})):
            result = self.call(tool, given)
            sent = dict(given)
            if 'handlers' in sent:
                sent['handler'] = sent.pop('handlers')
            self.assertEqual(self.told(result), [tool, sent], given)
            note = self.note(result)
            self.assertTrue(note.startswith('Note: this server knows no parameter '), (given, note))
            self.assertTrue(note.endswith('A parameter that is not known is not used.'), (given, note))
            for name, proper in nearest.items():
                self.assertIn('"%s"' % name, note, given)
                self.assertIn('(the nearest is "%s")' % proper, note, given)

    def test_no_script_is_written_where_the_object_is_no_id(self):
        # Without the name that is no id, the call would change the script
        # of the stack itself: a button's handler put into its stack. It is
        # not passed on, and the answer says what to give
        self.echo()
        code = {'handler': 'mouseUp', 'code': 'on mouseUp\nend mouseUp'}
        for tool, given, name in (
                ('edit_script', dict(code, stack='S', target='the card'), 'target'),
                ('edit_script', dict(code, object='button "Go"'), 'object'),
                ('edit_script', dict(code, target='this card'), 'target'),
                # 0 is the current card to the engine, and no object's id
                ('edit_script', dict(code, target=0), 'target'),
                ('edit_script', dict(code, target=-5), 'target'),
                ('edit_script', dict(code, target=5.5), 'target'),
                ('edit_script', dict(code, target=4294967296), 'target'),
                ('edit_script', dict(code, target=[5]), 'target'),
                ('edit_script', dict(code, target={'id': 5}), 'target'),
                ('edit_script', dict(code, target=False), 'target'),
                ('edit_script', {'target': 'card 1', 'from_line': 1, 'to_line': 2, 'old_text': 'a\nb', 'delete': True}, 'target'),
                # An id with nothing in it is none, as OXT-Beyond has it
                ('edit_script', dict(code, id='', target='the card'), 'target'),
                ('edit_script', dict(code, id=None, object='the card'), 'object'),
                # OXT-Beyond reads a name whatever the case of its letters
                ('edit_script', dict(code, Target='the card'), 'Target'),
                ('set_script_from_file', {'file': '/tmp/a', 'target': 'card 1'}, 'target'),
                ('set_script_from_file', {'file': '/tmp/a', 'object': 0}, 'object')):
            result = self.call(tool, given)
            text = result['content'][0]['text']
            self.assertTrue(result['isError'], given)
            self.assertTrue(text.startswith('Nothing was changed: %s takes a card or a control by its id' % tool), (given, text))
            self.assertIn('the "%s" of this call is not one that it can use' % name, text, given)
            self.assertIn('not passed on to OXT-Beyond', text, given)
        self.assertEqual([r for r in self.oxt.requests if r['method'] == 'call'], [])

    def test_a_script_is_written_where_the_call_says_which(self):
        # What the refusal above leaves alone: an id beside the other name,
        # another name for nothing, and the stack's own script
        self.echo()
        code = {'handler': 'mouseUp', 'code': 'on mouseUp\nend mouseUp'}
        for given, sent, noted in (
                (dict(code, id=5, target='the card'), dict(code, id=5, target='the card'), True),
                (dict(code, Id=5, target='the card'), dict(code, Id=5, target='the card'), True),
                (dict(code, target=''), dict(code, target=''), True),
                (dict(code, target=None), dict(code, target=None), True),
                (dict(code, target='stack'), code, False),
                # An empty id is none, so the other name is read
                (dict(code, id='', target=5), dict(code, id=5), False),
                (dict(code), code, False)):
            result = self.call('edit_script', given)
            self.assertFalse(result['isError'], given)
            self.assertEqual(self.told(result), ['edit_script', sent], given)
            self.assertEqual(bool(self.note(result)), noted, given)

    def test_an_id_by_another_name_is_read_as_the_id(self):
        # What the other names are for: edit_script with target 5 changed
        # the stack's own script until 0.4.0
        self.echo()
        for tool, given, sent in (
                ('edit_script', {'target': 5, 'handler': 'mouseUp', 'code': 'on mouseUp\nend mouseUp'},
                 {'id': 5, 'handler': 'mouseUp', 'code': 'on mouseUp\nend mouseUp'}),
                # As digits too, which OXT-Beyond reads as the number
                ('edit_script', {'object': '5', 'handler': 'a', 'delete': True}, {'id': '5', 'handler': 'a', 'delete': True}),
                ('read_script', {'target': ' 1005 '}, {'id': ' 1005 '}),
                ('read_stack', {'target': 1}, {'id': 1}),
                ('read_stack', {'object': '007'}, {'id': '007'}),
                ('look_at_card', {'object': 4294967295}, {'id': 4294967295}),
                ('wait_until', {'target': '12\n', 'exists': True}, {'id': '12\n', 'exists': True}),
                ('set_script_from_file', {'file': '/tmp/a', 'target': 1005.0}, {'file': '/tmp/a', 'id': 1005}),
                ('run_code', {'code': 'put 1', 'where': 'stack', 'object': '1005'}, {'code': 'put 1', 'where': 'stack', 'target': '1005'}),
                ('run_code', {'code': 'put 1', 'where': 'stack', 'id': 1005}, {'code': 'put 1', 'where': 'stack', 'target': 1005}),
                # The word stack is the stack itself, as before
                ('edit_script', {'target': 'Stack', 'handler': 'a', 'delete': True}, {'handler': 'a', 'delete': True}),
                ('wait_until', {'object': ' stack ', 'exists': True}, {'exists': True})):
            result = self.call(tool, given)
            self.assertEqual(self.told(result), [tool, sent], given)
            self.assertEqual(self.note(result), '', given)

    def test_entry_is_read_as_request_only_when_it_is_a_calls_number(self):
        # pending_result: entry (undo_changes' word) for request. What is
        # no number of a call was dropped, and the oldest result given
        self.start_server()
        self.initialize()
        for value in (0, -1, 1.5, 'the last one', '', True, [3]):
            result = self.call('pending_result', {'entry': value, 'wait_seconds': 0})
            self.assertFalse(result['isError'], value)
            self.assertIn('No call is waiting', result['content'][0]['text'], value)
            self.assertIn('Note: this server knows no parameter "entry" of pending_result (the nearest is "request").',
                          result['content'][0]['text'], value)
        result = self.call('pending_result', {'entry': 7})
        self.assertTrue(result['isError'])
        self.assertIn('There is no call 7 here', result['content'][0]['text'])
        self.assertNotIn('Note:', result['content'][0]['text'])

    def test_another_name_in_a_change_is_read_as_object_only_when_it_can_be_one(self):
        # A set or a delete with no object is refused by OXT-Beyond ("give
        # the object"), and so it was with id or target in its place. Read
        # as the object, 0 would be the current card: the engine takes
        # card id 0 to be that card
        self.echo()
        kept = [{'action': 'delete', 'id': 0},
                {'action': 'delete', 'target': '0'},
                {'action': 'set', 'id': 4294967296, 'script': ''},
                {'action': 'set', 'target': '0x0', 'script': ''},
                {'action': 'set', 'target': '-0', 'script': ''},
                {'action': 'set', 'target': ' inf ', 'script': ''},
                {'action': 'set', 'target': 'Infinity', 'script': ''},
                {'action': 'set', 'id': '', 'script': ''},
                {'action': 'set', 'id': True, 'script': ''},
                {'action': 'set', 'id': [1005], 'script': ''},
                {'action': 'set', 'id': {'id': 1005}, 'script': ''},
                {'action': 'set', 'id': 5.5, 'script': ''}]
        self.assertEqual(self.told(self.call('make_changes', {'changes': kept})), ['make_changes', {'changes': kept}])
        read = [({'action': 'set', 'id': 1005, 'script': ''}, 1005),
                ({'action': 'set', 'target': ' 1005 ', 'script': ''}, ' 1005 '),
                ({'action': 'delete', 'id': '1005'}, '1005'),
                ({'action': 'set', 'target': 'stack', 'script': ''}, 'stack'),
                ({'action': 'set', 'id': ' Stack ', 'script': ''}, ' Stack ')]
        for change, value in read:
            sent = {key: change[key] for key in change if key not in ('id', 'target')}
            sent['object'] = value
            self.assertEqual(self.told(self.call('make_changes', {'changes': [change]})), ['make_changes', {'changes': [sent]}], change)

    def test_a_word_in_a_change_is_read_as_object_when_the_batch_made_a_ref_of_it(self):
        # Besides an id and the word stack, OXT-Beyond takes one word for
        # an object: the ref of one that a change before it in the batch
        # makes, in any case. A name ("Go", "this card") is refused there
        # as object, and is told what an object is when it is left alone
        self.echo()
        changes = [{'action': 'set', 'target': 'okButton', 'script': ''},
                   {'action': 'Create', 'kind': 'button', 'name': 'Go', 'ref': 'okButton'},
                   {'action': 'create', 'kind': 'field', 'ref': ' _b1 '},
                   # (a word the engine reads as a number is a ref all the same)
                   {'action': 'create', 'kind': 'field', 'ref': 'inf'},
                   {'action': 'create', 'kind': 'field', 'ref': ''},
                   {'action': 'create', 'kind': 'field', 'ref': None},
                   {'action': 'set', 'target': 'okButton', 'script': ''},
                   {'action': 'set', 'id': ' OKBUTTON ', 'script': ''},
                   {'action': 'delete', 'id': '_B1'},
                   {'action': 'delete', 'target': 'inf'},
                   # No ref: names, and nothing at all
                   {'action': 'set', 'target': 'Go', 'script': ''},
                   {'action': 'set', 'target': 'button "Go"', 'script': ''},
                   {'action': 'delete', 'id': 'this card'},
                   {'action': 'delete', 'target': ''},
                   # What only a create reads makes no ref in another change
                   {'action': 'set', 'object': 5, 'ref': 'other', 'script': ''},
                   {'action': 'delete', 'target': 'other'}]
        sent = [dict(change) for change in changes]
        for index, name in ((6, 'target'), (7, 'id'), (8, 'id'), (9, 'target')):
            sent[index]['object'] = sent[index].pop(name)
        self.assertEqual(self.told(self.call('make_changes', {'changes': changes})), ['make_changes', {'changes': sent}])

    def test_handlers_is_read_as_handler_only_where_it_names_one(self):
        # read_script and edit_script take one handler's name, as handler.
        # "all" or a number is no name: read as one, the script "has no
        # handler named all", where the whole script was read before
        self.echo()
        for value in ('mouseUp', ' mouseUp ', '_go', 'go2', '\u00e9t\u00e9', 'allDone', 'trueName'):
            for tool, given in (('read_script', {'id': 5}), ('edit_script', {'id': 5, 'code': 'on a\nend a'}),
                                # An empty text, null or 0 gives no lines
                                ('edit_script', {'id': 5, 'code': 'on a\nend a', 'from_line': '', 'to_line': None}),
                                ('edit_script', {'id': 5, 'code': 'on a\nend a', 'from_line': 0, 'to_line': 0, 'old_text': ''})):
                result = self.call(tool, dict(given, handlers=value))
                self.assertEqual(self.told(result), [tool, dict(given, handler=value)], value)
                self.assertEqual(self.note(result), '', value)
        for value in ('all', ' ALL ', 'every', 'any', 'none', 'true', 'False', '*', '-', '5', '2go', '', 'mouseUp()', 'on mouseUp', 'this card',
                      'mouseUp, mouseDown', True, False, 5, 0, ['mouseUp'], {'name': 'mouseUp'}):
            for tool in ('read_script', 'edit_script'):
                given = {'id': 5, 'handlers': value}
                result = self.call(tool, given)
                self.assertEqual(self.told(result), [tool, given], value)
                self.assertIn('Note: this server knows no parameter "handlers" of ' + tool + ' (the nearest is "handler").', self.note(result), value)

    def test_handlers_beside_lines_is_not_read_as_handler(self):
        # A call that gives lines says by them which part of the script it
        # is about, and handlers was dropped from it. Read as handler, it
        # wins over the lines in OXT-Beyond: an edit of two lines was
        # refused (code is not the whole handler), and with delete the
        # handler itself was deleted, not the lines
        self.echo()
        lines = {'from_line': 2, 'to_line': 3, 'old_text': '  put 1\n  put 2'}
        for tool, given in (('edit_script', dict(lines, id=5, handlers='mouseUp', delete=True)),
                            ('edit_script', dict(lines, id=5, handlers='mouseUp', code='  put 3')),
                            ('edit_script', {'handlers': 'mouseUp', 'from_line': '2', 'delete': True}),
                            ('edit_script', {'handlers': 'mouseUp', 'to_line': 3, 'delete': True}),
                            ('read_script', {'handlers': 'mouseUp', 'from_line': 10}),
                            ('read_script', {'handlers': 'mouseUp', 'from_line': 1, 'to_line': 20})):
            result = self.call(tool, given)
            self.assertEqual(self.told(result), [tool, given], given)
            self.assertIn('Note: this server knows no parameter "handlers" of ' + tool + ' (the nearest is "handler").', self.note(result), given)

    def test_handler_is_read_as_handlers_only_where_that_can_run(self):
        # run_code's handlers is the text of whole handlers, for a run in
        # the sandbox. On the user's stack OXT-Beyond refuses it, and part
        # of a handler does not compile: such a call ran before, the word
        # dropped
        self.echo()
        text = 'on twice pX\n  put pX * 2\nend twice'
        for value in (text, text.replace('\n', '\r\n'), text.replace('\n', '\r'), '-- helpers\n\nlocal sX\n' + text,
                      '  Private Function f(pX)\n    return pX\n  END F -- done', 'on a\nend a\non b\nend b'):
            for given in ({'code': 'twice 4'}, {'code': 'twice 4', 'where': 'Sandbox'}, {'code': 'twice 4', 'where': None}):
                result = self.call('run_code', dict(given, handler=value))
                self.assertEqual(self.told(result), ['run_code', dict(given, handlers=value)], value)
                self.assertEqual(self.note(result), '', value)
        kept = [{'code': 'twice 4', 'where': where, 'handler': text} for where in ('stack', ' Stack ')]
        kept += [{'code': 'put 1', 'handler': value} for value in
                 ('twice', 'on twice', 'before the run', 'on twice pX\n  put pX', 'on twice\nend once', 'end twice\non twice', '', '5', 5, True, [text])]
        for given in kept:
            result = self.call('run_code', given)
            self.assertEqual(self.told(result), ['run_code', given])
            self.assertIn('Note: this server knows no parameter "handler" of run_code (the nearest is "handlers").', self.note(result), given)


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerSmallFaultsTest(McpBridgeServerBase):
    """A request that names no method, and pending_result given its
    numbers as digits."""

    def raw(self, text):
        McpBridgeServerFaultsTest.raw(self, text)

    def test_a_request_that_names_no_method_is_no_request(self):
        # JSON-RPC: -32600, Invalid Request. Until 0.4.0 it was answered
        # -32601, "Method not found: undefined"
        self.start_server()
        self.initialize()
        for line, sent in (('{"jsonrpc":"2.0","id":97}', 97),
                           ('{"jsonrpc":"2.0","id":"a","params":{}}', 'a'),
                           # A method is a name: a number or a list is none
                           ('{"jsonrpc":"2.0","id":98,"method":5}', 98),
                           ('{"jsonrpc":"2.0","id":99,"method":["ping"]}', 99),
                           ('{"jsonrpc":"2.0","id":100,"method":null}', 100)):
            self.raw(line)
            self.assertEqual(self.receive(), {'jsonrpc': '2.0', 'id': sent,
                                              'error': {'code': -32600, 'message': 'Invalid request: it names no method'}}, line)
        # A method this server does not have is still not found
        reply = self.request('resources/list')
        self.assertEqual((reply['error']['code'], reply['error']['message']), (-32601, 'Method not found: resources/list'))
        # And what has no id is answered nothing, as before
        self.raw('{"jsonrpc":"2.0"}')
        self.raw('{"jsonrpc":"2.0","method":7}')
        self.assertEqual(self.request('ping')['result'], {})

    def test_a_request_that_names_no_method_in_a_batch(self):
        self.start_server()
        self.initialize('2025-03-26')
        self.raw(json.dumps([{'jsonrpc': '2.0', 'id': 'a', 'method': 'ping'}, {'jsonrpc': '2.0', 'id': 'b'},
                             {'jsonrpc': '2.0', 'id': 'c', 'method': 'nothing/here'}]))
        by_id = {answer['id']: answer for answer in self.receive()}
        self.assertEqual(by_id['a']['result'], {})
        self.assertEqual(by_id['b']['error']['code'], -32600)
        self.assertEqual(by_id['c']['error']['code'], -32601)

    def two_results(self, **settings):
        """Two runs answered before they were done, calls 1 and 2, each
        waiting for its own event (the events are returned) and then
        giving 'ran one' or 'ran two'."""
        events = {'one': threading.Event(), 'two': threading.Event()}
        for event in events.values():
            self.addCleanup(event.set)

        def handler(request):
            code = request['arguments'].get('code')
            events[code].wait(20)
            return {'ok': True, 'isError': False, 'text': 'ran ' + code}
        self.start_oxt(handler, status='OXT-Beyond is carrying out run_code (for 0 seconds).', asking=False)
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='200', **settings)
        self.initialize()
        self.assertIn('pending_result with request 1 ', self.call('run_code', {'code': 'one'})['content'][0]['text'])
        events['one'].set()
        self.assertIn('pending_result with request 2 ', self.call('run_code', {'code': 'two'})['content'][0]['text'])
        return events

    def test_pending_result_reads_a_request_written_as_digits(self):
        # "2" was read as no number, and the oldest result given: call 1's,
        # for a model that asked for call 2's
        events = self.two_results()
        events['two'].set()
        result = self.call('pending_result', {'request': '2', 'wait_seconds': 10})
        self.assertIn('Call 2 (run_code) is done', result['content'][0]['text'])
        self.assertIn('ran two', result['content'][0]['text'])
        # ... and by the other name for it
        result = self.call('pending_result', {'entry': ' 1 ', 'wait_seconds': 10})
        self.assertIn('Call 1 (run_code) is done', result['content'][0]['text'])
        self.assertIn('ran one', result['content'][0]['text'])
        self.assertNotIn('Note:', result['content'][0]['text'])
        # A number of no call is said, as one written as a number is
        result = self.call('pending_result', {'request': '2'})
        self.assertTrue(result['isError'])
        self.assertIn('There is no call 2 here', result['content'][0]['text'])
        # What is no whole number is none, as before: the oldest
        for value in ('two', '1.5', '-1', '', True, 2.5):
            result = self.call('pending_result', {'request': value})
            self.assertIn('No call is waiting', result['content'][0]['text'], value)

    def test_pending_result_reads_wait_seconds_written_as_digits(self):
        # "0" was read as no number, and the call waited for half a minute
        self.two_results()
        started = time.time()
        result = self.call('pending_result', {'request': 2, 'wait_seconds': '0'})
        self.assertLess(time.time() - started, 15)
        self.assertIn('Call 2 (run_code) is not done yet', result['content'][0]['text'])


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeWebPageOnAnOlderNodeTest(unittest.TestCase):
    """The three tests that run the web IDE's page script under Node.js
    need a WebSocket built into it, which Node.js has from 22 on. The
    server itself runs on Node.js 16, and under one that old those tests
    ended in errors (the page script's output was no JSON) where they have
    nothing to say: they skip themselves, and say why."""

    #: Node.js 22 and later, started so, has no WebSocket: as one before 22
    WITHOUT = '--no-experimental-websocket'

    def outcome(self, name):
        """What came of the test name of McpBridgeWebServerTest, run here."""
        result = unittest.TestResult()
        McpBridgeWebServerTest(name).run(result)
        self.assertEqual([text for _, text in result.errors + result.failures], [], name)
        return [reason for _, reason in result.skipped]

    def test_the_page_tests_skip_themselves_where_node_has_no_websocket(self):
        env = {}
        if node_has_websocket():
            started = subprocess.run([NODE, self.WITHOUT, '-e', '0'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60)
            if started.returncode != 0:
                self.skipTest('this Node.js cannot be started without its WebSocket')
            env['NODE_OPTIONS'] = (os.environ.get('NODE_OPTIONS', '') + ' ' + self.WITHOUT).strip()
        with unittest.mock.patch.dict(os.environ, env):
            self.assertFalse(node_has_websocket())
            for name in ('test_web_the_page_script_connects_to_its_server',
                         'test_web_the_page_script_refuses_a_server_with_another_key',
                         'test_web_the_page_script_refuses_another_program_on_the_port'):
                self.assertEqual(self.outcome(name), [PAGE_NEEDS], name)
            # A test that runs no page script is not skipped there
            self.assertEqual(self.outcome('test_web_a_call_goes_to_the_page_without_a_token'), [])


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerReadsBeforeItSendsTest(McpBridgeServerUnreadBase):
    """A call that waited while nothing was read from the client (it took
    no answers: writeMessage in server.js) goes to OXT-Beyond only once
    what the client wrote meanwhile has been read, however much it is: the
    client may have cancelled it there (letCallsGo in server.js)."""

    def held(self, **settings):
        """A server with the pictures of requests 10 and 11 not taken and a
        run_code, request 12, that waits for that; what it gives makes the
        client take its answers."""
        self.big_pictures()
        read_on = self.start_unread(**settings)
        self.ask_unread(('look_at_card', {}), ('look_at_card', {}), ('run_code', {'code': 'put 1'}))
        self.wait_for_the_picture()
        self.assertTrue(self.wait_for(lambda: self.calls_got() == ['look_at_card', 'look_at_card']))
        return read_on

    def ping(self, id, size=0):
        return {'jsonrpc': '2.0', 'id': id, 'method': 'ping', 'params': {'pad': 'y' * size}}

    CANCELLED = {'jsonrpc': '2.0', 'method': 'notifications/cancelled', 'params': {'requestId': 12, 'reason': 'the user pressed stop'}}

    def assert_the_run_was_not_sent(self, before=('look_at_card', 'look_at_card')):
        """The cancelled run is neither sent nor answered: the next answer
        is that of the call after it."""
        after = self.send('tools/call', {'name': 'list_stacks', 'arguments': {}})
        self.assertEqual(self.receive()['id'], after)
        self.assertEqual(self.calls_got(), list(before) + ['list_stacks'])

    def test_a_cancellation_behind_a_long_request_is_read_before_the_call_is_sent(self):
        # The client wrote 5 MB before the cancellation while nothing was
        # read from it. That is far more than its pipe holds, and more than
        # the server reads in the two turns of its event loop it used to
        # wait: the run went to OXT-Beyond while the cancellation was still
        # in the client's hands.
        read_on = self.held()
        written = self.write_aside(self.ping(90, 5 * 1024 * 1024), self.CANCELLED)
        self.assertFalse(written.wait(0.5), 'it does not fit the pipe, so the cancellation is not in it yet')
        self.assertNotIn('run_code', self.calls_got(), 'the run waits while the pictures are not taken')
        read_on()
        self.assertTrue(written.wait(60))
        self.assertIn('serverInfo', self.receive()['result'])
        # (the second picture may come after the ping's answer)
        self.assertEqual(sorted(self.receive()['id'] for _ in range(3)), [10, 11, 90])
        self.assert_the_run_was_not_sent()

    def test_the_call_waits_on_while_more_keeps_coming(self):
        # One moment is not enough when what the client wrote takes longer
        # to arrive: each piece of it starts the moment again
        read_on = self.held(OXT_MCP_INPUT_QUIET_MS='600')
        enough = threading.Event()

        def write():
            index = 1000
            while not enough.wait(0.1):
                self.write(self.ping(index))
                index += 1
        writer = threading.Thread(target=write, daemon=True)
        writer.start()
        read_on()
        answered = []
        while not {10, 11} <= set(answered):
            answered.append(self.receive().get('id'))
        time.sleep(1)
        enough.set()
        writer.join(timeout=30)
        self.write(self.CANCELLED)
        after = self.send('tools/call', {'name': 'list_stacks', 'arguments': {}})
        while after not in answered:
            answered.append(self.receive().get('id'))
        self.assertNotIn(12, answered)
        self.assertEqual(self.calls_got(), ['look_at_card', 'look_at_card', 'list_stacks'])

    def test_the_call_waits_on_when_reading_is_stopped_again(self):
        # The client takes nothing at all. After OXT_MCP_OUTPUT_WAIT_MS the
        # server reads from it all the same, answers the first ping, and
        # stops reading again, with the cancellation still to come. That
        # nothing more came then does not say that all has been read.
        self.needs_a_server_that_goes_on()
        read_on = self.held(OXT_MCP_OUTPUT_WAIT_MS='1000')
        written = self.write_aside(self.ping(90), self.ping(91, 400000), self.CANCELLED)
        self.assertTrue(written.wait(30))
        read_on()
        self.assertIn('serverInfo', self.receive()['result'])
        self.assertEqual(sorted(self.receive()['id'] for _ in range(4)), [10, 11, 90, 91])
        self.assert_the_run_was_not_sent()

    def test_a_client_that_never_stops_writing_holds_no_call_up_for_good(self):
        read_on = self.held()
        enough = threading.Event()

        def write():
            index = 1000
            while not enough.wait(0.02):
                self.write(self.ping(index))
                index += 1
        writer = threading.Thread(target=write, daemon=True)
        writer.start()
        read_on()
        try:
            self.assertTrue(self.wait_for(lambda: 'run_code' in self.calls_got(), 20), 'the run is not sent')
        finally:
            enough.set()
            writer.join(timeout=10)
        while self.receive().get('id') != 12:
            pass

    def test_a_call_whose_turn_comes_while_the_server_catches_up_waits_too(self):
        # The answers not taken are not those of the calls: the first call
        # is still with OXT-Beyond when the server reads again, and ends
        # just then. The next one's turn has come, and it was sent at once.
        self.needs_a_server_that_goes_on()
        release = threading.Event()
        self.addCleanup(release.set)

        def handler(request):
            if request['tool'] == 'look_at_card':
                release.wait(20)
            return {'ok': True, 'isError': False, 'text': request['tool']}
        self.start_oxt(handler)
        # (longer than a busy computer takes to read the 200 answers below)
        read_on = self.start_unread(OXT_MCP_INPUT_QUIET_MS='6000')
        self.ask_unread(('look_at_card', {}))
        self.assertTrue(self.wait_for(lambda: self.calls_got() == ['look_at_card']))
        # 200 lists of the tools are about 6 MB
        self.write({'jsonrpc': '2.0', 'id': 12, 'method': 'tools/call', 'params': {'name': 'run_code', 'arguments': {'code': 'put 1'}}},
                   *({'jsonrpc': '2.0', 'id': 100 + index, 'method': 'tools/list'} for index in range(200)))
        # The server stops reading once 4 MB of them wait to be taken. Read
        # at once, they were sometimes taken as fast as they were made: it
        # never stopped, and rightly sent the run before it was cancelled.
        self.wait_for_the_picture()
        time.sleep(0.8)
        read_on()
        # Its moment runs from when they are taken, so they are parsed only
        # once the cancellation is written: that can take longer than the
        # moment on a busy computer.
        lines = [self.receive_line() for _ in range(201)]
        release.set()
        lines.append(self.receive_line())
        time.sleep(0.2)
        self.write(self.CANCELLED)
        answers = [json.loads(line) for line in lines]
        self.assertIn('serverInfo', answers[0]['result'])
        self.assertEqual([answer['id'] for answer in answers[1:]], list(range(100, 300)) + [10])
        self.assert_the_run_was_not_sent(['look_at_card'])

    @unittest.skipUnless(hasattr(signal, 'SIGUSR2'), 'no signal to keep the server busy with')
    def test_what_came_while_the_server_was_busy_is_read_first(self):
        # The moment in which nothing came is over, but the server was busy
        # for all of it, and the cancellation came meanwhile
        self.needs_a_server_that_goes_on()
        busy = os.path.join(self.folder, 'busy.js')
        with open(busy, 'w') as f:
            f.write("process.on('SIGUSR2', () => { const until = Date.now() + 1500; while (Date.now() < until) { } });")
        options = (os.environ.get('NODE_OPTIONS', '') + ' --require ' + json.dumps(busy)).strip()
        with unittest.mock.patch.dict(os.environ, NODE_OPTIONS=options):
            read_on = self.held(OXT_MCP_INPUT_QUIET_MS='1000')
        read_on()
        self.assertIn('serverInfo', self.receive()['result'])
        self.assertEqual([self.receive()['id'] for _ in range(2)], [10, 11])
        self.proc.send_signal(signal.SIGUSR2)
        time.sleep(0.2)
        self.write(self.CANCELLED)
        self.assert_the_run_was_not_sent()


@unittest.skipIf(os.name == 'nt', 'the tests above are of that here')
class McpBridgeServerUnreadAnswersAtOnceTest(McpBridgeServerUnreadAnswersTest):
    """The same with standard output written to as on Windows."""
    stands_still = True


@unittest.skipIf(os.name == 'nt', 'the tests above are of that here')
class McpBridgeServerCancelWhileHeldAtOnceTest(McpBridgeServerCancelWhileHeldTest):
    """The same with standard output written to as on Windows."""
    stands_still = True


@unittest.skipIf(os.name == 'nt', 'the tests above are of that here')
class McpBridgeServerReadsBeforeItSendsAtOnceTest(McpBridgeServerReadsBeforeItSendsTest):
    """The same with standard output written to as on Windows. A run that
    the user had stopped went to OXT-Beyond all the same there: the server
    stood still until the client took the picture, and the cancellation was
    read just after the run had gone."""
    stands_still = True


class McpBridgeServerReadmeTest(unittest.TestCase):
    """The README says what the server and OXT-Beyond do now."""

    def text(self, *path):
        with open(os.path.join(PLUGIN, *path), encoding='utf-8') as f:
            return f.read()

    def setUp(self):
        self.readme = self.text('mcp', 'README.md')

    def test_the_readme_lists_the_other_names_the_server_reads(self):
        # Those of server.js, and no others: request is none for entry
        server = self.text('mcp', 'server.js')
        read = set()
        for table in re.findall(r'(?ms)^const (?:CHANGE_)?ALIASES = \{(.*?)\};$', server):
            read |= set(re.findall(r"\b([a-z_]+): '([a-z_]+)'", table))
        self.assertIn(('entry', 'request'), read)
        names = self.readme.split('\n### The tools, by name\n', 1)[1].split('\n### ', 1)[0]
        said = set()
        for others, proper in re.findall(r'((?:`[a-z_]+` or )*`[a-z_]+`) for\s+`([a-z_]+)`', names):
            said |= {(other, proper) for other in re.findall('`([a-z_]+)`', others)}
        self.assertEqual(said, read)
        self.assertIn('the value can be what that name stands for', ' '.join(names.split()))
        # And which calls are not made without one (scriptNotGuessed,
        # undoNotGuessed)
        self.assertIn('Two kinds of call are not passed on to OXT-Beyond', ' '.join(names.split()))
        for tool in re.search(r"WRITES_A_SCRIPT = new Set\(\[(.*?)\]\)", server).group(1).replace("'", '').split(', '):
            self.assertIn('`%s`' % tool, names.split('Two kinds of call', 1)[1])

    def test_the_readme_says_which_questions_can_be_turned_off(self):
        # By the words on the menu's buttons, and with the two that stay
        menu = self.text('mcpbridge.livecodescript')
        tools = self.text('mcpbridge-tools.livecodescript')
        asked = self.readme.split('OXT-Beyond asks you\nitself in these cases:\n', 1)[1].split('\n### ', 1)[0]
        for button in ('Stop Asking...', 'Ask Me Again'):
            self.assertIn('"%s"' % button, menu)
            self.assertIn('**%s**' % button, asked)
        # mcbAllow asks unless that is turned off, mcbAsk always
        self.assertIn('mcbAllow("Claude asks to close the stack"', tools)
        self.assertIn('mcbAsk("Claude asks to close the stack"', tools)
        self.assertIn('mcbAsk("Undo Claude\'s change "', tools)
        self.assertIn('\n- before closing a stack', asked)
        self.assertIn('Two questions stay: before undoing something that you have changed, and before closing a stack with '
                      'changes not saved, or with a script not applied in the Script Editor. The web IDE always asks.',
                      ' '.join(asked.split()))
        self.assertIn('until the bridge is turned off or the stack is closed', ' '.join(asked.split()))
        self.assertNotIn('!', asked)


@unittest.skipUnless(NODE, 'Node.js is not installed')
class McpBridgeServerOpenAndShowTest(McpBridgeServerBase):
    """open_stack and show_in_ide: what the list says of them, how a call
    reaches OXT-Beyond, and a call that waits while the user is asked."""

    def text(self, *path):
        with open(os.path.join(PLUGIN, *path), encoding='utf-8') as f:
            return f.read()

    def echo(self):
        """A stand-in that answers each call with its tool and arguments."""
        self.start_oxt(lambda request: {'ok': True, 'isError': False,
                                        'text': json.dumps([request['tool'], request['arguments']], sort_keys=True)})
        self.start_server()
        self.initialize()

    def told(self, result):
        """What the stand-in of echo() was sent: [tool, arguments]."""
        self.assertFalse(result['isError'], result)
        return json.loads(result['content'][0]['text'].split('\n\n')[0])

    def test_both_are_listed_after_the_others(self):
        self.start_server()
        self.initialize()
        listed = self.request('tools/list')['result']['tools']
        self.assertEqual([t['name'] for t in listed[-3:]], ['pending_result', 'open_stack', 'show_in_ide'])
        opens, shows = listed[-2:]
        self.assertEqual(list(opens['inputSchema']['properties']), ['path', 'run_handlers'])
        self.assertEqual(opens['inputSchema']['required'], ['path'])
        self.assertEqual(opens['inputSchema']['properties']['run_handlers']['type'], 'boolean')
        # What run_handlers runs is code: the hints are those of run_code
        self.assertEqual(opens['annotations'], next(t for t in listed if t['name'] == 'run_code')['annotations'])
        self.assertEqual(list(shows['inputSchema']['properties']), ['stack', 'card', 'select', 'script_of', 'line', 'handler'])
        self.assertNotIn('required', shows['inputSchema'])
        self.assertEqual(shows['inputSchema']['properties']['select']['items'], {'type': 'integer'})
        # It moves windows and the selection, so it does not only read; and
        # nothing is lost by it
        self.assertEqual(shows['annotations'],
                         {'readOnlyHint': False, 'destructiveHint': False, 'idempotentHint': True, 'openWorldHint': False})

    def test_the_list_says_what_the_two_do(self):
        self.start_server()
        self.initialize()
        reply = self.request('tools/list')
        said = {t['name']: t['description'] for t in reply['result']['tools']}
        for words in ('Messages are locked as it opens', 'its opening handlers do not run (its others can once it is open',
                      'with the pointer tool', 'asked once for each file', 'turned that asking off',
                      'when no stack is named', 'import_hypercard', 'asked every time', 'refused where run_code is'):
            self.assertIn(words, said['open_stack'])
        for words in ('with messages locked', 'the user is not asked', 'not applied in the Script Editor stays', 'nothing is shown',
                      'opens no stack file (open_stack does)'):
            self.assertIn(words, said['show_in_ide'])
        for words in ('So does one that open_stack opened without run_handlers, while nothing in it was changed and no script of it was shown in '
                      'the Script Editor since.', 'changes not saved, or a script not applied, is asked about always'):
            self.assertIn(words, said['close_stack'])
        for name in ('open_stack', 'show_in_ide'):
            self.assertNotIn('!', said[name])
            self.assertNotIn('\u2014', said[name])
        # ... and OXT-Beyond's side has the words, the rule and the number
        bridge = self.text('mcpbridge-tools.livecodescript')
        self.assertIn('mcbAllow("Claude asks to open and run a stack."', bridge)
        self.assertIn('if mcbSwitchedOff("run_code") is not empty then', bridge)
        reading = re.search(r'(?m)^constant kReadingTools = "([^"]*)"$', bridge).group(1).split(',')
        self.assertEqual(reading[-2:], ['open_stack', 'show_in_ide'])
        build = self.text('..', 'org.openxtalk.plugin.xtalkassistant', 'xtalkassistant-build.livecodescript')
        shows = next(t for t in reply['result']['tools'] if t['name'] == 'show_in_ide')
        self.assertEqual(str(shows['inputSchema']['properties']['select']['maxItems']),
                         re.search(r'(?m)^constant kMaxSelected = (\d+)$', build).group(1))

    def test_the_instructions_name_them(self):
        self.start_server()
        instructions = self.initialize()['result']['instructions']
        self.assertIn('open_stack opens a stack file', instructions)
        self.assertIn('show_in_ide shows the user a card or a script', instructions)

    def test_the_arguments_reach_the_ide_as_they_are(self):
        self.echo()
        for tool, given in (
                ('open_stack', {'path': '/home/me/My Stacks/Notes.livecode'}),
                ('open_stack', {'path': 'Notes', 'run_handlers': True}),
                ('show_in_ide', {}),
                ('show_in_ide', {'stack': 'Notes', 'card': 1002, 'select': [1004, 1005]}),
                ('show_in_ide', {'script_of': 'stack', 'handler': 'openStack'}),
                ('show_in_ide', {'script_of': 1004, 'line': 12}),
                # What is wrong is for OXT-Beyond to say, with every id
                ('show_in_ide', {'card': 0, 'select': [0]})):
            result = self.call(tool, given)
            self.assertEqual(self.told(result), [tool, given], given)
            self.assertNotIn('Note:', result['content'][0]['text'], given)

    def test_the_names_of_the_other_tools_are_read(self):
        self.echo()
        for tool, given, sent in (
                # stack in the tools that read, file in save_stack
                ('open_stack', {'stack': '/home/me/Notes.livecode'}, {'path': '/home/me/Notes.livecode'}),
                ('open_stack', {'file': '/home/me/Notes.livecode', 'run_handlers': False}, {'path': '/home/me/Notes.livecode', 'run_handlers': False}),
                # ids in read_stack
                ('show_in_ide', {'card': 1002, 'ids': [1004, '1005']}, {'card': 1002, 'select': [1004, '1005']})):
            result = self.call(tool, given)
            self.assertEqual(self.told(result), [tool, sent], given)
            self.assertNotIn('Note:', result['content'][0]['text'], given)
        # Never in place of the tool's own, nor what cannot be it
        for tool, given, other, proper in (
                ('open_stack', {'path': '/a.livecode', 'file': '/b.livecode'}, 'file', 'path'),
                ('show_in_ide', {'select': [5], 'ids': [6]}, 'ids', 'select'),
                ('show_in_ide', {'ids': [0]}, 'ids', 'select'),
                ('show_in_ide', {'ids': []}, 'ids', 'select'),
                ('show_in_ide', {'ids': ['button 1']}, 'ids', 'select')):
            result = self.call(tool, given)
            self.assertEqual(self.told(result), [tool, given], given)
            self.assertIn('Note: this server knows no parameter "%s" of %s' % (other, tool), result['content'][0]['text'], given)

    def test_a_stack_the_user_is_asked_about_is_answered_before_the_app_gives_up(self):
        # Claude's app waits about a minute for a call, and the user may
        # take longer: the call is answered that it waits, is not sent
        # twice, and pending_result says what came of it
        release = threading.Event()

        def handler(request):
            release.wait(20)
            return {'ok': True, 'isError': False, 'text': 'Opened the stack "Notes"'}
        self.start_oxt(handler, status='OXT-Beyond is waiting for the user to answer its question "Claude asks to open a stack file."', asking=True)
        self.start_server(OXT_MCP_ANSWER_WAIT_MS='200')
        self.initialize()
        result = self.call('open_stack', {'path': '/home/me/Notes.livecode'})
        self.assertFalse(release.is_set())
        self.assertFalse(result['isError'])
        text = result['content'][0]['text']
        for words in ('Not done yet', 'pending_result with request 1', 'Claude asks to open a stack file.'):
            self.assertIn(words, text)
        release.set()
        result = self.call('pending_result', {'request': 1, 'wait_seconds': 10})
        self.assertFalse(result['isError'])
        self.assertIn('Call 1 (open_stack) is done', result['content'][0]['text'])
        self.assertIn('Opened the stack "Notes"', result['content'][0]['text'])
        self.assertEqual([r.get('tool') for r in self.oxt.requests if r['method'] == 'call'], ['open_stack'])


if __name__ == '__main__':
    unittest.main()
