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

"""Keep the extensions OXT-Beyond offers the same as the xTalk Suite's.

Every extension of the suite (github.com/SethMorrowSoftware/xtalk-suite) is
meant to be in OXT-Beyond: built into the full downloads, and in Tools >
Components for a Core download. Both are made from the members of
tools/oxt/xtalk-extensions.json, which were written by hand until December
2026, so an extension that joined the suite was offered only when somebody
remembered it; twelve of the suite's thirty-three were missing by then. This
tool compares that file with the suite's own tables and brings it up to
date.

Subcommands

  status [--members-only] [--json]
         Lists the suite's extensions that OXT-Beyond does not offer, the
         members whose files in the suite are newer than the pins, and the
         suite's web libraries that the web engine does not link or has an
         older copy of ("web_libraries", which tools/web-ide/
         xtalk_web_libraries.py pins; update moves only those pinned at
         their member's own commit, with the member). Exit
         status 1 when an extension is missing; the rest alone is not a
         failure. --members-only asks only the first question, with
         a handful of requests: tag-release.yml runs it, so that no release
         leaves out an extension the suite has.
  update [--member NAME ...]
         Adds every extension that is missing, takes the newer files, and
         writes tools/oxt/xtalk-extensions.json. A member whose files are
         the same keeps its commit. Then it lists what still needs a
         person's words for each new member (README.md, the licence
         notices, the Components window's sentence and so on);
         tools/ci/tests/test_xtalk_suite_lists.py fails until each is
         there.

Where it reads. Two files at the head of the suite's main branch say what
the suite has: tools/member-registry.py (MEMBERS: every member, whether it
is an extension or an app, and its own repository) and
tools/build-lce-packages.py (PACKAGES: each extension's id, source, probe
and so on; LICENCES and VERSION_FROM). The suite's own gates hold those two
to its folders, so an extension cannot join the suite without a row there.
They are Python, and they are read, never run: only the literals of those
tables are evaluated (table()), and anything else in them stops this tool.

A member with native libraries whose src/code/MANIFEST.sha256 lists none
for a platform OXT-Beyond has is one the suite has not built yet: it is
named as waiting, and is not missing. NOT_OFFERED below is for an extension
OXT-Beyond leaves out on purpose, with the reason.

A new member is taken from the suite's repository (its files under
<member>/), as every member since curlxt is.

Only the Python 3 standard library is used.
"""

import argparse
import ast
import collections
import concurrent.futures
import hashlib
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import xtalk_extensions as xe  # noqa: E402

SUITE_REPOSITORY = 'SethMorrowSoftware/xtalk-suite'
REGISTRY = 'tools/member-registry.py'
PACKAGES = 'tools/build-lce-packages.py'

# The suite's extensions that OXT-Beyond leaves out on purpose: {member: why}.
# Empty, and meant to stay so. An entry for a member that is offered, or that
# the suite does not have, is refused.
NOT_OFFERED = {}

# The licence role of the OpenSSL text in the suite's LICENCES ('@openssl'):
# its packages download the text, and the members that need it also keep it
# in their folder, which is where the pins take it from
OPENSSL_LICENCE = 'OpenSSL-LICENSE.txt'

DOWNLOADS = 8


class SuiteError(xe.XtalkError):
    pass


# ---------------------------------------------------------------------------
# The suite's tables, read as text

class NotLiteral(Exception):
    pass


def _value(node, names, calls):
    """The value of an expression made of literals, of the names in names
    (the module's own constants) and of calls to the functions in calls."""
    if isinstance(node, ast.Constant):
        return node.value
    if isinstance(node, (ast.Tuple, ast.List)):
        items = [_value(x, names, calls) for x in node.elts]
        return tuple(items) if isinstance(node, ast.Tuple) else items
    if isinstance(node, ast.Dict):
        out = collections.OrderedDict()
        for k, v in zip(node.keys, node.values):
            if k is None:
                raise NotLiteral('a ** in a dict')
            out[_value(k, names, calls)] = _value(v, names, calls)
        return out
    if isinstance(node, ast.Name) and node.id in names:
        return names[node.id]
    if isinstance(node, ast.BinOp) and isinstance(node.op, ast.Add):
        left, right = _value(node.left, names, calls), _value(node.right, names, calls)
        if type(left) is type(right) and isinstance(left, (str, tuple, list)):
            return left + right
    if isinstance(node, ast.Call) and isinstance(node.func, ast.Name) and node.func.id in calls:
        if any(isinstance(a, ast.Starred) for a in node.args) or any(k.arg is None for k in node.keywords):
            raise NotLiteral('a * argument')
        return calls[node.func.id](*[_value(a, names, calls) for a in node.args],
                                   **{k.arg: _value(k.value, names, calls) for k in node.keywords})
    raise NotLiteral('%s at line %s' % (type(node).__name__, getattr(node, 'lineno', '?')))


