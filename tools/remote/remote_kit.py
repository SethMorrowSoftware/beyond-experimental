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

  python3 tools/remote/remote_kit.py pack --out FILE.zip [--repo DIR]
      Writes what "make" writes into one zip, with this tool and the
      kit's README beside it: the kit for someone who has the IDE and no
      checkout. Unzipped, its ide/remote-deploy.livecodescript opens in
      the IDE as the Deploy to Server window, which finds the kit it sits
      in; "serve", "check" and "probe" of the tool in it work as they do
      here ("make" and "deploy" need a checkout). The same sources give
      the same zip, byte for byte.

  python3 tools/remote/remote_kit.py serve --kit DIR --engine FILE [--port N]
      Serves DIR/site on 127.0.0.1 and runs its .lc pages with the server
      engine FILE as a CGI program, one request at a time each in a
      process of its own, as Apache's mod_cgi does. For trying a
      deployment out on your own computer; it is no web server for the
      internet (no TLS, no limits), and it listens on the loopback only.

  python3 tools/remote/remote_kit.py deploy --app DIR --out DIR
      [--site-path PATH] [--engine-path PATH] [--repo DIR]
      Lays your own application out as a deployment. --app is a folder
      shaped as the sample is: site/ (your pages, among them the .lc page
      that calls remoteServe), private/ (your application scripts) and,
      if you have one, client/ (a stack front end). Written to --out:
      your files, the kit's libraries as this checkout has them, an empty
      private/state for the server's user alone, and webserver/ settings
      with the paths filled in. A state folder in --app is not copied.
      The deployment is then checked as "check" does, and nothing is left
      in --out if anything is wrong.

  python3 tools/remote/remote_kit.py probe URL [--kit DIR] [--name FILE ...]
      Looks at a deployment that is running from outside, as anyone on
      the network can: URL is the address of its page. A dozen or two
      requests that sign nobody in and change nothing: that the page
      answers as the server library does and is not handed out as text,
      that it refuses what is not a call and other sites' pages, that
      the session cookie is HttpOnly (and Secure over https), and that
      no private file can be fetched where a mistake in the web server's
      settings would put one. --kit names your copy of the deployment,
      whose private file names are then looked for; --name adds one.
      Exit status 1 when something is wrong. Use it on your own server.

  python3 tools/remote/remote_kit.py check --kit DIR
      Looks through a deployment for what would give a private script
      out, and says so (exit status 1): private inside site; a script, a
      stack or an editor's leftover in site; a file marked
      "-- beyond-remote: server-only" in site or client; a line of a
      private script found word for word in a file that is given out; a
      page that loads a script from inside site or names one that is not
      there; a state folder other users can read. It warns of an exposed
      handler with no return, and of a private
      script that is not marked and of a missing .htaccess. It reads
      files and runs nothing; what it cannot see (a rule restated in
      other words, a web server set up by hand) it does not find.

