script "ProjectBrowserRowPictures"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

-- OXT-Beyond: the small pictures of the Project Browser's rows and the
-- lines between them (pbColorRow of its behavior, which the rows' behaviors
-- call). The pictures are drawn for light rows: on dark ones those of
-- fields, graphics, stacks and cards could hardly be seen, a lock that is
-- off was brighter than an eye that is on, and the lines were nearly white;
-- and on a chosen row, blue in both appearances, the eye was grey on blue.
-- Each test asks for both appearances, whatever this desktop's is.

constant kStack = "OXT PB Row Pictures"
constant kDark = "30,30,30"
constant kDarkAlternate = "42,42,42"

local sBrowser, sRow, sButton

on TestSetup
   local tList, tEnd
   create stack kStack
   set the defaultStack to kStack
   create button "First"
   put the long id of button "First" of stack kStack into sButton
   put revIDEPaletteToStackName("project browser") into sBrowser
   revIDEOpenPalette "project browser"
   wait 500 milliseconds with messages
   TestSendWaitingMessages
   revIDEShowInProjectBrowser sButton
   put the long id of group "objectList" of card "list" of stack sBrowser into tList
   -- (messages fill the list: on a busy machine that takes longer)
   put the seconds + 30 into tEnd
   repeat
      wait 500 milliseconds with messages
      TestSendWaitingMessages
      dispatch function "getVisibleRow" to card "list" of stack sBrowser with sButton
      put the dvControlOfRow[the result] of tList into sRow
      if sRow is not empty or the seconds > tEnd then exit repeat
   end repeat
end TestSetup

on TestTeardown
   if sBrowser is not empty and there is a stack sBrowser then close stack sBrowser
   if there is a stack kStack then delete stack kStack
end TestTeardown

private command colorRow pHilited, pHiliteColor, pDark
   dispatch "pbColorRow" to stack sBrowser with sRow, pHilited, pHiliteColor, pDark
end colorRow

private function pictureName pButton
   dispatch function "pbPictureName" to stack sBrowser with the long id of button pButton of sRow
   return the result
end pictureName

private function linesId pName
   if there is not an image (pName && "lines") of card "templates" of stack sBrowser then return "none"
   return the id of image (pName && "lines") of card "templates" of stack sBrowser
end linesId

on TestLightRowsShowThePicturesAsTheyAre
   local tButton
   TestAssert "the test's button has a row", sRow is not empty and there is a sRow
   if sRow is empty then exit TestLightRowsShowThePicturesAsTheyAre
   colorRow true, "48,160,209", true
   colorRow false, empty, false
   repeat for each item tButton in "controlIcon,visible,cantSelect"
      TestAssert "light:" && tButton && "has no colour laid over it", the colorOverlay of button tButton of sRow is empty
   end repeat
   TestAssert "light: the picture of a button", the icon of button "controlIcon" of sRow is \
         the id of image "button.png" of card "templates" of stack sBrowser
   TestAssert "light: the eye that is on", the icon of button "visible" of sRow is \
         the id of image "visible_on" of card "templates" of stack sBrowser
   TestAssert "light: the lock that is off", the icon of button "cantSelect" of sRow is \
         the id of image "cantSelect_off" of card "templates" of stack sBrowser
   TestAssert "light: the line under the row as it was", the foregroundColor of graphic "bottom_border" of sRow is "234,234,234"
end TestLightRowsShowThePicturesAsTheyAre

on TestDarkRowsShowThemInLightLines
   local tKind, tOn, tOff, tLine, tBack
   if sRow is empty then
      TestAssert "the test's button has a row", false
      exit TestDarkRowsShowThemInLightLines
   end if
   colorRow false, empty, true
   TestAssert "dark: the lines of a button's picture", the icon of button "controlIcon" of sRow is linesId("button.png")
   TestAssert "dark: the lines of the eye", the icon of button "visible" of sRow is linesId("visible_on")
   TestAssert "dark: the lines of the lock", the icon of button "cantSelect" of sRow is linesId("cantSelect_off")
   put the colorOverlay["color"] of button "controlIcon" of sRow into tKind
   put the colorOverlay["color"] of button "visible" of sRow into tOn
   put the colorOverlay["color"] of button "cantSelect" of sRow into tOff
   put the foregroundColor of graphic "bottom_border" of sRow into tLine
   repeat for each line tBack in kDark & return & kDarkAlternate
      TestAssert "dark: a button's picture can be seen on" && tBack, __Contrast(tKind, tBack) >= 4.5
      TestAssert "dark: the eye that is on can be seen on" && tBack, __Contrast(tOn, tBack) >= 4.5
      TestAssert "dark: the lock that is off can be told on" && tBack, __Contrast(tOff, tBack) >= 2
      TestAssert "dark: the line under a row does not stand out from" && tBack, __Contrast(tLine, tBack) < 1.6
   end repeat
   TestAssert "dark: what is off is dimmer than what is on", __Contrast(tOff, kDark) < __Contrast(tOn, kDark) / 1.5
   TestAssert "dark: laid over the lines in full", the colorOverlay["opacity"] of button "visible" of sRow is 255
end TestDarkRowsShowThemInLightLines

