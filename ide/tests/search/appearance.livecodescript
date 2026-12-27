script "FindAndReplaceAppearance"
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

-- OXT-Beyond: Find and Replace, "Specific open stack file": the arrow of
-- the menu beside the stack's name was nearly black on the dark appearance's
-- window.

constant kArrow = 202662
constant kDarkOffset = 1000000

local sDark

on TestTeardown
   local tStack
   __Dark false
   put revIDEPaletteToStackName("search") into tStack
   if tStack is not empty and there is a stack tStack then
      close stack tStack
      if tStack is among the lines of the mainStacks then delete stack tStack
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

-- How many buttons of the window show the picture pIcon
private function __Showing pStack, pIcon
   local tFound, i
   put 0 into tFound
   repeat with i = 1 to the number of buttons of card 1 of stack pStack
      if the icon of button i of card 1 of stack pStack is pIcon then add 1 to tFound
   end repeat
   return tFound
end __Showing

on TestTheArrowOfTheMenu
   local tStack, tDark
   -- (from its file each time: its pictures stay as they are while it is
   -- in memory)
   repeat for each item tDark in "false,true"
      __Dark tDark
      put revIDEPaletteToStackName("search") into tStack
      if tStack is among the lines of the mainStacks then delete stack tStack
      revIDEOpenPalette "search"
      wait 300 milliseconds with messages
      TestSendWaitingMessages
      if tDark then
         TestAssert "dark: the arrow is the one for the dark", __Showing(tStack, kDarkOffset + kArrow) > 0
         TestAssert "dark: and none is the dark one", __Showing(tStack, kArrow) is 0
      else
         TestAssert "light: the arrow is as it was drawn", __Showing(tStack, kArrow) > 0
         TestAssert "light: and none is for the dark", __Showing(tStack, kDarkOffset + kArrow) is 0
      end if
   end repeat
end TestTheArrowOfTheMenu
