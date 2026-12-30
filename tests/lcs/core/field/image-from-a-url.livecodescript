script "CoreFieldImageFromAUrl"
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
The picture that the imageSource of a character shows. It is an image with that name or
that id, or the picture that a URL has. The engine keeps an image that it read from a URL
while something shows it, so that two characters with the same URL share it.
*/

local sFile, sOther

on TestSetup
   TestSkipIfNot "ui"
end TestSetup

on TestTeardown
   repeat for each item tName in "Source,Shows"
      if there is a stack tName then
         delete stack tName
      end if
   end repeat
   repeat for each item tPath in sFile & "," & sOther
      if there is a file tPath then
         delete file tPath
      end if
   end repeat
end TestTeardown

-- A picture of 20 x 20 pixels in one color
private command _MakePicture pPath, pColor
   create stack "Source"
   set the defaultStack to "Source"
   create graphic "Fill"
   set the style of graphic "Fill" to "rectangle"
   set the opaque of graphic "Fill" to true
   set the lineSize of graphic "Fill" to 0
   set the backgroundColor of graphic "Fill" to pColor
   set the rect of graphic "Fill" to 0,0,20,20
   export snapshot from graphic "Fill" to file pPath as PNG
   delete stack "Source"
end _MakePicture

private command _MakeField
   put the tempName & ".png" into sFile
   put the tempName & ".png" into sOther
   _MakePicture sFile, "255,0,0"
   _MakePicture sOther, "0,0,255"
   create stack "Shows"
   set the defaultStack to "Shows"
   set the rect of stack "Shows" to 100,100,400,300
   create field "Text"
   set the rect of field "Text" to 0,0,300,120
   set the backgroundColor of field "Text" to "255,255,255"
   set the fixedLineHeight of field "Text" to false
   put "a" & return & "b" & return & "c" into field "Text"
   go stack "Shows"
end _MakeField

-- How many pixels of the field have that color
private function _Pixels pColor
   local tData, tPixel, tCount, i
   lock screen
   import snapshot from rect "0,0,300,120" of card 1 of stack "Shows"
   put the imageData of last image into tData
   delete last image
   unlock screen
   put numToByte(0) & numToByte(item 1 of pColor) & numToByte(item 2 of pColor) & numToByte(item 3 of pColor) into tPixel
   put 0 into tCount
   repeat with i = 0 to the number of bytes in tData div 4 - 1
      if byte i * 4 + 2 to i * 4 + 4 of tData is byte 2 to 4 of tPixel then
         add 1 to tCount
      end if
   end repeat
   return tCount
end _Pixels

on TestAPictureFromAFile
   _MakeField
   TestAssertIs "no red at the start", _Pixels("255,0,0"), 0
   set the imageSource of char 1 of line 1 of field "Text" to "binfile:" & sFile
   TestAssertIs "the picture of the file is shown", _Pixels("255,0,0"), 400
   TestAssertIs "the property is what it was set to", the imageSource of char 1 of line 1 of field "Text", "binfile:" & sFile

   -- The engine has it already
   set the imageSource of char 1 of line 2 of field "Text" to "binfile:" & sFile
   TestAssertIs "a second character shows it as well", _Pixels("255,0,0"), 800
   set the imageSource of char 1 of line 2 of field "Text" to "binfile:" & sOther
   TestAssertIs "another file", _Pixels("0,0,255"), 400
   TestAssertIs "in place of the first", _Pixels("255,0,0"), 400

   -- Nobody shows the first any more, so it is forgotten when another is looked for
   set the imageSource of char 1 of line 1 of field "Text" to empty
   TestAssertIs "gone", _Pixels("255,0,0"), 0
   put url ("binfile:" & sOther) into url ("binfile:" & sFile)
   set the imageSource of char 1 of line 3 of field "Text" to "binfile:" & sFile & ".missing"
   get _Pixels("0,0,255")
   set the imageSource of char 1 of line 1 of field "Text" to "binfile:" & sFile
   TestAssertIs "the file as it is now", _Pixels("0,0,255"), 800
end TestAPictureFromAFile

on TestAPictureThatThereIsNot
   _MakeField
   set the imageSource of char 1 of line 1 of field "Text" to "binfile:" & sFile & ".missing"
   TestAssertIs "nothing is drawn for a file that there is not", _Pixels("255,0,0"), 0
   set the imageSource of char 1 of line 1 of field "Text" to "NoSuchImage"
   TestAssertIs "nor for an image that there is not", _Pixels("255,0,0"), 0
   set the imageSource of char 1 of line 1 of field "Text" to "binfile:" & sFile
   TestAssertIs "a file that there is", _Pixels("255,0,0"), 400
   -- A text file has the line ends of its system, and a PNG does not survive that
   set the imageSource of char 1 of line 1 of field "Text" to "file:" & sFile
   TestAssertIs "nor for one that is read as text", _Pixels("255,0,0"), 0
end TestAPictureThatThereIsNot

on TestAnImageOfAnotherStack
   _MakeField
   create invisible stack "Source"
   set the defaultStack to "Source"
   create image "TheOne"
   set the text of image "TheOne" to url ("binfile:" & sOther)
   set the defaultStack to "Shows"
   set the imageSource of char 1 of line 1 of field "Text" to "TheOne"
   TestAssertIs "by its name", _Pixels("0,0,255"), 400
   set the imageSource of char 1 of line 1 of field "Text" to the id of image "TheOne" of stack "Source"
   TestAssertIs "by its id", _Pixels("0,0,255"), 400
end TestAnImageOfAnotherStack
