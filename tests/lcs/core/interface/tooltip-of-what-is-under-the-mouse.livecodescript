script "CoreInterfaceTooltipOfWhatIsUnderTheMouse"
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

-- The tooltip is on the screen while the mouse is over a control that has one. When
-- a script changes it meanwhile the old words are gone at once, and it goes when they
-- are taken away. The tooltip of a control that the mouse is not over changes nothing
-- that is to be seen.

constant kStack = "Tooltip"

-- A setting that is not the stack's
local sDelay

on TestSetup
   TestSkipIfNot "ui"
   TestSkipIfNot "desktop"
   put the toolTipDelay into sDelay
   set the toolTipDelay to 20
   create stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to 60,60,460,360
   create button "under"
   set the rect of button "under" to 20,20,120,44
   set the toolTip of button "under" to "one"
   create button "beside"
   set the rect of button "beside" to 20,240,120,264
end TestSetup

on TestTeardown
   set the toolTipDelay to sDelay
   if there is a stack kStack then delete stack kStack
end TestTeardown

-- What is on the screen below the first button, where its tooltip opens
private function _Screen
   local tImage, tPicture
   wait 200 milliseconds with messages
   import snapshot from rect (globalLoc("20,46"), globalLoc("380,230"))
   put it into tImage
   put the imageData of tImage into tPicture
   delete tImage
   return "x" & tPicture
end _Screen

on TestTheTooltipChangesUnderTheMouse
   local tNone, tOne
   set the caseSensitive to true
   set the defaultStack to kStack
   set the screenMouseLoc to globalLoc("300,280")
   put _Screen() into tNone
   if the mouseLoc is not "300,280" then
      TestSkip "the tooltip of a control under the mouse", "a script can't move the mouse here"
      exit TestTheTooltipChangesUnderTheMouse
   end if

   set the screenMouseLoc to globalLoc("70,30")
   put _Screen() into tOne
   if tOne is tNone then
      TestSkip "the tooltip of a control under the mouse", "none opens here"
      exit TestTheTooltipChangesUnderTheMouse
   end if

   set the toolTip of button "beside" to "of another one"
   TestAssert "that of another control changes nothing", _Screen() is tOne

   set the toolTip of button "under" to "two words, and more"
   TestAssert "the old words go when there are others", _Screen() is not tOne

   set the toolTip of button "under" to empty
   TestAssert "it goes when they are taken away", _Screen() is tNone

   set the toolTip of button "under" to "one"
   TestAssert "and is there again with new ones", _Screen() is tOne

   set the screenMouseLoc to globalLoc("300,280")
   TestAssert "it goes with the mouse", _Screen() is tNone
end TestTheTooltipChangesUnderTheMouse
