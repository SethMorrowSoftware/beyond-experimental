"""Tests of tools/ci/ubuntu_pango.py's download: the snapshot first, then
the archive, then Launchpad; asked again while they fail for the moment;
and nothing taken that does not match its SHA-256.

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
        """The URLs asked for, in order, while answers (bytes, or an HTTP
        status that is not 200) are given in turn."""
        asked = []

        def urlopen(url, timeout):
            asked.append(url)
            answer = answers[len(asked) - 1]
            if isinstance(answer, int):
                raise urllib.error.HTTPError(url, answer, 'No', None, None)
            return io.BytesIO(answer)

        with tempfile.TemporaryDirectory() as work, mock.patch('urllib.request.urlopen', urlopen), \
                mock.patch('time.sleep'), mock.patch('builtins.print'):
            with open(ubuntu_pango.fetch('p/x.deb', DIGEST, work), 'rb') as f:
                self.assertEqual(f.read(), b'deb')
        return asked

    def test_the_snapshot_alone_when_it_answers(self):
        self.assertEqual(self.fetch([b'deb']), [ubuntu_pango.SNAPSHOT + 'p/x.deb'])

    def test_the_archive_when_the_snapshot_does_not_answer(self):
        self.assertEqual(self.fetch([503, b'deb']), [ubuntu_pango.SNAPSHOT + 'p/x.deb', ubuntu_pango.ARCHIVE + 'p/x.deb'])

    def test_launchpad_when_neither_answers(self):
        self.assertEqual(self.fetch([503, 404, b'deb'])[2], ubuntu_pango.LAUNCHPAD + 'x.deb')

    def test_asked_again_while_they_fail_for_the_moment(self):
        self.assertEqual(len(self.fetch([503, 502, 500, 503, 503, b'deb'])), 6)

    def test_other_bytes_are_refused_at_once(self):
        with self.assertRaisesRegex(RuntimeError, 'SHA-256'):
            self.fetch([503, b'other'])

    def test_none_has_it(self):
        with self.assertRaises(urllib.error.HTTPError):
            self.fetch([404, 404, 404])

    def test_none_answers(self):
        with self.assertRaises(urllib.error.HTTPError):
            self.fetch([503] * 3 * ubuntu_pango.ATTEMPTS)


if __name__ == '__main__':
    unittest.main()
