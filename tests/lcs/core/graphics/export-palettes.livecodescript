script "CoreGraphicsExportPalettes"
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
"export ... with ... palette": the colours that a GIF, a PNG or a raw picture may have.
*/

on TestSetup
   create invisible stack "ExportPalettes"
   set the defaultStack to "ExportPalettes"
   -- 64 columns, from red to blue
   create image "Source"
   set the rect of image "Source" to 0,0,64,16
   local tColumns, tData
   repeat with i = 0 to 63
      put numToByte(255) & numToByte(255 - 4 * i) & numToByte(0) & numToByte(4 * i) after tColumns
   end repeat
   repeat 16 times
      put tColumns after tData
   end repeat
   set the imageData of image "Source" to tData
   create image "Result"
end TestSetup

on TestTeardown
   if there is a stack "ExportPalettes" then delete stack "ExportPalettes"
end TestTeardown

-- The colours of a picture, each as "red.green.blue", in order
private function __Colours pPicture
   local tData, tSeen, tColours
   put pPicture into image "Result" of stack "ExportPalettes"
   put the imageData of image "Result" of stack "ExportPalettes" into tData
   repeat with i = 0 to the number of bytes of tData div 4 - 1
      add 1 to tSeen[byteToNum(byte i * 4 + 2 of tData) & "." & byteToNum(byte i * 4 + 3 of tData) & "." & \
            byteToNum(byte i * 4 + 4 of tData)]
   end repeat
   put the keys of tSeen into tColours
   sort lines of tColours
   return tColours
end __Colours

private command __AssertRefused pLine, pName, pWhat
   local tError
   try
      do pLine
   catch tError
   end try
   TestAssert pWhat, TestErrorMatches(tError, pName)
end __AssertRefused

on TestNamedColours
   local tPicture
   set the defaultStack to "ExportPalettes"
   export image "Source" to tPicture as gif with palette "red" & return & "0,0,255"
   TestAssertIs "two colours", __Colours(tPicture), "0.0.255" & return & "255.0.0"
   export snapshot from rect 0,0,64,16 of image "Source" to tPicture as png with palette "#00FF00"
   TestAssertIs "one colour", __Colours(tPicture), "0.255.0"
   __AssertRefused "local tPicture" & return & "export image" && quote & "Source" & quote && \
         "to tPicture as gif with palette" && quote & "no such colour" & quote, \
         "EE_EXPORT_BADPALETTE", "a word that is no colour"
   __AssertRefused "local tPicture" & return & "export image" && quote & "Source" & quote && \
         "to tPicture as gif with palette empty", "EE_EXPORT_BADPALETTE", "no colour"
end TestNamedColours

on TestSomeColours
   local tPicture
   set the defaultStack to "ExportPalettes"
   export image "Source" to tPicture as gif with 4 color palette
   TestAssertIs "four", the number of lines of __Colours(tPicture), 4
   export image "Source" to tPicture as gif with 16 color optimized palette
   TestAssertIs "sixteen, optimized", the number of lines of __Colours(tPicture), 16
   export snapshot from rect 0,0,64,16 of image "Source" to tPicture as png with 2 color optimized palette
   TestAssertIs "two, of a snapshot as PNG", the number of lines of __Colours(tPicture), 2
   __AssertRefused "local tPicture" & return & "export image" && quote & "Source" & quote && \
         "to tPicture as gif with 300 color palette", "EE_EXPORT_BADPALETTESIZE", "more than 256"
end TestSomeColours

on TestAsManyColoursAsThereAre
   local tPicture
   set the defaultStack to "ExportPalettes"
   export image "Source" to tPicture as gif with optimized palette
   TestAssertIs "optimized", the number of lines of __Colours(tPicture), 64
   export image "Source" to tPicture as gif with 0 color palette
   TestAssertIs "none are as many as there are", the number of lines of __Colours(tPicture), 64
   export image "Source" to tPicture as gif
   TestAssertIs "no palette", the number of lines of __Colours(tPicture), 64
end TestAsManyColoursAsThereAre

-- Whether each colour is one of the 216 that every screen had: each of its
-- parts a multiple of 51
private function __AreWebSafe pColours
   set the itemDelimiter to "."
   repeat for each line tColour in pColours
      repeat for each item tPart in tColour
         if tPart mod 51 is not 0 then
            return false
         end if
      end repeat
   end repeat
   return true
end __AreWebSafe

on TestStandardPalette
   local tPicture, tColours
   set the defaultStack to "ExportPalettes"
   export image "Source" to tPicture as gif with standard palette
   TestAssertIs "a GIF", byte 1 to 3 of tPicture, "GIF"
   put __Colours(tPicture) into tColours
   TestAssert "with its colours", the number of lines of tColours > 1
   TestAssertBroken "the 216 colours that are safe for the web", __AreWebSafe(tColours), \
         "the picture's own colours are used, since LiveCode 7"
end TestStandardPalette

on TestRawPictureWithAPalette
   local tPicture
   set the defaultStack to "ExportPalettes"
   -- one bit for each pixel where two colours do: 64 of them are 8 bytes
   export image "Source" to tPicture as raw with palette "red" & return & "blue"
   TestAssertIs "how long it is", the number of bytes of tPicture, 8 * 16
end TestRawPictureWithAPalette
