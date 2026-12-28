script "IDEToolsUtilities"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

/*
Copyright (C) 2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

on _TestIcons pArray
   local tThemePath
   put revIDEThemePath() into tThemePath

   repeat for each key tKey in pArray
      TestAssert tKey & "icon file exists", there is a file (tThemePath & slash & tKey & ".icon.png")
   end repeat
end _TestIcons

on TestGraphicsIcons
   _TestIcons revIDEGraphics()
end TestGraphicsIcons

on TestGraphicToolsIcons
   _TestIcons revIDEGraphicTools()
end TestGraphicToolsIcons

on TestPaintToolsIcons
   _TestIcons revIDEPaintTools()
end TestPaintToolsIcons

on TestRunEditIcons
   _TestIcons revIDERunEditTools()
end TestRunEditIcons

on TestClassicControlsIcons
   _TestIcons revIDEClassicControls()
end TestClassicControlsIcons

-- OXT-Beyond: the Tools palette, its filter and its tooltips name a tool by
-- its title. The line had none, and was "LineGraphic".
on TestEachToolHasItsName
   local tOrder, tType, tTitle
   put revIDESpecialFolderPath("Object Property Definitions") & "/classicToolsOrder.tsv" into tOrder
   put url ("file:" & tOrder) into tOrder
   TestAssert "the palette's order names its tools", the number of lines of tOrder > 30
   repeat for each line tType in tOrder
      put __Title(tType) into tTitle
      TestDiagnostic tType & ":" && tTitle
      -- (a Linux with no program to play with has no player in the palette,
      -- so there is nothing to name)
      if tType is "com.livecode.interface.classic.Player" and tTitle is empty and the platform is "linux" then next repeat
      TestAssert tType && "has a name", tTitle is not empty
   end repeat
   TestAssert "the line's name", __Title("com.livecode.interface.classic.LineGraphic") is "Line Graphic"
end TestEachToolHasItsName

private function __Title pType
   local tTools
   put revIDEClassicControls() into tTools
   if pType is not among the keys of tTools then put revIDEGraphics() into tTools
   if pType is not among the keys of tTools then put revIDEGraphicTools() into tTools
   return tTools[pType]["title"]
end __Title

-- OXT-Beyond: each widget has a picture that is a path, which the palette and
-- the Extension Manager draw in their own color. The calendar had none, and
-- its picture was gray between blue ones.
on TestEachWidgetHasAPictureOfItsOwnThatIsAPath
   local tFolder, tFolders, tFile, tText, tCount
   put 0 into tCount
   put revEnvironmentToolsetPath() into tFolder
   set the itemDelimiter to slash
   put item 1 to -2 of tFolder & "/Extensions" into tFolder
   if there is not a folder tFolder then
      TestDiagnostic "no folder" && tFolder
      exit TestEachWidgetHasAPictureOfItsOwnThatIsAPath
   end if
   put folders(tFolder) into tFolders
   filter tFolders with "com.livecode.widget.*"
   repeat for each line tFile in tFolders
      put url ("file:" & tFolder & slash & tFile & "/manifest.xml") into tText
      if "<type>widget</type>" is not in tText then next repeat
      add 1 to tCount
      TestAssert tFile && "has its picture as a path", matchText(tText, "<metadata key=.svgicon.>[MmLlHhVvCcSsQqTtAaZz0-9 ,.eE-]+</metadata>")
   end repeat
   TestAssert "the folder has widgets", tCount > 0
end TestEachWidgetHasAPictureOfItsOwnThatIsAPath
