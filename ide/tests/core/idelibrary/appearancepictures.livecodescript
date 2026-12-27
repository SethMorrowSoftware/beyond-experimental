script "CoreIDELibraryAppearancePictures"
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

-- OXT-Beyond: the small pictures of the IDE's buttons are drawn for a light
-- window; in the dark appearance the buttons show copies that can be seen
-- there (revIDEIconsForAppearance of revIDELibrary). Each test asks for
-- both appearances, whatever this desktop's is.

constant kStack = "OXT Appearance Pictures"
constant kDarkOffset = 1000000
-- (all of them dark lines on nothing)
constant kLines = "200888,202662,202663,202667,202668,202669,202670,202672,202706,202707,202708,202709,202710,202711,203281,203282,203283,203284,203285,203286,203287,203288,203289,203290"
-- (the two warning signs and the cross that empties a field, on white)
constant kSigns = "202696,202697,205493"

on TestSetup
   create stack kStack
end TestSetup

on TestTeardown
   if there is a stack kStack then delete stack kStack
end TestTeardown

private function newButton pIcon, pHiliteIcon
   set the defaultStack to kStack
   create button
   set the icon of it to pIcon
   if pHiliteIcon is not empty then set the hiliteIcon of it to pHiliteIcon
   return the long id of it
end newButton

-- the picture's own stack comes first, as it does for a button
private function pictureOf pIcon
   local tStack
   repeat for each item tStack in "revIcons,revGeneralIcons,revStandaloneSettings,revIDELibrary"
      if there is an image id pIcon of stack tStack then return the long id of image id pIcon of stack tStack
   end repeat
   throw "no picture" && pIcon
end pictureOf

-- how light the pixels of a picture are that are not clear, 0 to 255
private function lightness pImage
   local tPixels, tAlphas, tSum, tCount, i
   put the imageData of pImage into tPixels
   put the alphaData of pImage into tAlphas
   repeat with i = 1 to the number of bytes of tAlphas
      if byteToNum(byte i of tAlphas) < 128 then next repeat
      add byteToNum(byte 4 * i - 2 of tPixels) * 0.299 + byteToNum(byte 4 * i - 1 of tPixels) * 0.587 + \
            byteToNum(byte 4 * i of tPixels) * 0.114 to tSum
      add 1 to tCount
   end repeat
   return tSum / tCount
end lightness

on TestPicturesOfLinesAreLightInTheDark
   local tButton, tIcon, tBefore, tAfter
   repeat for each item tIcon in kLines
      put newButton(tIcon) into tButton
      revIDEIconsForAppearance tButton, true
      TestAssert "picture" && tIcon && "has a copy for the dark", the icon of tButton is kDarkOffset + tIcon
      put lightness(pictureOf(tIcon)) into tBefore
      put lightness(pictureOf(kDarkOffset + tIcon)) into tAfter
      TestDiagnostic "picture" && tIcon && "lightness" && round(tBefore) && "and" && round(tAfter)
      -- (some are middle grey, and seen on both)
      TestAssert "picture" && tIcon && "is for light, and its copy for dark", tBefore < 145 and tAfter > 125
      TestAssert "picture" && tIcon && "has the same shape", \
            the alphaData of pictureOf(tIcon) is the alphaData of pictureOf(kDarkOffset + tIcon)
      revIDEIconsForAppearance tButton, false
      TestAssert "picture" && tIcon && "is itself again in the light", the icon of tButton is tIcon
   end repeat
end TestPicturesOfLinesAreLightInTheDark

-- The white around the three goes, and on white they look as they did
on TestSignsHaveNoWhiteAroundThem
   local tButton, tIcon, tPixels, tAlphas, tNewPixels, tNewAlphas, tWidth, tHeight, tCorners, tMost, tShown, i, j
   repeat for each item tIcon in kSigns
      put newButton(tIcon) into tButton
      revIDEIconsForAppearance tButton, true
      put the imageData of pictureOf(tIcon) into tPixels
      put the alphaData of pictureOf(tIcon) into tAlphas
      put the imageData of pictureOf(kDarkOffset + tIcon) into tNewPixels
      put the alphaData of pictureOf(kDarkOffset + tIcon) into tNewAlphas
      put the width of pictureOf(tIcon) into tWidth
      put the height of pictureOf(tIcon) into tHeight
      put 0 into tCorners
      -- (the signs stand on the whole of their last row)
      repeat for each item i in 1, tWidth, 2 * tWidth, 3 * tWidth
         add byteToNum(byte i of tNewAlphas) to tCorners
      end repeat
      TestAssert "picture" && tIcon && "is clear in its upper corners", tCorners is 0
      TestAssert "picture" && tIcon && "is there in its middle", \
            byteToNum(byte ((tHeight div 2) * tWidth + tWidth div 2) of tNewAlphas) is 255
      put 0 into tMost
      repeat with i = 1 to the number of bytes of tAlphas
         if byteToNum(byte i of tAlphas) is 0 then next repeat
         repeat with j = 4 * i - 2 to 4 * i
            put 255 + (byteToNum(byte j of tNewPixels) - 255) * byteToNum(byte i of tNewAlphas) / 255 into tShown
            put max(tMost, abs(tShown - byteToNum(byte j of tPixels))) into tMost
         end repeat
      end repeat
      TestDiagnostic "picture" && tIcon && "differs by at most" && round(tMost) && "on white"
      TestAssert "picture" && tIcon && "looks as it did on white", tMost <= 40
   end repeat
