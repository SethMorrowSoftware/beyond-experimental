script "OXTScreenCheck"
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

-- The part of tools/ci/screen_check.py that runs in the engine: it says what a script
-- sees of the computer's screens, and makes what opens a window of its own near the edge
-- of one, a menu or a tooltip. window-check.livecodescript makes the stacks and notes the
-- messages, and is a library beside this one.

-- What a script saw of the screens, and which one each stack was on, the last time
local sSeen

on screenCheckStart
   local tScript, tHandler
   -- (whether a script that is told so sees the new screens already)
   put the script of stack "Messages" into tScript
   put "on desktopChanged p1, p2, p3, p4" & return into tHandler
   replace tHandler with tHandler & "windowCheckSay" && quote & "the screens are" && quote && \
         "& screenCheckList(the screenRects)" & return in tScript
   set the script of stack "Messages" to tScript
end screenCheckStart

function screenCheckList pLines
   if pLines is empty then return "(none)"
   replace return with " and " in pLines
   return pLines
end screenCheckList

-- What is something else than the last time
on screenCheckLook
   local tNow, tStack
   put screenCheckList(the screenRects) into tNow
   if the working screenRects is not the screenRects then
      put ", with room at" && screenCheckList(the working screenRects) after tNow
   end if
   if the effective working screenRects is not the working screenRects then
      put ", and at" && screenCheckList(the effective working screenRects) after tNow
   end if
   put "; the main one is" && the screenRect & ", its middle" && the screenLoc after tNow
   if the working screenRect is not line 1 of the working screenRects then
      put ", its room" && the working screenRect after tNow
   end if
   put "; the windowBoundingRect is" && the windowBoundingRect after tNow
   put "; the scale is" && screenCheckList(shortScales()) after tNow
   put ", at most" && the systemPixelScale & ", and" && the pixelScale after tNow
   if the usePixelScaling then put " (used)" after tNow
   seen "screens", "a script sees the screens" && tNow
   repeat for each item tStack in "Main,Other,Third,Dialog,Palette"
      put empty into tNow
      if there is a stack tStack and the mode of stack tStack is not 0 then
         put tStack && "is on screen" && the screen of stack tStack into tNow
      end if
      seen tStack, tNow
   end repeat
end screenCheckLook

private command seen pWhat, pNow
   if pNow is not sSeen[pWhat] then
      if pNow is not empty then windowCheckSay pNow
      put pNow into sSeen[pWhat]
   end if
end seen

private function shortScales
   local tLine, tOut
   repeat for each line tLine in the screenPixelScales
      put tLine + 0 & return after tOut
   end repeat
   delete the last char of tOut
   return tOut
end shortScales

on screenCheckEnd
   put empty into sSeen
end screenCheckEnd

-- In stack "Main": a button with this kind of menu, or one with a tooltip
on screenCheckMenu pMode, pRect, pCount
   local tItems, tNumber
   repeat with tNumber = 1 to pCount
      put "Item" && tNumber & return after tItems
   end repeat
   delete the last char of tItems
   set the defaultStack to "Main"
   create button "menu"
   set the style of button "menu" to "menu"
   set the menuMode of button "menu" to pMode
   set the rect of button "menu" to pRect
   set the text of button "menu" to tItems
   set the defaultStack to "Exchange"
end screenCheckMenu

on screenCheckTooltip pRect, pText
   set the defaultStack to "Main"
   create button "tip"
   set the rect of button "tip" to pRect
   set the toolTip of button "tip" to pText
   set the defaultStack to "Exchange"
end screenCheckTooltip

-- A stack that has this rect and comes from disk
on screenCheckSaved pName, pRect
   local tFile
   lock messages
   put the tempName into tFile
   set the rect of stack pName to pRect
   save stack pName as tFile
   delete stack pName
   get the name of stack tFile
   -- (what is noted of a stack goes by its name, which the long id has only of one
   -- without a file)
   set the filename of stack pName to empty
   delete file tFile
   unlock messages
   set the defaultStack to "Exchange"
end screenCheckSaved

-- The colour in the middle of a picture of this part of the screen, and how large it is
on screenCheckPicture pRect
   local tData, tAt
   set the defaultStack to "Exchange"
   import snapshot from rect pRect
   put the imageData of the last image into tData
   put (the height of the last image div 2) * (the width of the last image) * 4 + \
         (the width of the last image div 2) * 4 into tAt
   windowCheckSay "a picture of" && the width of the last image & "x" & the height of the last image & \
         ", in the middle" && byteToNum(byte tAt + 2 of tData) & "," & byteToNum(byte tAt + 3 of tData) & \
         "," & byteToNum(byte tAt + 4 of tData)
   delete the last image
end screenCheckPicture
