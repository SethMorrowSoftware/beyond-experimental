script "CoreInterfaceShownAtOnce"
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

/*
When a property of an object is set, the engine draws again what it takes to look
different (engine/src/redraw.cpp, and the setters in exec-interface-*.cpp). The screen
must then show what it shows when all of the window is drawn again.

The first tests are settings that did not do so, in LiveCode 9.6.3 too. Those after them
set every property of every kind of object, which lcs-input-files/object-settings.txt has.
The last one sets properties by chance, but the same ones in every run.
*/

constant kWidth = 200
constant kHeight = 160

on TestSetup
   TestSkipIfNot "ui"
   -- Not tried yet: whether what a window shows can be read on every Mac and Windows, and
   -- whether their themes draw a part as they draw all of it
   TestSkipIfNot "platform", "Linux"
end TestSetup

private function _Quoted pText
   return quote & pText & quote
end _Quoted

private command _ShowStack
   if there is a stack "ShownAtOnce" then delete stack "ShownAtOnce"
   create invisible stack "ShownAtOnce"
   set the defaultStack to "ShownAtOnce"
   set the rect of this stack to 100, 100, 100 + kWidth, 100 + kHeight
   set the backgroundColor of this card to "white"
   set the blinkRate to 60000
   -- the first field of a card gets the focus when the card is opened, and a list shows it
   create field "Focus"
   set the rect of field "Focus" to 0, 0, 1, 1
   set the style of field "Focus" to "transparent"
   show stack "ShownAtOnce"
   wait 50 milliseconds with messages
end _ShowStack

-- Pixels of many colours
private function _Pixels pCount
   local tData
   repeat with tPixel = 1 to pCount
      put numToByte(255) & numToByte((tPixel * 7) mod 256) & numToByte((tPixel * 31) mod 256) & \
            numToByte((tPixel * 101) mod 256) after tData
   end repeat
   return tData
end _Pixels

-- (The middle of an even number of pixels lies between two of them, and drawn smaller it can
-- be either one.)
private command _MakeImage
   create image "Picture"
   set the lockLoc of image "Picture" to true
   set the rect of image "Picture" to 60, 50, 93, 75
   set the imageData of image "Picture" to _Pixels(33 * 25)
end _MakeImage

-- What the screen shows of the window
private function _Screen
   local tImage, tPicture
   wait 0 milliseconds with messages
   import snapshot from rect (globalLoc("0,0"), globalLoc(kWidth & comma & kHeight))
   put it into tImage
   put the imageData of tImage into tPicture
   delete tImage
   return tPicture
end _Screen

local sDifference
local sFar = 16

-- Whether two pictures of the window look the same, and in sDifference where they do not.
-- (A picture that is drawn larger or turned, a gradient and a soft edge can have pixels of
-- slightly another colour when only a part of the window is drawn: up to sFar of 255.)
private function _LooksLike pShown, pDrawn
   local tLeft, tTop, tRight, tBottom, tAt, tMost, tCount, tFar
   if pShown is pDrawn then return true
   put kWidth into tLeft
   put kHeight into tTop
   put -1 into tRight
   put -1 into tBottom
   put 0 into tMost
   put 0 into tCount
   repeat with tRow = 0 to kHeight - 1
      put tRow * kWidth * 4 into tAt
      if byte tAt + 1 to tAt + kWidth * 4 of pShown is byte tAt + 1 to tAt + kWidth * 4 of pDrawn then next repeat
      repeat with tColumn = 0 to kWidth - 1
         put (tRow * kWidth + tColumn) * 4 into tAt
         if byte tAt + 1 to tAt + 4 of pShown is byte tAt + 1 to tAt + 4 of pDrawn then next repeat
         put 0 into tFar
         repeat with tColor = 2 to 4
            put max(tFar, abs(byteToNum(byte tAt + tColor of pShown) - byteToNum(byte tAt + tColor of pDrawn))) into tFar
         end repeat
         if tFar <= sFar then next repeat
         add 1 to tCount
         put max(tMost, tFar) into tMost
         put min(tLeft, tColumn) into tLeft
         put max(tRight, tColumn) into tRight
         put min(tTop, tRow) into tTop
         put tRow into tBottom
      end repeat
   end repeat
   put tCount && "pixels in" && tLeft & comma & tTop & comma & (tRight + 1) & comma & (tBottom + 1) & \
         ", by at most" && tMost into sDifference
   return tCount is 0
