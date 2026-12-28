script "CoreGraphicsPictureAtAnAddress"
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
An image whose filename is an address. The engine asks the scripts of the
default stack for the data (getURL), and shows what they give.
*/

on TestSetup
   local tPixels
   -- (3 by 2 pixels)
   repeat 6 times
      put numToByte(0) & numToByte(200) & numToByte(20) & numToByte(20) after tPixels
   end repeat
   create invisible stack "PictureAtAnAddress"
   set the defaultStack to "PictureAtAnAddress"
   create image "made"
   set the rect of image "made" to 0,0,3,2
   set the imageData of image "made" to tPixels
   export image "made" to tPixels as PNG
   delete image "made"
   set the uPicture of stack "PictureAtAnAddress" to tPixels
   set the script of stack "PictureAtAnAddress" to \
         "on getURL pURL" & return & \
         "   local tAnswer" & return & \
         "   set the uAsked of me to the uAsked of me & pURL & return" & return & \
         "   if pURL contains " & quote & "throws" & quote & " then throw pURL" & return & \
         "   if pURL contains " & quote & "picture" & quote & " then put the uPicture of me into tAnswer" & return & \
         "   if pURL contains " & quote & "text" & quote & " then put pURL into tAnswer" & return & \
         "   if pURL contains " & quote & "array" & quote & " then put the uPicture of me into tAnswer[1]" & return & \
         "   return empty with urlResult tAnswer" & return & \
         "end getURL"
end TestSetup

on TestTearDown
   if there is a stack "PictureAtAnAddress" then
      delete stack "PictureAtAnAddress"
   end if
end TestTearDown

-- The size of such an image, and what the script was asked
private function __Shown pAddress
   local tShown
   set the defaultStack to "PictureAtAnAddress"
   set the uAsked of stack "PictureAtAnAddress" to empty
   create image "there"
   set the filename of image "there" to pAddress
   put the formattedWidth of image "there" & "," & the formattedHeight of image "there" into tShown
   -- (it keeps what it got)
   put "," & the formattedWidth of image "there" after tShown
   delete image "there"
   return tShown && the uAsked of stack "PictureAtAnAddress"
end __Shown

on TestPictureAtAnAddress
   TestAssertIs "the picture", __Shown("http://nowhere.invalid/picture.png"), "3,2,3 http://nowhere.invalid/picture.png" & return
end TestPictureAtAnAddress

on TestNoPictureAtAnAddress
   local tNone, tAddress
   put the formattedWidth of the templateImage & "," & the formattedHeight of the templateImage into tNone
   repeat for each word tAddress in "http://nowhere.invalid/nothing http://nowhere.invalid/text http://nowhere.invalid/throws"
      TestDiagnostic tAddress && __Shown(tAddress)
      TestAssertIs tAddress, word 1 of __Shown(tAddress), tNone & "," & item 1 of tNone
      TestAssertIs "asked for" && tAddress, line 1 of (word 2 to -1 of __Shown(tAddress)), tAddress
   end repeat
end TestNoPictureAtAnAddress

on TestArrayAtAnAddress
   -- (it has no text, and so there is no picture)
   TestAssertIs "an array", word 1 of __Shown("http://nowhere.invalid/array"), word 1 of __Shown("http://nowhere.invalid/nothing")
end TestArrayAtAnAddress