def table(source, name, what, calls=None):
    """The value of the module-level table called name in source, a Python
    file of the suite. Nothing of the file is run: see _value. calls maps
    the names of the row functions a table is written with (Member, P) to
    functions of this file. Raises SuiteError for a table that is not there
    or is not made of literals."""
    calls = calls or {}
    try:
        tree = ast.parse(source)
    except (SyntaxError, ValueError) as e:
        raise SuiteError('%s cannot be read: %s' % (what, e))
    names = {}
    for node in tree.body:
        if not (isinstance(node, ast.Assign) and len(node.targets) == 1 and isinstance(node.targets[0], ast.Name)):
            continue
        target = node.targets[0].id
        try:
            value = _value(node.value, names, calls)
        except (NotLiteral, TypeError) as e:
            names.pop(target, None)
            if target == name:
                raise SuiteError('%s: %s is not the plain table this tool can read: %s. Read %s again and '
                                 'teach tools/oxt/xtalk_suite.py its new form' % (what, name, e, what))
            continue
        if target == name:
            return value
        names[target] = value
    raise SuiteError('%s has no table %s: read it again and teach tools/oxt/xtalk_suite.py where it went'
                     % (what, name))


def _member(name, title, kind, repo, native, siblings=(), mirror_note='', **more):
    return {'name': name, 'title': title, 'kind': kind, 'repository': repo, 'native': native}


def _package(kind, member, ident, main, file, probe, expect, **more):
    row = collections.OrderedDict([('kind', kind), ('member', member), ('id', ident), ('main', main),
                                   ('probe', probe), ('expect', expect)])
    row.update(more)
    return row


class Suite(object):
    """The suite at one commit. read(repository, commit, path) gives a
    file's bytes, or None when that commit has no such file."""

    def __init__(self, commit, read):
        self.commit = commit
        self._read = read
        registry = self.text(REGISTRY)
        packages = self.text(PACKAGES)
        members = table(registry, 'MEMBERS', REGISTRY, {'Member': _member})
        self.extensions = [m for m in members if m['kind'] == 'extension']
        self.packages = table(packages, 'PACKAGES', PACKAGES, {'P': _package})
        self.licences = table(packages, 'LICENCES', PACKAGES)
        self.version_from = table(packages, 'VERSION_FROM', PACKAGES)
        if not self.extensions or not self.packages:
            raise SuiteError('the suite at %s lists no extensions: nothing can be compared with that' % commit[:12])

    def read(self, path):
        return self._read(SUITE_REPOSITORY, self.commit, path)

    def text(self, path):
        data = self.read(path)
        if data is None:
            raise SuiteError('the suite at %s has no %s' % (self.commit[:12], path))
        return data.decode('utf-8')

    def names(self):
        return [m['name'] for m in self.extensions]

    def rows(self, name):
        return [r for r in self.packages if r['member'] == name]

    def native(self, name):
        """Whether the member has native libraries (a pure LCB module says
        native=False in its package row)."""
        return any(r['kind'] == 'lcb' and r.get('native', True) for r in self.rows(name))

    def libraries(self, name, platforms):
        """[(platform, file name)] of the native libraries the member has
        for those platforms, from its MANIFEST.sha256, a platform's own
        library before the ones that ship beside it."""
        data = self.read(code_manifest(name))
        return libraries_of(data, platforms, name) if data is not None else []

    def waiting(self, name, platforms):
        return self.native(name) and not self.libraries(name, platforms)


def code_manifest(name):
    return name + '/src/code/MANIFEST.sha256'


def libraries_of(manifest, platforms, token):
    listed = xe.parse_sha256_list(manifest, 'MANIFEST.sha256')
    out = [tuple(rel.split('/')) for rel in listed if rel.count('/') == 1 and rel.split('/')[0] in platforms]
    return sorted(out, key=lambda x: (platforms.index(x[0]), x[1].rsplit('.', 1)[0] != token, x[1]))