Only the Python 3 standard library is used.
"""

import argparse
import http.client
import http.server
import json
import os
import re
import shutil
import ssl
import subprocess
import sys
import urllib.parse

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
    ('extensions/script-libraries/remoteclient/remoteclient.livecodescript', 'client/beyond-remote-client.livecodescript'),
    ('extensions/script-libraries/jsoncodec/jsoncodec.livecodescript', 'client/jsoncodec.livecodescript'),
    # the screen player: the same open stack for every application
    ('tools/remote/player/remote-player.livecodescript', 'client/beyond-remote-player.livecodescript'),
    ('tools/remote/webserver/apache-site.conf', 'webserver/apache-site.conf'),
    ('tools/remote/webserver/nginx-site.conf', 'webserver/nginx-site.conf'),
    ('tools/remote/webserver/Dockerfile', 'webserver/Dockerfile'),
    ('tools/remote/ide/remote-deploy.livecodescript', 'ide/remote-deploy.livecodescript'),
    ('tools/remote/ide/remote-tryout.livecodescript', 'ide/remote-tryout.livecodescript'),
    ('tools/remote/ide/remote-users.livecodescript', 'ide/remote-users.livecodescript'),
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


# What "pack" adds to the sample deployment: (source, place in the zip)
PACK_EXTRAS = (
    ('tools/remote/remote_kit.py', 'remote_kit.py'),
    ('tools/remote/README.md', 'README.md'),
)
# One date for every file of the zip, so that the same sources give the
# same bytes (the day the kit was first packed).
PACK_DATE = (2026, 12, 11, 0, 0, 0)


def pack(out, repo=REPO):
    """Write the kit as one zip (see the docstring). Returns the names in
    it."""
    import tempfile
    import zipfile
    if os.path.exists(out):
        raise KitError('%s exists' % out)
    work = tempfile.mkdtemp(prefix='beyond-remote-kit-')
    try:
        kit = make(os.path.join(work, 'kit'), repo)
        for source, place in PACK_EXTRAS:
            src = os.path.join(repo, *source.split('/'))
            if not os.path.isfile(src):
                raise KitError('missing %s' % source)
            dst = os.path.join(kit, *place.split('/'))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            shutil.copyfile(src, dst)
        errors, _ = check(kit)
        if errors:
            raise KitError('the kit does not pass its own check: ' + '; '.join(errors))
        names = sorted(os.path.relpath(path, kit).replace(os.sep, '/')
                       for path, _ in _files(kit))
        os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
        with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
            # the state folder, empty: a zip has no folder without an entry
            info = zipfile.ZipInfo('beyond-remote-kit/' + STATE + '/', PACK_DATE)
            info.external_attr = (0o40700 << 16) | 0x10
            z.writestr(info, b'')
            for name in names:
                info = zipfile.ZipInfo('beyond-remote-kit/' + name, PACK_DATE)
                info.compress_type = zipfile.ZIP_DEFLATED
                info.external_attr = 0o100644 << 16
                with open(os.path.join(kit, *name.split('/')), 'rb') as f:
                    z.writestr(info, f.read())
        return names
    finally:
        shutil.rmtree(work, ignore_errors=True)


# The line that marks a script as one that stays on the server (in two
# halves: this file is given out with the kit and marks nothing).
SERVER_ONLY = '-- beyond-remote: ' + 'server-only'
# What a site folder may not hold: a script the server would hand out as
# text, a stack, or what an editor leaves behind.
SCRIPT_SUFFIXES = ('.livecodescript', '.oxtscript', '.livecode', '.oxtstack', '.rev', '.mc', '.stk', '.irev')
LEFTOVER_SUFFIXES = ('~', '.bak', '.orig', '.swp', '.swo', '.tmp', '.old', '.save')
# The kit's own files in a deployment, refreshed by deploy: (source, place)
LIBRARIES = (
    ('tools/remote/server/beyond-remote-server.livecodescript', 'private/beyond-remote-server.livecodescript'),
    ('extensions/script-libraries/jsoncodec/jsoncodec.livecodescript', 'private/jsoncodec.livecodescript'),
    ('tools/remote/client/beyond-remote.js', 'site/beyond-remote.js'),
    ('tools/remote/client/LICENSE', 'site/beyond-remote.LICENSE.txt'),
    ('extensions/script-libraries/remoteclient/remoteclient.livecodescript', 'client/beyond-remote-client.livecodescript'),
    ('extensions/script-libraries/jsoncodec/jsoncodec.livecodescript', 'client/jsoncodec.livecodescript'),
    # the screen player: the same open stack for every application
    ('tools/remote/player/remote-player.livecodescript', 'client/beyond-remote-player.livecodescript'),
    ('tools/remote/webserver/apache-site.conf', 'webserver/apache-site.conf'),
    ('tools/remote/webserver/nginx-site.conf', 'webserver/nginx-site.conf'),
    ('tools/remote/webserver/Dockerfile', 'webserver/Dockerfile'),
)
# A line of a private script this long, found word for word in a file that
# is given out, is reported as copied.
COPIED_LINE = 28


def _files(top):
    """Every file under top as (path, name relative to top with /)."""
    found = []
    for where, folders, names in os.walk(top):
        folders.sort()
        for name in sorted(names):
            path = os.path.join(where, name)
            found.append((path, os.path.relpath(path, top).replace(os.sep, '/')))
    return found


def _text(path, limit=8 * 1024 * 1024):
    try:
        with open(path, 'rb') as f:
            return f.read(limit).decode('utf-8', 'replace')
    except OSError:
        return ''


def is_server_only(text):
    """The mark is a line of its own, as the Standalone Builder reads it."""
    return any(line.strip() == SERVER_ONLY for line in text.replace('\r', '\n').split('\n'))


def _telling_lines(text):
    """The lines of a private script that would give it away elsewhere:
    code, not comments, long enough not to be anybody's line."""
    lines = set()
    for line in text.replace('\r', '\n').split('\n'):
        line = ' '.join(line.split())
        if len(line) < COPIED_LINE or line.startswith(('--', '#', '//', '/*', '*')):
            continue
        lines.add(line)
    return lines


