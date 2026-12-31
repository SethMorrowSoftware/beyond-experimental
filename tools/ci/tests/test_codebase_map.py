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
"""The codebase map (tools/codebase-map): the engine's layers and files on it,
which product it says it is of, and that its page is a whole one. How often it
draws is held by test_pages_at_rest.py.

  python3 -m unittest discover -s tools/ci/tests
"""

import contextlib
import io
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
import unittest.mock

import yaml

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
MAP = os.path.join(REPO, 'tools', 'codebase-map')
sys.path.insert(0, MAP)
import build_map  # noqa: E402
import engine_layers  # noqa: E402

LICENCE = '/* Copyright (C) 2026 OXT-Beyond contributors.\n\nThis file is part of OXT-Beyond.  */\n\n'


def read(*path):
    with open(os.path.join(REPO, *path), encoding='utf-8') as f:
        return f.read()


def uses(**wanted):
    """{file: {other: names}} from exec='oxterror': exec.cpp uses oxterror.cpp."""
    found = dict((name + '.cpp', dict((o + '.cpp', ['_Z4used' + o]) for o in others.split()))
                 for name, others in wanted.items())
    for others in list(found.values()):
        for other in others:
            found.setdefault(other, {})
    return found


# A small engine with a file or two in most of the layers
ENGINE = dict(oxterror='', exec='oxterror', uidc='exec', sockets='', object='uidc', control='object', field='control',
              image='control', card='field image cardhelp', cardhelp='card', stack='card', dispatch='stack',
              stackfile='dispatch', chunk='stackfile execengine', execengine='chunk', cmds='chunk', mode='sockets')


class Layers(unittest.TestCase):

    def stand(self, graph):
        said = []
        found, takes = engine_layers.layers(graph, said.append)
        return dict((y['title'], y['files']) for y in found), takes, said

    def test_a_file_stands_where_the_highest_that_it_needs_does(self):
        found, takes, said = self.stand(uses(**ENGINE))
        self.assertEqual(list(found.items()), [
            ('Script language', ['exec.cpp', 'oxterror.cpp']),
            ('Services', ['mode.cpp', 'sockets.cpp', 'uidc.cpp']),
            ('What all objects derive from', ['object.cpp']),
            ('What all controls share', ['control.cpp']),
            ('Fields and their text', ['field.cpp']),
            ('Images, graphics, players, clips', ['image.cpp']),
            ('Groups, buttons, cards', ['card.cpp', 'cardhelp.cpp']),
            ('Stacks and their windows', ['stack.cpp']),
            ('The dispatcher', ['dispatch.cpp']),
            ('Stack files', ['stackfile.cpp']),
            ('Chunks', ['chunk.cpp', 'execengine.cpp']),
            ('Commands, events and start', ['cmds.cpp'])])
        self.assertEqual(takes['exec.cpp'], 2)
        self.assertEqual(takes['card.cpp'], 9)
        # there is no widget.cpp here, and it says so
        self.assertEqual(said, ['engine layers: widget.cpp is not in the build; its layer is left out '
                                '(LAYERS in engine_layers.py)'])

    def test_layers_that_need_each_other_are_one(self):
        # an image that needs a card pulls all between them into one layer
        found, _, said = self.stand(uses(**dict(ENGINE, field='control stack')))
        self.assertIn('no longer stand above what is named before them: image.cpp, card.cpp, stack.cpp', said[-1])
        title = [t for t in found if t.startswith('Fields')]
        self.assertEqual(title, ['Fields and their text + images, graphics, players, clips + groups, buttons, cards '
                                 '+ stacks and their windows'])
        self.assertEqual(found[title[0]], ['card.cpp', 'cardhelp.cpp', 'field.cpp', 'image.cpp', 'stack.cpp'])
        self.assertEqual(found['The dispatcher'], ['dispatch.cpp'])

    def test_each_layer_is_named_by_a_file_of_the_engine(self):
        # when one of these is renamed, LAYERS in engine_layers.py has to know
        for anchor, title, what in engine_layers.LAYERS:
            if anchor.endswith('.cpp'):
                self.assertTrue(os.path.exists(os.path.join(REPO, 'engine', 'src', anchor)), anchor)
            self.assertTrue(what.endswith('.'), title)
        for name in engine_layers.TOP:
            self.assertIn(name, [a for a, _, _ in engine_layers.LAYERS])

    def test_names_without_their_arguments(self):
        for name, wanted in [
                ('OXTStack::close()', 'OXTStack::close'),
                ('OXTEventQueuePost(OXTEvent*)', 'OXTEventQueuePost'),
                ('vtable for OXTCard', 'OXTCard'),
                ('OXTAutoArray<char, void (*)(char*)>::~OXTAutoArray()', 'OXTAutoArray<char, void (*)(char*)>::~OXTAutoArray'),
                ('OXTRectangle::operator()(int) const', 'OXTRectangle::operator()'),
                ('(anonymous namespace)::find(int)', '(anonymous namespace)::find'),
                ('OXTdebug', 'OXTdebug')]:
            self.assertEqual(engine_layers.without_arguments(name), wanted)