end _LooksLike

-- Whether the window shows what it shows when all of it is drawn again
private function _IsDrawn
   local tShown
   put _Screen() into tShown
   lock screen
   set the backgroundColor of this card to "255,255,254"
   set the backgroundColor of this card to "white"
   unlock screen
   return _LooksLike(tShown, _Screen())
end _IsDrawn

-- Whether the window shows what it shows after its card was left and opened again. (The
-- focus is not looked at. It comes with the first wait after that.)
private function _IsOpenedAgain
   local tShown, tHadCards
   focus on nothing
   put _Screen() into tShown
   put the number of cards of this stack into tHadCards
   lock screen
   lock messages
   if tHadCards is 1 then
      create card
      set the backgroundColor of this card to "white"
   end if
   go to card 2 of this stack
   go to card 1 of this stack
   unlock messages
   unlock screen
   wait 0 milliseconds with messages
   focus on nothing
   return _LooksLike(tShown, _Screen())
end _IsOpenedAgain

private command _LookAtSetting pWhat, pObject, pProperty, pValue
   local tBefore, tDrawn
   put _Screen() into tBefore
   do "set the" && pProperty && "of" && pObject && "to pValue"
   put _IsDrawn() into tDrawn
   TestAssert pWhat && "is seen at once", tDrawn
   TestAssert pWhat && "looks different", _Screen() is not tBefore
end _LookAtSetting

-- How smooth a picture is that is drawn larger than it is, or turned
on TestQualityOfAnImage
   _ShowStack
   _MakeImage
   set the rect of image "Picture" to 60, 50, 140, 110
   _LookAtSetting "a good picture", "image" && _Quoted("Picture"), "resizeQuality", "good"
   _LookAtSetting "the best one", "image" && _Quoted("Picture"), "resizeQuality", "best"
   _LookAtSetting "a normal one", "image" && _Quoted("Picture"), "resizeQuality", "normal"
   -- a button that has it as its icon
   set the visible of image "Picture" to false
   create button "Icon"
   set the style of button "Icon" to "rectangle"
   set the rect of button "Icon" to 40, 20, 160, 120
   set the showIcon of button "Icon" to true
   set the showName of button "Icon" to false
   set the icon of button "Icon" to the id of image "Picture"
   _LookAtSetting "a good icon", "image" && _Quoted("Picture"), "resizeQuality", "good"
   _LookAtSetting "a normal icon", "image" && _Quoted("Picture"), "resizeQuality", "normal"
end TestQualityOfAnImage

-- An image that is turned, and no longer locked, takes the size its picture has
on TestTurnedImageWithoutItsLock
   local tRect
   _ShowStack
   _MakeImage
   set the lockLoc of image "Picture" to false
   set the angle of image "Picture" to 30
   set the lockLoc of image "Picture" to true
   set the rect of image "Picture" to 60, 50, 90, 130
   TestAssert "a turned image of another size", _IsDrawn()
   put the rect of image "Picture" into tRect
   _LookAtSetting "the image without its lock", "image" && _Quoted("Picture"), "lockLoc", "false"
   TestAssert "it has another size then", the rect of image "Picture" is not tRect
end TestTurnedImageWithoutItsLock

-- The lines below and through a text are no part of its font
on TestLinesOfAName
   local tObject, tStyle
   _ShowStack
   create button "Thing"
   set the style of button "Thing" to "rectangle"
   set the rect of button "Thing" to 10, 5, 150, 45
   create graphic "Thing"
   set the showName of graphic "Thing" to true
   set the rect of graphic "Thing" to 10, 50, 150, 90
   create button "Inside"
   set the rect of button "Inside" to 10, 125, 150, 150
   group button "Inside"
   set the name of it to "Thing"
   set the showName of group "Thing" to true
   repeat for each item tObject in "button,graphic,group"
      put space & _Quoted("Thing") after tObject
      do "set the textSize of" && tObject && "to 18"
      repeat for each item tStyle in "underline,plain,strikeout,plain"
         _LookAtSetting word 1 of tObject && tStyle, tObject, "textStyle", tStyle
      end repeat
   end repeat
end TestLinesOfAName