def _handlers_without_return(script, names):
    """The handlers of script, among names, with no return statement in
    them (comments left out; names without regard to case)."""
    wanted = dict((n.lower(), n) for n in names)
    found = []
    for m in re.finditer(r'(?ims)^[ \t]*(?:private[ \t]+)?(?:function|command|on)[ \t]+(\w+)\b[^\n]*\n(.*?)^[ \t]*end[ \t]+\1\b',
                         script):
        if m.group(1).lower() not in wanted:
            continue
        body = re.sub(r'(?m)(--|#|//).*$', '', m.group(2))
        if not re.search(r'(?im)^[ \t]*(?:.*\bthen[ \t]+|else[ \t]+)?return\b', body):
            found.append(wanted[m.group(1).lower()])
    return found


def check(kit):
    """What is wrong with the deployment in kit, as (errors, warnings):
    lists of sentences. An error is something that would give a private
    script out, or stop the deployment from working; a warning is a
    protection that is missing."""
    errors, warnings = [], []
    site, private, client = (os.path.join(kit, name) for name in ('site', 'private', 'client'))
    if not os.path.isdir(site):
        return ['%s has no site folder' % kit], warnings
    if not os.path.isdir(private):
        return ['%s has no private folder beside site' % kit], warnings

    real_site = os.path.realpath(site)
    real_private = os.path.realpath(private)
    if (real_private + os.sep).startswith(real_site + os.sep) or real_private == real_site:
        errors.append('private is inside the site folder: the web server would hand its scripts out')

    # what the private scripts say, to look for it where it must not be
    telling = {}
    private_scripts = []
    for path, name in _files(private):
        if name.startswith('state/'):
            continue
        if os.path.basename(name) in ('beyond-remote-server.livecodescript', 'jsoncodec.livecodescript'):
            continue        # the kit's own, which anyone may read
        if name.lower().endswith(SCRIPT_SUFFIXES + ('.lc',)):
            text = _text(path)
            private_scripts.append((name, text))
            for line in _telling_lines(text):
                telling.setdefault(line, name)
    for name, text in private_scripts:
        if not is_server_only(text):
            warnings.append('private/%s is not marked "%s": the Standalone Builder would not refuse to build it '
                            'into a standalone' % (name, SERVER_ONLY))

    given_out = [(path, 'site/' + name) for path, name in _files(site)]
    if os.path.isdir(client):
        given_out += [(path, 'client/' + name) for path, name in _files(client)]
    # a folder that is a link is not walked into (os.walk), so its files
    # are not in the lists above; a web server would follow it. One that
    # leads out of the site folder, to private/ say, is refused
    for where, folders, names in os.walk(site):
        for folder in sorted(folders):
            path = os.path.join(where, folder)
            if os.path.islink(path):
                target = os.path.realpath(path)
                if not (target + os.sep).startswith(real_site + os.sep):
                    errors.append('site/%s is a link to the folder %s, outside the site folder'
                                  % (os.path.relpath(path, site).replace(os.sep, '/'), target))
    pages = []
    for path, name in given_out:
        lower = name.lower()
        base = os.path.basename(lower)
        if os.path.islink(path):
            target = os.path.realpath(path)
            if not (target + os.sep).startswith(real_site + os.sep) and name.startswith('site/'):
                errors.append('%s is a link to %s, outside the site folder' % (name, target))
                continue
        if name.startswith('site/'):
            if lower.endswith(SCRIPT_SUFFIXES):
                errors.append('%s is a script or a stack in the site folder: it belongs in private' % name)
            elif lower.endswith(LEFTOVER_SUFFIXES) or (base.startswith('.') and base not in ('.htaccess', '.well-known')):
                errors.append('%s looks like a file an editor or a tool left behind: a web server may hand it out '
                              'as text' % name)
            if lower.endswith('.lc'):
                pages.append((path, name))
        text = _text(path)
        if is_server_only(text):
            errors.append('%s is marked "%s" and is where clients can get it' % (name, SERVER_ONLY))
            continue
        if base in ('beyond-remote.js', 'beyond-remote-client.livecodescript', 'jsoncodec.livecodescript'):
            continue
        copied = [line for line in _telling_lines(text) if line in telling]
        if copied:
            errors.append('%s holds %d line%s of private/%s word for word, the first: %s'
                          % (name, len(copied), '' if len(copied) == 1 else 's', telling[copied[0]], sorted(copied)[0][:80]))

    # each page that serves calls names an application script in private
    serving = 0
    for path, name in pages:
        text = _text(path)
        if 'remoteServe' not in text:
            continue
        serving += 1
        named = [line.split('"')[1] for line in text.split('\n')
                 if line.strip().startswith(('remoteApp ', 'start using stack ')) and line.count('"') >= 2]
        for target in named:
            there = os.path.realpath(os.path.join(os.path.dirname(path), *target.split('/')))
            if not os.path.isfile(there):
                errors.append('%s names %s, which is not there' % (name, target))
            elif (there + os.sep).startswith(real_site + os.sep):
                errors.append('%s loads %s from inside the site folder' % (name, target))
        # an exposed handler that never says "return" answers with
        # whatever the engine's "the result" last held, which can be
        # something of another handler's that was never meant to go out
        exposed = []
        for line in text.split('\n'):
            if line.strip().startswith('remoteExpose ') and line.count('"') >= 2:
                exposed += [x.strip() for x in re.split(r'[,\s]+', line.split('"')[1]) if x.strip()]
        for target in named:
            there = os.path.realpath(os.path.join(os.path.dirname(path), *target.split('/')))
            if not os.path.isfile(there) or os.path.basename(there) in (
                    'beyond-remote-server.livecodescript', 'jsoncodec.livecodescript'):
                continue
            for handler in _handlers_without_return(_text(there), exposed):
                warnings.append('%s exposes %s, which never says "return": a client is answered with whatever '
                                'the engine\'s result held last' % (name, handler))
        if 'allowAppInDocumentRoot' in text:
            warnings.append('%s sets allowAppInDocumentRoot: the library will not refuse an application script '
                            'the web server can hand out' % name)
    if not serving:
        errors.append('no page of the site calls remoteServe: there is nothing for a client to call')

    if not os.path.isfile(os.path.join(site, '.htaccess')):
        warnings.append('site/.htaccess is missing: with Apache, nothing stops a script that lands in the site '
                        'folder from being handed out')
    state = os.path.join(kit, *STATE.split('/'))
    if not os.path.isdir(state):
        warnings.append('%s is missing: the library keeps its counts, sessions and sign-in tokens there' % STATE)
    elif os.name != 'nt' and os.stat(state).st_mode & 0o077:
        errors.append('%s can be read by other users of the server (mode %o): chmod 700 it and give it to the '
                      'web server\'s user' % (STATE, os.stat(state).st_mode & 0o777))
    return errors, warnings


