script "OXTHiddenCardCheck"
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

-- The stack for tools/ci/hidden_card_check.py (see there), which runs
--
--    <standalone engine> tools/ci/hidden-card-check.livecodescript
--
-- on Linux under Xvfb. A stack with acceleratedRendering changes while it is
-- hidden: it goes to another card, or a graphic of its card gets another
-- colour. What its window shows afterwards is read back from the screen.
-- One card has 3,000 graphics: with the numbers its layers had when it was
-- last drawn, it writes far past the end of a table as long as the other
-- card has layers.
--
-- It writes a PASS or FAIL line for each check to $OXT_HC_OUT, then DONE.

constant kStack = "oxtHiddenCard"
constant kPicture = "oxtHiddenCardPicture"
constant kMany = 3000

local sOut

on startup
   send "changeRun" to me in 200 milliseconds
end startup

on changeRun
   try
      changeCards
   catch tError
      put "FAIL error:" && line 1 of tError & return after sOut
   end try
   put "DONE" & return after sOut
   put sOut into URL ("binfile:" & $OXT_HC_OUT)
   lock messages
   quit 0
end changeRun

command changeCards
   local i, tRound
   create invisible stack kPicture
   create invisible stack kStack
   set the backgroundColor of stack kStack to "255,255,255"
   set the width of stack kStack to 320
   set the height of stack kStack to 240
   set the topLeft of stack kStack to 100,100
   set the defaultStack to kStack
   lock screen
   create graphic "last"
   set the rect of it to 10,10,60,60
   set the style of graphic "last" to "rectangle"
   set the opaque of graphic "last" to true
   set the backgroundColor of graphic "last" to "255,0,0"
   repeat with i = 2 to kMany
      clone graphic "last"
      set the name of it to "more"
   end repeat
   set the name of this card to "many"
   create card "few"
   create graphic "one"
   set the style of graphic "one" to "rectangle"
   set the rect of graphic "one" to 100,10,150,60
   set the opaque of graphic "one" to true
   set the backgroundColor of graphic "one" to "0,0,255"
   unlock screen
   set the acceleratedRendering of stack kStack to true
   check "the stack is drawn with acceleratedRendering", the acceleratedRendering of stack kStack, true

   go card "many" of stack kStack
   show stack kStack
   seen
   repeat with tRound = 1 to 3
      go card "few" of stack kStack
      seen
      hide stack kStack
      go card "many" of stack kStack
      set the height of stack kStack to 240 + tRound
      seen
      show stack kStack
      seen
      check "round" && tRound & ": the card it went to while hidden", colorsShown(), "255,0,0 and white"
      hide stack kStack
      go card "few" of stack kStack
      set the height of stack kStack to 250 + tRound
      seen
      show stack kStack
      seen
      check "round" && tRound & ": and back", colorsShown(), "white and 0,0,255"
   end repeat
   -- hidden, and to another card, before a change of the card that showed
   -- was drawn: the window is drawn once more then
   go card "many" of stack kStack
   seen
   repeat with tRound = 1 to 3
      go card "few" of stack kStack
      seen
      lock screen
      set the backgroundColor of graphic "one" of card "few" of stack kStack to "0,0," & 250 + tRound
      hide stack kStack
      go card "many" of stack kStack
      unlock screen
      seen
      show stack kStack
      seen
      check "round" && tRound & ": hidden before it was drawn", colorsShown(), "255,0,0 and white"
   end repeat
   -- a change of the card itself while it is hidden
   go card "few" of stack kStack
   seen
   hide stack kStack
   set the backgroundColor of graphic "one" of card "few" of stack kStack to "0,255,0"
   seen
   show stack kStack
   seen
   check "a change of its card while it is hidden", colorsShown(), "white and 0,255,0"
   close stack kStack
end changeCards

command seen
   wait 200 milliseconds with messages
end seen

-- What the screen shows where the first card has its graphics, and where
-- the second has its one
function colorsShown
   return colorAt(35, 35) && "and" && colorAt(125, 35)
end colorsShown

function colorAt pX, pY
   local tData, tOffset
   put pictureOf(the windowID of stack kStack) into tData
   put (pY * the width of stack kStack + pX) * 4 into tOffset
   get byteToNum(byte tOffset + 2 of tData), byteToNum(byte tOffset + 3 of tData), byteToNum(byte tOffset + 4 of tData)
   if it is "255,255,255" then return "white"
   return it
end colorAt

-- The window's pixels as the screen has them
function pictureOf pWindow
   local tOld, tData
   put the defaultStack into tOld
   set the defaultStack to kPicture
   import snapshot from window pWindow
   put the imageData of the last image of this card into tData
   delete the last image of this card
   set the defaultStack to tOld
   return tData
end pictureOf

command check pName, pGot, pWanted
   if pGot is pWanted then
      put "PASS" && pName & return after sOut
   else
      put "FAIL" && pName & ": got" && pGot & ", wanted" && pWanted & return after sOut
   end if
end check
