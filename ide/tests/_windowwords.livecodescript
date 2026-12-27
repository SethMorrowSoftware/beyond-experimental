script "TestWindowWords"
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

-- OXT-Beyond: whether the words of a window of the IDE have the room they
-- need, for the tests of its windows.
--
--   put the long id of stack <this file> into sWords
--   insert the script of sWords into back
--   openUnseen "revRotate"
--   put wordsWithoutRoom("revRotate") into tCut  -- in the window's own font
--   setWindowFont "revRotate", "DejaVu Sans", 13
--   ...
--   closeUnseen "revRotate"
--   remove the script of sWords from back

local sFont, sSize, sVisible

-- The words of a window that is not open have no size, so it is opened,
-- without its messages and where nobody sees it
command openUnseen pStack
   lock messages
   keepWindowFont pStack
   put the visible of stack pStack into sVisible[pStack]
   set the visible of stack pStack to false
   open stack pStack
   unlock messages
end openUnseen

command closeUnseen pStack
   lock messages
   giveBackWindowFont pStack
   close stack pStack
   set the visible of stack pStack to sVisible[pStack]
   unlock messages
end closeUnseen

-- (a window that its own scripts have opened already is measured between
-- these two)
command keepWindowFont pStack
   put the textFont of stack pStack into sFont[pStack]
   put the textSize of stack pStack into sSize[pStack]
end keepWindowFont

command giveBackWindowFont pStack
   setWindowFont pStack, sFont[pStack], sSize[pStack]
end giveBackWindowFont

command setWindowFont pStack, pFont, pSize
   set the textFont of stack pStack to pFont
   set the textSize of stack pStack to pSize
end setWindowFont

-- The two fonts the tests measure in: the desktop's own, and Ubuntu's, one
-- of the widest. Each line is a font and a size
function fontsToMeasureIn pStack
   local tFonts
   put sFont[pStack] & tab & sSize[pStack] into tFonts
   if "DejaVu Sans" is among the lines of the fontNames then put return & "DejaVu Sans" & tab & 13 after tFonts
   return tFonts
end fontsToMeasureIn

-- One line for each label, check box, radio button and button of the card
-- pCard of stack pStack whose words do not have the room they need: which
-- it is, how wide or high it is and how wide or high it must be. The
-- formatted size has a margin on each side (8 points for a field, 4 for a
-- button), and nothing is cut off while one of the two is still there
function wordsWithoutRoom pStack, pCard
   local tCut, tControl, tCard, tKind, tMargin, tWraps, tHigh, tShown, i
   if pCard is empty then put 1 into pCard
   put the long id of card pCard of stack pStack into tCard
   repeat with i = 1 to the number of controls of tCard
      put the long id of control i of tCard into tControl
      if not isShown(tControl) then next repeat
      put word 1 of tControl into tKind
      if tKind is "field" then
         if the style of tControl is not "transparent" or the text of tControl is empty then next repeat
         put 8 into tMargin
         put not the dontWrap of tControl into tWraps
         put highWithoutEmptyLines(tControl) into tHigh
         if tHigh - tMargin > the height of tControl then
            put describeControl(tControl) && "is" && the height of tControl && "high, not" && tHigh - tMargin & return after tCut
         end if
      else if tKind is "button" then
         if not the showName of tControl or the style of tControl is "menu" and the menuMode of tControl is not "option" then next repeat
         if the label of tControl is empty and (the short name of tControl is empty or the short name of tControl is the abbreviated id of tControl) then next repeat
         put 4 into tMargin
         put false into tWraps
         -- (the words of a check box are around its middle, up to half a
         -- point lower than that, so the tails of a "g" or a "p" need a
         -- point more than the line is high)
         put the label of tControl into tShown
         if tShown is empty then put the short name of tControl into tShown
         if the style of tControl is among the items of "checkbox,radiobutton" and matchText(tShown, "[gjpqy]") and \
               the formattedHeight of tControl - 2 * tMargin + 1 > the height of tControl then
            put describeControl(tControl) && "is" && the height of tControl && "high, not" && the formattedHeight of tControl - 2 * tMargin + 1 & return after tCut
         end if
      else
         next repeat
      end if
      if the formattedWidth of tControl is 0 then
         put describeControl(tControl) && "is not measured" & return after tCut
      else if not tWraps and the formattedWidth of tControl - tMargin > the width of tControl then
         put describeControl(tControl) && "is" && the width of tControl && "wide, not" && the formattedWidth of tControl - tMargin & return after tCut
      end if
   end repeat
   return tCut
end wordsWithoutRoom

