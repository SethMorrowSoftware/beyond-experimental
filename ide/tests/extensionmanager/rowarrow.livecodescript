script "ExtensionManagerRowArrow"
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

-- OXT-Beyond: the arrow at the end of a row of the Extension Manager, which
-- opens the row's menu, was black on the dark appearance's dark rows.

local sDark

on TestTeardown
   local tStack
   __Dark false
   put revIDEPaletteToStackName("extension manager") into tStack
   if tStack is not empty and there is a stack tStack then close stack tStack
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

on TestTheArrowOfARow
   local tStack, tDark, tTemplate, tRow, tArrow
   repeat for each item tDark in "true,false"
      __Dark tDark
      put revIDEPaletteToStackName("extension manager") into tStack
      if tStack is not empty and there is a stack tStack then close stack tStack
      revIDEOpenPalette "extension manager"
      wait 500 milliseconds with messages
      TestSendWaitingMessages
      put the foregroundColor of widget "ActionIcon" of group "extensionRow" of card "templates" of stack tStack into tTemplate
      put the dvControlOfRow[1] of group "extensionList" of card "list" of stack tStack into tRow
      TestAssert "dark" && tDark & ": the list has a row", tRow is not empty and there is a tRow
      if tRow is empty then next repeat
      put the foregroundColor of widget "ActionIcon" of tRow into tArrow
      TestDiagnostic "dark" && tDark & ": the arrow is" && tArrow & ", the template's" && tTemplate
      if tDark then
         TestAssert "dark: the arrow is light", item 1 of tArrow > 180 and item 2 of tArrow > 180 and item 3 of tArrow > 180
      else
         TestAssert "light: the arrow is the template's", tArrow is tTemplate
      end if
   end repeat
end TestTheArrowOfARow
