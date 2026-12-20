script "CoreGraphicsXPMHeader"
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

-- The values line of an XPM picture ("width height colours
-- chars-per-pixel", which XPM lets go on with a hotspot and "XPMEXT").
-- An old note in the reader (engine/src/ibmp.cpp) said a hotspot or an
-- extension there would make the picture fail to load; it never did,
-- because the reader takes the first four numbers and ignores the rest.
-- These tests hold that, and that a values line the reader cannot use
-- leaves the image empty, as before (the reader now refuses a negative
-- number there before it sets any memory aside).

-- A two-by-two XPM picture, red and blue, with pValues as its values line
private function _XPM pValues
   return "/* XPM */" & lf & "static char *two[] = {" & lf & "/* values */" & lf & \
         quote & pValues & quote & "," & lf & \
         quote & ". c #FF0000" & quote & "," & lf & \
         quote & "# c #0000FF" & quote & "," & lf & \
         quote & ".#" & quote & "," & lf & \
         quote & "#." & quote & "};" & lf
end _XPM

-- What an image makes of pText: "not taken", or its size and the colour
-- of its first pixel
private function _Outcome pText
   local tOut
   create image "xpm"
   set the text of image "xpm" to pText
   if the text of image "xpm" is empty then
      put "not taken" into tOut
   else
      put the width of image "xpm" & "x" & the height of image "xpm" into tOut
      get the imageData of image "xpm"
      put space & byteToNum(byte 2 of it) & "," & byteToNum(byte 3 of it) & "," & byteToNum(byte 4 of it) after tOut
   end if
   delete image "xpm"
   return tOut
end _Outcome

on TestXPMValuesLine
   TestAssert "an XPM picture is read", _Outcome(_XPM("2 2 2 1")) is "2x2 255,0,0"
end TestXPMValuesLine

on TestXPMWithAHotspot
   TestAssert "an XPM picture with a hotspot is read", _Outcome(_XPM("2 2 2 1 1 0")) is "2x2 255,0,0"
end TestXPMWithAHotspot

on TestXPMWithAnExtension
   TestAssert "an XPM picture with a hotspot and XPMEXT is read", \
         _Outcome(_XPM("2 2 2 1 1 0 XPMEXT")) is "2x2 255,0,0"
end TestXPMWithAnExtension

-- A negative number in the values line was read as a huge one: the 64-bit
-- ARM Linux engine went on to set aside gigabytes and was killed before it
-- gave up. Such a picture never loaded, and now it is refused at once
on TestXPMNegativeColoursAreNotTaken
   TestAssert "a negative number of colours is not taken", _Outcome(_XPM("2 2 -2 1")) is "not taken"
end TestXPMNegativeColoursAreNotTaken

on TestXPMNegativeWidthIsNotTaken
   TestAssert "a negative width is not taken", _Outcome(_XPM("-2 2 2 1")) is "not taken"
end TestXPMNegativeWidthIsNotTaken

on TestXPMNegativeHeightIsNotTaken
   TestAssert "a negative height is not taken", _Outcome(_XPM("2 -2 2 1")) is "not taken"
end TestXPMNegativeHeightIsNotTaken

on TestXPMNegativeCharsPerPixelAreNotTaken
   TestAssert "a negative number of characters a pixel is not taken", _Outcome(_XPM("2 2 2 -1")) is "not taken"
end TestXPMNegativeCharsPerPixelAreNotTaken

on TestXPMOtherBadValuesAreNotTaken
   TestAssert "no characters a pixel is not taken", _Outcome(_XPM("2 2 2 0")) is "not taken"
   TestAssert "three numbers are not taken", _Outcome(_XPM("2 2 2")) is "not taken"
end TestXPMOtherBadValuesAreNotTaken