def deploy(app, out, repo=REPO, site_path=None, engine_path=None):
    """Lays the application in app (its own site/ and private/, and
    client/ if it has one) out in out as a deployment: its files, the
    kit's libraries as this checkout has them, an empty state folder for
    the server's user alone, and web server settings with the paths
    filled in. Then checks it; returns (errors, warnings). Nothing is
    left in out when there are errors."""
    for name in ('site', 'private'):
        if not os.path.isdir(os.path.join(app, name)):
            raise KitError('%s has no %s folder' % (app, name))
    if os.path.exists(out) and os.listdir(out):
        raise KitError('%s is not empty' % out)
    inside = os.path.realpath(out) + os.sep
    if inside.startswith(os.path.realpath(app) + os.sep):
        raise KitError('%s is inside %s' % (out, app))
    made = not os.path.exists(out)
    for name in ('site', 'private', 'client'):
        src = os.path.join(app, name)
        if os.path.isdir(src):
            # the state of a deployment that ran (counts, sessions,
            # sign-in tokens) is not the application's, and is never copied
            shutil.copytree(src, os.path.join(out, name), symlinks=True,
                            ignore=(lambda where, names: ['state'] if os.path.realpath(where) == os.path.realpath(src)
                                    else []) if name == 'private' else None)
    for source, place in LIBRARIES:
        src = os.path.join(repo, *source.split('/'))
        if not os.path.isfile(src):
            raise KitError('missing %s' % source)
        dst = os.path.join(out, *place.split('/'))
        # a client is refreshed where the application has one: a site
        # with no JavaScript client is given none, nor its licence
        if place.startswith('site/') and not os.path.isfile(os.path.join(out, 'site', 'beyond-remote.js')):
            continue
        if place.startswith('client/') and not os.path.isfile(dst):
            continue
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copyfile(src, dst)
    state = os.path.join(out, *STATE.split('/'))
    os.makedirs(state, exist_ok=True)
    os.chmod(state, 0o700)
    conf = os.path.join(out, 'webserver', 'apache-site.conf')
    with open(conf, encoding='utf-8') as f:
        text = f.read()
    text = text.replace('/srv/quotes/site', site_path or os.path.abspath(os.path.join(out, 'site')).replace(os.sep, '/'))
    if engine_path:
        text = text.replace('/opt/oxt-beyond-server', engine_path)
    with open(conf, 'w', encoding='utf-8') as f:
        f.write(text)
    conf = os.path.join(out, 'webserver', 'nginx-site.conf')
    with open(conf, encoding='utf-8') as f:
        text = f.read()
    text = text.replace('/srv/quotes/site', site_path or os.path.abspath(os.path.join(out, 'site')).replace(os.sep, '/'))
    if engine_path:
        text = text.replace('/opt/oxt-beyond-server', engine_path)
    with open(conf, 'w', encoding='utf-8') as f:
        f.write(text)
    errors, warnings = check(out)
    if errors:
        if made:
            shutil.rmtree(out, ignore_errors=True)
        else:
            for name in os.listdir(out):
                path = os.path.join(out, name)
                shutil.rmtree(path, ignore_errors=True) if os.path.isdir(path) else os.remove(path)
    return errors, warnings


