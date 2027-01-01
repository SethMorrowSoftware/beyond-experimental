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

"""tools/oxt/xtalk_suite.py: it compares the extensions OXT-Beyond offers
with the xTalk Suite's own tables and brings the manifest up to date. Here
it reads a small made-up suite instead of GitHub. No network.

  python3 -m unittest discover -s tools/ci/tests
"""

import argparse
import hashlib
import json
import os
import shutil
import sys
import tempfile
import unittest
from unittest import mock

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
sys.path.insert(0, os.path.join(REPO, 'tools', 'oxt'))

import xtalk_extensions as xe  # noqa: E402
import xtalk_suite as xs  # noqa: E402

SUITE = xs.SUITE_REPOSITORY
HEAD = 'a' * 40
OLD = 'b' * 40
OWN = 'SethMorrowSoftware/Alpha'
OWN_HEAD = 'c' * 40
PLATFORMS = ['x86_64-linux', 'universal-mac']

REGISTRY = '''
OWNER = "SethMorrowSoftware"


class Member(object):
    def __init__(self, *args, **more):
        raise SystemExit("this file is read, never run")


MEMBERS = [
    Member("alpha", "Alpha", "extension", OWNER + "/Alpha", native=True, siblings=[], mirror_note="a "
           "note"),
    Member("beta", "beta", "extension", OWNER + "/beta", native=True),
    Member("gamma", "gamma", "extension", OWNER + "/gamma", native=False),
    Member("game", "Game", "app", OWNER + "/game", native=False),
]
COUNT = len(MEMBERS)
'''
PACKAGES = '''
import os
HERE = os.path.dirname(__file__)
LCB_VERSION = r'^metadata version is "([^"]+)"'
VERSION_FROM = {
    'alpha': ('src/alpha.lcb', LCB_VERSION),
    'beta': ('src/beta.lcb', LCB_VERSION),
    'gamma': ('src/gamma.livecodescript', r'constant kVersion = "([^"]+)"'),
}
LICENCES = {
    'alpha': [('LICENSE', None, None)],
    'beta': [('LICENSE', None, None), ('src/vendor/code.c', 'code-NOTICE.txt', 'leading-comment')],
    'gamma': [('LICENSE', None, None)],
}
PACKAGES = [
    P('lcb', 'alpha', 'org.x.alpha', 'src/alpha.lcb', 'alpha', 'alVersion()', '^1$'),
    P('lcb', 'beta', 'org.x.beta', 'src/beta.lcb', 'beta', 'beVersion()', '^beta; Linux$',
      expect_windows='^beta; Windows$', expect_macos='^beta; macOS$'),
    P('lcs', 'beta', 'betaHelpers', 'src/h.livecodescript', 'beta-helpers', 'beHelp()', '^1$',
      stack='betaHelpers', title='beta helpers', author='The authors', requires=['org.x.beta']),
    P('lcs', 'gamma', 'gamma', 'src/gamma.livecodescript', 'gamma', 'gaVersion()', '^gamma',
      stack='gamma', title='gamma', author='The authors', requires=[]),
]
'''
MIT = b'MIT License\n\nCopyright (c) 2026 The authors\n\nPermission is hereby granted\n'


def sha(body):
    return hashlib.sha256(body).hexdigest()


def lcb(name, version='1.0.0'):
    return ('library org.x.%s\nmetadata version is "%s"\nend library\n' % (name, version)).encode()


