script "CoreInterfaceMagnify"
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
The magnify of an image: a stack called Magnify shows a part of it with each
pixel eight times as large, to paint in. The IDE has that stack, in
Toolset/palettes/revicons.rev. What shows the pixels there is a control that no
script can make.
*/

constant kStack = "MagnifyTest"

on TestTeardown
   local tStack
   repeat for each item tStack in kStack & ",revIcons"
      if there is a stack tStack then
         delete stack tStack
      end if
   end repeat
end TestTeardown

-- An image of 100 by 60: red to the left of x = 50, blue from there
private command _MakeImage pName
   local tRow, tData
   create image pName in card 1 of stack kStack
   set the rect of image pName of card 1 of stack kStack to 10, 10, 110, 70
   repeat 50 times
      put numToByte(0) & numToByte(255) & numToByte(0) & numToByte(0) after tRow
   end repeat
   repeat 50 times
      put numToByte(0) & numToByte(0) & numToByte(0) & numToByte(255) after tRow
   end repeat
   repeat 60 times
      put tRow after tData
   end repeat
   set the imageData of image pName of card 1 of stack kStack to tData
end _MakeImage

-- With the IDE's stack in memory
private command _Prepare
   local tFile
   put TestGetIDERepositoryPath() & "/Toolset/palettes/revicons.rev" into tFile
   if there is not a file tFile then
      throw "SKIP the IDE's Magnify stack is not here"
   end if
   create stack kStack
   _MakeImage "one"
   _MakeImage "two"
   get the short name of stack tFile
end _Prepare

private function _Magnify pName
   return the magnify of image pName of card 1 of stack kStack
end _Magnify

private function _IsOpen
   return "Magnify" is among the lines of the openStacks
end _IsOpen

on TestMagnifyShowsAPart
   _Prepare
   set the defaultStack to kStack
   TestAssert "an image is not magnified at first", not _Magnify("one")
   TestAssert "   and Magnify is not open", not _IsOpen()

   set the magnify of image "one" of card 1 of stack kStack to true
   TestAssert "a script can have it magnified", _Magnify("one")
   TestAssert "   which opens Magnify", _IsOpen()
   TestAssertIs "   that shows 32 of its pixels across", the width of stack "Magnify", 32 * 8
   TestAssertIs "   and 32 down", the height of stack "Magnify", 32 * 8
   TestAssertIs "   and can be as wide as shows all", the maxWidth of stack "Magnify", 100 * 8
   TestAssertIs "   and as high", the maxHeight of stack "Magnify", 60 * 8
end TestMagnifyShowsAPart

on TestMagnifyOfOneImageAtATime
   _Prepare
   set the magnify of image "one" of card 1 of stack kStack to true
   set the magnify of image "two" of card 1 of stack kStack to true
   TestAssert "another image can be magnified", _Magnify("two")
   TestAssert "   and then the first is not", not _Magnify("one")
   TestAssert "   and Magnify stays open", _IsOpen()

   set the magnify of image "two" of card 1 of stack kStack to false
   TestAssert "a script can have it no more", not _Magnify("two")
   TestAssert "   which closes Magnify", not _IsOpen()
end TestMagnifyOfOneImageAtATime

on TestMagnifyEndsWithItsStack
   _Prepare
   set the magnify of image "one" of card 1 of stack kStack to true
   close stack "Magnify"
   TestAssert "an image is not magnified once Magnify is closed", not _Magnify("one")

   set the magnify of image "one" of card 1 of stack kStack to true
   TestAssert "   but can be again", _Magnify("one") and _IsOpen()
   delete image "one" of card 1 of stack kStack
   set the magnify of image "two" of card 1 of stack kStack to true
   TestAssert "   and so can another when it is deleted", _Magnify("two") and _IsOpen()
end TestMagnifyEndsWithItsStack

-- As in an app, which has no such stack
on TestMagnifyWithoutItsStack
   create stack kStack
   _MakeImage "one"
   set the magnify of image "one" of card 1 of stack kStack to true
   TestAssert "an image can be magnified without a stack to show it", _Magnify("one")
   TestAssert "   and no stack opens", not _IsOpen()

   -- Each of these draws the image anew, which stopped the engine
   select image "one" of card 1 of stack kStack
   TestAssert "   and the image can be selected", the selected of image "one" of card 1 of stack kStack
   select empty
   TestAssert "   and no more", not the selected of image "one" of card 1 of stack kStack

   set the magnify of image "one" of card 1 of stack kStack to false
   TestAssert "   and it is not magnified once a script says so", not _Magnify("one")
end TestMagnifyWithoutItsStack

private function _ColorAt pPixels, pX, pY
   local tPixel, tColor
   put byte (pY * 256 + pX) * 4 + 2 to (pY * 256 + pX) * 4 + 4 of pPixels into tPixel
   put byteToNum(byte 1 of tPixel), byteToNum(byte 2 of tPixel), byteToNum(byte 3 of tPixel) into tColor
   return tColor
end _ColorAt

on TestMagnifyShowsThePixels
   local tPixels, tX
   _Prepare
   set the magnify of image "one" of card 1 of stack kStack to true
   -- The middle of the image: 34 to 66 across, so what is blue begins 16
   -- pixels from the left
   export snapshot from card 1 of stack "Magnify" to tPixels as raw argb
   TestAssertIs "Magnify is as large as it shows", the number of bytes in tPixels, 256 * 256 * 4
   repeat for each item tX in "4,64,127"
      TestAssertIs "red is red in Magnify at" && tX, _ColorAt(tPixels, tX, 100), "255,0,0"
   end repeat
   repeat for each item tX in "128,200,252"
      TestAssertIs "blue is blue in Magnify at" && tX, _ColorAt(tPixels, tX, 100), "0,0,255"
   end repeat
end TestMagnifyShowsThePixels