on TestShadowWithANumber
   _ShowStack
   create button "Shadow"
   set the style of button "Shadow" to "rectangle"
   set the rect of button "Shadow" to 40, 40, 150, 100
   _LookAtSetting "a shadow", "button" && _Quoted("Shadow"), "shadow", "true"
   _LookAtSetting "a shadow of 12", "button" && _Quoted("Shadow"), "shadow", 12
   _LookAtSetting "a shadow of 2", "button" && _Quoted("Shadow"), "shadow", 2
end TestShadowWithANumber

-- A script gave an option menu another label, and then chose the line that was chosen
on TestLineOfAMenuAgain
   _ShowStack
   create button "Menu"
   set the style of button "Menu" to "menu"
   set the menuMode of button "Menu" to "option"
   set the rect of button "Menu" to 40, 40, 160, 64
   set the text of button "Menu" to "One" & return & "Two" & return & "Three"
   set the menuHistory of button "Menu" to 2
   TestAssertIs "the line that was chosen", the label of button "Menu", "Two"
   _LookAtSetting "a label", "button" && _Quoted("Menu"), "label", "Choose one"
   _LookAtSetting "the same line again", "button" && _Quoted("Menu"), "menuHistory", 2
   TestAssertIs "the line again", the label of button "Menu", "Two"
end TestLineOfAMenuAgain

on TestNameOfALockedGroup
   _ShowStack
   create button "Inside"
   set the rect of button "Inside" to 60, 60, 160, 90
   group button "Inside"
   set the name of it to "Things"
   set the lockLoc of group "Things" to true
   set the rect of group "Things" to 20, 20, 180, 140
   set the showBorder of group "Things" to true
   set the vScrollbar of group "Things" to true
   _LookAtSetting "a name", "group" && _Quoted("Things"), "showName", "true"
   _LookAtSetting "no name", "group" && _Quoted("Things"), "showName", "false"
end TestNameOfALockedGroup

-- A pattern in letters starts where the text does, also when only a part of the text is
-- drawn again
on TestTextInAPattern
   local tObject
   _ShowStack
   _MakeImage
   set the visible of image "Picture" to false
   create field "Thing"
   put "Some text of it" & return & "and a second line" into field "Thing"
   create button "Thing"
   set the style of button "Thing" to "rectangle"
   set the label of button "Thing" to "Some text of it"
   repeat for each item tObject in "field,button"
      put space & _Quoted("Thing") after tObject
      do "set the rect of" && tObject && "to 40, 40, 161, 103"
      do "set the textSize of" && tObject && "to 16"
      do "set the foregroundPattern of" && tObject && "to the id of image" && _Quoted("Picture")
      TestAssert word 1 of tObject && "with a pattern", _IsDrawn()
      create graphic "Over"
      set the rect of graphic "Over" to 73, 57, 111, 79
      set the opaque of graphic "Over" to true
      TestAssert "something over it", _IsDrawn()
      delete graphic "Over"
      TestAssert "and gone again", _IsDrawn()
      do "hide" && tObject
   end repeat
end TestTextInAPattern

-- The scrollbars lie inside the border
on TestScrollbarsInsideTheBorder
   _ShowStack
   create field "Text"
   set the rect of field "Text" to 40, 30, 160, 120
   put "One" & return & "Two" & return & "Three" into field "Text"
   set the vScrollbar of field "Text" to true
   set the hScrollbar of field "Text" to true
   _LookAtSetting "a wide border of a field", "field" && _Quoted("Text"), "borderWidth", 9
   TestAssert "the field looks the same when it is opened again", _IsOpenedAgain()
   delete field "Text"

   create button "Inside"
   set the rect of button "Inside" to 60, 60, 160, 90
   group button "Inside"
   set the name of it to "Things"
   set the lockLoc of group "Things" to true
   set the rect of group "Things" to 40, 30, 150, 120
   set the vScrollbar of group "Things" to true
   set the hScrollbar of group "Things" to true
   set the borderWidth of group "Things" to 7
   _LookAtSetting "a border of a group", "group" && _Quoted("Things"), "showBorder", "true"
   TestAssert "the group looks the same when it is opened again", _IsOpenedAgain()
   _LookAtSetting "a narrower border", "group" && _Quoted("Things"), "borderWidth", 2
   TestAssert "and it does then", _IsOpenedAgain()
end TestScrollbarsInsideTheBorder

