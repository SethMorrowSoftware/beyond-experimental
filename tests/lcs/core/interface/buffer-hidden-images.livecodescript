script "CoreInterfaceBufferHiddenImages"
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
The bufferHiddenImages: whether an image that is not visible is opened with its card. An
image without lockLoc takes the size of its picture as it is opened, which shows it.
*/

local sBuffer

on TestSetup
   put the bufferHiddenImages into sBuffer
end TestSetup

on TestTeardown
   set the bufferHiddenImages to sBuffer
   if there is a stack "Buffer" then
      delete stack "Buffer"
   end if
end TestTeardown

private command _MakeStack
   create stack "Buffer"
   set the defaultStack to "Buffer"
   create image "Picture"
   set the text of image "Picture" to url ("binfile:" & TestGetInputFile("tiny.png"))
   hide image "Picture"
   create card
end _MakeStack

private function _Size
   return the width of image "Picture" of card 1 of stack "Buffer" & "," & the height of image "Picture" of card 1 of stack "Buffer"
end _Size

-- Its size after its card was opened, with another size before
private function _SizeAfterOpening
   go card 2 of stack "Buffer"
   set the rect of image "Picture" of card 1 of stack "Buffer" to 20,20,80,90
   go card 1 of stack "Buffer"
   return _Size()
end _SizeAfterOpening

on TestHiddenImagesAreOpened
   local tPicture
   TestAssertIs "at the start", sBuffer, false
   _MakeStack
   put _Size() into tPicture
   TestAssertIs "off: a hidden image is not opened with its card", _SizeAfterOpening(), "60,70"
   set the bufferHiddenImages to true
   TestAssertIs "it is what it is set to", the bufferHiddenImages, true
   TestAssertIs "on: it is", _SizeAfterOpening(), tPicture
   set the bufferHiddenImages to false
   TestAssertIs "off again: it is not", _SizeAfterOpening(), "60,70"
   set the alwaysBuffer of image "Picture" of card 1 of stack "Buffer" to true
   TestAssertIs "but one with alwaysBuffer is", _SizeAfterOpening(), tPicture
end TestHiddenImagesAreOpened

on TestImageOfATextIsOpened
   local tPicture
   _MakeStack
   put _Size() into tPicture
   go card 1 of stack "Buffer"
   create field "Text"
   set the text of field "Text" to "a b c"
   -- (below the image, so that it is opened before it)
   set the layer of field "Text" to 1
   set the bufferHiddenImages to false
   TestAssertIs "a hidden image is not opened", _SizeAfterOpening(), "60,70"
   set the imageSource of char 3 of field "Text" to the id of image "Picture"
   TestAssertIs "that of a text is, with the text", _SizeAfterOpening(), tPicture
   TestAssertIs "which leaves the setting off", the bufferHiddenImages, false
   set the bufferHiddenImages to true
   get _SizeAfterOpening()
   TestAssertIs "or on", the bufferHiddenImages, true
end TestImageOfATextIsOpened

on TestImageOfACursorIsOpened
   local tPicture, tCursor
   _MakeStack
   put _Size() into tPicture
   put the cursor into tCursor
   set the bufferHiddenImages to false
   go card 1 of stack "Buffer"
   set the rect of image "Picture" to 20,20,80,90
   set the cursor to the id of image "Picture"
   TestAssertIs "a hidden image that is the cursor is opened", _Size(), tPicture
   set the cursor to tCursor
   TestAssertIs "which leaves the setting off", the bufferHiddenImages, false
end TestImageOfACursorIsOpened
