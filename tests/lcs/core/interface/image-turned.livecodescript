script "CoreInterfaceImageTurned"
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
An image whose lockLoc is false is as large as its picture, and as the turned picture when it
has an angle. When the engine opened it with its picture's size again, one with an even width
or height moved to the left or up by a pixel, in LiveCode 9.6.3 too
(OXTImage::takepicturesize, engine/src/iutil.cpp).
*/

on TestSetup
   TestSkipIfNot "ui"
end TestSetup

private function _Pixels pCount
   local tData
   repeat with tPixel = 1 to pCount
      put numToByte(255) & numToByte(tPixel mod 256) & numToByte(tPixel * 7 mod 256) & numToByte(90) after tData
   end repeat
   return tData
end _Pixels

on TestTurnedImageStays
   local tRect, tData, tFile, tWhat, tHeight
   create stack "TurnedImage"
   set the defaultStack to "TurnedImage"
   create card
   go to card 1 of this stack
   put the tempName into tFile
   put 25 into tHeight
   repeat for each word tWidth in "40 33"
      create image "Turned"
      set the lockLoc of image "Turned" to true
      set the rect of image "Turned" to 60, 50, 60 + tWidth, 50 + tHeight
      set the imageData of image "Turned" to _Pixels(tWidth * tHeight)
      export image "Turned" to tData as PNG
      put tData into URL ("binfile:" & tFile)
      set the lockLoc of image "Turned" to false
      set the alwaysBuffer of image "Turned" to true
      repeat for each word tAngle in "30 45 200 317"
         put "of" && tWidth && "by" && tHeight && "pixels, turned by" && tAngle into tWhat
         set the text of image "Turned" to tData
         set the angle of image "Turned" to tAngle
         wait 0 milliseconds with messages
         put the rect of image "Turned" into tRect
         repeat 3 times
            go to card 2 of this stack
            go to card 1 of this stack
         end repeat
         TestAssertIs tWhat & ", its card opened again", the rect of image "Turned", tRect
         repeat 3 times
            set the text of image "Turned" to tData
         end repeat
         wait 0 milliseconds with messages
         TestAssertIs tWhat & ", its text set again", the rect of image "Turned", tRect
         repeat 3 times
            set the filename of image "Turned" to empty
            set the filename of image "Turned" to tFile
         end repeat
         wait 0 milliseconds with messages
         TestAssertIs tWhat & ", its filename set again", the rect of image "Turned", tRect
         set the filename of image "Turned" to empty
         set the angle of image "Turned" to 0
      end repeat
      delete image "Turned"
      add 1 to tHeight
   end repeat
   delete file tFile
   delete stack "TurnedImage"
end TestTurnedImageStays

-- It takes the size of another picture around its middle
on TestTurnedImageTakesAnotherSize
   local tLoc, tData
   create stack "TurnedImage"
   set the defaultStack to "TurnedImage"
   repeat for each item tSize in "40 25,33 26,21 50"
      create image "Other"
      set the rect of image "Other" to 0, 0, word 1 of tSize, word 2 of tSize
      set the imageData of image "Other" to _Pixels(word 1 of tSize * word 2 of tSize)
      export image "Other" to tData[tSize] as PNG
      delete image "Other"
   end repeat
   create image "Turned"
   set the text of image "Turned" to tData["40 25"]
   set the angle of image "Turned" to 30
   set the loc of image "Turned" to 150, 150
   wait 0 milliseconds with messages
   put the loc of image "Turned" into tLoc
   repeat for each item tSize in "33 26,21 50,40 25"
      set the text of image "Turned" to tData[tSize]
      wait 0 milliseconds with messages
      TestDiagnostic tSize & ":" && the rect of image "Turned"
      TestAssert "at most a pixel away with" && tSize, abs(item 1 of the loc of image "Turned" - item 1 of tLoc) <= 1 and abs(item 2 of the loc of image "Turned" - item 2 of tLoc) <= 1
   end repeat
   delete stack "TurnedImage"
end TestTurnedImageTakesAnotherSize
