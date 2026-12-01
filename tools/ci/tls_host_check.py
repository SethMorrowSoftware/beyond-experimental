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

"""Check that a secure socket refuses a certificate for another host even
when a read on it was asked for while the handshake ran.

  python3 tools/ci/tls_host_check.py --engine FILE [--log FILE]
      [--timeout SECONDS]

The engine checks the server's host name after SSL_connect has finished
(post_connection_check, engine/src/opensslsocket.cpp). When that happened
inside a read the script had asked for (`read from socket ... with
message`, the doread flag), MCSocket::readsome took the failure for "nothing
to read yet" and closed nothing, and the next read went through SSL_read on
the finished connection: a certificate that chains to a trusted root but
names another host was accepted, and the script got the server's data. Up
to 0.2.8-dp.3 (and in LiveCode). A failed handshake now marks the socket
(SSTATE_FATALERROR): readsome closes it with the error, and no read or
write goes through it again.

The server here (Python's ssl) has a certificate for 127.0.0.1 only, which
the script trusts (the sslCertificates), and sends GREETING as soon as each
handshake ends. tools/ci/tls-host-check.livecodescript is the client, run by
a standalone engine with -ui; its header lists the four ways it starts a
conversation, each run for 127.0.0.1 and for localhost. Up to 0.2.8-dp.3
two or three of the four (the third by timing) read the greeting for
localhost. The check fails, rather
than passing blind, when the right-host case of a way does not read the
greeting (then a refusal proves nothing). Needs the openssl command.
Exit status 0 when every check passed, 1 otherwise; under GitHub Actions a
failure is an annotation and the results go into the job summary.
"""

import argparse
import os
import re
import shutil
import socket
import ssl
import subprocess
import sys
import tempfile
import threading

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from tls_write_check import stage_engine  # noqa: E402

SCRIPT = os.path.join(HERE, 'tls-host-check.livecodescript')
GREETING = b'GREETING\r\n'
WAYS = ('EMPTY-THEN-READ', 'READ-THEN-WRITE', 'READ-THEN-WRITEM', 'WRITEM-THEN-READ')
CASES = tuple(side + '-' + way for way in WAYS for side in ('RIGHT', 'WRONG'))


def log(msg=''):
    print(msg, flush=True)


