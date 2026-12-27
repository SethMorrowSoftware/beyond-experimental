script "CoreInterfaceToolSettings"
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
The colors and pictures that the paint tools draw with, and the colors of the
engine's own that belong to no object: what a script gives them is what it
reads back.
*/

private function _Setting pName
   local tValue
   do "put the" && pName && "into tValue"
   return tValue
end _Setting

private function _Set pName, pValue
   local tError
   try
      do "set the" && pName && "to pValue"
   catch tError
   end try
   return tError
end _Set

-- (a "#" would end the name of a test)
private function _Shown pValue
   replace "#" with "number sign " in pValue
   return quote & pValue & quote
end _Shown

private command _TestReadsBack pName, pValue
   local tError
   put _Set(pName, pValue) into tError
   TestAssertIs "the" && pName && "is set to" && _Shown(pValue), tError, empty
   TestAssertIs "   and reads as it was set", _Setting(pName), pValue
end _TestReadsBack

private command _TestRefuses pName, pValue
   local tBefore, tError
   put _Setting(pName) into tBefore
   put _Set(pName, pValue) into tError
   TestAssert "the" && pName && "refuses" && _Shown(pValue), tError is not empty
   TestAssertIs "   and stays as it was", _Setting(pName), tBefore
end _TestRefuses

private command _TestColor pName, pBegins
   local tBefore
   put _Setting(pName) into tBefore
   -- (in a standalone, the web's and Android's, the tests share one engine,
   -- and another may have set it)
   if not TestIsInStandalone() then
      TestAssertIs "the" && pName && "begins as" && pBegins, tBefore, pBegins
   end if
   _TestReadsBack pName, "red"
   _TestReadsBack pName, "Dark Green"
   _TestReadsBack pName, "10,20,30"
   _TestReadsBack pName, "#A0B0C0"
   _TestReadsBack pName, empty
   _TestReadsBack pName, "blue"
   _TestRefuses pName, "no such color"
   _TestRefuses pName, "1,2"
   get _Set(pName, tBefore)
end _TestColor

on TestColorsOfNoObject
   _TestColor "penColor", "0,0,0"
   _TestColor "brushColor", "255,255,255"
   _TestColor "selectionHandleColor", "0,0,0"
end TestColorsOfNoObject

-- Each keeps its own name
on TestColorsAreKeptApart
   local tBefore, tColor
   repeat for each item tColor in "penColor,brushColor,accentColor,hiliteColor,selectionHandleColor"
      put _Setting(tColor) into tBefore[tColor]
   end repeat
   set the penColor to "red"
   set the brushColor to "green"
   set the accentColor to "blue"
   set the hiliteColor to "yellow"
   set the selectionHandleColor to "white"
   TestAssertIs "the penColor", the penColor, "red"
   TestAssertIs "the brushColor", the brushColor, "green"
   TestAssertIs "the accentColor", the accentColor, "blue"
   TestAssertIs "the hiliteColor", the hiliteColor, "yellow"
   TestAssertIs "the selectionHandleColor", the selectionHandleColor, "white"
   repeat for each key tColor in tBefore
      get _Set(tColor, tBefore[tColor])
   end repeat
end TestColorsAreKeptApart

private command _MakeImages
   local tId
   create invisible stack "ToolSettingsTest"
   set the defaultStack to "ToolSettingsTest"
   repeat for each item tId in "360001,360002,360003,36004,36005"
      create image
      set the width of the last image to 8
      set the height of the last image to 8
      set the id of the last image to tId
   end repeat
end _MakeImages

private command _RemoveImages
   delete stack "ToolSettingsTest"
end _RemoveImages

-- The tools' pictures, by the id of an image that a script can reach
on TestToolPictures
   local tTool, tId
   _MakeImages
   if not TestIsInStandalone() then
      -- (the engine's own pictures 108, 134 and 102)
      TestAssertIs "the brush begins as 8", the brush, 8
      TestAssertIs "the spray begins as 34", the spray, 34
      TestAssertIs "the eraser begins as 2", the eraser, 2
      TestAssertIs "the penPattern begins as empty", the penPattern, empty
      TestAssertIs "the brushPattern begins as empty", the brushPattern, empty
   end if
   put 360000 into tId
   repeat for each item tTool in "brush,spray,eraser"
      add 1 to tId
      _TestReadsBack tTool, tId
      _TestRefuses tTool, 369999
      _TestRefuses tTool, empty
      _TestRefuses tTool, "round"
   end repeat
   TestAssertIs "the three are kept apart", the brush && the spray && the eraser, "360001 360002 360003"
   _RemoveImages
end TestToolPictures

on TestToolPatterns
   local tTool, tId
   _MakeImages
   -- (an image whose id is over 65535 cannot be a pattern)
   _TestRefuses "penPattern", 360001
   put 36003 into tId
   repeat for each item tTool in "penPattern,brushPattern"
      add 1 to tId
      _TestReadsBack tTool, tId
      _TestRefuses tTool, 36999
      _TestRefuses tTool, "stripes"
   end repeat
   TestAssertIs "the two are kept apart", the penPattern && the brushPattern, "36004 36005"
   set the penPattern to 0
   set the brushPattern to empty
   TestAssertIs "a pattern of 0 is none", the penPattern, empty
   TestAssertIs "and so is one of empty", the brushPattern, empty
   _RemoveImages
end TestToolPatterns
