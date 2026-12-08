script "OXTCheckBoxLabelCheck"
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

-- The stack of tools/ci/check_box_label_check.py (see there), which runs
--
--    <standalone engine> tools/ci/check-box-label-check.livecodescript
--
-- on a Mac. It makes check boxes and radio buttons at text sizes 10 to 18
-- and two heights, plain and hilited, and a push button of each size, takes
-- a snapshot of each from the card and writes one line per button to
-- $OXT_CHECK_DIR/log.txt: the rows of the box's ink and of the label's
-- ink, and the columns that hold ink. The card goes to card.png beside it.
-- The Python script decides what passes.

command logLine pText
   put pText & return after URL ("binfile:" & $OXT_CHECK_DIR & "/log.txt")
end logLine

on openStack
   send "runCheck" to me in 300 milliseconds
end openStack

-- 1 when the pixel at pOffset (0-based, in imageData) is ink on white
function isInk pData, pOffset
   local r, g, b
   put byteToNum(byte pOffset + 2 of pData) into r
   put byteToNum(byte pOffset + 3 of pData) into g
   put byteToNum(byte pOffset + 4 of pData) into b
   return (255 - r) + (255 - g) + (255 - b) > 90
end isInk

-- The first and last rows with ink between columns pFrom and pTo, or empty
function inkRows pData, pW, pH, pFrom, pTo
   local tFirst, tLast
   put empty into tFirst
   repeat with y = 0 to pH - 1
      repeat with x = pFrom to min(pTo, pW - 1)
         if isInk(pData, (y * pW + x) * 4) then
            if tFirst is empty then put y into tFirst
            put y into tLast
            exit repeat
         end if
      end repeat
   end repeat
   if tFirst is empty then return empty
   return tFirst & "," & tLast
end inkRows

-- One character a column: # where the column holds ink, . where not
function inkCols pData, pW, pH
   local tCols, tHas
   repeat with x = 0 to pW - 1
      put false into tHas
      repeat with y = 0 to pH - 1
         if isInk(pData, (y * pW + x) * 4) then
            put true into tHas
            exit repeat
         end if
      end repeat
      if tHas then put "#" after tCols else put "." after tCols
   end repeat
   return tCols
end inkCols

command makeButton pName, pStyle, pSize, pRect, pHilite
   create button pName
   set the style of button pName to pStyle
   set the showBorder of button pName to (pStyle is "standard")
   -- as the IDE makes them: a hilited one with threeD draws a bevel along
   -- its bottom and right that runs into its label
   set the threeD of button pName to (pStyle is "standard")
   set the textSize of button pName to pSize
   set the label of button pName to "Label" && pSize
   set the showName of button pName to true
   set the rect of button pName to pRect
   if pHilite then set the hilite of button pName to true
end makeButton

on runCheck
   local tDir, tX, tY, tName, tRect, tData, tW, tH, tCols, tBoxEnd, tGap, tBox, tLabel
   put $OXT_CHECK_DIR into tDir
   try
      logLine "INFO version=" & the version & " platform=" & the platform & " systemVersion=" & the systemVersion & " processor=" & the processor & " appearance=" & the systemAppearance
      set the rect of me to 40,60,40+880,60+300
      set the backgroundColor of me to "255,255,255"
      put 10 into tY
      repeat for each item tSize in "10,11,12,13,14,16,18"
         put 10 into tX
         repeat for each item tKind in "checkbox 18,checkbox 23,radioButton 18,radioButton 23,checkbox 23 on,radioButton 23 on,standard 23"
            put "b" & tSize & "_" & (word 1 of tKind) & "_" & (word 2 of tKind) & "_" & (word 3 of tKind is "on") into tName
            makeButton tName, word 1 of tKind, tSize, (tX & "," & tY & "," & tX + 118 & "," & tY + word 2 of tKind), (word 3 of tKind is "on")
            add 124 to tX
         end repeat
         if tSize > 14 then add 36 to tY else add 30 to tY
      end repeat
      wait 300 milliseconds with messages
      export snapshot from this card to file (tDir & "/card.png") as PNG
      repeat with i = 1 to the number of buttons of me
         put the rect of button i of me into tRect
         import snapshot from rect tRect of card 1 of me
         put the imageData of last image into tData
         put the width of last image into tW
         put the height of last image into tH
         delete last image
         put inkCols(tData, tW, tH) into tCols
         -- the box: the first run of ink; the label: the ink after the
         -- first gap of three columns or more after it
         put empty into tBox
         put empty into tLabel
         put offset("#", tCols) into tBoxEnd
         if tBoxEnd > 0 then
            put offset("...", tCols, tBoxEnd) into tGap
            if tGap > 0 then
               put inkRows(tData, tW, tH, tBoxEnd - 1, tBoxEnd + tGap - 1) into tBox
               put inkRows(tData, tW, tH, tBoxEnd + tGap, tW - 1) into tLabel
            end if
         end if
         logLine "BTN" && the short name of button i of me && "height=" & tH && "box=" & tBox && "label=" & tLabel && "cols=" & tCols
      end repeat
   catch tError
      logLine "ERROR" && tError && "|" && the executionContexts
   end try
   logLine "DONE"
   quit
end runCheck
