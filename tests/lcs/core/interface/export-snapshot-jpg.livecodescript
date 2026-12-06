script "CoreInterfaceExportSnapshotJpg"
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

/*
These tests are in a file of their own, not in snapshot.livecodescript,
because "as JPG" does not compile in an older engine (LiveCode Community
9.6.3, which the Android tests also run): there a script that holds it
fails as a whole, and snapshot.livecodescript's own tests should still
run on such an engine.
*/

-- An image pWidth by pHeight of one opaque colour (pRGB is "r,g,b"),
-- as in snapshot.livecodescript.
private command _TestMakeSolidImage pName, pWidth, pHeight, pRGB, pGroup
   local tPixel, tData
   put numToByte(255) & numToByte(item 1 of pRGB) & \
         numToByte(item 2 of pRGB) & numToByte(item 3 of pRGB) into tPixel
   repeat pWidth * pHeight times
      put tPixel after tData
   end repeat
   if pGroup is empty then
      create image pName
   else
      create image pName in group pGroup
   end if
   set the width of image pName to pWidth
   set the height of image pName to pHeight
   set the imageData of image pName to tData
end _TestMakeSolidImage

-- A group of three images side by side, 300 by 100.
private command _TestMakeImageGroup
   create group "mixed"
   _TestMakeSolidImage "red", 100, 100, "255,0,0", "mixed"
   set the topLeft of image "red" to 0,0
   _TestMakeSolidImage "green", 100, 100, "0,255,0", "mixed"
   set the topLeft of image "green" to 100,0
   _TestMakeSolidImage "blue", 100, 100, "0,0,255", "mixed"
   set the topLeft of image "blue" to 200,0
end _TestMakeImageGroup

-- The width and height of the image held in pData.
private function _TestImageSize pData
   local tSize
   create image "probe"
   set the text of image "probe" to pData
   put the formattedWidth of image "probe" & "," & the formattedHeight of image "probe" into tSize
   delete image "probe"
   return tSize
end _TestImageSize

-- "as JPG" (forum, richmond62, 0.2.8-dp.4): 'export snapshot from group
-- "guff" to file "guff.jpg" as JPG' did not compile ("export: bad image
-- or image type expression"), though OpenXTalk Lite 7 took it. JPG is
-- now JPEG after "as", and only there. The lines below are compiled, not
-- run, so they need no window; each says whether it compiles. The ones
-- that do not mention JPG compiled the same way in 0.2.8-dp.4's engine,
-- so a change to them would break a stack that already works.
private function _TestCompiles pLine
   set the script of button "compile probe" to \
         "on _probe" & return & "local tData, tMeta, tPath" & return & pLine & return & "end _probe"
   return the result is empty
end _TestCompiles

on TestExportSnapshotSyntax
   local tCase, tLine, tExpected
   create button "compile probe"
   repeat for each line tCase in \
         "yes|export snapshot from group" && quote & "guff" & quote && "to file" && quote & "guff.jpg" & quote && "as JPG" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "to file tPath as jpg" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "to file tPath as Jpg" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "to file tPath as JPEG" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "to file tPath as PNG" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "to file tPath as GIF" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "to file tPath as BMP" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "to file tPath" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "to tData as JPG" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "at size 100,50 to file tPath as JPG" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "at size 100,50 to file tPath as JPEG" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "at size 100,50 to tData as PNG" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "with effects to tData as JPG" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "without effects at size 10,10 to tData as GIF" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "with metadata tMeta to file tPath as JPG" & return & \
         "yes|export snapshot from group" && quote & "guff" & quote && "with metadata tMeta to file tPath as JPEG" & return & \
         "yes|export snapshot from rect 0,0,10,10 to file tPath as JPG" & return & \
         "yes|export snapshot from rectangle 0,0,10,10 of group" && quote & "guff" & quote && "at size 5,5 to tData as JPEG" & return & \
         "yes|export snapshot to file tPath as PNG" & return & \
         "yes|export snapshot at size 10,10 to tData as GIF" & return & \
         "yes|export image" && quote & "x" & quote && "to file tPath as JPG" & return & \
         "yes|export image" && quote & "x" & quote && "to tData as JPEG" & return & \
         "yes|export JPEG to file tPath" & return & \
         "yes|export jpg to file tPath" & return & \
         "no|export snapshot from group" && quote & "guff" & quote && "to file tPath as" && quote & "jpg" & quote & return & \
         "no|export snapshot from group" && quote & "guff" & quote && "to file tPath as" && quote & "JPEG" & quote & return & \
         "no|export snapshot from group" && quote & "guff" & quote && "to file tPath as jpgx" & return & \
         "no|export snapshot from group" && quote & "guff" & quote && "to file tPath as tData" & return & \
         "no|export snapshot from group" && quote & "guff" & quote && "to file tPath as"
      set the itemDelimiter to "|"
      put item 1 of tCase is "yes" into tExpected
      put item 2 to -1 of tCase into tLine
      set the itemDelimiter to comma
      if tExpected then
         TestAssert "compiles:" && tLine, _TestCompiles(tLine)
      else
         TestAssert "does not compile:" && tLine, not _TestCompiles(tLine)
      end if
   end repeat
end TestExportSnapshotSyntax

-- And what "as JPG" writes is a JPEG, the same as "as JPEG", from an
-- object to a file and to a variable, with and without "at size".
on TestExportSnapshotAsJpg
   local tGroupSize, tPath, tData, tJpeg
   _TestMakeImageGroup
   put the width of group "mixed" & "," & the height of group "mixed" into tGroupSize
   put numToByte(255) & numToByte(216) & numToByte(255) into tJpeg

   put the tempName into tPath
   export snapshot from group "mixed" to file tPath as JPG
   TestAssert "as JPG writes the file", there is a file tPath
   put url ("binfile:" & tPath) into tData
   TestAssert "as JPG writes a JPEG file", byte 1 to 3 of tData is tJpeg
   TestAssert "the JPG file is the size of the group", _TestImageSize(tData) is tGroupSize
   delete file tPath

   export snapshot from group "mixed" to tData as jpg
   TestAssert "as jpg makes JPEG data", byte 1 to 3 of tData is tJpeg
   TestAssert "the JPG data is the size of the group", _TestImageSize(tData) is tGroupSize

   local tViaJpeg
   export snapshot from group "mixed" to tViaJpeg as JPEG
   TestAssert "as JPG makes the same bytes as as JPEG", tData is tViaJpeg

   export snapshot from group "mixed" at size 150,50 to tData as JPG
   TestAssert "as JPG at size makes a JPEG of that size", \
         byte 1 to 3 of tData is tJpeg and _TestImageSize(tData) is "150,50"

   put the tempName into tPath
   export snapshot from group "mixed" at size 60,20 to file tPath as JPG
   put url ("binfile:" & tPath) into tData
   TestAssert "as JPG at size to a file makes a JPEG of that size", \
         byte 1 to 3 of tData is tJpeg and _TestImageSize(tData) is "60,20"
   delete file tPath

   export image "red" to tData as JPG
   TestAssert "export image as JPG makes JPEG data", \
         byte 1 to 3 of tData is tJpeg and _TestImageSize(tData) is "100,100"
end TestExportSnapshotAsJpg