end TestSignsHaveNoWhiteAroundThem

-- The Script Editor's toolbar: Undo's dark blue arrow becomes a lighter
-- blue, and lighter than when it cannot be pressed; Step Into gets back the
-- lines beside its arrow
private function colourShown pIcon, pBack
   local tPixels, tAlphas, tSum, tCount, tAlpha, i, j
   put the imageData of pictureOf(pIcon) into tPixels
   put the alphaData of pictureOf(pIcon) into tAlphas
   repeat with i = 1 to the number of bytes of tAlphas
      put byteToNum(byte i of tAlphas) into tAlpha
      if tAlpha < 100 then next repeat
      add 1 to tCount
      repeat with j = 1 to 3
         add pBack + (byteToNum(byte 4 * i - 3 + j of tPixels) - pBack) * tAlpha / 255 to tSum[j]
      end repeat
   end repeat
   return round(tSum[1] / tCount), round(tSum[2] / tCount), round(tSum[3] / tCount)
end colourShown

on TestToolbarOfTheScriptEditor
   local tButton, tDim, tUndo, tDisabled
   put newButton(205006) into tButton
   set the disabledIcon of tButton to 205150
   revIDEIconsForAppearance tButton, true
   TestAssert "dark: Undo has its copy", the icon of tButton is kDarkOffset + 205006
   TestAssert "dark: and for when there is nothing to undo", the disabledIcon of tButton is kDarkOffset + 205150
   put colourShown(205006, 37) into tDim
   put colourShown(kDarkOffset + 205006, 37) into tUndo
   put colourShown(kDarkOffset + 205150, 37) into tDisabled
   TestDiagnostic "Undo" && tDim & ", in the dark" && tUndo & ", nothing to undo" && tDisabled
   TestAssert "dark: it is blue still", item 3 of tUndo > item 1 of tUndo + 40
   TestAssert "dark: and much lighter", item 2 of tUndo > item 2 of tDim + 60
   TestAssert "dark: lighter than with nothing to undo", item 2 of tUndo > item 2 of tDisabled + 40
   revIDEIconsForAppearance tButton, false
   TestAssert "light: Undo itself", the icon of tButton is 205006 and the disabledIcon of tButton is 205150
   put newButton(205002) into tButton
   put colourShown(205002, 37) into tDim
   revIDEIconsForAppearance tButton, true
   put colourShown(kDarkOffset + 205002, 37) into tUndo
   TestDiagnostic "Step Into" && tDim & ", in the dark" && tUndo
   TestAssert "dark: Step Into's lines are light", item 1 of tUndo > item 1 of tDim + 60
end TestToolbarOfTheScriptEditor

-- The picture of a Linux window (the Geometry page of the Property
-- Inspector): its dark title bar, with the three buttons in it, stays as it
-- is, pixel for pixel, and what is below becomes dark. (Two of the buttons
-- were garbled once: their greys are bytes that are letters as text, and a
-- capital and a small one were taken for the same.)
on TestLinuxWindowKeepsItsTitleBar
   local tButton, tPixels, tDark, tWidth, tRow, tWrong, i
   put newButton(210118) into tButton
   revIDEIconsForAppearance tButton, true
   TestAssert "dark: it has its copy", the icon of tButton is kDarkOffset + 210118
   put the imageData of pictureOf(210118) into tPixels
   put the imageData of pictureOf(kDarkOffset + 210118) into tDark
   put 4 * the width of pictureOf(210118) into tWidth
   put 0 into tWrong
   set the caseSensitive to true
   repeat with i = 0 to 21
      if byte i * tWidth + 1 to (i + 1) * tWidth of tPixels is not byte i * tWidth + 1 to (i + 1) * tWidth of tDark then
         add 1 to tWrong
      end if
   end repeat
   TestDiagnostic tWrong && "rows of the title bar differ"
   TestAssert "dark: the title bar and its buttons are as they were", tWrong is 0
   put byte 40 * tWidth + 41 to 40 * tWidth + 44 of tPixels into tRow
   TestAssert "light: the window is light", byteToNum(byte 2 of tRow) > 200
   put byte 40 * tWidth + 41 to 40 * tWidth + 44 of tDark into tRow
   TestAssert "dark: the window is dark", byteToNum(byte 2 of tRow) < 80
