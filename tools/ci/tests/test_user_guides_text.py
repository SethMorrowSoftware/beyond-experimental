"""The lessons stack (Help > User Guides) keeps each lesson twice: the text
with its marks, and the page made from it. A line changed in one only comes
back, or goes, when the page is drawn again."""
import os
import unittest

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
STACK = os.path.join(ROOT, 'ide', 'Toolset', 'palettes', 'userguides', 'userguides.oxtstack')


class UserGuidesText(unittest.TestCase):

    def test_the_credit_lines_are_the_same_in_the_text_and_the_page(self):
        with open(STACK, 'rb') as f:
            data = f.read()
        for line in (b'by an OpenXTalk member.', b'Additional notes from a member:'):
            self.assertEqual(data.count(line), 2, line)


if __name__ == '__main__':
    unittest.main()
