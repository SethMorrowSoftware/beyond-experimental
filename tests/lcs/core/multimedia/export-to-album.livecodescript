script "CoreMultimediaExportToAlbum"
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

-- mobileExportImageToAlbum with an object in place of the data of an image. The
-- engine locks its errors while it looks for the object, and it kept them locked
-- when the object was no image, and when it was one: whatever went wrong after that
-- in the same script had no text (LiveCode Community 9.6.3 does the same).

on TestSetup
   TestSkipIfNot "platform", "android"
end TestSetup

private function _ErrorAfter pObject
   local tError
   mobileExportImageToAlbum pObject
   try
      get 1 / 0
   catch tError
   end try
   return line 1 of tError
end _ErrorAfter

on TestErrorsAfterNoImage
   local tResult
   create button "no image"
   mobileExportImageToAlbum the long id of button "no image"
   put the result into tResult
   TestAssert "it is no image", tResult is "not an image"
   TestAssert "an error after it has a text", item 1 of _ErrorAfter(the long id of button "no image") is a number
end TestErrorsAfterNoImage

on TestErrorsAfterNoObject
   -- (as before)
   local tResult
   mobileExportImageToAlbum "button" && quote & "there is none" & quote
   put the result into tResult
   TestAssert "there is no such object", tResult is "could not find image"
   TestAssert "an error after it has a text", item 1 of _ErrorAfter("button 99") is a number
end TestErrorsAfterNoObject
