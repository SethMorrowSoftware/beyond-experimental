script "MessageBoxRowPictures"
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

-- OXT-Beyond: the small pictures in the rows of the Message Box's lists
-- (front scripts, back scripts, stacks in use, pending messages). The one
-- at the start of a row was dark grey on nearly black in the dark
-- appearance, and in the row that is chosen it was the accent colour, a
-- blue on blue. The button at the end stood on a square of another grey.
-- And the window beside the name of the stack, above the lists, was dark
-- grey on a dark grey.

constant kStack = "TestMessageBoxRowPictures"
constant kBlue = "10,95,244"

local sBox, sDark

on TestSetup
   local tKind
   put revIDEPaletteToStackName("message box") into sBox
   create stack kStack
   set the defaultStack to kStack
   -- (a copy of what the lists copy for each of their rows)
   repeat for each item tKind in "frontScriptsRow,stacksRow"
      copy group tKind of card "templates" of stack sBox to card 1 of stack kStack
   end repeat
end TestSetup

on TestTeardown
   __Dark false
   if there is a stack kStack then
      revIDESetUnedited kStack
      delete stack kStack
   end if
end TestTeardown

-- the dark appearance is stood in for (_darkdesktop.livecodescript)
private command __Dark pDark
   local tFile
   if sDark is not empty then remove the script of sDark from back
   put empty into sDark
   if pDark then
      set the itemDelimiter to slash
      put item 1 to -3 of the filename of this me & "/_darkdesktop.livecodescript" into tFile
      put the long id of stack tFile into sDark
      insert the script of sDark into back
   end if
end __Dark

-- The row pKind with something in it, and its picture
private command __Fill pKind, @rRow, @rPicture
   local tData
   put the long id of group pKind of card 1 of stack kStack into rRow
   put "stack" && quote & kStack & quote & comma & the long id of stack kStack & ",12,-" into tData
   dispatch "FillInData" to rRow with tData, 1
   put the long id of image "stack.png" of rRow into rPicture
end __Fill

on TestThePictureOfAChosenRow
   local tKind, tRow, tPicture, tShown
   repeat for each item tKind in "frontScriptsRow,stacksRow"
      __Fill tKind, tRow, tPicture
      set the dvHilite[kBlue] of tRow to true
      put the colorOverlay["color"] of tPicture into tShown
      TestDiagnostic tKind & ", chosen:" && tShown
      TestAssert tKind & ": the chosen row's picture has the colour of its words", tShown is revIDEHilitedTextColor(kBlue)
      TestAssert tKind & ": which is not the blue behind it", tShown is among the lines of "0,0,0" & return & "255,255,255"
   end repeat
end TestThePictureOfAChosenRow

on TestThePictureOfOtherRows
   local tKind, tDark, tRow, tPicture, tShown
   repeat for each item tKind in "frontScriptsRow,stacksRow"
      repeat for each item tDark in "false,true,false"
         __Dark tDark
         __Fill tKind, tRow, tPicture
         -- (chosen, and then no longer)
         set the dvHilite[kBlue] of tRow to true
         set the dvHilite[kBlue] of tRow to false
         put the colorOverlay["color"] of tPicture into tShown
         TestDiagnostic tKind & ", dark" && tDark & ":" && tShown
         if tDark then
            TestAssert tKind & ", dark: its picture is light", item 1 of tShown > 180 and item 3 of tShown > 180
         else
            TestAssert tKind & ", light: its picture is as it was drawn", the colorOverlay of tPicture is empty
         end if
      end repeat
   end repeat
end TestThePictureOfOtherRows

-- The small window beside the name of the stack that the Message Box works
-- with, in each of its three sizes: how light its pixels are, 0 to 255
private function __WindowLightness
   local tPicture, tPixels, tAlphas, tSum, tCount, i
   dispatch "positionOpenStacksButton" to stack sBox
   put the icon of button "Open Stacks" of group "Stacks" of card "Single Line" of stack sBox into tPicture
   if tPicture > 1000000 then
      put the long id of image id tPicture of stack "revIDELibrary" into tPicture
   else
      put the long id of image id tPicture of stack sBox into tPicture
   end if
   put the imageData of tPicture into tPixels
   put the alphaData of tPicture into tAlphas
   repeat with i = 1 to the number of bytes of tAlphas
      if byteToNum(byte i of tAlphas) < 128 then next repeat
      add byteToNum(byte 4 * i - 2 of tPixels) to tSum
      add 1 to tCount
   end repeat
   return round(tSum / tCount)
end __WindowLightness

on TestTheWindowBesideTheStacksName
   local tBefore, tSize, tDark, tShown, tError
   put revIDEGetPreference("revPaletteFrameSize") into tBefore
   try
      repeat for each item tSize in "small,medium,large"
         revIDESetPreference "revPaletteFrameSize", tSize
         repeat for each item tDark in "false,true,false"
            __Dark tDark
            put __WindowLightness() into tShown
            TestDiagnostic tSize & ", dark" && tDark & ": the window is" && tShown
            if tDark then
               TestAssert tSize & ", dark: the window beside the stack's name is light", tShown > 150
            else
               TestAssert tSize & ", light: the window beside the stack's name is dark", tShown < 110
            end if
         end repeat
      end repeat
   catch tError
   end try
   __Dark false
   revIDESetPreference "revPaletteFrameSize", tBefore
   dispatch "positionOpenStacksButton" to stack sBox
   if tError is not empty then throw tError
end TestTheWindowBesideTheStacksName

-- The buttons at the end of the rows, on the row's own colour
on TestTheButtonsAtTheEnd
   local tKind, i, tButtons
   repeat for each item tKind in "frontScriptsRow,stacksRow,pendingMessagesRow"
      put 0 into tButtons
      repeat with i = 1 to the number of buttons of group tKind of card "templates" of stack sBox
         add 1 to tButtons
         TestAssert tKind & ": nothing behind" && the short name of button i of group tKind of card "templates" of stack sBox, \
               not the opaque of button i of group tKind of card "templates" of stack sBox
      end repeat
      TestAssert tKind & ": it has a button", tButtons > 0
   end repeat
end TestTheButtonsAtTheEnd