class FakeGitHub(object):
    """The files of the made-up repositories, {(repository, commit): {path:
    bytes}}, given to the tool in the place of GitHub."""

    def __init__(self):
        self.heads = {SUITE: HEAD, OWN: OWN_HEAD}
        self.files = {(SUITE, HEAD): {}, (OWN, OLD): {}, (OWN, OWN_HEAD): {}}
        self.asked = []
        suite = self.files[(SUITE, HEAD)]
        suite[xs.REGISTRY] = REGISTRY.encode()
        suite[xs.PACKAGES] = PACKAGES.encode()
        for prefix, where, name in (('alpha/', suite, 'alpha'), ('beta/', suite, 'beta'),
                                    ('', self.files[(OWN, OLD)], 'alpha'), ('', self.files[(OWN, OWN_HEAD)], 'alpha')):
            where[prefix + 'src/%s.lcb' % name] = lcb(name)
            where[prefix + 'LICENSE'] = MIT
            self.libraries(where, prefix, {'x86_64-linux/%s.so' % name: b'linux ' + name.encode(),
                                           'universal-mac/%s.dylib' % name: b'mac ' + name.encode()})
        suite['beta/src/h.livecodescript'] = b'script "betaHelpers"\n'
        suite['beta/src/vendor/code.c'] = b'/* code: its notice */\nint x;\n'
        suite['gamma/src/gamma.livecodescript'] = b'script "gamma"\nconstant kVersion = "0.3.0"\n'
        suite['gamma/LICENSE'] = MIT

    @staticmethod
    def libraries(where, prefix, built, listed=None):
        code = prefix + 'src/code/'
        for path in [p for p in where if p.startswith(code)]:
            del where[path]
        where.update({code + rel: body for rel, body in built.items()})
        where[code + 'MANIFEST.sha256'] = ''.join(
            '%s  %s\n' % (sha(body), rel) for rel, body in sorted((listed or built).items())).encode()

    def head(self, repository):
        return self.heads[repository]

    def read(self, repository, commit, path):
        self.asked.append((repository, commit, path))
        return self.files[(repository, commit)].get(path)

    def http_get(self, url, log):
        prefix = 'https://raw.githubusercontent.com/'
        owner, name, commit, path = url[len(prefix):].split('/', 3)
        return self.files[(owner + '/' + name, commit)][path]


def alpha_row():
    """Alpha as the manifest offers it, from its own repository at OLD."""
    return {'name': 'Alpha', 'repository': OWN, 'commit': OLD, 'version': '1.0.0',
            'version_from': {'path': 'src/alpha.lcb', 'pattern': r'^metadata version is "([^"]+)"'},
            'licence': 'MIT (The authors)',
            'files': [{'path': 'src/alpha.lcb', 'role': 'source'},
                      {'path': 'src/code/MANIFEST.sha256', 'role': 'code-manifest'},
                      {'path': 'src/code/x86_64-linux/alpha.so', 'role': 'library'},
                      {'path': 'src/code/universal-mac/alpha.dylib', 'role': 'library'},
                      {'path': 'LICENSE', 'role': 'licence'}],
            'extensions': [{'kind': 'lcb', 'id': 'org.x.alpha', 'folder': 'org.x.alpha', 'main': 'src/alpha.lcb',
                            'probe': 'alVersion()', 'expect': '^1$'}]}


class SuiteCase(unittest.TestCase):
    def setUp(self):
        self.hub = FakeGitHub()
        self.dir = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.dir)
        self.manifest = os.path.join(self.dir, 'manifest.json')
        row = alpha_row()
        for f in row['files']:
            body = self.hub.files[(OWN, OLD)][f['path']]
            f.update(sha256=sha(body), size=len(body))
        self.write({'comment': [], 'platforms': PLATFORMS, 'members': [row]})
        patch = mock.patch.object(xe, '_http_get', side_effect=self.hub.http_get)
        patch.start()
        self.addCleanup(patch.stop)

    def write(self, data):
        xe.write_manifest(self.manifest, data)

    def data(self):
        return xe.load_manifest(self.manifest)

    def suite(self):
        return xs.Suite(HEAD, self.hub.read)

    def run_command(self, command, **args):
        said = []
        args = argparse.Namespace(**dict({'manifest': self.manifest, 'repo': None, 'members_only': False,
                                          'json': False, 'member': None, 'cache': None, 'no_cache': True}, **args))
        code = command(args, said.append, (self.hub.head, self.hub.read))
        return code, '\n'.join(said)


