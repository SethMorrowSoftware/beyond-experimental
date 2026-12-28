script "CoreFieldJoinedLetters"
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

-- Where the letters of Arabic are, in a field. A letter that is joined to those beside
-- it has another form there than alone, and another width: the text up to it was
-- measured as if it stood alone, so its place was not where it is drawn, and a click in
-- the middle of a letter was one on the letter beside it (LiveCode 9.6.3 has this too).
--
-- A small font says how wide each form is
-- (tools/ci/tests/thirdparty/fonts/make_fonts.py): Linux and the web take it from its
-- file, and the numbers are right to the pixel. The system's own font is tried too, where
-- it has such letters: there the letters are compared with each form alone, which the
-- system gives a letter beside a ZERO WIDTH JOINER.

constant kSize = 50
constant kBeh = 0x0628
constant kJoiner = 0x200D

local sFont

on TestSetup
   -- (with -ui the engine has no fonts)
   if the platform is "Linux" then TestSkipIfNot "ui"
   put empty into sFont
end TestSetup

on TestTeardown
   if sFont is not empty then stop using font file sFont
   put empty into sFont
   if there is a stack "Joined" then delete stack "Joined"
end TestTeardown

private command _UseTheSmallFont
   TestSkipIfNot "platform", "Linux,HTML5"
   put TestGetEngineRepositoryPath() & "/tools/ci/tests/thirdparty/fonts/oxt-tiny-joined.ttf.fixture" into sFont
   start using font file sFont
   if the result is not empty then throw "the font file" && sFont & ":" && the result
end _UseTheSmallFont

private command _MakeField pSize
   create stack "Joined"
   set the defaultStack to "Joined"
   set the rect of stack "Joined" to 60,80,560,280
   create field "Text"
   set the rect of field "Text" to 20,20,480,160
   set the showBorder of field "Text" to false
   set the lockText of field "Text" to true
   if sFont is not empty then set the textFont of field "Text" to "Oxt Tiny Joined"
   set the textSize of field "Text" to pSize
end _MakeField

-- The letters with these numbers (in hexadecimal, with a space between them)
private function _Letters pNumbers
   local tText
   repeat for each word tNumber in pNumbers
      put numToCodepoint(baseConvert(tNumber, 16, 10)) after tText
   end repeat
   return tText
end _Letters

private function _Near pOne, pOther, pBeside
   return abs(pOne - pOther) <= pBeside
end _Near

-- The widths of the chars, by items, from their formattedRects. Each has to begin where
-- the one before it ends, and all have to be as wide as the line
private function _Widths pWhat
   local tRect, tBefore, tWidths, tSum
   repeat with tChar = 1 to the number of chars of field "Text"
      put the formattedRect of char tChar of field "Text" into tRect
      if tChar > 1 then
         TestAssert pWhat & ": char" && tChar && "is beside the one before it", _Near(item 3 of tRect, item 1 of tBefore, 1)
      end if
      put item 3 of tRect - item 1 of tRect & comma after tWidths
      add item 3 of tRect - item 1 of tRect to tSum
      put tRect into tBefore
   end repeat
   TestAssert pWhat & ": together they are as wide as the line", \
         _Near(tSum, the formattedWidth of line 1 of field "Text", the number of chars of field "Text")
   return char 1 to -2 of tWidths
end _Widths

-- pThousandths: the width of each, as a part of the size (JOINED and LIGATURES of
-- make_fonts.py). A box goes out to whole pixels on both sides
private command _CheckWidths pNumbers, pThousandths
   local tWidths, tAt, tNear, tOver
   set the text of field "Text" to _Letters(pNumbers)
   put "letters" && pNumbers into pNumbers
   put _Widths(pNumbers) into tWidths
   put the number of items of tWidths is the number of items of pThousandths into tNear
   repeat with tAt = 1 to the number of items of pThousandths
      put item tAt of tWidths - item tAt of pThousandths * kSize / 1000 into tOver
      if tOver < -1 or tOver >= 2 then put false into tNear
   end repeat
   TestAssert pNumbers & ": their widths are" && tWidths & ", and have to be" && pThousandths && "thousandths of" && kSize, tNear
end _CheckWidths