-- The number that a scale shows has the font of scales
on TestNumberOfAScale
   _ShowStack
   create scrollbar "Scale"
   set the style of scrollbar "Scale" to "scale"
   set the rect of scrollbar "Scale" to 40, 20, 150, 120
   set the showValue of scrollbar "Scale" to true
   TestAssert "the scale looks the same when it is opened again", _IsOpenedAgain()
end TestNumberOfAScale

-- The card draws the handles of a selected object, and of a polygon whose points are edited,
-- above all objects. They come, change and go with it.
on TestHandles
   local tColor, tWhat
   put the selectionHandleColor into tColor
   set the selectGroupedControls to true
   repeat for each item tHandles in "selected,edited"
      put tHandles && "polygon:" into tWhat
      _ShowStack
      _MakePolygon tHandles
      TestAssert tWhat && "its handles", _IsDrawn()
      set the selectionHandleColor to "red"
      TestAssert tWhat && "another selectionHandleColor", _IsDrawn()
      set the lockLoc of graphic "Thing" to true
      TestAssert tWhat && "lockLoc", _IsDrawn()
      set the visible of graphic "Thing" to false
      TestAssert tWhat && "hidden", _IsDrawn()
      set the visible of graphic "Thing" to true
      TestAssert tWhat && "shown again", _IsDrawn()
      delete graphic "Thing"
      TestAssert tWhat && "deleted", _IsDrawn()
      _MakePolygon tHandles
      group graphic "Thing"
      set the name of last group to "Around"
      if tHandles is "selected" then set the selected of graphic "Thing" to true
      set the lockLoc of group "Around" to true
      set the rect of group "Around" to 70, 60, 130, 90
      TestAssert tWhat && "in a group", _IsDrawn()
      set the hScroll of group "Around" to 20
      TestAssert tWhat && "in a group with another hScroll", _IsDrawn()
      set the vScroll of group "Around" to 10
      TestAssert tWhat && "in a group with another vScroll", _IsDrawn()
      set the left of group "Around" to 20
      TestAssert tWhat && "in a group that moves", _IsDrawn()
      delete group "Around"
      TestAssert tWhat && "deleted with its group", _IsDrawn()
      set the selectionHandleColor to tColor
   end repeat
   set the selectGroupedControls to false
end TestHandles

private command _MakePolygon pHandles
   create graphic "Thing"
   set the style of graphic "Thing" to "polygon"
   set the points of graphic "Thing" to "60,50" & return & "120,60" & return & "90,100"
   if pHandles is "edited" then set the editMode of graphic "Thing" to "polygon"
   else set the selected of graphic "Thing" to true
end _MakePolygon

-- An image that is given another picture, or another mask, shows it
on TestAnotherPicture
   local tFile, tPNG, tMask, tObject, tShown
   _ShowStack
   _MakeImage
   put "image" && _Quoted("Picture") into tObject
   put the tempName into tFile
   export image "Picture" to tPNG as PNG
   put tPNG into URL ("binfile:" & tFile)
   repeat 33 * 25 times
      put numToByte(random(2) * 255 - 255) after tMask
   end repeat
   repeat for each item tLook in "as it is,turned,larger"
      set the lockLoc of image "Picture" to (tLook is "larger")
      set the angle of image "Picture" to item offset(tLook, "as it is,turned,larger") of "0,30,0"
      if tLook is "larger" then set the rect of image "Picture" to 40, 20, 160, 110
      repeat for each word tProperty in "imageData alphaData maskData text filename"
         put _Screen() into tShown
         switch tProperty
            case "imageData"
               set the imageData of image "Picture" to byte 21 to -1 of _Pixels(33 * 25 + 5)
               break
            case "alphaData"
               set the alphaData of image "Picture" to tMask
               break
            case "maskData"
               set the maskData of image "Picture" to char 34 to -1 of tMask & char 1 to 33 of tMask
               break
            case "text"
               set the text of image "Picture" to tPNG
               break
            case "filename"
               set the text of image "Picture" to empty
               put _Screen() into tShown
               set the filename of image "Picture" to tFile
         end switch
         TestAssert tProperty && tLook && "is seen at once", _IsDrawn()
         TestAssert tProperty && tLook && "looks different", _Screen() is not tShown
         TestAssert tProperty && tLook && "is the same when it is opened again", _IsOpenedAgain()
      end repeat
      set the filename of image "Picture" to empty
      set the imageData of image "Picture" to _Pixels(33 * 25)
   end repeat
   delete file tFile
end TestAnotherPicture

