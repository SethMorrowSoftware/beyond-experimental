script "CoreInterfaceLookAndFeel"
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
The lookAndFeel: whose controls the engine draws, the system's own ("Appearance
Manager") or one of the three that it draws itself, and the colors that a system
gives it for them.
*/

constant kLooks = "Appearance Manager,Macintosh,Motif,Windows 95"

local sLook, sColors

on TestSetup
   put the lookAndFeel into sLook
   put the accentColor into sColors["accentColor"]
   put the hiliteColor into sColors["hiliteColor"]
end TestSetup

on TestTeardown
   set the lookAndFeel to sLook
   set the accentColor to sColors["accentColor"]
   set the hiliteColor to sColors["hiliteColor"]
end TestTeardown

-- Whether the system's own controls can be drawn here
private function _HasTheme
   local tHas
   set the lookAndFeel to "Appearance Manager"
   put the lookAndFeel is "Appearance Manager" into tHas
   set the lookAndFeel to sLook
   return tHas
end _HasTheme

on TestLookAtTheStart
   switch the platform
      case "HTML5"
         TestAssertIs "the look of a web page", sLook, "Windows 95"
         break
      case "android"
      case "iphone"
         TestAssertIs "the look on a phone", sLook, "Motif"
         break
      default
         if _HasScreen() then
            TestAssertIs "the look with a screen", sLook, "Appearance Manager"
         else if the platform is "Linux" then
            TestAssertIs "the look without a screen", sLook, "Windows 95"
         else
            TestAssert "the look is one of the four", sLook is among the items of kLooks
         end if
   end switch
end TestLookAtTheStart

private function _HasScreen
   return the environment is not "server" and the environment is not "command line"
end _HasScreen

on TestLookIsSet
   local tLook, tHasTheme
   put _HasTheme() into tHasTheme
   repeat for each item tLook in "Macintosh,Motif,Windows 95"
      set the lookAndFeel to toUpper(tLook)
      TestAssertIs "the look that was set", the lookAndFeel, tLook
      set the lookAndFeel to tLook
      TestAssertIs "the look that was set again", the lookAndFeel, tLook
      -- a system that has no controls of its own to draw keeps the look it has
      set the lookAndFeel to "Appearance Manager"
      if tHasTheme then
         TestAssertIs "the system's own after" && tLook, the lookAndFeel, "Appearance Manager"
      else
         TestAssertIs "no other where the system has none", the lookAndFeel, tLook
      end if
   end repeat
end TestLookIsSet

on TestLookIsRefused
   local tLook, tWrong, tError
   repeat for each item tLook in kLooks
      set the lookAndFeel to tLook
      put the lookAndFeel into tLook
      repeat for each item tWrong in "Windows,mac,Windows 11,1,true,"
         put empty into tError
         try
            set the lookAndFeel to tWrong
         catch tError
         end try
         TestAssert "a look that there is not is an error:" && quote & tWrong & quote, \
               TestErrorMatches(tError, "EE_PROPERTY_BADENUMVALUE")
         TestAssertIs "the look after it", the lookAndFeel, tLook
      end repeat
   end repeat
end TestLookIsRefused

-- One of everything whose drawing the look changes
private command _MakeControls
   local tStyle, tLeft, tTop, tNumber
   create stack "Looks"
   set the defaultStack to "Looks"
   set the width of this stack to 400
   set the height of this stack to 300
   create group "All"
   set the rect of group "All" to 0,0,400,300
   put 10 into tLeft
   put 10 into tTop
   repeat for each item tStyle in "standard,shadow,roundrect,rectangle,checkbox,radiobutton"
      add 1 to tNumber
      create button tStyle in group "All"
      set the style of button tStyle to tStyle
      set the rect of button tStyle to tLeft, tTop, tLeft + 110, tTop + 24
      add 125 to tLeft
      if tNumber mod 3 is 0 then
         put 10 into tLeft
         add 35 to tTop
      end if
   end repeat
   create button "Choice" in group "All"
   set the style of button "Choice" to "menu"
   set the menuMode of button "Choice" to "option"
   set the text of button "Choice" to "one" & return & "two"
   set the rect of button "Choice" to 10,85,120,109
   create scrollbar "Bar" in group "All"
   set the rect of scrollbar "Bar" to 135,85,245,103
   create scrollbar "Progress" in group "All"
   set the style of scrollbar "Progress" to "progress"
   set the rect of scrollbar "Progress" to 260,85,370,103
   set the thumbPosition of scrollbar "Progress" to 30000
   create field "Text" in group "All"
   set the rect of field "Text" to 10,120,120,200
   set the vScrollbar of field "Text" to true
   put "a" & return & "b" into field "Text"