class Tables(SuiteCase):
    def test_the_suites_tables_are_read_and_not_run(self):
        # The registry's own Member would stop the program, and the other
        # file's P and os are not there
        suite = self.suite()
        self.assertEqual(suite.names(), ['alpha', 'beta', 'gamma'])
        self.assertEqual([r['id'] for r in suite.rows('beta')], ['org.x.beta', 'betaHelpers'])
        self.assertTrue(suite.native('alpha'))
        self.assertFalse(suite.native('gamma'))

    def test_a_table_that_is_no_longer_literal_stops_it(self):
        for source, why in (('MEMBERS = [make(x) for x in range(3)]', 'ListComp'), ('MEMBERS = load()', 'Call'),
                            ('OTHER = 1', 'has no table MEMBERS'), ('MEMBERS = [', 'cannot be read')):
            with self.assertRaisesRegex(xs.SuiteError, why):
                xs.table(source, 'MEMBERS', 'a.py', {'Member': xs._member})

    def test_a_suite_without_extensions_is_not_believed(self):
        # an empty answer would read as "nothing is missing"
        self.hub.files[(SUITE, HEAD)][xs.REGISTRY] = b'MEMBERS = []\n'
        with self.assertRaisesRegex(xs.SuiteError, 'lists no extensions'):
            self.suite()

    def test_an_extension_without_a_package_row_stops_it(self):
        text = PACKAGES.replace("P('lcs', 'gamma', 'gamma'", "P('lcs', 'delta', 'gamma'")
        self.hub.files[(SUITE, HEAD)][xs.PACKAGES] = text.encode()
        with self.assertRaisesRegex(xs.SuiteError, 'gamma and has no package row'):
            xs.compare(self.data(), self.suite())


class Status(SuiteCase):
    def test_what_is_missing_fails(self):
        code, out = self.run_command(xs.cmd_status)
        self.assertEqual(code, 1)
        self.assertIn('has 3 extensions; OXT-Beyond offers 1 of them', out)
        self.assertIn('MISSING  beta (org.x.beta, betaHelpers)', out)
        self.assertIn('MISSING  gamma (gamma)', out)
        # an app of the suite is not an extension
        self.assertNotIn('game', out)

    def test_members_only_reads_the_tables_alone(self):
        # what tag-release.yml runs: few requests, and no look at the pins
        code, out = self.run_command(xs.cmd_status, members_only=True)
        self.assertEqual(code, 1)
        self.assertNotIn(OWN, {repository for repository, _, _ in self.hub.asked})

    def test_nothing_missing_passes_and_newer_files_are_named(self):
        self.run_command(xs.cmd_update)
        code, out = self.run_command(xs.cmd_status)
        self.assertEqual(code, 0, out)
        self.assertNotIn('newer', out)
        self.hub.files[(OWN, OWN_HEAD)]['src/alpha.lcb'] = lcb('alpha', '1.1.0')
        code, out = self.run_command(xs.cmd_status)
        self.assertEqual(code, 0, out)
        self.assertIn('newer    Alpha: src/alpha.lcb', out)

    def test_an_extension_a_member_gained_is_missing(self):
        text = PACKAGES.replace("    P('lcs', 'gamma'", "    P('lcs', 'alpha', 'alphaHelpers', 'src/a.livecodescript', "
                                "'a', 'x()', '^1$', stack='alphaHelpers', title='a', author='a'),\n    P('lcs', 'gamma'")
        self.hub.files[(SUITE, HEAD)][xs.PACKAGES] = text.encode()
        found = xs.compare(self.data(), self.suite())
        self.assertEqual(found.missing['alpha'], ['alphaHelpers'])

    def test_one_the_suite_has_not_built_waits(self):
        # no library for a platform OXT-Beyond has: nothing to offer yet
        for listed in ({}, {'wasm32-emscripten/beta.a': b'web'}):
            self.hub.libraries(self.hub.files[(SUITE, HEAD)], 'beta/', listed)
            found = xs.compare(self.data(), self.suite())
            self.assertEqual(list(found.waiting), ['beta'])
            self.assertEqual(list(found.missing), ['gamma'])

    def test_left_out_on_purpose(self):
        found = xs.compare(self.data(), self.suite(), {'beta': 'a reason', 'gamma': 'another'})
        self.assertEqual((dict(found.left_out), dict(found.missing)), ({'beta': 'a reason', 'gamma': 'another'}, {}))
        # a reason that outlived its extension is refused, so that it
        # cannot hide the next one of that name
        for name, why in (('alpha', 'which OXT-Beyond offers'), ('omega', 'which the suite does not have')):
            with self.assertRaisesRegex(xs.SuiteError, why):
                xs.compare(self.data(), self.suite(), {name: 'a reason'})

    def test_a_member_the_suite_no_longer_has_is_a_note(self):
        self.hub.files[(SUITE, HEAD)][xs.REGISTRY] = REGISTRY.replace('"alpha", "Alpha", "extension"',
                                                                      '"alpha", "Alpha", "app"').encode()
        code, out = self.run_command(xs.cmd_status, members_only=True)
        self.assertIn('Alpha is no longer an extension of the suite', out)

    def test_the_suites_web_libraries(self):
        self.run_command(xs.cmd_update)
        suite_files = self.hub.files[(SUITE, HEAD)]
        built = {'x86_64-linux/beta.so': b'linux beta', 'universal-mac/beta.dylib': b'mac beta',
                 'wasm32-emscripten/beta.a': b'web beta'}
        self.hub.libraries(suite_files, 'beta/', built)
        self.assertEqual(list(xs.web_differences(self.data(), self.suite())), ['beta'])
        code, out = self.run_command(xs.cmd_status)
        self.assertEqual(code, 0, out)
        self.assertIn('web      beta: the suite builds it for the web, and the web engine does not link it', out)
        data = self.data()
        data['web_libraries'] = {'libraries': [{'name': 'beta', 'sha256': sha(b'web beta')}]}
        self.assertEqual(xs.web_differences(data, self.suite()), {})
        data['web_libraries']['libraries'][0]['sha256'] = sha(b'older')
        self.assertIn('another build', xs.web_differences(data, self.suite())['beta'])

    def test_json(self):
        code, out = self.run_command(xs.cmd_status, json=True)
        self.assertEqual(code, 1)
        self.assertEqual(json.loads(out)['missing'], {'beta': ['org.x.beta', 'betaHelpers'], 'gamma': ['gamma']})