def report(errors, warnings, out=sys.stdout):
    for line in errors:
        print('WRONG    ' + line, file=out)
    for line in warnings:
        print('WARNING  ' + line, file=out)


# ---------------------------------------------------------------------
# probe: a deployment looked at from outside, as anyone on the network can

PROBE_TIMEOUT = 30


def _fetch(url, method='GET', body=None, headers=None, raw_path=None):
    """(status, headers as (name, value) pairs, body) of one request.
    raw_path replaces the URL's path as it is, ".." included, which a
    browser would tidy away and an attacker would not."""
    parts = urllib.parse.urlsplit(url)
    if parts.scheme not in ('http', 'https') or not parts.hostname:
        raise KitError('not an http or https address: %s' % url)
    if parts.scheme == 'https':
        conn = http.client.HTTPSConnection(parts.hostname, parts.port, timeout=PROBE_TIMEOUT,
                                           context=ssl.create_default_context())
    else:
        conn = http.client.HTTPConnection(parts.hostname, parts.port, timeout=PROBE_TIMEOUT)
    path = raw_path if raw_path is not None else (parts.path or '/') + ('?' + parts.query if parts.query else '')
    try:
        conn.putrequest(method, path, skip_accept_encoding=True)
        for k, v in (headers or {}).items():
            conn.putheader(k, v)
        if body is not None:
            conn.putheader('Content-Length', str(len(body)))
        conn.endheaders(body)
        r = conn.getresponse()
        return r.status, r.getheaders(), r.read(4 * 1024 * 1024)
    except (OSError, http.client.HTTPException) as e:
        raise KitError('%s %s: %s' % (method, url if raw_path is None else raw_path, e))
    finally:
        conn.close()


def _json(body):
    try:
        value = json.loads(body.decode('utf-8'))
    except ValueError:
        return None
    return value if isinstance(value, dict) else None


def _looks_like_script(body):
    """Whether what a request got back is a script or a stack: the page's
    own source, a script-only stack, a stack file."""
    head = body[:4096].lstrip(b'\xef\xbb\xbf \t\r\n')
    text = body.decode('utf-8', 'replace')
    return (b'<?lc' in body or b'<?rev' in body or head.startswith((b'script "', b'REVO', b'#!/bin/sh\n# MetaCard'))
            or is_server_only(text) or re.search(r'(?m)^\s*(on|command|function|private)\s+\w+', text) is not None)


def probe_paths(page_path, names):
    """Where a private file could be reachable by mistake: beside the
    page, in a private folder beside or above it, and at the top."""
    folder = page_path.rsplit('/', 1)[0]
    places = [folder, folder + '/private', folder + '/../private', '/private', '',
              folder + '/private/state', folder + '/../private/state']
    out = []
    for name in names:
        for place in places:
            path = place + '/' + urllib.parse.quote(name)
            if path not in out:
                out.append(path)
    return out