-- The settings of object-settings.txt. One object of each kind, and of each look that is
-- drawn in another way, is made for every property and given one value after the other.

-- Returns the object as a script names it
private function _MadeObject pKind, pLook
   local tObject, tUnder, tButton
   set the itemDelimiter to comma
   switch pKind
      case "button"
         create button "Thing"
         if pLook is among the items of "option,comboBox,tabbed" then
            set the style of button "Thing" to "menu"
            set the text of button "Thing" to "One" & return & "Two" & return & "Three"
            set the menuMode of button "Thing" to pLook
         else if pLook is "icon" then
            set the style of button "Thing" to "rectangle"
            set the showIcon of button "Thing" to true
            set the icon of button "Thing" to the id of image "Picture"
         else
            set the style of button "Thing" to pLook
         end if
         break
      case "graphic"
         create graphic "Thing"
         set the style of graphic "Thing" to pLook
         set the lineSize of graphic "Thing" to 3
         set the opaque of graphic "Thing" to (pLook is not "line")
         set the showName of graphic "Thing" to true
         if pLook is "oval" then set the arcAngle of graphic "Thing" to 200
         if pLook is "line" then set the endArrow of graphic "Thing" to true
         break
      case "image"
         create image "Thing"
         set the lockLoc of image "Thing" to true
         set the rect of image "Thing" to 80, 60, 113, 85
         set the imageData of image "Thing" to _Pixels(33 * 25)
         set the lockLoc of image "Thing" to (pLook is "scaled")
         if pLook is "turned" then set the angle of image "Thing" to 30
         break
      case "scrollbar"
         create scrollbar "Thing"
         set the style of scrollbar "Thing" to pLook
         set the showValue of scrollbar "Thing" to true
         set the thumbPosition of scrollbar "Thing" to 20000
         break
      case "field"
         create field "Thing"
         put "Some text of it" & return & "and a second line which is longer than the field" & return & \
               "three" & tab & "tab" & tab & "x" & return & "four" & return & "five" & return & "six" into field "Thing"
         set the vScrollbar of field "Thing" to true
         if pLook is "list" then
            set the listBehavior of field "Thing" to true
            set the lockText of field "Thing" to true
         else if pLook is "table" then
            set the hGrid of field "Thing" to true
            set the vGrid of field "Thing" to true
            set the tabStops of field "Thing" to "40,80"
         end if
         break
      case "group"
         create graphic "Under"
         put it into tUnder
         set the backgroundColor of tUnder to "200,90,90"
         set the opaque of tUnder to true
         set the rect of tUnder to 60, 50, 130, 100
         create button "Inside"
         put it into tButton
         set the rect of tButton to 80, 80, 150, 104
         group tUnder and tButton
         set the name of it to "Thing"
         set the showName of group "Thing" to (pLook is "named")
         set the showBorder of group "Thing" to (pLook is "named")
         if pLook is "scrolled" then
            set the lockLoc of group "Thing" to true
            set the rect of group "Thing" to 50, 40, 135, 105
            set the hScrollbar of group "Thing" to true
            set the vScrollbar of group "Thing" to true
         end if
         break
   end switch
   put pKind && "id" && the short id of control "Thing" into tObject
   if pKind is "graphic" and pLook is among the items of "line,polygon" then
      set the points of tObject to "50,40" & return & "140,50" & return & "100,110" & \
            char 1 to 6 * (the number of items of pLook) of (return & "50,40")
   else if pLook is among the items of "option,comboBox" then
      set the rect of tObject to 50, 60, 150, 84
   else if pKind is "scrollbar" then
      set the rect of tObject to 40, 60, 160, 90
   else if pKind is not "group" and (pKind is not "image" or pLook is "scaled") then
      set the rect of tObject to 50, 40, 140, 110
   end if
   return tObject
end _MadeObject

private function _Settings
   return URL ("file:" & TestGetEngineRepositoryPath() & "/tests/lcs-input-files/object-settings.txt")
end _Settings

-- A value as it is written in the settings
private function _Value pText
   if pText is "empty" then return empty
   replace "|" with return in pText
   replace "picture" with the id of image "Picture" in pText
   return pText
end _Value