-- One line for each two controls of the card of which the words of one run
-- into the other: which they are and by how much
function wordsThatMeet pStack, pCard
   local tMeet, tCard, tControl, tShown, tSeen, tWide, tHigh, tOne, tTwo, i, j
   if pCard is empty then put 1 into pCard
   put the long id of card pCard of stack pStack into tCard
   put 0 into tShown
   repeat with i = 1 to the number of controls of tCard
      put the long id of control i of tCard into tControl
      if word 1 of tControl is among the items of "group,graphic" then next repeat
      if not isShown(tControl) then next repeat
      add 1 to tShown
      put tControl into tSeen[tShown]["control"]
      put whatIsSeenOf(tControl) into tSeen[tShown]["rect"]
   end repeat
   repeat with i = 1 to tShown - 1
      put tSeen[i]["rect"] into tOne
      if tOne is empty then next repeat
      repeat with j = i + 1 to tShown
         put tSeen[j]["rect"] into tTwo
         if tTwo is empty then next repeat
         put min(item 3 of tOne, item 3 of tTwo) - max(item 1 of tOne, item 1 of tTwo) into tWide
         put min(item 4 of tOne, item 4 of tTwo) - max(item 2 of tOne, item 2 of tTwo) into tHigh
         if tWide > 0 and tHigh > 2 then
            put describeControl(tSeen[i]["control"]) && "and" && describeControl(tSeen[j]["control"]) && "meet:" && tWide && "by" && tHigh & return after tMeet
         end if
      end repeat
   end repeat
   return tMeet
end wordsThatMeet

-- The rectangle of what is seen of a control: the words of a label, with
-- the box of a check box or a radio button; all of anything else. Empty when
-- it is nothing
private function whatIsSeenOf pControl
   local tRect, tWide, tHigh
   put the rect of pControl into tRect
   if word 1 of pControl is "button" and the style of pControl is among the items of "checkbox,radiobutton" then
      -- (the words begin beside the box, and are as high as a line)
      put item 1 of tRect + the formattedWidth of pControl - 4 into item 3 of tRect
      put (item 2 of tRect + item 4 of tRect) div 2 into tHigh
      put tHigh - 7 into item 2 of tRect
      put tHigh + 7 into item 4 of tRect
   end if
   if word 1 of pControl is "field" and the style of pControl is "transparent" then
      if the text of pControl is empty then return empty
      if not the dontWrap of pControl then
         put min(the formattedWidth of pControl, the width of pControl) - 16 into tWide
      else
         put the formattedWidth of pControl - 16 into tWide
      end if
      put highWithoutEmptyLines(pControl) - 16 into tHigh
      if the textAlign of pControl is "right" then
         put item 3 of tRect - 8 - tWide into item 1 of tRect
      else if the textAlign of pControl is "center" then
         put (item 1 of tRect + item 3 of tRect - tWide) div 2 into item 1 of tRect
      else
         add 8 to item 1 of tRect
      end if
      put item 1 of tRect + tWide into item 3 of tRect
      put item 2 of tRect + 8 into item 2 of tRect
      put item 2 of tRect + tHigh into item 4 of tRect
   end if
   return tRect
end whatIsSeenOf

-- The buttons and menus of the card that are lower than most of the IDE's,
-- so that a Mac's are cut off. (A Mac's button is whole from 24 points on:
-- of one of 23, the usual height, the engine leaves the line at the top out,
-- and of a menu at every height.)
function buttonsTooLow pStack, pCard
   local tLow, tControl, tCard, i
   if pCard is empty then put 1 into pCard
   put the long id of card pCard of stack pStack into tCard
   repeat with i = 1 to the number of buttons of tCard
      put the long id of button i of tCard into tControl
      if not isShown(tControl) then next repeat
      if the style of tControl is "standard" and the height of tControl < 23 or \
            the style of tControl is "menu" and the menuMode of tControl is "option" and the height of tControl < 22 then
         put describeControl(tControl) && "is" && the height of tControl && "high" & return after tLow
      end if
   end repeat
   return tLow
end buttonsTooLow

-- The formatted height of a field, without the empty lines that some of the
-- IDE's labels end with
-- The first and the last row of a field that have some of its words on
-- them, in the coordinates of its card: "top,bottom". The picture of the
-- field that they are read from is made in stack pStack, and is gone again.
-- (The field has no background of its own.)
function rowsWithWords pField, pStack
   local tSaved, tData, tWide, tHigh, tFirst, tLast, x, y
   put the defaultStack into tSaved
   set the defaultStack to pStack
   import snapshot from pField
   put the alphaData of last image into tData
   put the width of last image into tWide
   put the height of last image into tHigh
   delete last image
   set the defaultStack to tSaved
   put 0 into tFirst
   repeat with y = 1 to tHigh
      repeat with x = 1 to tWide
         if byteToNum(byte (y - 1) * tWide + x of tData) > 100 then
            if tFirst is 0 then put y into tFirst
            put y into tLast
            exit repeat
         end if
      end repeat
   end repeat
   return the top of pField + tFirst - 1 & comma & the top of pField + tLast
end rowsWithWords

private function highWithoutEmptyLines pField
   local tHigh, tText
   put the formattedHeight of pField into tHigh
   put the text of pField into tText
   repeat while the last char of tText is return
      subtract the formattedHeight of line 1 of pField from tHigh
      delete the last char of tText
   end repeat
   return tHigh
end highWithoutEmptyLines

private function describeControl pControl
   local tWords
   put the short name of pControl into tWords
   if word 1 of pControl is "field" then put line 1 of the text of pControl into tWords
   if word 1 of pControl is "button" and the label of pControl is not empty then put line 1 of the label of pControl into tWords
   return word 1 to 3 of pControl && quote & tWords & quote
end describeControl

private function isShown pControl
   repeat while word 1 of pControl is not "card" and word 1 of pControl is not "stack"
      if not the visible of pControl then return false
      put the long id of the owner of pControl into pControl
   end repeat
   return true
end isShown