# ---------------------------------------------------------------------------
# What is missing, and what is newer

def is_offered(data, name):
    return next((m for m in data['members'] if m['name'].lower() == name.lower()), None)


class Difference(object):
    """What compare() finds: missing {member: [extension ids]}, waiting
    {member: why}, left_out {member: why}, gone [members the suite no
    longer has]."""

    def __init__(self):
        self.missing = collections.OrderedDict()
        self.waiting = collections.OrderedDict()
        self.left_out = collections.OrderedDict()
        self.gone = []


def compare(data, suite, not_offered=None):
    not_offered = NOT_OFFERED if not_offered is None else not_offered
    out = Difference()
    known = {n.lower() for n in suite.names()}
    for name in sorted(not_offered):
        if name.lower() not in known or is_offered(data, name):
            raise SuiteError('NOT_OFFERED names %s, which %s: take the entry out' % (
                name, 'OXT-Beyond offers' if is_offered(data, name) else 'the suite does not have'))
    for name in suite.names():
        rows = suite.rows(name)
        if not rows:
            raise SuiteError('the suite lists the extension %s and has no package row for it (%s, PACKAGES), so '
                             'its id and probe are not known' % (name, PACKAGES))
        member = is_offered(data, name)
        have = {e['id'].lower() for e in member['extensions']} if member else set()
        lacking = [r['id'] for r in rows if r['id'].lower() not in have]
        if not lacking:
            continue
        if name in not_offered:
            out.left_out[name] = not_offered[name]
        elif member is None and suite.waiting(name, data['platforms']):
            out.waiting[name] = 'the suite has built no library of it yet'
        else:
            out.missing[name] = lacking
    out.gone = [m['name'] for m in data['members'] if m['name'].lower() not in known]
    return out


def newer(data, suite, head, read, members=None):
    """{member name: [paths]} of the files that differ from the pins at the
    head of the repository each member is taken from, and of the libraries
    its MANIFEST.sha256 has gained or lost there. Only small files are
    read: a library's hash is the one its MANIFEST.sha256 gives. head(
    repository) is a repository's newest commit."""
    chosen = [m for m in data['members'] if members is None or m['name'].lower() in members]
    jobs = []
    for m in chosen:
        for f in m['files']:
            if f['role'] != 'library' and 'repository' not in f:
                jobs.append((m, f))
    commits = {r: head(r) for r in sorted({m['repository'] for m in chosen})}

    def one(job):
        return read(job[0]['repository'], commits[job[0]['repository']], job[1]['path'])

    with concurrent.futures.ThreadPoolExecutor(DOWNLOADS) as pool:
        bodies = list(pool.map(one, jobs))
    out = collections.OrderedDict()
    for (m, f), body in zip(jobs, bodies):
        changed = out.setdefault(m['name'], [])
        if body is None:
            raise SuiteError('%s at %s has no %s any more: its row in xtalk-extensions.json needs a person'
                             % (m['repository'], commits[m['repository']][:12], f['path']))
        if hashlib.sha256(body).hexdigest() != f['sha256']:
            changed.append(f['path'])
        if f['role'] == 'code-manifest':
            code = xe.posix_dirname(f['path'])
            pinned = {x['path'][len(code) + 1:]: x['sha256'] for x in xe.member_files(m, 'library')}
            listed = {rel: sha for rel, sha in xe.parse_sha256_list(body, f['path']).items()
                      if rel.split('/')[0] in data['platforms']}
            changed.extend(code + '/' + rel for rel in sorted(set(pinned) | set(listed))
                           if pinned.get(rel) != listed.get(rel))
    return collections.OrderedDict((k, v) for k, v in out.items() if v), commits


WEB = 'wasm32-emscripten'


def web_differences(data, suite):
    """{library name: what} for the suite's web libraries (<name>.a in a
    member's MANIFEST.sha256) that data's "web_libraries" lacks or pins
    another copy of."""
    linked = {x['name']: x['sha256'] for x in data.get('web_libraries', {}).get('libraries', [])}
    out = collections.OrderedDict()
    for name in suite.names():
        if not suite.native(name):
            continue
        manifest = suite.read(code_manifest(name))
        if manifest is None:
            continue
        for rel, sha in xe.parse_sha256_list(manifest, code_manifest(name)).items():
            if not (rel.startswith(WEB + '/') and rel.endswith('.a')):
                continue
            library = rel.rsplit('/', 1)[1][:-2]
            if library not in linked:
                out[library] = 'the suite builds it for the web, and the web engine does not link it'
            elif linked[library] != sha:
                out[library] = 'the web engine links another build of it than the suite has now'
    return out


