"""Tests of tools/ci/ubuntu_pango.py's download: the snapshot first, then
the archive and Launchpad, and nothing taken that does not match its
SHA-256. (test_fontfile_check.py tests the rounds of asking again.)

  python3 -m unittest discover -s tools/ci/tests
"""

import hashlib
import io
import os
import sys
import tempfile
import unittest
import urllib.error
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import ubuntu_pango  # noqa: E402

DIGEST = hashlib.sha256(b'deb').hexdigest()


class Fetch(unittest.TestCase):
    def fetch(self, answers):
        asked = []

        def urlopen(request, timeout):
            url = request.full_url
            # (the archive refuses "Python-urllib/3.12")
            self.assertEqual(request.get_header('User-agent'), ubuntu_pango.USER_AGENT)
            asked.append(url)
            answer = answers[len(asked) - 1]
            if answer is None:
                raise urllib.error.HTTPError(url, 503, 'Service Unavailable', None, None)
            return io.BytesIO(answer)

        with tempfile.TemporaryDirectory() as work, mock.patch('urllib.request.urlopen', urlopen), \
                mock.patch.object(ubuntu_pango.time, 'sleep'), mock.patch('sys.stdout', io.StringIO()):
            with open(ubuntu_pango.fetch('p/x.deb', DIGEST, work), 'rb') as f:
                self.assertEqual(f.read(), b'deb')
        return asked

    def test_the_snapshot_alone_when_it_answers(self):
        self.assertEqual(self.fetch([b'deb']), [ubuntu_pango.SNAPSHOT + 'p/x.deb'])

    def test_the_archive_when_the_snapshot_does_not_answer(self):
        self.assertEqual(self.fetch([None, b'deb'])[1], 'https://archive.ubuntu.com/ubuntu/pool/main/p/x.deb')

    def test_launchpad_when_neither_answers(self):
        self.assertEqual(self.fetch([None, None, b'deb'])[2],
                         'https://launchpad.net/ubuntu/+archive/primary/+files/x.deb')

    def test_the_archive_is_held_to_the_sha256(self):
        with self.assertRaisesRegex(RuntimeError, 'archive.ubuntu.com.*SHA-256'):
            self.fetch([None, b'other'])

    def test_none_answers(self):
        with self.assertRaises(urllib.error.HTTPError):
            self.fetch([None] * (ubuntu_pango.ATTEMPTS * len(ubuntu_pango.SOURCES)))


class Keep(unittest.TestCase):
    """fetch with a folder the packages stay in (--keep)."""

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.keep = os.path.join(folder.name, 'keep')
        self.work = folder.name
        self.asked = []

        def urlopen(url, timeout):
            self.asked.append(url)
            return io.BytesIO(b'deb')

        patch = mock.patch('urllib.request.urlopen', urlopen)
        patch.start()
        self.addCleanup(patch.stop)

    def fetch(self):
        deb = ubuntu_pango.fetch('p/x.deb', DIGEST, self.work, self.keep)
        self.assertEqual(deb, os.path.join(self.keep, 'x.deb'))
        with open(deb, 'rb') as f:
            self.assertEqual(f.read(), b'deb')

    def test_the_second_run_asks_nobody(self):
        self.fetch()
        self.assertEqual(len(self.asked), 1)
        self.fetch()
        self.assertEqual(len(self.asked), 1)

    def test_a_kept_file_that_is_not_the_package_is_not_used(self):
        os.makedirs(self.keep)
        with open(os.path.join(self.keep, 'x.deb'), 'wb') as f:
            f.write(b'half')
        self.fetch()
        self.assertEqual(len(self.asked), 1)


if __name__ == '__main__':
    unittest.main()
