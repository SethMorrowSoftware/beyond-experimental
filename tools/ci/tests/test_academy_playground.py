"""The Academy's scratch pad: its first words fit the editor.

The scratch pad began with the line "-- The playground: type xTalk here and
press Run.", and in a window 1024 points wide the editor ended behind "here
an". The editor of the smallest window has room for 36 characters, and no
line that is there before anything is typed is longer now. A learner who had
not typed anything has the older words kept, and gets the new ones.
"""

import os
import re
import unittest

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
ACADEMY = os.path.join(REPO, 'ide', 'Toolset', 'palettes', 'academy', 'revacademy.livecodescript')

# The code font's characters are six tenths of its size wide, and the editor's
# margins are four points on each side (lkCodeField)
CODE_WIDTH = 0.6
MARGINS = 8


class ScratchPadTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with open(ACADEMY, encoding='utf-8-sig') as f:
            cls.text = f.read()

    def handler(self, name):
        found = re.search(r'(?ms)^private function %s\b.*?^end %s$' % (name, name), self.text)
        self.assertIsNotNone(found, name)
        return found.group(0)

    def words(self, name):
        """The text the function returns, its lines apart"""
        code = self.handler(name).replace('\\\n', ' ')
        value = re.search(r'(?m)^ *return (?:pCode is )?(.*)$', code).group(1)
        text = ''
        for sign, word in re.findall(r'(&&?|^) *("[^"]*"|return|quote)', value):
            text += (' ' if sign == '&&' else '')
            text += {'return': '\n', 'quote': '"'}.get(word, word.strip('"'))
        return text

    def editor_characters(self):
        """How many characters a line of the narrowest editor has room for"""
        play = int(re.search(r'(?m)^constant kMinPlay = (\d+)$', self.text).group(1))
        left, right = re.search(r'(?m)^ *set the rect of field "ed" to tX \+ (\d+), .*?, tW - (\d+), ',
                                self.text).groups()
        size = int(re.search(r'(?m)^ *put lkCodeField\("ed", .*?\), (\d+), \d+, "play"\)', self.text).group(1))
        return int((play - int(left) - int(right) - MARGINS) / (size * CODE_WIDTH))

    def test_every_line_fits(self):
        room = self.editor_characters()
        self.assertEqual(room, 36)
        lines = self.words('acScratchPad').split('\n')
        self.assertEqual(len(lines), 3)
        for line in lines:
            self.assertLessEqual(len(line), room, line)

    def test_it_says_what_to_do_and_runs(self):
        lines = self.words('acScratchPad').split('\n')
        self.assertEqual([line[:3] for line in lines], ['-- ', '-- ', 'put'])
        self.assertIn('press Run', ' '.join(lines))

    def test_the_old_one_is_known(self):
        self.assertEqual(self.words('acIsOldScratchPad'),
                         '-- The playground: type xTalk here and press Run.\n'
                         'put "Hello from the xTalk Academy!"')
        self.assertIn('if tCode is empty or acIsOldScratchPad(tCode) then', self.text)

    def test_both_places_ask_for_it(self):
        self.assertEqual(self.text.count('put acScratchPad() into tCode'), 2)


if __name__ == '__main__':
    unittest.main()