def move_web_library(data, member, old_commit, read, log):
    """Take the web library that was pinned at member's own commit along to
    its new one, so that the web engine keeps answering the calls of the
    desktop libraries. One pinned at a commit of its own is left there."""
    for lib in data.get('web_libraries', {}).get('libraries', []):
        if (lib['name'].lower() != member['name'].lower() or lib['repository'] != member['repository']
                or lib['commit'] != old_commit or member['commit'] == old_commit):
            continue
        body = read(lib['repository'], member['commit'], lib['path'])
        if body is None:
            raise SuiteError('%s is not in %s at %s any more, and the web engine links it'
                             % (lib['path'], lib['repository'], member['commit']))
        digest = hashlib.sha256(body).hexdigest()
        log('  %s: %s' % (lib['path'], 'the same file' if digest == lib['sha256'] else
                          'a newer build: the web engine is to be tried with it'))
        lib['commit'], lib['sha256'], lib['size'] = member['commit'], digest, len(body)


# ---------------------------------------------------------------------------
# Rows for xtalk-extensions.json

def expect_of(row):
    """The one pattern a probe's value must match. The suite has a pattern
    of its own for Windows and macOS where a library names the system it is
    on (serialxt, gpioxt): any of them may answer here."""
    patterns = []
    for key in ('expect', 'expect_windows', 'expect_macos'):
        if row.get(key) and row[key] not in patterns:
            patterns.append(row[key])
    return '|'.join(patterns)


def extension_row(row, prefix):
    if row['kind'] == 'lcb':
        return collections.OrderedDict([
            ('kind', 'lcb'), ('id', row['id']), ('folder', row['id']), ('main', prefix + row['main']),
            ('probe', row['probe']), ('expect', expect_of(row))])
    return collections.OrderedDict([
        ('kind', 'lcs'), ('id', row['id']), ('folder', row['id']), ('stack', row['stack']),
        ('main', prefix + row['main']), ('title', row['title']), ('author', row['author']),
        ('requires', list(row.get('requires', []))), ('probe', row['probe']), ('expect', expect_of(row))])


def library_rows(libraries, code_dir):
    return [collections.OrderedDict([('path', '%s/%s/%s' % (code_dir, p, n)), ('role', 'library')])
            for p, n in libraries]


def licence_rows(suite, name):
    out = []
    for path, shown, extract in suite.licences.get(name, []):
        if path == '@openssl':
            path, shown = OPENSSL_LICENCE, None
        f = collections.OrderedDict([('path', '%s/%s' % (name, path)), ('role', 'licence')])
        if shown:
            f['name'] = shown
        if extract:
            f['extract'] = extract
        out.append(f)
    if not out:
        raise SuiteError('the suite names no licence file for %s (%s, LICENCES)' % (name, PACKAGES))
    return out


def licence_words(suite, name):
    """The start of a new member's "licence" field. What its libraries link
    is written by hand, after it."""
    text = suite.text('%s/LICENSE' % name)
    first = text.lstrip().split('\n', 1)[0].strip()
    if first != 'MIT License':
        raise SuiteError('%s/LICENSE begins with %r, not with the MIT License of the other members: read it '
                         'before OXT-Beyond ships the extension' % (name, first))
    m = re.search(r'^Copyright \(c\) [0-9, -]+ (.+?)\s*$', text, re.M | re.I)
    return 'MIT (%s)' % m.group(1) if m else 'MIT'


def new_member(suite, name, platforms):
    """The row of a member OXT-Beyond does not have yet, without the
    hashes, sizes, version and imports, which xtalk_extensions.pin_member
    fills in."""
    prefix = name + '/'
    version_path, pattern = suite.version_from[name]
    rows = suite.rows(name)
    sources = []
    for r in rows:
        if prefix + r['main'] not in sources:
            sources.append(prefix + r['main'])
    if prefix + version_path not in sources:
        sources.append(prefix + version_path)
    files = [collections.OrderedDict([('path', p), ('role', 'source')]) for p in sources]
    if suite.native(name):
        files.append(collections.OrderedDict([('path', code_manifest(name)), ('role', 'code-manifest')]))
        files.extend(library_rows(suite.libraries(name, platforms), prefix + 'src/code'))
    files.extend(licence_rows(suite, name))
    return collections.OrderedDict([
        ('name', name), ('repository', SUITE_REPOSITORY), ('commit', ''), ('version', ''),
        ('version_from', collections.OrderedDict([('path', prefix + version_path), ('pattern', pattern)])),
        ('licence', licence_words(suite, name)),
        ('files', files), ('extensions', [extension_row(r, prefix) for r in rows])])


