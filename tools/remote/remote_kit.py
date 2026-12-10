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

"""Beyond Remote's kit (EXPERIMENTAL): lay a deployment out, and serve one
on this computer to try it.

  python3 tools/remote/remote_kit.py make --out DIR [--repo DIR]
      Writes the sample deployment to DIR (which must not exist or be
      empty):

        DIR/site/      what the web server serves: remote.lc (the page
                       clients call), index.html, beyond-remote.js with
                       its MIT licence, .htaccess
        DIR/private/   what it must never serve: the application script,
                       the server library and the JSON Codec library, and
                       state/, where the library keeps its counts and
                       sessions (give it to the web server's user: chown)
        DIR/webserver/ settings for Apache and nginx

      Point the web server's document root at DIR/site, with the .lc
      handler of OXT-Beyond Server's README.

  python3 tools/remote/remote_kit.py serve --kit DIR --engine FILE [--port N]
      Serves DIR/site on 127.0.0.1 and runs its .lc pages with the server
      engine FILE as a CGI program, one request at a time each in a
      process of its own, as Apache's mod_cgi does. For trying a
      deployment out on your own computer; it is no web server for the
      internet (no TLS, no limits), and it listens on the loopback only.

Only the Python 3 standard library is used.
"""

import argparse
import http.server
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))

# (source in the checkout, place in the kit)
SAMPLE = (
    ('tools/remote/sample/quote/site/remote.lc', 'site/remote.lc'),
    ('tools/remote/sample/quote/site/index.html', 'site/index.html'),
    ('tools/remote/sample/quote/site/.htaccess', 'site/.htaccess'),
    ('tools/remote/client/beyond-remote.js', 'site/beyond-remote.js'),
    ('tools/remote/client/LICENSE', 'site/beyond-remote.LICENSE.txt'),
    ('tools/remote/sample/quote/private/quote-app.livecodescript', 'private/quote-app.livecodescript'),
    ('tools/remote/server/beyond-remote-server.livecodescript', 'private/beyond-remote-server.livecodescript'),
    ('extensions/script-libraries/jsoncodec/jsoncodec.livecodescript', 'private/jsoncodec.livecodescript'),
    # the front end as a stack: what a user of the application is given
    ('tools/remote/sample/quote/client/quote-desk.livecodescript', 'client/quote-desk.livecodescript'),
    ('tools/remote/client/beyond-remote-client.livecodescript', 'client/beyond-remote-client.livecodescript'),
    ('extensions/script-libraries/jsoncodec/jsoncodec.livecodescript', 'client/jsoncodec.livecodescript'),
    ('tools/remote/webserver/apache-site.conf', 'webserver/apache-site.conf'),
    ('tools/remote/webserver/nginx-site.conf', 'webserver/nginx-site.conf'),
)
# The folder the server library keeps its counts and sessions in. The web
# server's user must be able to write to it, and nobody else.
STATE = 'private/state'

# What the try-out server hands out as a file. A script never is one.
STATIC_TYPES = {
    '.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8',
    '.css': 'text/css; charset=utf-8', '.txt': 'text/plain; charset=utf-8',
    '.json': 'application/json', '.png': 'image/png', '.jpg': 'image/jpeg',
    '.svg': 'image/svg+xml', '.ico': 'image/x-icon', '.wasm': 'application/wasm',
    '.zip': 'application/zip',
}
CGI_TIMEOUT = 60


class KitError(Exception):
    pass


def make(out, repo=REPO):
    if os.path.exists(out) and os.listdir(out):
        raise KitError('%s is not empty' % out)
    for source, place in SAMPLE:
        src = os.path.join(repo, *source.split('/'))
        if not os.path.isfile(src):
            raise KitError('missing %s' % source)
        dst = os.path.join(out, *place.split('/'))
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copyfile(src, dst)
    state = os.path.join(out, *STATE.split('/'))
    os.makedirs(state, exist_ok=True)
    os.chmod(state, 0o700)
    return out


def parse_cgi(out):
    """A CGI program's output as (status, [(name, value)], body)."""
    for sep in (b'\r\n\r\n', b'\n\n'):
        at = out.find(sep)
        if at >= 0:
            head, body = out[:at], out[at + len(sep):]
            break
    else:
        head, body = out, b''
    status, headers = 200, []
    for line in head.replace(b'\r\n', b'\n').split(b'\n'):
        name, colon, value = line.decode('latin-1').partition(':')
        if not colon:
            continue
        value = value.strip()
        if name.lower() == 'status':
            try:
                status = int(value.split()[0])
            except (ValueError, IndexError):
                status = 500
        else:
            headers.append((name, value))
    return status, headers, body