# Names that a deployment made by this kit has in private/
PROBE_NAMES = ('beyond-remote-server.livecodescript', 'jsoncodec.livecodescript')


def _probe_private(url, parts, names, kit, errors, notes):
    """Nothing private can be fetched (see probe)."""
    wanted, site_scripts = list(PROBE_NAMES), []
    for name in names:
        if name not in wanted:
            wanted.append(name)
    if kit:
        private = os.path.join(kit, 'private')
        for path, rel in _files(private) if os.path.isdir(private) else ():
            if not rel.startswith('state/') and rel not in wanted:
                wanted.append(rel)
        site = os.path.join(kit, 'site')
        for path, rel in _files(site) if os.path.isdir(site) else ():
            if rel.lower().endswith(SCRIPT_SUFFIXES):
                site_scripts.append(rel)
    page_path = parts.path or '/'
    folder = page_path.rsplit('/', 1)[0]
    # a server that answers 200 whatever is asked for says nothing by it
    status, headers, body = _fetch(url, raw_path=folder + '/private/br-probe-no-such-file.livecodescript')
    any_is_200 = status == 200
    tried = 0
    for path in probe_paths(page_path, wanted):
        tried += 1
        status, headers, body = _fetch(url, raw_path=path)
        if status == 200 and body and (_looks_like_script(body) or not any_is_200):
            errors.append('%s can be fetched (%d bytes): a private file is reachable from outside' % (path, len(body)))
    for place in (folder + '/private/', folder + '/../private/', '/private/', folder + '/private/state/'):
        tried += 1
        status, headers, body = _fetch(url, raw_path=place)
        if status == 200 and re.search(rb'(?i)index of|<a href', body):
            errors.append('%s lists its files' % place)
    for rel in site_scripts:
        tried += 1
        status, headers, body = _fetch(url, raw_path=folder + '/' + urllib.parse.quote(rel))
        if status == 200:
            errors.append('%s/%s, a script in the site folder, can be fetched' % (folder, rel))
    if not [e for e in errors if 'fetch' in e or 'lists' in e]:
        notes.append('none of %d places a private file could be reachable at gives one' % tried)