def extend_member(suite, member, name, platforms, manifest):
    """Bring the row of a member OXT-Beyond has up to the suite's: the
    extensions it gained, with their source files, and the libraries its
    MANIFEST.sha256 (the bytes in manifest) lists now."""
    prefix = name + '/' if member['repository'].lower() == SUITE_REPOSITORY.lower() else ''
    have = {e['id'].lower() for e in member['extensions']}
    paths = {f['path'] for f in member['files']}
    for r in suite.rows(name):
        if r['id'].lower() in have:
            continue
        row = extension_row(r, prefix)
        member['extensions'].append(row)
        if row['main'] not in paths:
            last = max(i for i, f in enumerate(member['files']) if f['role'] == 'source')
            member['files'].insert(last + 1, collections.OrderedDict([('path', row['main']), ('role', 'source')]))
            paths.add(row['main'])
    cm = xe.member_files(member, 'code-manifest')
    if not cm:
        return
    code = xe.posix_dirname(cm[0]['path'])
    wanted = library_rows(libraries_of(manifest, platforms, name), code)
    old = {f['path']: f for f in xe.member_files(member, 'library')}
    if set(old) == {f['path'] for f in wanted}:
        return
    at = member['files'].index(cm[0]) + 1
    rest = [f for f in member['files'] if f['role'] != 'library']
    member['files'][:] = rest[:at] + [old.get(f['path'], f) for f in wanted] + rest[at:]


# What a new member still needs, that no table of the suite can give it.
# tools/ci/tests/test_xtalk_suite_lists.py holds the first five to the
# manifest, tools/ci/tests/test_pages_extensions.py the card,
# tools/ci/tests/test_android_xtalk.py the Android test, and
# tools/ci/tests/test_platform_matrix.py the last.
BY_HAND = (
    ('tools/oxt/xtalk-extensions.json', '"licence": what its native libraries link, after the MIT line'),
    ('tools/oxt/components.py', 'MEMBER_ABOUT: the sentence the Components window shows'),
    ('README.md', '"xTalk Suite extensions": its row in the table'),
    ('THIRD-PARTY-NOTICES.md', '"xTalk Suite extensions": its row, from its LICENSE and THIRD-PARTY-LICENSES.md'),
    ('ide/Extensions/org.openxtalk.plugin.xtalkassistant/xtalk-guide.md',
     'the start of its handlers\' names (the guide is almost as long as it may be: shorten something for it)'),
    ('tools/pages/build_pages.py', 'EXTENSIONS: its card on the website\'s extensions page'),
    ('tools/ci/android_check.py', 'for one with Android libraries, its functional test (XTALK_TESTS), written in '
                                  'tools/ci/android-xtalk-tests.livecodescript'),
    ('tools/ci/platform-matrix.json', 'an exception for a library that needs a newer system than the others, and '
                                      'its line in README.md'),
)


# ---------------------------------------------------------------------------
# Commands

def github(log):
    """(head, read) that ask GitHub, each answer kept for the run."""
    heads, files = {}, {}

    def head(repository):
        if repository not in heads:
            heads[repository] = xe.resolve_commit(repository, 'HEAD', log)
        return heads[repository]

    def read(repository, commit, path):
        key = (repository, commit, path)
        if key not in files:
            try:
                files[key] = xe._http_get(xe.RAW_URL % (repository, commit, xe.urllib.parse.quote(path)), log)
            except xe.HttpError as e:
                if e.code != 404:
                    raise
                files[key] = None
        return files[key]

    return head, read


