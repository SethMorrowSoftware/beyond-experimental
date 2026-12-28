script "CoreFieldMissingLetters"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

-- Letters that no font has. A browser app has the letters of its own font only, and draws a
-- sign for each of the others (U+FFFD). The signs had almost no width: they lay on top of
-- each other, and what followed lay on top of them.

on TestSetup
   TestSkipIfNot "platform", "HTML5"
   create stack "MissingLetters"
   set the defaultStack to "MissingLetters"
   create field "Measured"
   set the dontWrap of field "Measured" of stack "MissingLetters" to true
   set the textSize of field "Measured" of stack "MissingLetters" to 24
end TestSetup

on TestTeardown
   if there is a stack "MissingLetters" then delete stack "MissingLetters"
end TestTeardown

private function __Width pText
   set the text of field "Measured" of stack "MissingLetters" to pText
   return the formattedWidth of field "Measured" of stack "MissingLetters"
end __Width

private function __Letters pFirst, pCount
   local tLetters, i
   repeat with i = 0 to pCount - 1
      put numToCodepoint(pFirst + i) after tLetters
   end repeat
   return tLetters
end __Letters

private function __Signs pCount
   local tSigns
   repeat pCount times
      put numToCodepoint(0xFFFD) after tSigns
   end repeat
   return tSigns
end __Signs

on TestEachMissingLetterIsAsWideAsItsSign
   local tOne, tScript, tEmpty
   put __Width(empty) into tEmpty
   put __Width(__Signs(1)) - tEmpty into tOne
   TestAssert "the sign has a width:" && tOne, tOne > 10
   -- (from right to left and from left to right)
   repeat for each item tScript in "Hebrew 0x5D0,Hindi 0x905,Thai 0xE01"
      TestAssertIs "five letters of" && word 1 of tScript, \
            __Width(__Letters(word 2 of tScript, 5)) - tEmpty, __Width(__Signs(5)) - tEmpty
   end repeat
   TestAssertIs "between other letters", __Width("ab" & __Letters(0x905, 3) & "cd"), \
         __Width("ab" & __Signs(3) & "cd")
end TestEachMissingLetterIsAsWideAsItsSign

on TestMissingLettersBreakIntoLines
   set the dontWrap of field "Measured" of stack "MissingLetters" to false
   set the width of field "Measured" of stack "MissingLetters" to 200
   set the text of field "Measured" of stack "MissingLetters" to __Letters(0x905, 6) && __Letters(0x905, 6)
   TestAssertIs "two words that are wider than the field", the number of lines of \
         the formattedText of field "Measured" of stack "MissingLetters", 2
end TestMissingLettersBreakIntoLines

on TestInvisibleLettersHaveNoWidth
   local tLetter
   -- (a zero width space, two joiners, two marks of direction, a soft hyphen, the mark for an
   -- emoji in colour and that for the order of bytes: they have no sign)
   repeat for each item tLetter in "0x200B,0x200C,0x200D,0x200E,0x200F,0xAD,0xFE0F,0xFEFF"
      TestAssertIs "between two letters:" && tLetter, __Width("a" & numToCodepoint(tLetter) & "b"), __Width("ab")
   end repeat
end TestInvisibleLettersHaveNoWidth
