"""tools/ci/fetch_newest_release.py: the newest release that has a file,
fetched without the GitHub CLI, which the Linux build job's container does
not have (the comparisons with the release were skipped on every build:
"gh release list" found no command and its loop ran no times)."""
import io
import json
import os
import re
import sys
import tempfile
import unittest
from unittest import mock

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
sys.path.insert(0, os.path.join(REPO, 'tools', 'ci'))
import fetch_newest_release as f  # noqa: E402

SUFFIX = '-linux-x86_64-binaries.tar.xz'


def rel(tag, names, draft=False):
    return {'tag_name': tag, 'draft': draft,
            'assets': [{'name': n, 'url': 'https://api/asset/' + n} for n in names]}


class ChooseTest(unittest.TestCase):

    def test_the_newest_with_the_file(self):
        got = f.choose([rel('nightly-2026-12-20', ['OXT' + SUFFIX]),
                        rel('v0.3.0-rc.1', ['OXT-0.3.0-win.zip']),
                        rel('v0.2.9', ['OXT-0.2.9' + SUFFIX]),
                        rel('v0.2.8', ['OXT-0.2.8' + SUFFIX])], SUFFIX)
        self.assertEqual(got[0], 'v0.2.9')
        self.assertEqual(got[1]['name'], 'OXT-0.2.9' + SUFFIX)

    def test_drafts_and_other_tags_are_left(self):
        got = f.choose([rel('v0.3.0', ['a' + SUFFIX], draft=True),
                        rel('runtimes-0.2.9', ['b' + SUFFIX]),
                        rel('v0.2.9-rc.2', ['c' + SUFFIX])], SUFFIX)
        self.assertEqual(got[0], 'v0.2.9-rc.2')

    def test_none(self):
        self.assertIsNone(f.choose([rel('v1', ['x.zip'])], SUFFIX))
        self.assertIsNone(f.choose([], SUFFIX))


class Response(io.BytesIO):
    def __enter__(self):
        return self

    def __exit__(self, *a):
        self.close()


class MainTest(unittest.TestCase):

    def run_main(self, listing):
        seen = []

        def fake(request, timeout):
            seen.append((request.full_url, request.get_header('Accept'),
                         request.get_header('Authorization')))
            if '/releases?' in request.full_url:
                return Response(json.dumps(listing).encode())
            return Response(b'archive')
        with tempfile.TemporaryDirectory() as d, \
                mock.patch.dict(os.environ, {'GH_TOKEN': 't0k'}, clear=False), \
                mock.patch.object(f.urllib.request, 'urlopen', fake), \
                mock.patch('sys.stdout', new_callable=io.StringIO) as out:
            status = f.main(['--repo', 'o/r', '--suffix=' + SUFFIX, '--dir', d])
            printed = out.getvalue()
            files = {n: open(os.path.join(d, n), 'rb').read() for n in os.listdir(d)}
        return status, printed, files, seen

    def test_the_file_is_written_and_named(self):
        status, printed, files, seen = self.run_main([rel('v0.2.9', ['OXT-0.2.9' + SUFFIX])])
        self.assertEqual(status, 0)
        self.assertTrue(printed.startswith('v0.2.9 '))
        self.assertTrue(printed.strip().endswith('OXT-0.2.9' + SUFFIX))
        self.assertEqual(files, {'OXT-0.2.9' + SUFFIX: b'archive'})
        # the asset through the API, as bytes, with the token
        self.assertEqual(seen[-1], ('https://api/asset/OXT-0.2.9' + SUFFIX,
                                    'application/octet-stream', 'Bearer t0k'))

    def test_no_release_with_it_prints_nothing(self):
        status, printed, files, seen = self.run_main([rel('v0.2.9', ['x.zip'])])
        self.assertEqual((status, printed, files), (0, '', {}))


class WorkflowTest(unittest.TestCase):
    """The Linux build job runs in a container with no GitHub CLI."""

    def test_the_build_job_does_not_use_the_github_cli(self):
        with open(os.path.join(REPO, '.github', 'workflows', 'build-linux.yml'), encoding='utf-8') as h:
            text = h.read()
        start = text.index('      - name: The newest release\n')
        end = text.index('\n      - name:', start + 1)
        step = text[start:end]
        self.assertIn('tools/ci/fetch_newest_release.py', step)
        self.assertNotRegex(step, r'(?m)^\s*[^#\n]*\bgh (release|api)\b')
        self.assertIn('RELEASE_BIN=', step)


if __name__ == '__main__':
    unittest.main()