class WhatAFileSays(unittest.TestCase):

    def test_the_first_comment_of_a_header(self):
        said = engine_layers.own_words(
            LICENCE + '/* Modified in 2026. */\n#ifndef X_H\n#define X_H\n\n#include "a.h"\nclass OXTStack;\n\n'
            '// Which stack is the defaultStack, and who has set it. Every part of the\n'
            '// engine asks here.\n//\n// More.\nclass X {};\n')
        self.assertEqual(said, 'Which stack is the defaultStack, and who has set it. Every part of the engine asks here.')

    def test_code_before_a_comment_is_not_about_the_file(self):
        self.assertEqual(engine_layers.own_words(LICENCE + 'int one;\n// What this one does is count.\nint two;\n'), '')
        self.assertEqual(engine_layers.own_words(LICENCE + '// TODO this is not said of a file.\nint two;\n'), '')
        self.assertEqual(engine_layers.own_words(''), '')

    def test_only_whole_sentences(self):
        self.assertEqual(engine_layers.sentences('One is here. Two is too. Three.', 25), 'One is here. Two is too.')
        self.assertEqual(engine_layers.sentences('One is here. These are left:', 99), 'One is here.')
        self.assertEqual(engine_layers.sentences('One without an end', 99), 'One without an end.')

    def test_every_file_has_a_subject(self):
        for name, wanted in [('stack.cpp', 'objects'), ('stackfile.cpp', 'stackfile'), ('w32dce.cpp', 'platform-win'),
                             ('exec-interface.cpp', 'commands'), ('exec-math.cpp', 'interpreter'), ('field.h', 'text-fields'),
                             ('socket_io.cpp', 'network'), ('srvmain.cpp', 'server'), ('zzz.cpp', 'misc')]:
            self.assertEqual(engine_layers.subject(name), wanted, name)


HOST = LICENCE + '''// What a dog asks of the rest of the zoo.
class OXTDogHost
{
public:
\tvirtual bool IsFed(OXTDog *dog) = 0;
\tvirtual void Bark(void) = 0;
protected:
\t~OXTDogHost(void) {}
};

void OXTDogSetHost(OXTDogHost *host);
'''


class Hosts(unittest.TestCase):
    """How the page finds who asks and who answers."""

    def test_who_asks_and_who_answers(self):
        found = engine_layers.interfaces({
            'dog-host.h': HOST, 'zoo.h': '#include "dog-host.h"\n',
            'dog.cpp': '#include "dog-host.h"\nvoid OXTDogSetHost(OXTDogHost *host)\n{\n}\n',
            'keeper.cpp': '#include "dog-host.h"\nclass OXTKeeper: public OXTDogHost\n{\n};\n',
        }, {'test_dog.cpp': 'class NoZoo: public OXTDogHost {};', 'test_cat.cpp': ''})
        self.assertEqual(found, [dict(
            name='OXTDogHost', header='dog-host.h', base='', said='What a dog asks of the rest of the zoo.',
            questions=['IsFed', 'Bark'], asks=['dog.cpp'], answers=['keeper.cpp'], tests=['test_dog.cpp'])])

    def test_those_of_the_engine(self):
        folder = os.path.join(REPO, 'engine')
        found = dict((h['name'], h) for h in engine_layers.interfaces(
            engine_layers.read_folder(os.path.join(folder, 'src'), ('.cpp', '.mm', '.h')),
            engine_layers.read_folder(os.path.join(folder, 'test'), ('.cpp', '.mm', '.h'))))
        for name, asks, answers in [('OXTObjectHost', 'object.cpp', 'object-host.cpp'), ('OXTFieldHost', 'field.cpp', 'field-host.cpp'),
                                    ('OXTScriptObjectHost', 'scriptobject.cpp', 'language-host.cpp')]:
            self.assertEqual((found[name]['asks'], found[name]['answers']), ([asks], [answers]))
            self.assertTrue(found[name]['said'] and found[name]['questions'] and found[name]['tests'], name)


