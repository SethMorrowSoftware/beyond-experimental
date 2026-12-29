script "OXTSelectedTextCheck"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

-- The stack for tools/ci/selected_text_check.py (see there), which runs
--
--    <standalone engine> tools/ci/selected-text-check.livecodescript
--
-- on Linux under Xvfb. It writes a PASS or FAIL line for each check to
-- $OXT_ST_OUT, then DONE.

constant kStack = "oxtSelectedText"
constant kPicture = "oxtSelectedTextPicture"
constant kSelection = "180,215,255"
constant kDarkSelection = "0,60,160"

local sOut

on startup
   send "selectedRun" to me in 200 milliseconds
end startup

on selectedRun
   try
      create invisible stack kPicture
      checkSelections
   catch tError
      put "FAIL error:" && line 1 of tError & return after sOut
   end try
   put "DONE" & return after sOut
   put sOut into URL ("binfile:" & $OXT_ST_OUT)
   lock messages
   quit 0
end selectedRun

command seen
   wait 200 milliseconds with messages
end seen

command checkSelections
   local tAll, tPlain, tSelected, tRed, tLook
   buildText
   -- (the insertion point stays as it is: it would blink between pictures)
   set the blinkRate to 60000
   put "11,11,389,69" into tAll

   -- a run on its own colour, selected, is as one with no colour (which has
   -- the field's white here)
   set the hiliteColor of field "Words" of stack kStack to kDarkSelection
   selectChars 1, 30
   put pixelsOf(tAll) into tPlain
   colourChars "backgroundColor", 1, 40, "255,255,255"
   selectChars 1, 30
   check "selected words on white of their own look as others do", pixelsOf(tAll) is tPlain, true
   put "11,11," & edgeOf(30) - 3 & ",28" into tSelected
   colourChars "backgroundColor", 1, 40, empty
   selectChars 1, 30
   put pixelsOf(tSelected) into tPlain
   colourChars "backgroundColor", 1, 40, "255,255,0"
   selectChars 1, 30
   check "selected words on yellow do too, where the selection ends in them", pixelsOf(tSelected) is tPlain, true
   check "and what is not selected stays on yellow", countOf("255,255,0", edgeOf(31), 11, 389, 28) > 50, true

   -- its words keep a colour of their own that reads on the selection
   set the hiliteColor of field "Words" of stack kStack to kSelection
   colourChars "backgroundColor", 1, 40, empty
   colourChars "foregroundColor", 1, 40, "120,0,0"
   selectChars 1, 60
   put pixelsOf(tAll) into tPlain
   colourChars "backgroundColor", 1, 40, "255,255,255"
   selectChars 1, 60
   check "selected words in a colour of their own keep it", pixelsOf(tAll) is tPlain, true

   -- and are black where it does not, such as white chosen for black
   colourChars "foregroundColor", 1, 40, "0,0,0"
   colourChars "backgroundColor", 1, 40, empty
   selectChars 1, 60
   put pixelsOf(tAll) into tPlain
   colourChars "foregroundColor", 1, 40, "255,255,255"
   colourChars "backgroundColor", 1, 40, "0,0,0"
   selectChars 1, 60
   check "selected words in white on black are black on a pale selection", pixelsOf(tAll) is tPlain, true

   -- also when that white is not their own but what the field gives them:
   -- its fill, or with a Mac's look its words' colour
   put "11,11," & edgeOf(40) - 3 & ",28" into tSelected
   put pixelsOf(tSelected) into tPlain
   colourChars "foregroundColor", 1, 40, empty
   selectChars 1, 60
   check "so are those on black with the white of the field", pixelsOf(tSelected) is tPlain, true
   put the lookAndFeel into tLook
   set the lookAndFeel to "Macintosh"
   set the foregroundColor of field "Words" of stack kStack to "255,255,255"
   selectChars 1, 60
   check "and with a Mac's look", the lookAndFeel && (pixelsOf(tSelected) is tPlain), "Macintosh true"
   set the lookAndFeel to tLook
   set the foregroundColor of field "Words" of stack kStack to empty

   -- a list's hilited line keeps the colours in it
   put countOf("255,0,0", 11, 81, 389, 98) into tRed
   set the hilitedLine of field "List" of stack kStack to 1
   seen
   check "the swatch in a list has its colour", tRed > 50, true
   check "and keeps it in the hilited line", countOf("255,0,0", 11, 81, 389, 98), tRed
   check "which is hilited", countOf(kSelection, 11, 81, 389, 98) > 500, true
   delete stack kStack
end checkSelections

command buildText
   create invisible stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to 200, 200, 600, 400
   create field "Words"
   set the rect of field "Words" to 10, 10, 390, 70
   put "Some words that were copied from a web page" & return & "and more words on a second line" into field "Words"
   create field "List"
   set the rect of field "List" to 10, 80, 390, 140
   put "## Red" & return & "## Green" into field "List"
   set the listBehavior of field "List" to true
   set the lockText of field "List" to true
   set the backgroundColor of word 1 of line 1 of field "List" to "255,0,0"
   set the foregroundColor of word 1 of line 1 of field "List" to "255,0,0"
   repeat for each item tField in "Words,List"
      set the threeD of field tField to false
      set the borderWidth of field tField to 0
      set the backgroundColor of field tField to "255,255,255"
      set the hiliteColor of field tField to kSelection
      set the textSize of field tField to 12
   end repeat
   show stack kStack
   seen
end buildText

command colourChars pProperty, pFrom, pTo, pColour
   if pProperty is "backgroundColor" then set the backgroundColor of char pFrom to pTo of field "Words" of stack kStack to pColour
   else set the foregroundColor of char pFrom to pTo of field "Words" of stack kStack to pColour
end colourChars

command selectChars pFrom, pTo
   select char pFrom to pTo of field "Words" of stack kStack
   seen
end selectChars

function edgeOf pChar
   return item 3 of the formattedRect of char pChar of field "Words" of stack kStack
end edgeOf

---------- The window's pixels, as the screen has them

function pixelsOf pRect
   return pixelsIn(item 1 of pRect, item 2 of pRect, item 3 of pRect, item 4 of pRect)
end pixelsOf

function windowPixels @rWidth
   local tOld, tData
   put the defaultStack into tOld
   set the defaultStack to kPicture
   import snapshot from window (the windowID of stack kStack)
   put the imageData of the last image of this card into tData
   put the width of the last image of this card into rWidth
   delete the last image of this card
   set the defaultStack to tOld
   return tData
end windowPixels

function pixelsIn pLeft, pTop, pRight, pBottom
   local tData, tWidth, tPixels, tY
   put windowPixels(tWidth) into tData
   repeat with tY = pTop to pBottom
      put byte (tY * tWidth + pLeft) * 4 + 1 to (tY * tWidth + pRight + 1) * 4 of tData after tPixels
   end repeat
   return base64Encode(sha1Digest(tPixels))
end pixelsIn

function countOf pColour, pLeft, pTop, pRight, pBottom
   local tData, tWidth, tCount, tX, tY, tOffset, tPixel
   put windowPixels(tWidth) into tData
   put numToByte(item 1 of pColour) & numToByte(item 2 of pColour) & numToByte(item 3 of pColour) into tPixel
   put 0 into tCount
   repeat with tY = pTop to pBottom
      repeat with tX = pLeft to pRight
         put (tY * tWidth + tX) * 4 into tOffset
         if byte tOffset + 2 to tOffset + 4 of tData is tPixel then add 1 to tCount
      end repeat
   end repeat
   return tCount
end countOf

command check pName, pGot, pWanted
   if pGot is pWanted then
      put "PASS" && pName & return after sOut
   else
      put "FAIL" && pName & ": got" && pGot & ", wanted" && pWanted & return after sOut
   end if
end check
