script "StandaloneSettingsAppearance"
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

-- OXT-Beyond: the Standalone Settings in the light and the dark appearance:
-- the buttons of its pages, the rows of Inclusions with their small
-- pictures, and the wheel of the window that shows the builder's progress.
-- In the dark one the pictures were dark grey, the rows a middle grey with
-- white words, and the wheel nearly black.

-- (not the name of this script's own stack, which a test cannot delete)
constant kStack = "OXTSettingsAppearanceProbe"
constant kDarkWindow = "45,50,52"

local sFolder, sDark

on TestSetup
   -- (the builder's library, which another test may have loaded already)
   if there is not a stack "revSBLibrary" then
      get the short name of stack (TestGetEngineRepositoryPath() & "/ide-support/revsblibrary.livecodescript")
   end if
   start using stack "revSBLibrary"
   put specialFolderPath("temporary") & slash & "oxt-settings-appearance-" & the milliseconds into sFolder
   create folder sFolder
   create stack kStack
   -- (the Standalone Settings ask to save a stack that has no file)
   save stack kStack as (sFolder & slash & kStack & ".oxtstack")
end TestSetup

on TestTeardown
   __Dark false
   if there is a stack "revStandaloneSettings" then close stack "revStandaloneSettings"
   if kStack is among the lines of the mainStacks then
      revIDESetUnedited kStack
      delete stack kStack
   end if
   if there is a file (sFolder & slash & kStack & ".oxtstack") then delete file (sFolder & slash & kStack & ".oxtstack")
   delete folder sFolder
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

private command __Open pCard
   if there is a stack "revStandaloneSettings" then close stack "revStandaloneSettings"
   revIDEStandaloneSettingsForStack the long id of stack kStack
   wait 500 milliseconds with messages
   TestSendWaitingMessages
   dispatch "navigateToCard" to stack "revStandaloneSettings" with pCard
   wait 500 milliseconds with messages
   TestSendWaitingMessages
end __Open

-- How well the colour pOne is seen on pOther, 1 to 21 (WCAG 2)
private function __Contrast pOne, pOther
   local tLight, tDark
   put max(__Luminance(pOne), __Luminance(pOther)) into tLight
   put min(__Luminance(pOne), __Luminance(pOther)) into tDark
   return (tLight + 0.05) / (tDark + 0.05)
end __Contrast

private function __Luminance pColour
   local tSum, tValue, i
   put 0 into tSum
   repeat with i = 1 to 3
      put item i of pColour / 255 into tValue
      if tValue <= 0.03928 then
         put tValue / 12.92 into tValue
      else
         put ((tValue + 0.055) / 1.055) ^ 2.4 into tValue
      end if
      add tValue * item i of "0.2126,0.7152,0.0722" to tSum
   end repeat
   return tSum
end __Luminance

-- The page that is shown has its button disabled, and a theme may draw an
-- opaque button that is disabled as a box
on TestTheButtonsOfThePages
   local tOpaque, tButtons, tCard, i
   __Open "General"
   put the long id of card "General" of stack "revStandaloneSettings" into tCard
   put 0 into tButtons
   repeat with i = 1 to the number of buttons of group "cards" of tCard
      add 1 to tButtons
      if the opaque of button i of group "cards" of tCard then
         put the short name of button i of group "cards" of tCard & comma after tOpaque
      end if
   end repeat
   TestDiagnostic tButtons && "buttons, opaque:" && tOpaque
   TestAssert "the window has a button for each page", tButtons > 5
   TestAssert "none has a box behind its picture", tOpaque is empty
end TestTheButtonsOfThePages

-- Their pictures: those of the Inclusions and Mac pages are lines
on TestThePicturesOfThePages
   local tDark, tFound, i, tCard
   repeat for each item tDark in "true,false"
      __Dark tDark
      __Open "General"
      put the long id of card "General" of stack "revStandaloneSettings" into tCard
      put 0 into tFound
      repeat with i = 1 to the number of buttons of group "cards" of tCard
         if the icon of button i of group "cards" of tCard > 1000000 then add 1 to tFound
      end repeat
      TestDiagnostic "dark" && tDark & ":" && tFound && "pictures for the dark"
      if tDark then
         TestAssert "dark: Inclusions and Mac have pictures for it", tFound >= 2
      end if
      if not tDark then
         -- (the library asks itself which it is: light, where these tests run)
         dispatch "revIDEIconsForAppearance" to stack "revIDELibrary" with tCard, false
         put 0 into tFound
         repeat with i = 1 to the number of buttons of group "cards" of tCard
            if the icon of button i of group "cards" of tCard > 1000000 then add 1 to tFound
         end repeat
         TestAssert "light: every button has its own picture", tFound is 0
      end if
   end repeat
end TestThePicturesOfThePages

on TestTheRowsOfInclusions
   local tDark, tList, tRow, tRowColour, tOther, tPicture, tLine, i, tFound
   repeat for each item tDark in "true,false"
      __Dark tDark
      __Open "Inclusions"
      put the long id of group "extensionList" of card "Inclusions" of stack "revStandaloneSettings" into tList
      put the viewProp["row color"] of tList into tRowColour
      put the viewProp["alternate row color"] of tList into tOther
      TestDiagnostic "dark" && tDark & ": rows" && tRowColour && "and" && tOther
      if tDark then
         TestAssert "dark: the rows are dark, white words can be read on them", \
               __Contrast("255,255,255", tRowColour) >= 7 and __Contrast("255,255,255", tOther) >= 7
         TestAssert "dark: and the two kinds can be told apart", tRowColour is not tOther
      end if
      -- a row that shows the pictures of the systems
      put empty into tRow
      repeat with i = 1 to 40
         put the dvControlOfRow[i] of tList into tRow
         if tRow is empty then exit repeat
         if the visible of image "macosx" of tRow then exit repeat
         put empty into tRow
      end repeat
      TestAssert "dark" && tDark & ": a row for the Mac is shown", tRow is not empty
      if tRow is empty then next repeat
      put the colorOverlay["color"] of image "macosx" of tRow into tPicture
      put the foregroundColor of graphic "border" of tRow into tLine
      if tDark then
         TestAssert "dark: the picture of the Mac can be seen", \
               __Contrast(tPicture, tRowColour) >= 4.5 and __Contrast(tPicture, tOther) >= 4.5
         TestAssert "dark: so can that of iOS", the colorOverlay["color"] of image "ios" of tRow is tPicture
         TestAssert "dark: the line under a row does not stand out", __Contrast(tLine, tOther) < 1.6
      else
         TestAssert "light: the pictures are as they were drawn", \
               the colorOverlay of image "macosx" of tRow is empty and the colorOverlay of image "ios" of tRow is empty
         TestAssert "light: the line under a row as it was", tLine is "217,217,217"
      end if
   end repeat
end TestTheRowsOfInclusions

-- The wheel of the progress window: twelve lines, one of them the brightest
on TestTheWheelOfTheProgress
   local tWheel, i, tColour, tLeast, tMost, tContrast
   -- (its stack is in memory with the settings')
   get the short name of stack "revStandaloneSettings"
   TestAssert "the progress window is there", there is a stack "revStandaloneProgress"
   put the long id of group "Loader" of card 1 of stack "revStandaloneProgress" into tWheel
   __Dark true
   dispatch "calculateColormap" to tWheel
   put 21 into tLeast
   put 0 into tMost
   repeat with i = 1 to the number of graphics of tWheel
      put the textColor of graphic i of tWheel into tColour
      if tColour is empty then next repeat
      put __Contrast(tColour, kDarkWindow) into tContrast
      put min(tLeast, tContrast) into tLeast
      put max(tMost, tContrast) into tMost
      TestAssert "dark: line" && i && "is lighter than the window", __Luminance(tColour) > __Luminance(kDarkWindow)
   end repeat
   TestDiagnostic "dark: contrast" && round(tLeast, 1) && "to" && round(tMost, 1)
   TestAssert "dark: the brightest is seen well", tMost >= 4.5
   TestAssert "dark: and the others less, so that it goes round", tLeast < tMost / 1.5
   __Dark false
   dispatch "calculateColormap" to tWheel
end TestTheWheelOfTheProgress
