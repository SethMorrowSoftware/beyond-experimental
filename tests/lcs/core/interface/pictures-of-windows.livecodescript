script "CoreInterfacePicturesOfWindows"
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
Pictures of the screen and of a window by its number, taken into a variable, into a file
and as a new image, and "export paint", which takes the image that is selected.
*/

on TestSetup
   TestSkipIfNot "ui"
   TestSkipIfNot "desktop"
end TestSetup

on TestTeardown
   if there is a stack "PicturesOfWindows" then delete stack "PicturesOfWindows"
end TestTeardown

private command __Show
   create stack "PicturesOfWindows"
   set the defaultStack to "PicturesOfWindows"
   set the rect of stack "PicturesOfWindows" to 100,120,300,320
   set the backgroundColor of stack "PicturesOfWindows" to "red"
   create image "Result"
   set the visible of image "Result" to false
   wait 300 milliseconds with messages
end __Show

private function __SizeOf pPicture
   put pPicture into image "Result" of stack "PicturesOfWindows"
   return the formattedWidth of image "Result" of stack "PicturesOfWindows" & "," & \
         the formattedHeight of image "Result" of stack "PicturesOfWindows"
end __SizeOf

private function __FirstColour pPicture
   local tData
   put pPicture into image "Result" of stack "PicturesOfWindows"
   put the imageData of image "Result" of stack "PicturesOfWindows" into tData
   return byteToNum(byte 2 of tData) & "," & byteToNum(byte 3 of tData) & "," & byteToNum(byte 4 of tData)
end __FirstColour

private command __AssertRefused pLine, pName, pWhat
   local tError
   try
      do pLine
   catch tError
   end try
   TestAssert pWhat, TestErrorMatches(tError, pName)
end __AssertRefused

on TestTheScreen
   local tPicture, tFolder
   __Show
   export snapshot from rect 110,140,130,155 to tPicture as png
   TestAssertIs "its size", __SizeOf(tPicture), "20,15"
   export snapshot from rect 110,140,130,155 at size 10,5 to tPicture as png
   TestAssertIs "at another size", __SizeOf(tPicture), "10,5"

   put TestMakeFolder() into tFolder
   export snapshot from rect 110,140,130,155 to file (tFolder & "/screen.png") as png
   TestAssertIs "in a file", __SizeOf(url ("binfile:" & tFolder & "/screen.png")), "20,15"
   __AssertRefused "export snapshot from rect 110,140,130,155 to file" && \
         quote & tFolder & "/nowhere/screen.png" & quote && "as png", "EE_EXPORT_CANTOPEN", \
         "in a folder that is not there"
   TestRemoveFolder tFolder

   import snapshot from rect 110,140,130,155
   TestAssertIs "as a new image", the formattedWidth of the last image & "," & \
         the formattedHeight of the last image, "20,15"
end TestTheScreen

on TestAWindow
   local tPicture, tFolder, tWindow
   __Show
   put the windowId of stack "PicturesOfWindows" into tWindow
   export snapshot from rect 10,20,30,35 of window tWindow to tPicture as png
   TestAssertIs "its size", __SizeOf(tPicture), "20,15"
   TestAssertIs "its colour", __FirstColour(tPicture), "255,0,0"
   export snapshot from rect 10,20,30,35 of window tWindow at size 10,5 to tPicture as png
   TestAssertIs "at another size", __SizeOf(tPicture), "10,5"

   put TestMakeFolder() into tFolder
   export snapshot from rect 10,20,30,35 of window tWindow to file (tFolder & "/window.png") as png
   TestAssertIs "in a file", __SizeOf(url ("binfile:" & tFolder & "/window.png")), "20,15"
   TestRemoveFolder tFolder

   import snapshot from rect 10,20,30,35 of window tWindow
   TestAssertIs "as a new image", the formattedWidth of the last image & "," & \
         the formattedHeight of the last image, "20,15"
end TestAWindow

on TestTheSelectedImage
   local tPicture, tFolder
   __Show
   create image "Chosen"
   set the rect of image "Chosen" to 50,50,90,80
   export snapshot from rect 0,0,40,30 of card 1 of stack "PicturesOfWindows" to image "Chosen" as png
   create image "Last"
   set the rect of image "Last" to 100,50,125,70
   export snapshot from rect 0,0,25,20 of card 1 of stack "PicturesOfWindows" to image "Last" as png
   create button "Other"

   select image "Chosen"
   export paint to tPicture as png
   TestAssertIs "into a variable", __SizeOf(tPicture), "40,30"
   put TestMakeFolder() into tFolder
   export paint to file (tFolder & "/chosen.png") as png
   TestAssertIs "into a file", __SizeOf(url ("binfile:" & tFolder & "/chosen.png")), "40,30"
   TestRemoveFolder tFolder

   select empty
   export paint to tPicture as png
   TestAssertIs "with nothing selected, the last image of the card", __SizeOf(tPicture), "25,20"
   select button "Other"
   __AssertRefused "local tNone" & return & "export paint to tNone as png", "EE_EXPORT_NOTANIMAGE", \
         "another object is selected"
   create card
   __AssertRefused "local tNone" & return & "export paint to tNone as png", "EE_EXPORT_NOSELECTED", \
         "a card without an image"
end TestTheSelectedImage