def handler_class(site, engine, log=None):
    site = os.path.realpath(site)

    class Handler(http.server.BaseHTTPRequestHandler):
        server_version = 'BeyondRemoteTryOut/1'
        protocol_version = 'HTTP/1.1'

        def log_message(self, fmt, *args):
            if log:
                log('%s %s' % (self.address_string(), fmt % args))

        def _plain(self, status, text):
            body = (text + '\n').encode('utf-8')
            self.send_response(status)
            self.send_header('Content-Type', 'text/plain; charset=utf-8')
            self.send_header('Content-Length', str(len(body)))
            self.end_headers()
            if self.command != 'HEAD':
                self.wfile.write(body)

        def _file_for(self):
            path, _, query = self.path.partition('?')
            if '\\' in path or '\0' in path or '%' in path:
                return None, query
            parts = [p for p in path.split('/') if p]
            if any(p.startswith('.') for p in parts):
                return None, query
            full = os.path.realpath(os.path.join(site, *parts)) if parts else site
            if os.path.isdir(full):
                full = os.path.join(full, 'index.html')
            if full != site and not full.startswith(site + os.sep):
                return None, query
            return full, query

        def _serve(self):
            full, query = self._file_for()
            if full is None or not os.path.isfile(full):
                return self._plain(404, 'Not found')
            ext = os.path.splitext(full)[1].lower()
            if ext == '.lc':
                return self._cgi(full, query)
            if self.command not in ('GET', 'HEAD'):
                return self._plain(405, 'Method not allowed')
            if ext not in STATIC_TYPES:
                # in particular .livecodescript: a script is never a download
                return self._plain(403, 'Forbidden')
            with open(full, 'rb') as f:
                body = f.read()
            self.send_response(200)
            self.send_header('Content-Type', STATIC_TYPES[ext])
            self.send_header('Content-Length', str(len(body)))
            self.send_header('Cache-Control', 'no-cache')
            self.end_headers()
            if self.command != 'HEAD':
                self.wfile.write(body)

        def _cgi(self, page, query):
            try:
                length = int(self.headers.get('Content-Length') or 0)
            except ValueError:
                return self._plain(400, 'Bad request')
            body = self.rfile.read(length) if length > 0 else b''
            keep = ('PATH', 'SYSTEMROOT', 'SystemRoot', 'TEMP', 'TMP', 'TMPDIR', 'WINDIR', 'COMSPEC', 'LANG')
            env = {k: os.environ[k] for k in keep if k in os.environ}
            name = '/' + os.path.relpath(page, site).replace(os.sep, '/')
            env.update({
                'GATEWAY_INTERFACE': 'CGI/1.1', 'SERVER_PROTOCOL': 'HTTP/1.1',
                'SERVER_SOFTWARE': self.server_version, 'SERVER_NAME': '127.0.0.1',
                'SERVER_PORT': str(self.server.server_address[1]), 'REMOTE_ADDR': self.client_address[0],
                'REQUEST_METHOD': self.command, 'QUERY_STRING': query,
                'REQUEST_URI': self.path, 'SCRIPT_NAME': '/cgi/' + os.path.basename(engine),
                'PATH_INFO': name, 'PATH_TRANSLATED': page, 'SCRIPT_FILENAME': page,
                'DOCUMENT_ROOT': site, 'REDIRECT_STATUS': '200'})
            if body or 'Content-Length' in self.headers:
                env['CONTENT_LENGTH'] = str(len(body))
            if self.headers.get('Content-Type'):
                env['CONTENT_TYPE'] = self.headers['Content-Type']
            for key, value in self.headers.items():
                if key.lower() in ('content-type', 'content-length', 'proxy'):
                    continue
                env['HTTP_' + key.upper().replace('-', '_')] = value
            try:
                p = subprocess.run([engine], input=body, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                   env=env, cwd=os.path.dirname(page), timeout=CGI_TIMEOUT)
            except (OSError, subprocess.TimeoutExpired) as e:
                if log:
                    log('engine: %s' % e)
                return self._plain(502, 'The engine did not answer')
            if p.returncode != 0 and log:
                log('engine exit status %s' % p.returncode)
            if p.stderr and log:
                log('engine stderr: ' + p.stderr.decode('utf-8', 'replace').rstrip())
            if p.returncode != 0 and not p.stdout:
                return self._plain(502, 'The engine stopped')
            status, headers, out = parse_cgi(p.stdout)
            self.send_response(status)
            for key, value in headers:
                if key.lower() not in ('content-length', 'connection', 'transfer-encoding'):
                    self.send_header(key, value)
            if status == 204:
                out = b''
            self.send_header('Content-Length', str(len(out)))
            self.end_headers()
            if self.command != 'HEAD':
                self.wfile.write(out)

        def do_GET(self):
            self._serve()

        do_HEAD = do_POST = do_OPTIONS = do_PUT = do_DELETE = do_GET

    return Handler


def server(kit, engine, port=0, log=None):
    """An http.server on the loopback for the kit; the caller runs
    serve_forever (and server_close)."""
    site = os.path.join(kit, 'site')
    if not os.path.isdir(site):
        raise KitError('%s has no site folder' % kit)
    if not os.path.isfile(engine):
        raise KitError('no engine at %s' % engine)
    return http.server.ThreadingHTTPServer(('127.0.0.1', port), handler_class(site, os.path.abspath(engine), log))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='command', required=True)
    m = sub.add_parser('make')
    m.add_argument('--out', required=True)
    m.add_argument('--repo', default=REPO)
    s = sub.add_parser('serve')
    s.add_argument('--kit', required=True)
    s.add_argument('--engine', required=True)
    s.add_argument('--port', type=int, default=8088)
    args = ap.parse_args(argv)
    try:
        if args.command == 'make':
            print('wrote', make(args.out, args.repo))
            return 0
        httpd = server(args.kit, args.engine, args.port, log=lambda line: print(line, file=sys.stderr))
    except KitError as e:
        print('remote_kit: %s' % e, file=sys.stderr)
        return 2
    print('http://127.0.0.1:%d/  (Ctrl+C stops it)' % httpd.server_address[1])
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        httpd.server_close()
    return 0


if __name__ == '__main__':
    sys.exit(main())
