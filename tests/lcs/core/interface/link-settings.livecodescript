script "CoreInterfaceLinkSettings"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

/*
How links look: the linkColor, the linkHiliteColor, the linkVisitedColor and the
underlineLinks of all stacks, and those that a stack has of its own.
*/

local sSettings

on TestSetup
   put the linkColor into sSettings["linkColor"]
   put the linkHiliteColor into sSettings["linkHiliteColor"]
   put the linkVisitedColor into sSettings["linkVisitedColor"]
   put the underlineLinks into sSettings["underlineLinks"]
end TestSetup

on TestTeardown
   set the linkColor to sSettings["linkColor"]
   set the linkHiliteColor to sSettings["linkHiliteColor"]
   set the linkVisitedColor to sSettings["linkVisitedColor"]
   set the underlineLinks to sSettings["underlineLinks"]
end TestTeardown

on TestLinkSettingsAtTheStart
   TestAssertIs "linkColor", the linkColor, "0,0,239"
   TestAssertIs "linkHiliteColor", the linkHiliteColor, "255,0,0"
   TestAssertIs "linkVisitedColor", the linkVisitedColor, "81,24,128"
   TestAssertIs "underlineLinks", the underlineLinks, true
end TestLinkSettingsAtTheStart

on TestLinkSettingsAreSet
   set the linkColor to "1,2,3"
   set the linkHiliteColor to "red"
   set the linkVisitedColor to "#0A0B0C"
   TestAssertIs "linkColor", the linkColor, "1,2,3"
   TestAssertIs "linkHiliteColor has the name that it was given", the linkHiliteColor, "red"
   TestAssertIs "linkVisitedColor", the linkVisitedColor, "#0A0B0C"

   set the linkHiliteColor to "4,5,6"
   TestAssertIs "a color without a name takes the name away", the linkHiliteColor, "4,5,6"

   set the underlineLinks to false
   TestAssertIs "underlineLinks", the underlineLinks, false
   show groups
   TestAssertIs "show groups underlines them", the underlineLinks, true
   hide groups
   TestAssertIs "hide groups does not", the underlineLinks, false
end TestLinkSettingsAreSet

private command _MakeStack
   create stack "Links"
   set the defaultStack to "Links"
   create field "Link"
   set the rect of field "Link" to 0, 0, 200, 80
   set the textFont of field "Link" to "DejaVu Sans"
   set the textSize of field "Link" to 48
   set the text of field "Link" to "IHI"
   set the textStyle of word 1 of field "Link" to "link"
   set the linkColor to "10,20,200"
   set the linkHiliteColor to "200,30,40"
   set the linkVisitedColor to "50,160,60"
end _MakeStack

private function _Picture
   local tData
   import snapshot from field "Link"
   put the imageData of the last image into tData
   delete the last image
   return tData
end _Picture

-- Which of these colors the field is drawn with
private function _ColorsOf pColors
   local tData, tColor, tPoint, tByte, tFound
   put _Picture() into tData
   set the lineDelimiter to "/"
   repeat for each line tColor in pColors
      put empty into tPoint
      repeat for each item tByte in tColor
         put numToByte(tByte) after tPoint
      end repeat
      if tPoint is in tData then
         put tColor & "/" after tFound
      end if
   end repeat
   return tFound
end _ColorsOf

on TestLinksAreDrawn
   local tAll, tUnderlined
   TestSkipIf "platform", "HTML5"
   _MakeStack
   put "10,20,200/200,30,40/50,160,60/70,80,90/7,8,9" into tAll
   TestAssertIs "a link has the linkColor", _ColorsOf(tAll), "10,20,200/"
   set the visited of word 1 of field "Link" to true
   TestAssertIs "a visited one the linkVisitedColor", _ColorsOf(tAll), "50,160,60/"
   set the visited of word 1 of field "Link" to false
   TestAssertIs "and one that is not, the linkColor again", _ColorsOf(tAll), "10,20,200/"

   put _Picture() into tUnderlined
   set the underlineLinks to false
   TestAssert "without the underline it is another picture", _Picture() is not tUnderlined
   TestAssertIs "of the same color", _ColorsOf(tAll), "10,20,200/"
   set the underlineLinks to true
   TestAssert "with it, the same again", _Picture() is tUnderlined

   set the linkColor to "7,8,9"
   TestAssertIs "another linkColor is there at once", _ColorsOf(tAll), "7,8,9/"
   set the textColor of word 1 of field "Link" to "70,80,90"
   TestAssertIs "but the color of the text goes first", _ColorsOf(tAll), "70,80,90/"
end TestLinksAreDrawn

on TestLinksOfAStack
   local tAll, tUnderlined
   TestSkipIf "platform", "HTML5"
   _MakeStack
   put "10,20,200/200,30,40/50,160,60/70,80,90/7,8,9" into tAll
   TestAssertIs "a stack has none of its own", the linkColor of stack "Links", empty
   TestAssertIs "but those of all", the effective linkColor of stack "Links", "10,20,200"
   TestAssertIs "nor an underlineLinks", the underlineLinks of stack "Links", empty
   TestAssertIs "but that of all", the effective underlineLinks of stack "Links", true

   set the linkColor of stack "Links" to "70,80,90"
   TestAssertIs "one of its own", the linkColor of stack "Links", "70,80,90"
   TestAssertIs "is drawn", _ColorsOf(tAll), "70,80,90/"
   TestAssertIs "and the others come with it", the linkVisitedColor of stack "Links", "50,160,60"
   TestAssertIs "as does the underlineLinks", the underlineLinks of stack "Links", true

   set the linkColor to "7,8,9"
   set the linkVisitedColor to "7,8,9"
   set the underlineLinks to false
   TestAssertIs "those of all stacks change nothing here", _ColorsOf(tAll), "70,80,90/"
   TestAssertIs "nor the others", the linkVisitedColor of stack "Links", "50,160,60"
   put _Picture() into tUnderlined
   set the underlineLinks of stack "Links" to false
   TestAssert "its own underlineLinks does", _Picture() is not tUnderlined

   set the linkColor of stack "Links" to empty
   TestAssertIs "without one it has none of them", \
         the linkVisitedColor of stack "Links" & the underlineLinks of stack "Links", empty
   TestAssertIs "and is drawn as all are", _ColorsOf(tAll), "7,8,9/"

   set the underlineLinks of stack "Links" to true
   TestAssertIs "the underlineLinks brings the colors", the linkColor of stack "Links", "7,8,9"
   set the underlineLinks of stack "Links" to empty
   TestAssertIs "and takes them away", the linkColor of stack "Links", empty
end TestLinksOfAStack

on TestLinksOfAStackHaveNames
   -- (The names go with the colors that they were copied from)
   _MakeStack
   set the linkColor to "navy"
   set the linkHiliteColor to "red"
   set the linkVisitedColor to "green"
   set the underlineLinks of stack "Links" to false
   set the linkColor to "white"
   set the linkHiliteColor to "white"
   set the linkVisitedColor to "white"
   TestAssertIs "of the stack", the linkColor of stack "Links" && the linkHiliteColor of stack "Links" && \
         the linkVisitedColor of stack "Links", "navy red green"
   TestAssertIs "of all", the linkColor && the linkHiliteColor && the linkVisitedColor, "white white white"
end TestLinksOfAStackHaveNames