class ThePage(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        # A small engine on the disk, and what a build of it says
        cls.root = tempfile.mkdtemp()
        graph = uses(**ENGINE)
        os.makedirs(os.path.join(cls.root, 'engine', 'src'))
        os.makedirs(os.path.join(cls.root, 'engine', 'test'))
        for name in graph:
            with open(os.path.join(cls.root, 'engine', 'src', name), 'w', encoding='utf-8') as f:
                f.write(LICENCE + '#include "%s"\n' % name.replace('.cpp', '.h'))
        for name, text in [('src/card.h', LICENCE + '// Cards, and what is on them.\nclass OXTCard;\n'),
                           ('src/lextable.cpp', LICENCE), ('src/w32only.cpp', LICENCE), ('test/test_card.cpp', '#include "card.h"\n')]:
            with open(os.path.join(cls.root, 'engine', *name.split('/')), 'w', encoding='utf-8') as f:
                f.write(text)
        cls.links = os.path.join(cls.root, 'links.json')
        with open(cls.links, 'w', encoding='utf-8') as f:
            json.dump(dict(uses=dict(('src/' + name, dict(('src/' + o, s) for o, s in others.items()))
                                     for name, others in dict(graph, **{'gone.cpp': {}}).items())), f)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.root)

    def analyse(self, *links):
        said = io.StringIO()
        with unittest.mock.patch.object(engine_layers, 'compiled_for', lambda root: {'w32only.cpp': [0], 'card.cpp': [0, 1, 2]}), \
                contextlib.redirect_stdout(said):
            return build_map.engine_analysis(self.root, *links)['map'], said.getvalue()

    def test_the_files_with_their_layers_and_links(self):
        found, said = self.analyse(self.links, 'abc')
        files = dict((f['n'], f) for f in found['files'])
        name = [f['n'] for f in found['files']]
        card = files['card.cpp']
        self.assertEqual((card['d'], card['t'], card['p'], card['k']), ('Cards, and what is on them.', ['test_card.cpp'], [0, 1, 2], 9))
        self.assertEqual(found['layers'][card['y']]['title'], 'Groups, buttons, cards')
        self.assertEqual(found['layers'][card['y']]['takes'], 9)
        self.assertNotIn('y', files['w32only.cpp'])
        self.assertIn([name.index('card.cpp'), name.index('field.cpp')], [link[:2] for link in found['links']])
        self.assertEqual([[name[i] for i in group] for group in found['groups']],
                         [['card.cpp', 'cardhelp.cpp'], ['chunk.cpp', 'execengine.cpp']])
        # all but the dispatcher, the stack files, the chunks and what is on them
        self.assertEqual((found['measured'], found['free'], found['commit']), (17, 12, 'abc'))
        self.assertTrue(all(a > b for a, b, _ in found['between']), found['between'])
        self.assertIn('engine links: the build has these, and this source does not: gone.cpp\n', said)

    def test_the_layers_in_the_log_of_a_build(self):
        said = io.StringIO()
        with contextlib.redirect_stdout(said):
            self.assertEqual(engine_layers.main([self.links, 'card.cpp']), 0)
            self.assertEqual(engine_layers.main([self.links, 'nothere.cpp']), 1)
        lines = said.getvalue().splitlines()
        # after what is said of the named files that this small build has not
        self.assertRegex(said.getvalue(), r'(?m)^18 files in \d+ layers$')
        self.assertRegex(said.getvalue(), r'(?m)^ +\d+ +2 files  Groups, buttons, cards$')
        self.assertIn('card.cpp: Groups, buttons, cards; it needs 8 other files, by way of others too', lines)
        self.assertEqual(lines[-1], 'nothere.cpp is not in this build')

    def test_without_a_build_there_are_files_and_no_layers(self):
        found, _ = self.analyse()
        self.assertEqual((found['layers'], found['links']), ([], []))
        self.assertIn('card.h', [f['n'] for f in found['files']])

    def test_which_product_it_is_of(self):
        for version, name, repository in [('0.2.10-experimental.3', 'OXT-Beyond Experimental', 'beyond-experimental'),
                                          ('0.2.10', 'OXT-Beyond', 'OpenXTalk-Beyond'), ('0.2.10-dp.1', 'OXT-Beyond', 'OpenXTalk-Beyond')]:
            os.makedirs(os.path.join(self.root, 'ide'), exist_ok=True)
            with open(os.path.join(self.root, 'ide', '.version'), 'w', encoding='utf-8') as f:
                f.write(version + '\n')
            found = build_map.product(self.root)
            self.assertEqual((found['name'], found['url'].split('/')[-1], found['version']), (name, repository, version))
            page = build_map.standalone(read('tools', 'codebase-map', 'template.html').replace('@PRODUCT@', name),
                                        'abc 2026', product=found, layers=True)
            self.assertIn('<title>%s Codebase Map</title>' % name, page)
            self.assertIn('content="%s Codebase Map"' % name, page)
            self.assertIn('<a href="%s" rel="noopener">%s on GitHub</a>' % (found['url'], name), page)
            self.assertEqual(re.findall(r'@[A-Z]+@', page), [])

    def test_a_test_build_is_no_stable_release(self):
        tags = 'v0.2.7 2026-11-01\nv0.2.8-rc.1 2026-11-02\nv0.2.8-dp.1 2026-11-03\nv0.2.8-experimental.1 2026-11-04\nruntimes-1 2026-11-05\n'
        with unittest.mock.patch.object(build_map, 'git', lambda *a: tags):
            self.assertEqual([r['tag'] for r in build_map.releases('.') if not r['rc']], ['v0.2.7'])
            self.assertEqual(len(build_map.releases('.')), 4)

    @unittest.skipUnless(shutil.which('node'), 'node reads the scripts')
    def test_the_scripts_of_the_page_parse(self):
        page = build_map.standalone(read('tools', 'codebase-map', 'template.html').replace('/*MAP_DATA*/null', '{}'), 'abc 2026')
        scripts = re.findall(r'<script>(.*?)</script>', page, re.S)
        self.assertEqual(len(scripts), 2)
        for script in scripts:
            ran = subprocess.run(['node', '--check', '-'], input=script, capture_output=True, text=True, encoding='utf-8')
            self.assertEqual(ran.returncode, 0, ran.stderr[:2000])


class TheWorkflows(unittest.TestCase):

    def test_the_site_takes_what_the_linux_build_uploads(self):
        build = yaml.safe_load(read('.github', 'workflows', 'build-linux.yml'))
        steps = dict((s.get('name'), s) for s in build['jobs']['build']['steps'])
        given = steps['Upload what they need']['with']
        self.assertEqual((given['name'], given['path']), ('engine-links', 'engine-links.json'))
        self.assertIn('--json engine-links.json', steps['Write down what they need, for the codebase map']['run'])
        pages = yaml.safe_load(read('.github', 'workflows', 'pages.yml'))
        made = [s for job in pages['jobs'].values() for s in job.get('steps', []) if s.get('id') == 'map'][0]['run']
        self.assertIn('--name engine-links --dir "$work/links"', made)
        self.assertIn('--links "$work/links/engine-links.json"', made)
        # main's, and not that of a fork whose branch is called main
        self.assertIn('.workflow_run.head_branch == "main"', made)
        self.assertIn('.workflow_run.head_repository_id == .workflow_run.repository_id', made)


if __name__ == '__main__':
    unittest.main()