on TestWidthsInTheSmallFont
   _UseTheSmallFont
   _MakeField kSize
   _CheckWidths "0628", "740"
   _CheckWidths "0628 0628", "300,660"
   _CheckWidths "0628 0628 0628", "300,360,660"
   _CheckWidths "0628 0627", "300,260"
   -- not joined: alef is, to the letter before it only
   _CheckWidths "0627 0628", "200,740"
   _CheckWidths "0628 0627 0628 0628", "300,260,300,660"
   -- one box for the two, which each has its part of: as wide as the form it would have
   _CheckWidths "0644 0627", (520 * 240 / 500) & comma & (520 * 260 / 500)
   _CheckWidths "0628 0644 0627 0628", "300" & comma & (480 * 280 / 540) & comma & (480 * 260 / 540) & comma & "740"
   -- words, and letters from left to right beside them
   _CheckWidths "0628 0628 0020 0628 0627", "300,660,320,300,260"
   _CheckWidths "0628 0020 0628", "740,320,740"
   -- behind what is in no script of its own, as a bracket is
   _CheckWidths "002E 0628 0627", "160,300,260"
   _CheckWidths "002E 0628 002E 0628 0628 002E", "160,740,160,300,660,160"
   -- a joiner that is there already (it is part of the letter before it)
   _CheckWidths "0628 200D", "300"
   -- and one that keeps them apart, which has a place of its own
   set the text of field "Text" to _Letters("0628 200C 0628")
   TestAssert "a non-joiner between them", _Near(the formattedWidth of line 1 of field "Text", 1480 * kSize / 1000, 1) \
         and _Near(the formattedWidth of char -1 of field "Text", 740 * kSize / 1000, 1)
end TestWidthsInTheSmallFont

-- A label is as wide as its letters too, in the order in which they are read
on TestWidthsOfLabels
   local tNumbers
   _UseTheSmallFont
   create stack "Joined"
   set the defaultStack to "Joined"
   create button "Label"
   set the textFont of button "Label" to "Oxt Tiny Joined"
   set the textSize of button "Label" to kSize
   set the margins of button "Label" to 0
   repeat for each line tNumbers in "0628 0627,560" & return & "0627 0628,940" & return & "0628 0628 0627 0628,1660" \
         & return & "002E 0628 0627 002E,880" & return & "0061 0628 0627,980" & return & "0628 0627 0061,980"
      set the label of button "Label" to _Letters(item 1 of tNumbers)
      TestAssert "a label of" && item 1 of tNumbers & "," && the formattedWidth of button "Label" && "wide", \
            _Near(the formattedWidth of button "Label", item 2 of tNumbers * kSize / 1000, 1)
   end repeat
end TestWidthsOfLabels

-- Another color begins a new piece of text, whose letters are drawn as if nothing were
-- beside them
on TestLettersOfTwoColors
   local tWidths
   _UseTheSmallFont
   _MakeField kSize
   set the text of field "Text" to _Letters("0628 0628 0628")
   set the foregroundColor of char 2 of field "Text" to "red"
   put _Widths("three in two colors") into tWidths
   TestAssertIs "each is as wide as alone", tWidths, "37,37,37"
end TestLettersOfTwoColors

-- The boxes that are drawn are where the letters are said to be
on TestTheyAreDrawnThere
   local tNumbers, tData, tRow, tWidth, tX, tRuns, tDark, tFrom, tChar, tRect
   _UseTheSmallFont
   _MakeField kSize
   repeat for each item tNumbers in "0628 0628 0628,0628 0627 0628 0628,0628 0628 0020 0628 0627,002E 0628 0628 002E"
      set the text of field "Text" to _Letters(tNumbers)
      import snapshot from field "Text"
      put the imageData of the last image into tData
      delete the last image
      put the width of field "Text" into tWidth
      -- a row through the middle of the boxes, which are from the baseline half the size up
      put the formattedTop of char 1 of field "Text" + round(kSize * 0.75) - the top of field "Text" into tRow
      put byte tRow * tWidth * 4 + 1 to (tRow + 1) * tWidth * 4 of tData into tRow
      put empty into tRuns
      put false into tDark
      repeat with tX = 0 to tWidth - 1
         if (byteToNum(byte tX * 4 + 2 of tRow) < 128) is not tDark then
            put not tDark into tDark
            if tDark then put tX into tFrom
            else put (tFrom + the left of field "Text") & comma & (tX + the left of field "Text") & return before tRuns
         end if
      end repeat
      -- (the first letter is the last box from the left; a space has none)
      repeat with tChar = 1 to the number of chars of field "Text"
         if char tChar of field "Text" is space then
            put return & empty before line tChar of tRuns
            next repeat
         end if
         put the formattedRect of char tChar of field "Text" into tRect
         TestAssert "letters" && tNumbers & ": char" && tChar && "of" && tRect && "is the box" && line tChar of tRuns, \
               _Near(item 1 of tRect + 2, item 1 of line tChar of tRuns, 1) \
               and _Near(item 3 of tRect - 2, item 2 of line tChar of tRuns, 1)
      end repeat
   end repeat
