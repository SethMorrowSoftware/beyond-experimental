script "CoreIDELibraryAppearanceColours"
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

-- OXT-Beyond: the colours that revIDELibrary gives what the IDE's windows
-- draw themselves: tree views, small pictures in rows, the space under the
-- rows of a list, the frames of fields and the rulers. Each test asks for
-- both appearances, and for macOS, whatever this desktop is.

constant kStack = "OXT Appearance Colours"

on TestSetup
   create stack kStack
end TestSetup

on TestTeardown
   if there is a stack kStack then delete stack kStack
end TestTeardown

-- how much lighter one colour is than another: 1 to 21
private function contrast pOne, pOther
   local tOne, tOther
   put luminance(pOne) into tOne
   put luminance(pOther) into tOther
   return (max(tOne, tOther) + 0.05) / (min(tOne, tOther) + 0.05)
end contrast

private function luminance pColor
   local tSum, tValue, i
   repeat with i = 1 to 3
      put (item i of pColor) / 255 into tValue
      if tValue <= 0.03928 then
         put tValue / 12.92 into tValue
      else
         put ((tValue + 0.055) / 1.055) ^ 2.4 into tValue
      end if
      add tValue * item i of "0.2126,0.7152,0.0722" to tSum
   end repeat
   return tSum
end luminance

-- (a field stands in for the widget: it has the four colours. The widget
-- draws a chosen row's words in the rows' colour)
on TestTreeView
   local tTree
   set the defaultStack to kStack
   create field
   put it into tTree
   revIDEColorTreeView tTree, empty, true
   TestAssert "dark: the rows are those of the other lists", the backgroundColor of tTree is "30,30,30"
   TestAssert "dark: the words can be read", contrast(the foregroundColor of tTree, the backgroundColor of tTree) > 7
   TestAssert "dark: and on a chosen row", contrast(the backgroundColor of tTree, the hiliteColor of tTree) > 4.5
   TestAssert "dark: the lines can be seen", contrast(the borderColor of tTree, the backgroundColor of tTree) > 3
   revIDEColorTreeView tTree, empty, false
   TestAssert "light: the widget's own colours", the foregroundColor of tTree is "50,50,50" and \
         the backgroundColor of tTree is "244,244,244" and the hiliteColor of tTree is "10,95,244" and \
         the borderColor of tTree is "109,109,109"
   revIDEColorTreeView tTree, "200,200,200", false
   TestAssert "light: the lines a window asks for", the borderColor of tTree is "200,200,200"
end TestTreeView

on TestLightenPicture
   set the defaultStack to kStack
   create image
   revIDELightenPicture the long id of it, true
   TestAssert "dark: light over the picture", the colorOverlay["color"] of it is "210,210,210"
   TestAssert "dark: but the picture is seen through it", \
         the colorOverlay["opacity"] of it > 0 and the colorOverlay["opacity"] of it < 255
   revIDELightenPicture the long id of it, false
   TestAssert "light: nothing over it", the colorOverlay of it is empty
end TestLightenPicture

-- The space under the rows is the window's own, but for macOS in the dark,
-- where the engine would fill it with a lighter grey
on TestListGround
   local tWindow
   put the long id of stack kStack into tWindow
   set the backgroundColor of stack kStack to "37,37,37"
   TestAssert "macOS, dark: the window's colour", revIDEListGround(tWindow, true, "MacOS") is "37,37,37"
   TestAssert "macOS, light: none", revIDEListGround(tWindow, false, "MacOS") is empty
   TestAssert "Windows, dark: none", revIDEListGround(tWindow, true, "Win32") is empty
   TestAssert "Linux, dark: none", revIDEListGround(tWindow, true, "Linux") is empty
end TestListGround

private command newField pName, p3D, pBorder, pWidth
   set the defaultStack to kStack
   create field pName
   set the threeD of field pName to p3D
   set the showBorder of field pName to pBorder
   set the borderWidth of field pName to pWidth
end newField

private function fieldFrames
   local tField, tFrames, i
   repeat with i = 1 to the number of fields of card 1 of stack kStack
      put the long id of field i of card 1 of stack kStack into tField
      put the short name of tField && the threeD of tField && the showBorder of tField && \
            the borderWidth of tField && quote & the borderColor of tField & quote & return after tFrames
   end repeat
   return tFrames
end fieldFrames

