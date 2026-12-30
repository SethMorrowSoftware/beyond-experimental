script "CoreFieldBidiOverride"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

-- Letters between an override (U+202D from left to right, U+202E from right to
-- left) and its end (U+202C) go the way that it says, whichever way they go by
-- themselves: early Ethiopic, for one, was written from right to left, and all of
-- its letters go from left to right in Unicode. On Windows a field drew them in
-- their own direction, each word at the place that it has in the other one
-- (0.2.10-experimental.3; up to 0.2.9 it was right).
-- printing.livecodescript has the same for a PDF.
--
-- The tests compare pictures: such a text must look more like the letters written
-- in the other order than like the letters without the override.

constant kLRO = 0x202D
constant kRLO = 0x202E
constant kPDF = 0x202C

private function _Override pControl, pText
   return numToCodepoint(pControl) & pText & numToCodepoint(kPDF)
end _Override

private function _Letters pNumbers
   local tLetters, tNumber
   repeat for each item tNumber in pNumbers
      put numToCodepoint(tNumber) after tLetters
   end repeat
   return tLetters
end _Letters

private function _Reversed pText
   local tReversed, tLetter
   repeat for each codepoint tLetter in pText
      put tLetter before tReversed
   end repeat
   return tReversed
end _Reversed

private command _Make
   open this stack
   create field "Text"
   set the rect of field "Text" to 10, 10, 390, 70
   set the showBorder of field "Text" to false
   set the opaque of field "Text" to false
   set the textSize of field "Text" to 24
   set the foregroundColor of field "Text" to "black"
   create image "Picture"
   set the visible of image "Picture" to false
end _Make

-- How many dark pixels each column of the field's picture has, from the first
-- column that has one to the last
private function _Picture
   local tData, tPixels, tAlpha, tWidth, tHeight, tX, tY, tCount, tColumns, tOffset
   export snapshot from field "Text" to tData as PNG
   set the text of image "Picture" to tData
   put the formattedWidth of image "Picture" into tWidth
   put the formattedHeight of image "Picture" into tHeight
   set the width of image "Picture" to tWidth
   set the height of image "Picture" to tHeight
   put the imageData of image "Picture" into tPixels
   put the alphaData of image "Picture" into tAlpha
   repeat with tX = 0 to tWidth - 1
      put 0 into tCount
      repeat with tY = 0 to tHeight - 1
         put tY * tWidth + tX + 1 into tOffset
         if byteToNum(byte tOffset of tAlpha) > 100 and byteToNum(byte tOffset * 4 - 1 of tPixels) < 128 then add 1 to tCount
      end repeat
      if tCount > 0 or tColumns is not empty then put tCount & comma after tColumns
   end repeat
   repeat while tColumns ends with ",0,"
      delete char -2 to -1 of tColumns
   end repeat
   return tColumns
end _Picture

private function _Columns pText
   set the text of field "Text" to pText
   return _Picture()
end _Columns

-- How much two such rows differ, at the place where they fit best
private function _Unlike pOne, pOther
   local tShift, tSum, tLeast, tItem, tAt, tTheirs
   put 1000000 into tLeast
   split pOther by comma
   repeat with tShift = -3 to 3
      put 0 into tSum
      put tShift into tAt
      repeat for each item tItem in pOne
         add 1 to tAt
         put pOther[tAt] into tTheirs
         add abs(tItem - (0 + tTheirs)) to tSum
      end repeat
      put min(tLeast, tSum) into tLeast
   end repeat
   return tLeast
end _Unlike

private command _Check pWhat, pText, pRight, pWrong
   local tText, tRight, tWrong
   put _Columns(pRight) into tRight
   put _Columns(pWrong) into tWrong
   if tRight is tWrong then
      TestSkip pWhat, "no font here has letters to tell them by"
      exit _Check
   end if
   put _Columns(pText) into tText
   TestDiagnostic pWhat & ":" && _Unlike(tText, tRight) && "from the other order," && _Unlike(tText, tWrong) && "from its own"
   TestAssert pWhat, _Unlike(tText, tRight) < _Unlike(tText, tWrong)
end _Check

on TestLettersFromRightToLeft
   local tEthiopic
   _Make
   _Check "Latin letters", _Override(kRLO, "Save"), "evaS", "Save"
   _Check "letters and a number", _Override(kRLO, "Save 174"), "471 evaS", "174 Save"
   -- (the words were in the right places, each of them the wrong way round)
   _Check "words", _Override(kRLO, "Save all Files"), "seliF lla evaS", "Files all Save"
   put _Letters("0x1200,0x1208,0x1210,0x1218") into tEthiopic
   _Check "Ethiopic letters", _Override(kRLO, tEthiopic), _Reversed(tEthiopic), tEthiopic
end TestLettersFromRightToLeft

on TestLettersFromLeftToRight
   local tHebrew
   _Make
   put _Letters("0x5D0,0x5D1,0x5D2") into tHebrew
   _Check "Hebrew letters", _Override(kLRO, tHebrew), _Reversed(tHebrew), tHebrew
end TestLettersFromLeftToRight

-- Only what is between the two characters is turned
on TestOverrideInAText
   _Make
   _Check "a word in an English text", "Go" && _Override(kRLO, "Lines") && "now", "Go seniL now", "Go Lines now"
   _Check "a word after the end", _Override(kRLO, "Lines") && "Go", "seniL Go", "Lines Go"
end TestOverrideInAText

-- A letter of another style is drawn on its own
on TestOverrideWithStyles
   local tRight, tWrong, tText
   _Make
   set the text of field "Text" to _Override(kRLO, "Save")
   TestAssertIs "the text has the letters in the order that they were written", \
         char 2 to 5 of field "Text", "Save"
   set the foregroundColor of char 3 of field "Text" to "0,0,1"
   put _Picture() into tText
   put _Columns("evaS") into tRight
   put _Columns("Save") into tWrong
   TestAssert "letters in two styles", _Unlike(tText, tRight) < _Unlike(tText, tWrong)
end TestOverrideWithStyles