end TestTheyAreDrawnThere

----------------------------------------------------------------------

private function _Width pText
   set the text of field "Text" to pText
   return the formattedWidth of line 1 of field "Text"
end _Width

-- Whether the font of the field, or the one that the system has for such letters, has
-- them with their forms
private function _HasForms
   local tBeh
   put numToCodepoint(kBeh) into tBeh
   return _Width(tBeh & tBeh) < 1.9 * _Width(tBeh)
end _HasForms

on TestWidthsInTheSystemsFont
   local tNumbers, tFirst, tSecond, tWidths, tJoiner
   TestSkipIf "platform", "HTML5"
   _MakeField 40
   if not _HasForms() then
      TestSkip "joined letters", "no font here has them"
      exit TestWidthsInTheSystemsFont
   end if
   put numToCodepoint(kJoiner) into tJoiner
   repeat for each item tNumbers in "0628 0628,0628 0627,064A 0627,0633 0645,0645 062D"
      put _Width(_Letters(word 1 of tNumbers) & tJoiner) into tFirst
      put _Width(tJoiner & _Letters(word 2 of tNumbers)) into tSecond
      set the text of field "Text" to _Letters(tNumbers)
      put _Widths("letters" && tNumbers) into tWidths
      TestDiagnostic tNumbers & ": the line" && the formattedWidth of line 1 of field "Text" & ", its letters" && tWidths & \
            ", their forms" && tFirst && tSecond
      if _Near(tFirst + tSecond, the formattedWidth of line 1 of field "Text", 1) then
         TestAssert "letters" && tNumbers & ": each is as wide as its form", _Near(item 1 of tWidths, tFirst, 2) and _Near(item 2 of tWidths, tSecond, 2)
      else if tNumbers is "0628 0628" and the platform is among the items of "Linux,Android" then
         -- (on Android the letters come from another font than the field's, and the joiner
         -- stayed behind in that one)
         TestAssert "letters" && tNumbers & ": a joiner gives each its form", false
      end if
      TestAssert "letters" && tNumbers & ": each has a place", item 1 of tWidths > 2 and item 2 of tWidths > 2
   end repeat
   repeat for each item tNumbers in "0644 0627,0633 0644 0627 0645,0628 064E 0628 064F,0628 0628 0020 0645 062D 0645 062F"
      set the text of field "Text" to _Letters(tNumbers)
      put _Widths("letters" && tNumbers) into tWidths
      TestDiagnostic tNumbers & ":" && tWidths
      repeat for each item tWidth in tWidths
         TestAssert "letters" && tNumbers & ": each has a place", tWidth > 2
      end repeat
   end repeat
end TestWidthsInTheSystemsFont

private command _CheckClicks
   local tNumbers, tChar, tRect
   repeat for each item tNumbers in "0628,0628 0628,0628 0627,064A 0627,0644 0627,0628 0628 0020 0628 0644 0627"
      set the text of field "Text" to _Letters(tNumbers)
      repeat with tChar = 1 to the number of chars of field "Text"
         put the formattedRect of char tChar of field "Text" into tRect
         click at round((item 1 of tRect + item 3 of tRect) / 2), (item 2 of tRect + item 4 of tRect) div 2
         TestAssertIs "letters" && tNumbers & ": a click in the middle of char" && tChar, word 1 to 4 of the clickCharChunk, "char" && tChar && "to" && tChar
      end repeat
   end repeat
end _CheckClicks

on TestClicksInTheSmallFont
   TestSkipIfNot "ui"
   _UseTheSmallFont
   _MakeField kSize
   go stack "Joined"
   _CheckClicks
end TestClicksInTheSmallFont

on TestClicksInTheSystemsFont
   TestSkipIfNot "ui"
   TestSkipIf "platform", "HTML5"
   _MakeField 40
   go stack "Joined"
   if not _HasForms() then
      TestSkip "joined letters", "no font here has them"
      exit TestClicksInTheSystemsFont
   end if
   _CheckClicks
end TestClicksInTheSystemsFont