def cmd_status(args, log=print, source=None):
    head, read = source or github(lambda text: print(text, file=sys.stderr))
    data = xe.load_manifest(args.manifest)
    suite = Suite(head(SUITE_REPOSITORY), read)
    found = compare(data, suite)
    changed, web = collections.OrderedDict(), collections.OrderedDict()
    if not args.members_only:
        changed, _ = newer(data, suite, head, read)
        web = web_differences(data, suite)
    if args.json:
        log(json.dumps({'suite': suite.commit, 'missing': found.missing, 'waiting': found.waiting,
                        'left_out': found.left_out, 'gone': found.gone, 'newer': changed,
                        'web': web}, indent=2))
        return 1 if found.missing else 0
    offered = [n for n in suite.names() if n not in found.missing and is_offered(data, n)]
    log('The xTalk Suite at %s has %d extensions; OXT-Beyond offers %d of them.'
        % (suite.commit[:12], len(suite.names()), len(offered)))
    for name, ids in found.missing.items():
        log('MISSING  %s (%s)' % (name, ', '.join(ids)))
    for name, why in found.waiting.items():
        log('waiting  %s: %s' % (name, why))
    for name, why in found.left_out.items():
        log('left out %s: %s' % (name, why))
    for name in found.gone:
        log('note     %s is no longer an extension of the suite' % name)
    for name, paths in changed.items():
        log('newer    %s: %s' % (name, ', '.join(paths)))
    for name, what in web.items():
        log('web      %s: %s' % (name, what))
    if found.missing or changed:
        log('Bring them in with: python3 tools/oxt/xtalk_suite.py update')
    return 1 if found.missing else 0


def cmd_update(args, log=print, source=None):
    head, read = source or github(log)
    data = xe.load_manifest(args.manifest)
    with open(args.manifest, encoding='utf-8') as f:
        before = f.read()
    suite = Suite(head(SUITE_REPOSITORY), read)
    found = compare(data, suite)
    wanted = {n.lower() for n in args.member} if args.member else None
    if wanted:
        unknown = wanted - {n.lower() for n in suite.names()} - {m['name'].lower() for m in data['members']}
        if unknown:
            raise SuiteError('unknown member: %s' % ', '.join(sorted(unknown)))
    changed, commits = newer(data, suite, head, read, wanted)
    cache = None if args.no_cache else xe.cache_dir(args.repo, args.cache)
    added = []
    for name in suite.names():
        if wanted is not None and name.lower() not in wanted:
            continue
        member = is_offered(data, name)
        if member is None:
            if name not in found.missing:
                continue
            log('%s: new, from %s at %s' % (name, SUITE_REPOSITORY, suite.commit[:12]))
            member = new_member(suite, name, data['platforms'])
            data['members'].append(member)
            added.append(name)
            commit = suite.commit
        elif member['name'] in changed or name in found.missing:
            commit = commits[member['repository']]
            log('%s: newer files at %s' % (member['name'], commit[:12]))
            cm = xe.member_files(member, 'code-manifest')
            manifest = read(member['repository'], commit, cm[0]['path']) if cm else b''
            extend_member(suite, member, name, data['platforms'], manifest)
        else:
            continue
        old_commit = member['commit']
        xe.pin_member(data, member, commit, cache, log)
        move_web_library(data, member, old_commit, read, log)
        log('  version %s' % member['version'])
    xe.validate(data, args.manifest)
    if xe.dump_manifest(data) == before:
        log('%s has every extension of the suite, at its newest files' % args.manifest)
        return 0
    xe.write_manifest(args.manifest, data)
    log('rewrote %s; review and commit it' % args.manifest)
    if added:
        log('\nNew: %s. Still to be written for each:' % ', '.join(added))
        for path, what in BY_HAND:
            log('  %s: %s' % (path, what))
        log('BUILDING.md, "Every extension of the suite", says more.')
    return 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0],
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--manifest', default=xe.DEFAULT_MANIFEST, help='default: tools/oxt/xtalk-extensions.json')
    parser.add_argument('--repo', help='repository root (default: the one this file is in)')
    sub = parser.add_subparsers(dest='command', required=True)
    p = sub.add_parser('status', help='what the suite has and OXT-Beyond does not')
    p.add_argument('--members-only', action='store_true', help='do not look for newer files of the members it has')
    p.add_argument('--json', action='store_true')
    p.set_defaults(run=cmd_status)
    p = sub.add_parser('update', help='add what is missing and take newer files')
    p.add_argument('--member', action='append', metavar='NAME', help='only this member (repeatable)')
    p.add_argument('--cache', help='keep the downloads in this folder (default: as xtalk_extensions.py)')
    p.add_argument('--no-cache', action='store_true')
    p.set_defaults(run=cmd_update)
    args = parser.parse_args(argv)
    try:
        return args.run(args)
    except xe.XtalkError as e:
        print('error: %s' % e, file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
