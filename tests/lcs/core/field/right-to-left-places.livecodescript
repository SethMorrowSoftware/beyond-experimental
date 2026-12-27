script "CoreFieldRightToLeftPlaces"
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

-- Where the letters of a field are when they go from right to left, as in Hebrew
-- and Arabic: what the formattedRect says, where a click puts the insertion point,
-- and the box around text that was found. A range of such letters had no width, a
-- click to the right of the line put the insertion point into its middle, and the
-- box went to the right edge of the field (LiveCode 9.6.3 has the three faults too).
--
-- The numbers depend on the fonts, so they are compared with each other, and with
-- where the field draws a color that is set behind the letters.

local sWord

on TestSetup
   repeat with tLetter = 0x05D0 to 0x05D4
      put numToCodepoint(tLetter) after sWord
   end repeat
end TestSetup

private command _MakeField pText, pDirection
   -- (with -ui the engine has no fonts)
   if the platform is "Linux" then TestSkipIfNot "ui"

   create stack "Places"
   set the defaultStack to "Places"
   set the rect of stack "Places" to 60,80,460,280
   create field "Text"
   set the rect of field "Text" to 20,20,380,160
   set the showBorder of field "Text" to false
   set the textSize of field "Text" to 24
   set the textDirection of field "Text" to pDirection
   set the text of field "Text" to pText
end _MakeField

private function _Near pOne, pOther
   return abs(pOne - pOther) <= 2
end _Near

-- The left and the right side of what is drawn behind the chars
private function _Drawn pFrom, pTo
   local tData, tRow, tX, tLeft, tRight, tWidth
   put the width of field "Text" into tWidth
   set the backgroundColor of field "Text" to "white"
   set the backgroundColor of char pFrom to pTo of field "Text" to "red"
   import snapshot from field "Text"
   put the imageData of the last image into tData
   delete the last image
   set the backgroundColor of char pFrom to pTo of field "Text" to empty

   -- a row through the first line: red has no green in it, white and black are gray
   put the formattedTop of char 1 of field "Text" + 3 - the top of field "Text" into tRow
   put byte tRow * tWidth * 4 + 1 to (tRow + 1) * tWidth * 4 of tData into tRow
   put -1 into tLeft
   repeat with tX = 0 to tWidth - 1
      if byteToNum(byte tX * 4 + 2 of tRow) > 200 and byteToNum(byte tX * 4 + 3 of tRow) < 100 then
         if tLeft is -1 then put tX into tLeft
         put tX + 1 into tRight
      end if
   end repeat
   return (tLeft + the left of field "Text", tRight + the left of field "Text")
end _Drawn

private command _CheckRect pFrom, pTo
   local tRect, tDrawn, tWhat
   put "chars" && pFrom && "to" && pTo into tWhat
   put the formattedRect of char pFrom to pTo of field "Text" into tRect
   put _Drawn(pFrom, pTo) into tDrawn
   TestAssert tWhat && "begin where they are drawn", _Near(item 1 of tRect, item 1 of tDrawn)
   TestAssert tWhat && "end where they are drawn", _Near(item 3 of tRect, item 2 of tDrawn)
   TestAssertIs "the formattedLeft of" && tWhat, \
         the formattedLeft of char pFrom to pTo of field "Text", item 1 of tRect
   TestAssert "the formattedWidth of" && tWhat, \
         _Near(the formattedWidth of char pFrom to pTo of field "Text", item 3 of tRect - item 1 of tRect)
end _CheckRect

on TestRectOfEachLetter
   local tChar, tRect, tNext
   _MakeField sWord, "auto"
   put the formattedRect of char 1 of field "Text" into tRect
   repeat with tChar = 2 to 5
      put the formattedRect of char tChar of field "Text" into tNext
      TestAssert "letter" && tChar && "has a width", item 3 of tNext - item 1 of tNext > 2
      TestAssert "letter" && tChar && "is left of the one before it", _Near(item 3 of tNext, item 1 of tRect)
      put tNext into tRect
   end repeat
   TestAssertIs "the word begins with its last letter", \
         the formattedLeft of char 1 to 5 of field "Text", item 1 of tRect
end TestRectOfEachLetter

