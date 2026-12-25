script "CoreInterfaceCursor"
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
The cursor and the defaultCursor, set to the id of an image. An image with no
picture makes no cursor: the cursor stays as it was. In an engine without
windows, or when the image was larger than the largest cursor (64 pixels on
most desktops), setting either to such an image crashed the engine.
*/

on TestCursorOfImageWithNoPicture
   local tCursor, tDefault, tId, tSize
   put the cursor into tCursor
   put the defaultCursor into tDefault
   create invisible stack "CursorTest"
   set the defaultStack to "CursorTest"
   repeat for each item tSize in "8,400"
      create image
      put the short id of the last image into tId
      set the lockLoc of the last image to true
      set the width of the last image to tSize
      set the height of the last image to tSize
      TestAssertIs "the image has no picture, and is" && tSize && "wide", \
            (the text of the last image is empty) && the width of the last image, true && tSize

      set the cursor to tId
      TestAssertIs "the cursor stays as it was", the cursor, tCursor
      set the defaultCursor to tId
      TestAssertIs "the defaultCursor is the image's id", the defaultCursor, tId
      set the defaultCursor to tDefault
      TestAssertIs "the defaultCursor is set back", the defaultCursor, tDefault
   end repeat
   delete stack "CursorTest"
end TestCursorOfImageWithNoPicture

on TestCursorOfImageWithPicture
   local tCursor, tId, tSize, tData, tShown
   put the cursor into tCursor
   create invisible stack "CursorTest"
   set the defaultStack to "CursorTest"
   repeat for each item tSize in "8,100"
      create image
      put the short id of the last image into tId
      set the lockLoc of the last image to true
      set the width of the last image to tSize
      set the height of the last image to tSize
      put empty into tData
      repeat tSize * tSize
         put numToByte(255) & numToByte(200) & numToByte(10) & numToByte(10) after tData
      end repeat
      set the imageData of the last image to tData

      -- An engine without windows has no cursor, nor has a phone
      if the screenDepth is 0 or the platform is among the items of "android,iphone" then
         put tCursor into tShown
      else
         put tId into tShown
      end if
      set the cursor to tId
      TestAssertIs "the cursor, set to an image that is" && tSize && "wide", the cursor, tShown
   end repeat
   -- (deleting an image takes its cursor away)
   delete stack "CursorTest"
   set the cursor to empty
end TestCursorOfImageWithPicture