private command _SetEverythingOf pKind, pLook
   local tSettings, tObject, tProperty, tValue, tWrong, tTaken, tNotTaken, tCount, tDiffers
   _ShowStack
   _MakeImage
   set the visible of image "Picture" to false
   put _Settings() into tSettings
   put 0 into tCount
   set the itemDelimiter to tab
   repeat for each line tLine in tSettings
      if tLine begins with "~ " and char 3 to -1 of item 1 of tLine is among the items of \
            ("object" & tab & pKind & tab & pLook && pKind) then put item 2 of tLine & return after tDiffers
   end repeat
   repeat for each line tLine in tSettings
      if item 1 of tLine is not "object" and item 1 of tLine is not pKind then next repeat
      put item 2 of tLine into tProperty
      put _MadeObject(pKind, pLook) into tObject
      put _IsDrawn() into tTaken
      if not tTaken then put "as it was made for" && tProperty & return after tWrong
      put false into tTaken
      set the itemDelimiter to tab
      repeat for each item tText in item 3 to -1 of tLine
         put _Value(tText) into tValue
         try
            do "set the" && tProperty && "of" && tObject && "to tValue"
         catch tError
            -- (not every kind of object has every value)
            next repeat
         end try
         put true into tTaken
         add 1 to tCount
         if not _IsDrawn() then
            put tProperty && "=" && tText & ":" && sDifference & return after tWrong
         else if tProperty is not among the lines of tDiffers and not _IsOpenedAgain() then
            put tProperty && "=" && tText & ", opened again:" && sDifference & return after tWrong
         end if
      end repeat
      if not tTaken and item 1 of tLine is not "object" then put tProperty & return after tNotTaken
      delete tObject
   end repeat
   repeat for each line tLine in tWrong
      TestDiagnostic tLine
   end repeat
   TestAssertIs "settings of a" && pLook && pKind && "that the window did not show", the number of lines of tWrong, 0
   TestAssertIs "settings of it that no value could be given", line 1 to -1 of tNotTaken, empty
   TestAssert "there were settings", tCount > 250
end _SetEverythingOf

on TestSettingsOfButtonRectangle
   _SetEverythingOf "button", "rectangle"
end TestSettingsOfButtonRectangle

on TestSettingsOfButtonStandard
   _SetEverythingOf "button", "standard"
end TestSettingsOfButtonStandard

on TestSettingsOfButtonCheckbox
   _SetEverythingOf "button", "checkbox"
end TestSettingsOfButtonCheckbox

on TestSettingsOfButtonOption
   _SetEverythingOf "button", "option"
end TestSettingsOfButtonOption

on TestSettingsOfButtonComboBox
   _SetEverythingOf "button", "comboBox"
end TestSettingsOfButtonComboBox

on TestSettingsOfButtonTabbed
   _SetEverythingOf "button", "tabbed"
end TestSettingsOfButtonTabbed

on TestSettingsOfButtonIcon
   _SetEverythingOf "button", "icon"
end TestSettingsOfButtonIcon

on TestSettingsOfGraphicRectangle
   _SetEverythingOf "graphic", "rectangle"
end TestSettingsOfGraphicRectangle

on TestSettingsOfGraphicPolygon
   _SetEverythingOf "graphic", "polygon"
end TestSettingsOfGraphicPolygon

on TestSettingsOfGraphicRegular
   _SetEverythingOf "graphic", "regular"
end TestSettingsOfGraphicRegular

on TestSettingsOfGraphicLine
   _SetEverythingOf "graphic", "line"
end TestSettingsOfGraphicLine

on TestSettingsOfGraphicOval
   _SetEverythingOf "graphic", "oval"
end TestSettingsOfGraphicOval

on TestSettingsOfImagePlain
   _SetEverythingOf "image", "plain"
end TestSettingsOfImagePlain

on TestSettingsOfImageScaled
   _SetEverythingOf "image", "scaled"
end TestSettingsOfImageScaled

on TestSettingsOfImageTurned
   _SetEverythingOf "image", "turned"
end TestSettingsOfImageTurned

on TestSettingsOfScrollbarScale
   _SetEverythingOf "scrollbar", "scale"
end TestSettingsOfScrollbarScale

on TestSettingsOfScrollbarProgress
   _SetEverythingOf "scrollbar", "progress"
end TestSettingsOfScrollbarProgress

on TestSettingsOfScrollbarScrollbar
   _SetEverythingOf "scrollbar", "scrollbar"
end TestSettingsOfScrollbarScrollbar

on TestSettingsOfFieldText
   _SetEverythingOf "field", "text"