end TestLinuxWindowKeepsItsTitleBar

-- The turned square beside Replicate's "Rotate": the arrow at its right was
-- black on a dark window. It is light, and the squares, their black lines and
-- their shadow are as they were, pixel for pixel.
on TestReplicatesArrowIsLightInTheDark
   local tButton, tPixels, tDark, tAlphas, tWidth, tColumn, tArrow, tDim, tWrong, i
   put newButton(200721) into tButton
   revIDEIconsForAppearance tButton, true
   TestAssert "dark: it has its copy", the icon of tButton is kDarkOffset + 200721
   put the imageData of pictureOf(200721) into tPixels
   put the alphaData of pictureOf(200721) into tAlphas
   put the imageData of pictureOf(kDarkOffset + 200721) into tDark
   put the width of pictureOf(200721) into tWidth
   put 0 into tArrow
   put 0 into tDim
   put 0 into tWrong
   set the caseSensitive to true
   repeat with i = 1 to the number of bytes of tAlphas
      if byteToNum(byte i of tAlphas) < 128 then next repeat
      put (i - 1) mod tWidth into tColumn
      if tColumn > 24 or (tColumn > 21 and i <= 7 * tWidth) then
         add 1 to tArrow
         -- (its shadow is a grey of 172)
         if byteToNum(byte 4 * i - 1 of tDark) < 172 then
            add 1 to tDim
         end if
      else if byte 4 * i - 2 to 4 * i of tPixels is not byte 4 * i - 2 to 4 * i of tDark then
         add 1 to tWrong
      end if
   end repeat
   TestDiagnostic "pixels of the arrow" && tArrow & ", not light" && tDim & ", changed beside it" && tWrong
   TestAssert "dark: the arrow is light", tArrow > 15 and tDim is 0
   TestAssert "dark: the squares are as they were", tWrong is 0
   TestAssert "dark: nothing is added", tAlphas is the alphaData of pictureOf(kDarkOffset + 200721)
   revIDEIconsForAppearance tButton, false
   TestAssert "light: the picture itself", the icon of tButton is 200721
end TestReplicatesArrowIsLightInTheDark

on TestOtherPicturesAreLeft
   local tButton
   -- (no icon, one of nobody's, and one of the IDE's with colours)
   repeat for each item tIcon in "0,99999999,202702"
      put newButton(tIcon) into tButton
      revIDEIconsForAppearance tButton, true
      TestAssert "icon" && tIcon && "stays in the dark", the icon of tButton is tIcon
      revIDEIconsForAppearance tButton, false
      TestAssert "icon" && tIcon && "stays in the light", the icon of tButton is tIcon
   end repeat
end TestOtherPicturesAreLeft

-- A card's buttons all get theirs, the one shown while it is pressed too,
-- and they follow when the desktop switches
on TestWindowFollowsTheDesktop
   local tFirst, tSecond, tNobody
   put newButton(200888, 202662) into tFirst
   put newButton(202670) into tSecond
   revIDEIconsForAppearance the long id of card 1 of stack kStack, false
   TestAssert "light: the pictures themselves", the icon of tFirst is 200888 and the icon of tSecond is 202670
   revIDEIconsAppearanceChanged true
   TestAssert "dark: the first button's copy", the icon of tFirst is kDarkOffset + 200888
   TestAssert "dark: and the one for when it is pressed", the hiliteIcon of tFirst is kDarkOffset + 202662
   TestAssert "dark: the second button's copy", the icon of tSecond is kDarkOffset + 202670
   revIDEIconsAppearanceChanged false
   TestAssert "light again: the pictures themselves", \
         the icon of tFirst is 200888 and the hiliteIcon of tFirst is 202662 and the icon of tSecond is 202670
   -- (a window that has gone is forgotten without an error)
   delete stack kStack
   try
      revIDEIconsAppearanceChanged true
   catch tNobody
   end try
   TestAssert "a window that is gone does no harm", tNobody is empty
   revIDEIconsAppearanceChanged revIDEAppearanceIsDark()
end TestWindowFollowsTheDesktop

-- For a picture in a line of a field
on TestPictureOfALine
   TestAssert "dark: the copy", revIDEIconForAppearance(202670, true) is kDarkOffset + 202670
   TestAssert "dark: of a copy, the copy", revIDEIconForAppearance(kDarkOffset + 202670, true) is kDarkOffset + 202670
   TestAssert "light: the picture", revIDEIconForAppearance(202670, false) is 202670
   TestAssert "light: of a copy, the picture", revIDEIconForAppearance(kDarkOffset + 202670, false) is 202670
   TestAssert "any other stays", revIDEIconForAppearance(202702, true) is 202702
end TestPictureOfALine