def probe(url, names=(), kit=None):
    """Looks at the deployment whose page is at url from outside, with a
    few requests that sign nobody in and change nothing. names are file
    names of private scripts to look for; kit, a local copy of the
    deployment, gives the names of everything in its private folder and
    of the scripts in its site folder. Returns (errors, warnings, notes)."""
    errors, warnings, notes = [], [], []
    parts = urllib.parse.urlsplit(url)
    if parts.scheme not in ('http', 'https') or not parts.hostname:
        raise KitError('not an http or https address: %s' % url)
    local = parts.hostname in ('127.0.0.1', 'localhost', '::1')
    if parts.scheme != 'https':
        (notes if local else errors).append(
            'the address is http, not https%s' % (' (this computer, so nothing travels)' if local else
                                                   ': passwords, cookies and every answer travel readable by anyone on the way'))
    call_headers = {'Content-Type': 'application/json', 'X-Beyond-Remote': '1'}

    def call(name, extra=None):
        h = dict(call_headers)
        h.update(extra or {})
        return _fetch(url, 'POST', json.dumps({'v': 1, 'call': name}).encode('utf-8'), h)

    # 1. it is the library that answers
    status, headers, body = call('remote.hello')
    hello = _json(body)
    if status != 200 or not hello or hello.get('ok') is not True or not isinstance(hello.get('result'), dict):
        errors.append('the page did not answer remote.hello as the server library does (status %s, %r)'
                      % (status, body[:120]))
        status, headers, body = _fetch(url)
        if _looks_like_script(body):
            errors.append('a GET of the page returns its script: the web server does not run .lc pages, and '
                          'gives the page to anyone as text')
        _probe_private(url, parts, names, kit, errors, notes)
        return errors, warnings, notes
    notes.append('the page answers, protocol %s' % hello['result'].get('protocol'))
    lower = dict((k.lower(), v) for k, v in headers)
    if 'no-store' not in lower.get('cache-control', ''):
        warnings.append('answers have no "Cache-Control: no-store": something between the server and the client '
                        'changes the headers')
    cookies = [v for k, v in headers if k.lower() == 'set-cookie' and not v.split('=', 1)[-1].startswith('EXPIRE')]
    if cookies:
        attrs = [x.strip().lower() for x in cookies[-1].split(';')[1:]]
        if 'httponly' not in attrs:
            errors.append('the session cookie is not HttpOnly: a script in the page could read it')
        if not any(x.startswith('samesite=') for x in attrs):
            errors.append('the session cookie has no SameSite')
        if parts.scheme == 'https' and 'secure' not in attrs:
            errors.append('the session cookie is not Secure over https (behind a proxy? the proxy must send '
                          'X-Forwarded-Proto, or set the secureCookies option to true)')
        if not [e for e in errors if 'cookie' in e]:
            notes.append('the session cookie is %s' % ', '.join(x for x in attrs if x.split('=')[0] in
                                                                ('httponly', 'secure', 'samesite')))

    # 2. the page is not readable, and refuses what is not a call
    status, headers, body = _fetch(url)
    if _looks_like_script(body):
        errors.append('a GET of the page returns its script')
    elif status != 405:
        warnings.append('a GET of the page is answered %s, not 405' % status)
    status, headers, body = _fetch(url, 'POST', b'{"v":1,"call":"remote.hello"}', {'Content-Type': 'application/json'})
    answer = _json(body) or {}
    if answer.get('ok') is not False:
        errors.append('a request without the X-Beyond-Remote header is answered (status %s): another site\'s '
                      'form could call the server' % status)
    status, headers, body = call('brNoSuchHandlerProbe')
    answer = _json(body) or {}
    if status != 404 or (answer.get('error') or {}).get('code') != 'no_such_call':
        errors.append('a call of a name that cannot be exposed is not refused as no_such_call (status %s, %r)'
                      % (status, body[:120]))
    status, headers, body = call('remote.hello', {'Origin': 'https://probe.invalid'})
    answer = _json(body) or {}
    allowed = dict((k.lower(), v) for k, v in headers).get('access-control-allow-origin')
    if answer.get('ok') is True or allowed:
        errors.append('a page of another site (Origin: https://probe.invalid) may call the server')
    else:
        notes.append('another site\'s page is refused')

    _probe_private(url, parts, names, kit, errors, notes)
    return errors, warnings, notes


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
    pk = sub.add_parser('pack')
    pk.add_argument('--out', required=True)
    pk.add_argument('--repo', default=REPO)
    d = sub.add_parser('deploy')
    d.add_argument('--app', required=True)
    d.add_argument('--out', required=True)
    d.add_argument('--site-path', help='where the site folder will be on the server (default: where it is written)')
    d.add_argument('--engine-path', help="the folder of OXT-Beyond Server's engine on the server")
    d.add_argument('--repo', default=REPO)
    c = sub.add_parser('check')
    c.add_argument('--kit', required=True)
    pr = sub.add_parser('probe')
    pr.add_argument('url', help="the address of the deployment's page, such as https://example.org/app/remote.lc")
    pr.add_argument('--kit', help='a copy of the deployment on this computer: its private file names are looked for')
    pr.add_argument('--name', action='append', default=[], help='the file name of a private script to look for')
    s = sub.add_parser('serve')
    s.add_argument('--kit', required=True)
    s.add_argument('--engine', required=True)
    s.add_argument('--port', type=int, default=8088)
    args = ap.parse_args(argv)
    try:
        if args.command == 'make':
            print('wrote', make(args.out, args.repo))
            return 0
        if args.command == 'pack':
            names = pack(args.out, args.repo)
            print('wrote %s (%d files)' % (args.out, len(names)))
            return 0
        if args.command in ('deploy', 'check'):
            if args.command == 'deploy':
                errors, warnings = deploy(args.app, args.out, args.repo, args.site_path, args.engine_path)
            else:
                if not os.path.isdir(args.kit):
                    raise KitError('no folder %s' % args.kit)
                errors, warnings = check(args.kit)
            report(errors, warnings)
            if errors:
                print('%d thing%s wrong%s' % (len(errors), '' if len(errors) == 1 else 's',
                                              ': nothing was written' if args.command == 'deploy' else ''))
                return 1
            print('wrote ' + args.out if args.command == 'deploy' else 'nothing wrong')
            return 0
        if args.command == 'probe':
            errors, warnings, notes = probe(args.url, args.name, args.kit)
            for line in notes:
                print('ok: ' + line)
            report(errors, warnings)
            print('%d thing%s wrong' % (len(errors), '' if len(errors) == 1 else 's') if errors else 'nothing wrong seen from outside')
            return 1 if errors else 0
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