on TestRectIsWhereItIsDrawn
   _MakeField sWord && sWord, "auto"
   _CheckRect 1, 1
   _CheckRect 2, 4
   _CheckRect 5, 5
   _CheckRect 4, 8
end TestRectIsWhereItIsDrawn

-- Letters that go one way, and then the other: a range can have its ends in the
-- middle of what is drawn
on TestRectInMixedText
   local tDirection
   repeat for each item tDirection in "ltr,rtl"
      _MakeField "abc" && sWord && "def", tDirection
      _CheckRect 1, 3
      _CheckRect 5, 9
      _CheckRect 5, 5
      _CheckRect 2, 6
      _CheckRect 8, 12
      _CheckRect 1, 13
      delete stack "Places"
   end repeat
end TestRectInMixedText

on TestRectInAlignedText
   local tAlign
   repeat for each item tAlign in "left,center,right"
      _MakeField "ab" && sWord, "auto"
      set the textAlign of field "Text" to tAlign
      _CheckRect 4, 6
      delete stack "Places"
   end repeat
end TestRectInAlignedText

-- The label of a list is left of the line. The first letter is at the other end
on TestRectOfAListLine
   _MakeField sWord, "auto"
   set the listStyle of line 1 of field "Text" to "decimal"
   _CheckRect 1, 1
   _CheckRect 2, 5
   TestAssert "the line has its label in its rect", \
         the formattedLeft of line 1 of field "Text" < the formattedLeft of char 5 of field "Text" - 5
end TestRectOfAListLine

private function _Clicked pX, pLine
   local tChunk
   select empty
   click at pX, the formattedTop of line pLine of field "Text" + 10
   put the selectedChunk into tChunk
   if word 2 of tChunk > word 4 of tChunk then return "before char" && word 2 of tChunk
   return tChunk
end _Clicked

on TestClickBesideTheLine
   TestSkipIfNot "ui"
   TestSkipIf "platform", "Web"

   local tLeft, tRight
   _MakeField sWord && "12" && sWord & return & "ab" && sWord, "auto"
   go stack "Places"
   put the formattedLeft of line 1 of field "Text" into tLeft
   put the formattedWidth of line 1 of field "Text" + tLeft into tRight
   TestAssertIs "a click to the right of the line", _Clicked(tRight + 40, 1), "before char 1"
   TestAssertIs "one closer to it", _Clicked(tRight + 5, 1), "before char 1"
   TestAssertIs "a click at its left edge", _Clicked(tLeft + 1, 1), "before char 15"
   TestAssertIs "a click between two letters", \
         _Clicked(the formattedLeft of char 2 of field "Text", 1), "before char 3"

   -- a line that begins with letters from left to right
   put the formattedLeft of char 16 of field "Text" into tLeft
   TestAssertIs "a click to the left of the second line", _Clicked(tLeft - 1, 2), "before char 16"
end TestClickBesideTheLine

on TestBoxAroundFoundText
   TestSkipIfNot "ui"

   local tBefore, tAfter, tByte, tX, tLeft, tRight, tWidth, tRect
   _MakeField "see" && sWord && "now", "ltr"
   go stack "Places"
   put the width of field "Text" into tWidth
   import snapshot from field "Text"
   put the imageData of the last image into tBefore
   delete the last image
   find string (char 6 to 8 of field "Text") in field "Text"
   TestAssertIs "the text is found", the foundChunk, "char 6 to 8 of field 1"
   import snapshot from field "Text"
   put the imageData of the last image into tAfter
   delete the last image

   put tWidth into tLeft
   put -1 into tRight
   repeat with tByte = 2 to the number of bytes of tAfter step 4
      if byte tByte of tAfter is byte tByte of tBefore then next repeat
      put (tByte div 4) mod tWidth into tX
      put min(tLeft, tX) into tLeft
      put max(tRight, tX + 1) into tRight
   end repeat
   put the formattedRect of char 6 to 8 of field "Text" into tRect
   TestAssert "the box begins with the text", _Near(tLeft + the left of field "Text", item 1 of tRect)
   TestAssert "the box ends with the text", _Near(tRight + the left of field "Text", item 3 of tRect)
end TestBoxAroundFoundText