-- On macOS a sunken frame of one pixel is half white: only such fields get
-- a grey one all round
on TestPlainFieldFrames
   local tBefore, tAfter
   newField "Thin", true, true, 1
   newField "System", true, true, 2
   newField "Flat", false, true, 1
   newField "None", true, false, 1
   put fieldFrames() into tBefore
   revIDEPlainFieldFrames the long id of stack kStack, "Linux"
   revIDEPlainFieldFrames the long id of stack kStack, "Win32"
   TestAssert "Linux and Windows: as they were", fieldFrames() is tBefore
   revIDEPlainFieldFrames the long id of stack kStack, "MacOS"
   put fieldFrames() into tAfter
   TestAssert "macOS: the thin one is flat and grey", \
         line 1 of tAfter is "Thin false true 1" && quote & "128,128,128" & quote
   TestAssert "macOS: the others are as they were", line 2 to 4 of tAfter is line 2 to 4 of tBefore
   TestAssert "the grey is seen on a light and on a dark window", \
         contrast("128,128,128", "255,255,255") > 3 and contrast("128,128,128", "37,37,37") > 3
end TestPlainFieldFrames

private command newGroup pName, p3D, pBorder, pWidth, pShowName
   set the defaultStack to kStack
   create group pName
   create button (pName && "button") in group pName
   set the threeD of group pName to p3D
   set the showBorder of group pName to pBorder
   set the borderWidth of group pName to pWidth
   set the showName of group pName to pShowName
end newGroup

private function groupFrames
   local tGroup, tFrames, i
   repeat with i = 1 to the number of groups of card 1 of stack kStack
      put the long id of group i of card 1 of stack kStack into tGroup
      put the short name of tGroup && the threeD of tGroup && the showBorder of tGroup && \
            the borderWidth of tGroup && quote & the borderColor of tGroup & quote && \
            the rect of button 1 of tGroup & return after tFrames
   end repeat
   return tFrames
end groupFrames

-- The system's frame of a group: macOS draws none any more, and Linux half
-- of one where the group does not show its name. Those get a plain grey one
on TestPlainGroupFrames
   local tBefore, tAfter
   newGroup "Named", true, true, 2, true
   newGroup "Unnamed", true, true, 2, false
   newGroup "Flat", false, true, 2, false
   newGroup "Thin", true, true, 1, false
   newGroup "None", true, false, 2, true
   put groupFrames() into tBefore
   TestAssert "there are five groups", the number of lines of tBefore is 5
   revIDEPlainGroupFrames the long id of stack kStack, "Win32"
   revIDEPlainGroupFrames the long id of stack kStack, "web"
   TestAssert "Windows and the web: as they were", groupFrames() is tBefore
   revIDEPlainGroupFrames the long id of stack kStack, "Linux"
   put groupFrames() into tAfter
   TestDiagnostic tAfter
   TestAssert "Linux: the one without a name is flat and grey, its button where it was", \
         line 2 of tAfter is "Unnamed false true 1" && quote & "128,128,128" & quote && the last word of line 2 of tBefore
   TestAssert "Linux: the others are as they were", \
         line 1 of tAfter is line 1 of tBefore and line 3 to 5 of tAfter is line 3 to 5 of tBefore
   revIDEPlainGroupFrames the long id of stack kStack, "MacOS"
   put groupFrames() into tAfter
   TestAssert "macOS: so is the one with a name", \
         line 1 of tAfter is "Named false true 1" && quote & "128,128,128" & quote && the last word of line 1 of tBefore
   TestAssert "macOS: the others are as they were", line 3 to 5 of tAfter is line 3 to 5 of tBefore
end TestPlainGroupFrames

on TestRulers
   local tRuler, tPaper
   repeat for each item tRuler in "revRulersH,revRulersV"
      if there is not a stack tRuler then throw "no stack" && tRuler
   end repeat
   revIDEColorRulers true
   put the foregroundColor of graphic id 1008 of card 1 of stack "revRulersH" into tPaper
   TestAssert "dark: dark paper", contrast(tPaper, "0,0,0") < 1.5 and the backgroundColor of stack "revRulersV" is tPaper
   TestAssert "dark: the marks can be seen", \
         contrast(the foregroundColor of graphic "left marker" of card 1 of stack "revRulersH", tPaper) > 3 and \
         contrast(the foregroundColor of graphic "top marker" of card 1 of stack "revRulersV", tPaper) > 3 and \
         contrast(the foregroundColor of graphic "end marker" of card 1 of stack "revRulersH", tPaper) > 3
   revIDEColorRulers false
   TestAssert "light: white paper", the foregroundColor of graphic id 1008 of card 1 of stack "revRulersH" is "white" \
         and the backgroundColor of stack "revRulersV" is "white"
   TestAssert "light: blue marks", \
         the foregroundColor of graphic "left marker" of card 1 of stack "revRulersH" is "blue" and \
         the foregroundColor of graphic "right marker" of card 1 of stack "revRulersH" is "blue" and \
         the foregroundColor of graphic "top marker" of card 1 of stack "revRulersV" is "blue" and \
         the foregroundColor of graphic "bottom marker" of card 1 of stack "revRulersV" is "blue"
   TestAssert "light: the end's mark has none of its own", \
         the foregroundColor of graphic "end marker" of card 1 of stack "revRulersH" is empty
   revIDEColorRulers
end TestRulers
