script "CoreRecentStacks"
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

-- OXT-Beyond: the window of recent stacks (File > Browse Recent Files...)
-- draws itself with no recent stack too. The field that its pictures stand
-- in is made together with the first picture, and the script went on to size
-- it all the same: an error that nobody saw, with a group left on the card.
-- The names below the pictures are whole, or end in three dots: they were
-- cut off at both ends.

local sWindow, sRecent, sTool

on TestSetup
   put revIDEGetPreference("cRecentStackPaths") into sRecent
   put the tool into sTool
   -- the window is a substack of the preferences' stack file
   get the short name of stack "revPreferencesGUI"
   put the long id of card 1 of stack "RecentStacksAsGallery" into sWindow
end TestSetup

on TestTeardown
   send "closeCard" to sWindow
   lock messages
   close stack "RecentStacksAsGallery"
   unlock messages
   revIDESetPreference "cRecentStackPaths", sRecent
   choose sTool
end TestTeardown

-- Draws the window for the recent stacks pPaths; the script error, or empty
private function __Draw pPaths
   local tError
   revIDESetPreference "cRecentStackPaths", pPaths
   lock messages
   open stack "RecentStacksAsGallery"
   unlock messages
   set the icon of button "Refresh" of sWindow to 0
   try
      send "openCard" to sWindow
   catch tError
      return tError
   end try
   return empty
end __Draw

private command __IsDrawn pWhat, pError
   TestAssert "no script error:" && pWhat, pError is empty
   if pError is not empty then TestDiagnostic line 1 to 3 of pError
   TestAssert "the refresh button has its picture:" && pWhat, the icon of button "Refresh" of sWindow is not 0
   TestAssert "nothing is left of the drawing:" && pWhat, there is not a group "mainGroup" of sWindow
end __IsDrawn

on TestNoRecentStack
   __IsDrawn "no recent stack", __Draw(empty)
   TestAssert "there is no picture", there is not a field "scroller" of sWindow
end TestNoRecentStack

on TestARecentStack
   __IsDrawn "one recent stack", __Draw("/no such folder/Once.oxtstack")
   TestAssert "there is one picture", the number of chars of field "scroller" of sWindow is 1
   TestAssert "its field has room for two rows", the height of field "scroller" of sWindow is 480
end TestARecentStack

-- The name below the first picture, as it is drawn: how wide its yellow
-- strip is, and how many points of the two columns at each end of the strip
-- have some of the name's black on them
private function __Caption
   local tImage, tData, tWide, tHigh, tAt, tRed, tGreen, tBlue, tLeft, tRight, tDark, x, y
   put the long id of image "1_GalleryItem.png" of sWindow into tImage
   put the imageData of tImage into tData
   put the width of tImage into tWide
   put the height of tImage into tHigh
   -- the strip is at the picture's lower edge, which has an empty margin of
   -- four points: the row above that has the strip's yellow only
   put (tHigh - 6) * tWide * 4 into tAt
   put 0 into tLeft
   put 0 into tRight
   repeat with x = 1 to tWide
      if byteToNum(byte tAt + 4 * x - 2 of tData) > 200 and byteToNum(byte tAt + 4 * x - 1 of tData) > 200 and byteToNum(byte tAt + 4 * x of tData) < 100 then
         if tLeft is 0 then put x into tLeft
         put x into tRight
      end if
   end repeat
   if tLeft is 0 then return "0,0"
   put 0 into tDark
   repeat with y = tHigh - 34 to tHigh - 5
      repeat for each item x in (tLeft, tLeft + 1, tRight - 1, tRight)
         put ((y - 1) * tWide + x - 1) * 4 into tAt
         put byteToNum(byte tAt + 2 of tData) into tRed
         put byteToNum(byte tAt + 3 of tData) into tGreen
         put byteToNum(byte tAt + 4 of tData) into tBlue
         if tRed + tGreen < 300 then add 1 to tDark
      end repeat
   end repeat
   return (tRight - tLeft + 1) & comma & tDark
end __Caption

on TestTheNameBelowAPictureIsWhole
   local tName, tCaption
   repeat for each item tName in "WWWWWW MMMMMM.oxtstack,i.rev,A stack with a name that is a good deal longer than its picture is wide and more.oxtstack"
      TestAssert "no script error:" && tName, __Draw("/no such folder/" & tName) is empty
      put __Caption() into tCaption
      TestDiagnostic tName & ": the name's strip is" && item 1 of tCaption && "wide, with" && item 2 of tCaption && "dark points at its ends"
      TestAssert "the name has a strip:" && tName, item 1 of tCaption > 20
      TestAssert "nothing of the name is cut off:" && tName, item 2 of tCaption is 0
      send "closeCard" to sWindow
   end repeat
end TestTheNameBelowAPictureIsWhole