def make_certificate(work):
    """A self-signed certificate for 127.0.0.1 only, as its subject and its
    one subjectAltName: "localhost" is another host to it."""
    openssl = shutil.which('openssl')
    if not openssl:
        raise RuntimeError('the openssl command is not installed')
    cert, key = os.path.join(work, 'cert.pem'), os.path.join(work, 'key.pem')
    subprocess.run([openssl, 'req', '-x509', '-newkey', 'rsa:2048', '-nodes', '-keyout', key, '-out', cert,
                    '-days', '2', '-subj', '/CN=127.0.0.1', '-addext', 'subjectAltName=IP:127.0.0.1'],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return cert, key


class Server:
    """Every connection: the handshake, GREETING, then a line if one comes.
    self.events records each connection."""

    def __init__(self, cert, key):
        self.ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        self.ctx.load_cert_chain(cert, key)
        self.listener = socket.socket()
        self.listener.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.listener.bind(('127.0.0.1', 0))
        self.listener.listen(8)
        self.port = self.listener.getsockname()[1]
        self.events = []
        self.stop = False
        self.thread = threading.Thread(target=self.run, daemon=True)

    def run(self):
        self.listener.settimeout(0.5)
        while not self.stop:
            try:
                conn, _ = self.listener.accept()
            except socket.timeout:
                continue
            except OSError:
                break
            threading.Thread(target=self.serve, args=(conn,), daemon=True).start()
        self.listener.close()

    def serve(self, conn):
        try:
            conn.settimeout(10)
            with self.ctx.wrap_socket(conn, server_side=True) as tls:
                tls.sendall(GREETING)
                self.events.append('greeted')
                try:
                    tls.settimeout(3)
                    tls.recv(100)
                except (socket.timeout, ssl.SSLError, OSError):
                    pass
        except (ssl.SSLError, OSError) as e:
            # A client that refuses the certificate during the handshake
            self.events.append('handshake ended: %s' % e.__class__.__name__)


LINE = re.compile(r'^(\S+) READ ?(.*?) ERROR ?(.*?) WRITE ?(.*)$')


def parse(result):
    """{case: {'READ': ..., 'ERROR': ..., 'WRITE': ...}} from the log."""
    out = {}
    for line in result:
        m = LINE.match(line)
        if m and m.group(1) in CASES:
            out[m.group(1)] = {'READ': m.group(2).strip(), 'ERROR': m.group(3).strip(),
                               'WRITE': m.group(4).strip()}
    return out


def evaluate(result):
    """[(name, ok, detail)]"""
    got = parse(result)
    checks = []
    errors = [x for x in result if x.startswith('ERROR')]
    checks.append(('the script ran without an error', not errors, '; '.join(errors)))
    for way in WAYS:
        right, wrong = got.get('RIGHT-' + way), got.get('WRONG-' + way)
        # Without the right host reading the greeting, a refusal proves
        # nothing: the engine might have read nothing at all
        checks.append(('%s, the right host: reads the greeting' % way,
                       right is not None and right['READ'] == 'GREETING' and not right['ERROR'], repr(right)))
        checks.append(('%s, another host: reads nothing' % way,
                       wrong is not None and not wrong['READ'], repr(wrong)))
        # The refusal reaches the script as a socketError, or, when the
        # handshake ended inside a blocking write, as that write's result
        # (READ-THEN-WRITE on linux-arm64, CI 2026-11-30): either way it
        # must name the failed check, not end in silence
        checks.append(('%s, another host: the failed check is reported' % way,
                       wrong is not None
                       and 'verification' in (wrong['ERROR'] + ' ' + wrong['WRITE']).lower(), repr(wrong)))
    checks.append(('the engine quit when it was done', 'QUIT' in result, ''))
    return checks


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('--engine', required=True, help='the standalone engine to run')
    ap.add_argument('--log', help='write the results to this file too')
    ap.add_argument('--timeout', type=int, default=90, help='seconds the engine may take')
    args = ap.parse_args(argv)
    engine = os.path.abspath(args.engine)

    lines, problems = [], []
    work = tempfile.mkdtemp(prefix='oxt-tlshost-')
    server = None
    try:
        cert, key = make_certificate(work)
        engine = stage_engine(engine, work)
        server = Server(cert, key)
        server.thread.start()
        result_log = os.path.join(work, 'engine.log')
        env = dict(os.environ)
        env.update({'OXT_TLSHOST_LOG': result_log, 'OXT_TLSHOST_HOST': '127.0.0.1:%d' % server.port,
                    'OXT_TLSHOST_CA': cert})
        log('Engine %s, TLS server on port %d' % (engine, server.port))
        try:
            proc = subprocess.run([engine, '-ui', SCRIPT], cwd=work, env=env, stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, timeout=args.timeout)
            code, output = proc.returncode, proc.stdout.decode('utf-8', 'replace')
        except subprocess.TimeoutExpired as e:
            code, output = None, (e.stdout or b'').decode('utf-8', 'replace')
        result = []
        if os.path.exists(result_log):
            with open(result_log, encoding='utf-8', errors='replace') as f:
                result = [x.rstrip('\r\n') for x in f if x.strip()]
        lines += ['INFO engine: ' + x for x in result]
        lines += ['INFO server: ' + x for x in server.events]
        if code is None:
            lines.append('INFO the engine timed out after %d seconds' % args.timeout)
        for name, ok, detail in evaluate(result):
            lines.append('%s %s%s' % ('PASS' if ok else 'FAIL', name, (': ' + detail) if detail and not ok else ''))
            if not ok:
                problems.append('%s%s' % (name, (': ' + detail) if detail else ''))
        if problems and output.strip():
            lines.append('INFO engine output: ' + output[-2000:])
    except (RuntimeError, subprocess.CalledProcessError, OSError) as e:
        problems.append(str(e))
        lines.append('FAIL ' + str(e))
    finally:
        if server is not None:
            server.stop = True
        shutil.rmtree(work, ignore_errors=True)

    log('\n'.join(lines))
    if args.log:
        with open(args.log, 'w', encoding='utf-8') as f:
            f.write('\n'.join(lines) + '\n')
    if os.environ.get('GITHUB_ACTIONS') == 'true':
        for p in problems:
            print('::error title=TLS host check::%s' % p.replace('\n', ' '))
        summary = os.environ.get('GITHUB_STEP_SUMMARY')
        if summary:
            with open(summary, 'a', encoding='utf-8') as f:
                f.write('### TLS host check\n\n```\n%s\n```\n' % '\n'.join(lines))
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