on TestAChosenRowsPicturesCanBeSeen
   local tDark, tText, tBlue
   if sRow is empty then
      TestAssert "the test's button has a row", false
      exit TestAChosenRowsPicturesCanBeSeen
   end if
   put revIDEColor("dataView_hiliteColor") into tBlue
   put revIDEHilitedTextColor(tBlue) into tText
   repeat for each item tDark in "true,false"
      colorRow true, tBlue, tDark
      TestAssert "chosen, dark" && tDark & ": the picture has the words' colour", \
            the colorOverlay["color"] of button "controlIcon" of sRow is tText
      TestAssert "chosen, dark" && tDark & ": so has the eye that is on", \
            the colorOverlay["color"] of button "visible" of sRow is tText
      TestAssert "chosen, dark" && tDark & ": the lock that is off is between that and the blue", \
            __Contrast(the colorOverlay["color"] of button "cantSelect" of sRow, tBlue) < __Contrast(tText, tBlue) and \
            __Contrast(the colorOverlay["color"] of button "cantSelect" of sRow, tBlue) > 1.4
      TestAssert "chosen, dark" && tDark & ": the eye is lines", the icon of button "visible" of sRow is linesId("visible_on")
   end repeat
   -- a hilite that is given by name, as a preference may give it
   colorRow true, "blue", false
   TestAssert "chosen, a colour by name: the lock has a colour", the colorOverlay["color"] of button "cantSelect" of sRow is not empty
end TestAChosenRowsPicturesCanBeSeen

on TestTheEyeCanStillBeSwitched
   local tDark
   if sRow is empty then
      TestAssert "the test's button has a row", false
      exit TestTheEyeCanStillBeSwitched
   end if
   repeat for each item tDark in "false,true"
      set the visible of sButton to true
      wait 300 milliseconds with messages
      TestSendWaitingMessages
      colorRow false, empty, tDark
      TestAssert "dark" && tDark & ": the eye is on", pictureName("visible") is "visible_on"
      dispatch "toggleVisible" to sRow
      TestAssert "dark" && tDark & ": a click on it hides the button", the visible of sButton is false
      TestAssert "dark" && tDark & ": and the eye is off", pictureName("visible") is "visible_off"
      colorRow false, empty, tDark
      dispatch "toggleVisible" to sRow
      TestAssert "dark" && tDark & ": another shows it again", the visible of sButton is true
      TestAssert "dark" && tDark & ": and the eye is on again", pictureName("visible") is "visible_on"
   end repeat
   dispatch "toggleCantSelect" to sRow
   TestAssert "a click on the lock locks the button", the cantSelect of sButton is true
   TestAssert "and the lock is on", pictureName("cantSelect") is "cantSelect_on"
   dispatch "toggleCantSelect" to sRow
   TestAssert "another unlocks it", the cantSelect of sButton is false
end TestTheEyeCanStillBeSwitched

on TestTheLinesOfAPicture
   local tFrom, tCopy, tAlphas, tSolid, tClear, i
   if sRow is empty then
      TestAssert "the test's button has a row", false
      exit TestTheLinesOfAPicture
   end if
   colorRow false, empty, true
   put the long id of image "button.png" of card "templates" of stack sBrowser into tFrom
   if linesId("button.png") is "none" then
      TestAssert "the picture's lines are there", false
      exit TestTheLinesOfAPicture
   end if
   put the long id of image "button.png lines" of card "templates" of stack sBrowser into tCopy
   TestAssert "as large as the picture", the width of tCopy is the width of tFrom and the height of tCopy is the height of tFrom
   put the alphaData of tCopy into tAlphas
   put 0 into tSolid
   put 0 into tClear
   repeat with i = 1 to the number of bytes of tAlphas
      if byteToNum(byte i of tAlphas) > 200 then add 1 to tSolid
      if byteToNum(byte i of tAlphas) < 30 then add 1 to tClear
   end repeat
   TestDiagnostic "solid:" && tSolid && "clear:" && tClear && "of" && the number of bytes of tAlphas
   TestAssert "its frame and its letter are there", tSolid > 20
   TestAssert "what was white in it is clear", tClear > 60
end TestTheLinesOfAPicture

-- the pictures of the libraries and of the headings have colours of their
-- own, and keep them on a row that is not chosen
on TestPicturesWithColoursKeepThem
   local tKept
   if sRow is empty then
      TestAssert "the test's button has a row", false
      exit TestPicturesWithColoursKeepThem
   end if
   put the icon of button "controlIcon" of sRow into tKept
   set the icon of button "controlIcon" of sRow to the id of image "Library stack" of card "templates" of stack sBrowser
   colorRow false, empty, true
   TestAssert "dark: the picture itself", the icon of button "controlIcon" of sRow is \
         the id of image "Library stack" of card "templates" of stack sBrowser
   TestAssert "dark: with nothing laid over it", the colorOverlay of button "controlIcon" of sRow is empty
   colorRow true, "48,160,209", true
   TestAssert "chosen: in the words' colour, as before", the colorOverlay["color"] of button "controlIcon" of sRow is \
         revIDEHilitedTextColor("48,160,209") and the colorOverlay["opacity"] of button "controlIcon" of sRow is 191
   set the icon of button "controlIcon" of sRow to tKept
end TestPicturesWithColoursKeepThem

private function __Luminance pRGB
   local tLuminance, tChannel, tValue
   put 0 into tLuminance
   repeat with tChannel = 1 to 3
      put item tChannel of pRGB / 255 into tValue
      if tValue <= 0.03928 then
         put tValue / 12.92 into tValue
      else
         put ((tValue + 0.055) / 1.055) ^ 2.4 into tValue
      end if
      add tValue * item tChannel of "0.2126,0.7152,0.0722" to tLuminance
   end repeat
   return tLuminance
end __Luminance

private function __Contrast pA, pB
   local tA, tB
   if the number of items of pA is not 3 or the number of items of pB is not 3 then return 0
   put __Luminance(pA) + 0.05 into tA
   put __Luminance(pB) + 0.05 into tB
   return max(tA, tB) / min(tA, tB)
end __Contrast