end _MakeControls

private function _Picture
   local tData
   import snapshot from group "All" of stack "Looks"
   put the imageData of the last image into tData
   delete the last image
   return tData
end _Picture

on TestLookIsDrawn
   local tLook, tOther, tPictures, tSame
   _MakeControls
   put _Picture() into tPictures["start"]
   repeat for each item tLook in "Macintosh,Motif,Windows 95"
      set the lookAndFeel to tLook
      put _Picture() into tPictures[tLook]
   end repeat
   repeat for each item tLook in "Macintosh,Motif,Windows 95"
      repeat for each item tOther in "Macintosh,Motif,Windows 95"
         if tOther is tLook then next repeat
         TestAssert tLook && "controls are not drawn as" && tOther, tPictures[tLook] is not tPictures[tOther]
      end repeat
   end repeat
   repeat for each item tLook in "Windows 95,Macintosh,Motif"
      set the lookAndFeel to tLook
      TestAssert tLook && "controls are drawn as they were", _Picture() is tPictures[tLook]
   end repeat
   -- (the system's own may move, as a progress bar does)
   set the lookAndFeel to sLook
   if sLook is not "Appearance Manager" then
      TestAssert "and so are those of the start", _Picture() is tPictures["start"]
   end if
end TestLookIsDrawn

local sMessages

on _Heard pMessage
   put pMessage & comma after sMessages
end _Heard

on TestLookAndTheFocus
   local tLook, tScript
   create stack "Looks"
   set the defaultStack to "Looks"
   create field "Text"
   create button "Other"
   repeat for each item tLook in "openField,closeField,exitField,focusIn,focusOut"
      put "on" && tLook & return & "send" && quote & "_Heard" && tLook & quote && "to" && the long id of me & return & \
            "end" && tLook & return after tScript
   end repeat
   set the script of field "Text" to tScript
   go stack "Looks"
   focus on field "Text"
   put empty into sMessages
   repeat for each item tLook in "Macintosh,Motif,Windows 95"
      set the lookAndFeel to tLook
      TestAssertIs "a field that has the focus loses it and has it again", sMessages, "exitField,openField,"
      put empty into sMessages
   end repeat
end TestLookAndTheFocus

on TestColorsOfTheSystem
   local tColor
   repeat for each item tColor in "accentColor,hiliteColor"
      switch
         case the platform is "HTML5"
            TestAssertIs "the" && tColor && "of a web page", sColors[tColor], "0,120,215"
            break
         case not _HasScreen() and the platform is "Linux"
            TestAssertIs "the" && tColor && "without a screen", sColors[tColor], "0,0,128"
            break
         default
            TestAssert "the" && tColor && "is a color", the number of items of sColors[tColor] is 3 and \
                  item 1 of sColors[tColor] is an integer and item 3 of sColors[tColor] is an integer
      end switch
   end repeat
end TestColorsOfTheSystem

-- Whether a picture of an object has points of a color
private function _Has pObject, pColor
   local tData, tPoint, tByte
   do "import snapshot from" && pObject
   put the imageData of the last image into tData
   delete the last image
   repeat for each item tByte in pColor
      put numToByte(tByte) after tPoint
   end repeat
   return tPoint is in tData
end _Has

on TestColorsAreDrawn
   local tLook
   -- (where the system says what color its controls have, that is the one)
   TestSkipIfNot "platform", "Linux"
   TestSkipIf "ui"
   create stack "Looks"
   set the defaultStack to "Looks"
   create field "List"
   set the listBehavior of field "List" to true
   set the text of field "List" to "one" & return & "two" & return & "three"
   set the hilitedLine of field "List" to 2
   create button "Pressed"
   set the style of button "Pressed" to "rectangle"
   set the hiliteColor to "40,50,60"
   set the accentColor to "200,150,100"
   repeat for each item tLook in "Macintosh,Motif,Windows 95"
      set the lookAndFeel to tLook
      set the hilite of button "Pressed" to false
      TestAssert tLook & ": a hilited line has the hiliteColor", _Has("field" && quote & "List" & quote, "40,50,60")
      TestAssert tLook & ": and not the accentColor", not _Has("field" && quote & "List" & quote, "200,150,100")
      TestAssert tLook & ": a button has neither", not _Has("button" && quote & "Pressed" & quote, "200,150,100")
      set the hilite of button "Pressed" to true
      TestAssert tLook & ": a hilited button has the accentColor", _Has("button" && quote & "Pressed" & quote, "200,150,100")
      TestAssert tLook & ": and not the hiliteColor", not _Has("button" && quote & "Pressed" & quote, "40,50,60")
   end repeat
end TestColorsAreDrawn