end TestSettingsOfFieldText

on TestSettingsOfFieldList
   _SetEverythingOf "field", "list"
end TestSettingsOfFieldList

on TestSettingsOfFieldTable
   _SetEverythingOf "field", "table"
end TestSettingsOfFieldTable

on TestSettingsOfGroupNamed
   _SetEverythingOf "group", "named"
end TestSettingsOfGroupNamed

on TestSettingsOfGroupScrolled
   _SetEverythingOf "group", "scrolled"
end TestSettingsOfGroupScrolled

-- Settings by chance, of objects that lie over one another, but the same ones in every run.
-- Not those of which a part does not look exactly as it does when all of it is drawn: the
-- dashes around a selected object, and curves and pictures that are drawn point by point.

constant kLooks = "button rectangle,button checkbox,button option,button comboBox,button tabbed,button icon,graphic rectangle,image plain,scrollbar scale,scrollbar scrollbar,scrollbar progress,field text,field list,field table,group named,group scrolled"
constant kNotByChance = "selected,style,angle,startAngle,arcAngle,roundRadius"

-- In a stack with acceleratedRendering they are also in layers of their own, and what is kept
-- of them is looked at only now and then. (On Linux the pattern of letters begins where they
-- do, and in such a layer that is another place of the window.)
private command _SetByChance pSeed, pAccelerated
   local tSettings, tObjects, tObject, tKind, tLine, tText, tValue, tDone, tWrong
   _ShowStack
   _MakeImage
   set the visible of image "Picture" to false
   put _Settings() into tSettings
   filter tSettings without "[#~-]*"
   filter tSettings without empty
   if pAccelerated then
      filter tSettings without "*Pattern*"
      filter tSettings without ("*" & tab & "patterns*")
      set the acceleratedRendering of this stack to true
   end if
   set the randomSeed to pSeed
   repeat with tRound = 1 to 12
      put empty into tObjects
      repeat 4 times
         set the itemDelimiter to comma
         get any item of kLooks
         put word 1 of it into tKind
         put _MadeObject(tKind, word 2 of it) into tObject
         set the name of tObject to the short id of tObject
         set the itemDelimiter to comma
         set the loc of tObject to random(kWidth), random(kHeight)
         if pAccelerated then set the layerMode of tObject to any item of "static,dynamic,dynamic"
         if pAccelerated and tKind is "graphic" then set the antialiased of tObject to false
         put tObject & return after tObjects
      end repeat
      put 0 into tDone
      repeat 40 times
         put any line of tObjects into tObject
         repeat forever
            put any line of tSettings into tLine
            set the itemDelimiter to tab
            if item 1 of tLine is not "object" and item 1 of tLine is not word 1 of tObject then next repeat
            put item 2 of tLine into tValue
            put item 3 to -1 of tLine into tText
            put any item of tText into tText
            set the itemDelimiter to comma
            if pAccelerated and tValue is "antialiased" then next repeat
            if tValue is not among the items of kNotByChance then exit repeat
         end repeat
         put tValue && "of" && tObject && "=" && tText into tLine
         try
            do "set the" && word 1 to 3 of tLine && word 4 of tLine && word 5 of tLine && "to _Value(tText)"
         catch tError
            next repeat
         end try
         if pAccelerated then
            add 1 to tDone
            get _Screen()
            if tDone mod 5 is not 0 then next repeat
         end if
         if not _IsDrawn() then
            put "seed" && pSeed & ", round" && tRound & "," && tLine & ":" && sDifference & return after tWrong
         end if
      end repeat
      repeat for each line tObject in tObjects
         if word 1 of tObject is "group" then set the cantDelete of tObject to false
         delete tObject
      end repeat
   end repeat
   repeat for each line tLine in tWrong
      TestDiagnostic tLine
   end repeat
   if pAccelerated then set the acceleratedRendering of this stack to false
   TestAssertIs "settings by chance" && pSeed && "that the window did not show", the number of lines of tWrong, 0
end _SetByChance

on TestSettingsByChance
   put 64 into sFar
   _SetByChance 1, false
   _SetByChance 2, false
   _SetByChance 3, false
end TestSettingsByChance

on TestSettingsByChanceAccelerated
   put 64 into sFar
   _SetByChance 1, true
   _SetByChance 13, true
   _SetByChance 28, true
end TestSettingsByChanceAccelerated