class Update(SuiteCase):
    def test_new_members_are_added_whole(self):
        code, out = self.run_command(xs.cmd_update)
        self.assertEqual(code, 0)
        data = self.data()
        self.assertEqual([m['name'] for m in data['members']], ['Alpha', 'beta', 'gamma'])
        beta, gamma = data['members'][1:]
        self.assertEqual((beta['repository'], beta['commit'], beta['version']), (SUITE, HEAD, '1.0.0'))
        self.assertEqual([(f['role'], f['path']) for f in beta['files']], [
            ('source', 'beta/src/beta.lcb'), ('source', 'beta/src/h.livecodescript'),
            ('code-manifest', 'beta/src/code/MANIFEST.sha256'),
            ('library', 'beta/src/code/x86_64-linux/beta.so'), ('library', 'beta/src/code/universal-mac/beta.dylib'),
            ('licence', 'beta/LICENSE'), ('licence', 'beta/src/vendor/code.c')])
        self.assertEqual(beta['files'][-1]['name'], 'code-NOTICE.txt')
        self.assertEqual(beta['files'][-1]['extract'], 'leading-comment')
        self.assertEqual(beta['files'][3]['sha256'], sha(b'linux beta'))
        self.assertEqual(beta['licence'], 'MIT (The authors)')
        # each system's own answer to the probe is one
        self.assertEqual(beta['extensions'][0]['expect'], '^beta; Linux$|^beta; Windows$|^beta; macOS$')
        self.assertEqual(beta['extensions'][1]['requires'], ['org.x.beta'])
        self.assertEqual((gamma['version'], [f['role'] for f in gamma['files']]), ('0.3.0', ['source', 'licence']))
        # and what a person still writes is said
        for path, _ in xs.BY_HAND:
            self.assertIn(path, out)

    def test_a_member_that_did_not_change_keeps_its_commit(self):
        self.run_command(xs.cmd_update)
        self.assertEqual(self.data()['members'][0]['commit'], OLD)
        with open(self.manifest, encoding='utf-8') as f:
            before = f.read()
        code, out = self.run_command(xs.cmd_update)
        self.assertEqual(code, 0)
        self.assertIn('has every extension of the suite, at its newest files', out)
        with open(self.manifest, encoding='utf-8') as f:
            self.assertEqual(f.read(), before)

    def test_newer_files_move_the_pin(self):
        newer = self.hub.files[(OWN, OWN_HEAD)]
        newer['src/alpha.lcb'] = lcb('alpha', '1.1.0')
        # a rebuilt library, and one for a file of its own beside it
        self.hub.libraries(newer, '', {'x86_64-linux/alpha.so': b'rebuilt', 'universal-mac/alpha.dylib': b'mac alpha',
                                       'x86_64-linux/second.so': b'second'})
        self.run_command(xs.cmd_update, member=['ALPHA'])
        data = self.data()
        self.assertEqual([m['name'] for m in data['members']], ['Alpha'])
        alpha = data['members'][0]
        self.assertEqual((alpha['commit'], alpha['version']), (OWN_HEAD, '1.1.0'))
        self.assertEqual({f['path']: f['sha256'] for f in alpha['files'] if f['role'] == 'library'}, {
            'src/code/x86_64-linux/alpha.so': sha(b'rebuilt'), 'src/code/x86_64-linux/second.so': sha(b'second'),
            'src/code/universal-mac/alpha.dylib': sha(b'mac alpha')})

    def test_a_web_library_goes_with_the_member_it_was_pinned_with(self):
        path = 'src/code/wasm32-emscripten/alpha.a'
        def pin(commit):
            data = self.data()
            data['web_libraries'] = {'libraries': [{'name': 'alpha', 'repository': OWN, 'commit': commit, 'path': path,
                                                    'sha256': sha(b'web'), 'size': 3, 'emscripten': '6.0.12'}]}
            xe.write_manifest(self.manifest, data)
            return data
        self.hub.files[(OWN, OWN_HEAD)][path] = b'web, rebuilt'
        for commit, after in ((OLD, (OWN_HEAD, sha(b'web, rebuilt'), 12)), ('d' * 40, ('d' * 40, sha(b'web'), 3))):
            data = pin(commit)
            member = dict(data['members'][0], commit=OWN_HEAD)
            xs.move_web_library(data, member, OLD, self.hub.read, lambda line: None)
            lib = data['web_libraries']['libraries'][0]
            self.assertEqual((lib['commit'], lib['sha256'], lib['size']), after)
        del self.hub.files[(OWN, OWN_HEAD)][path]
        with self.assertRaisesRegex(xs.SuiteError, 'the web engine links it'):
            xs.move_web_library(pin(OLD), member, OLD, self.hub.read, lambda line: None)

    def test_an_extension_a_member_gained_is_added_to_it(self):
        text = PACKAGES.replace("    P('lcs', 'gamma'", "    P('lcs', 'alpha', 'alphaHelpers', 'src/a.livecodescript', "
                                "'a', 'x()', '^1$', stack='alphaHelpers', title='a', author='a'),\n    P('lcs', 'gamma'")
        self.hub.files[(SUITE, HEAD)][xs.PACKAGES] = text.encode()
        self.hub.files[(OWN, OWN_HEAD)]['src/a.livecodescript'] = b'script "alphaHelpers"\n'
        self.run_command(xs.cmd_update, member=['alpha'])
        alpha = self.data()['members'][0]
        self.assertEqual([e['id'] for e in alpha['extensions']], ['org.x.alpha', 'alphaHelpers'])
        # in its own repository, so without the suite's folder
        self.assertEqual(alpha['extensions'][1]['main'], 'src/a.livecodescript')
        self.assertIn('src/a.livecodescript', [f['path'] for f in alpha['files'] if f['role'] == 'source'])

    def test_a_licence_that_is_not_the_mit_one_stops_it(self):
        self.hub.files[(SUITE, HEAD)]['gamma/LICENSE'] = b'Some Other License\n'
        with self.assertRaisesRegex(xs.SuiteError, 'gamma/LICENSE begins with'):
            self.run_command(xs.cmd_update)
        # and nothing was written
        self.assertEqual([m['name'] for m in self.data()['members']], ['Alpha'])

    def test_an_unknown_member(self):
        with self.assertRaisesRegex(xs.SuiteError, 'unknown member: omega'):
            self.run_command(xs.cmd_update, member=['omega'])


if __name__ == '__main__':
    unittest.main()
