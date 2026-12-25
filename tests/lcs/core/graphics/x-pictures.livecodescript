script "CoreGraphicsXPictures"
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

-- The picture formats of the X Window System, which the import command, a
-- file and the text of an image can give the engine (engine/src/ibmp.cpp):
-- XBM (two colours) and XPM, both a piece of C, and XWD, what the X tool
-- xwd writes of a window. Every assertion holds what OXT-Beyond 0.2.9 gave:
-- they were written with the fixes for damaged ones
-- (damaged-images.livecodescript), to show that the pictures that loaded
-- before them load the same. (xpm-header.livecodescript has the values line
-- of an XPM.)

-- The bytes given in hexadecimal in pHex, which can have spaces
private function _Bytes pHex
   replace space with empty in pHex
   return binaryEncode("H*", pHex)
end _Bytes

-- What an image makes of pData: "not taken" when it keeps no data, as for
-- any data the engine cannot read; else its size, the colour of each pixel
-- and, when any is not opaque, how opaque each is
private function _Outcome pData
   local tData, tAlpha, tOut, tPixel, tOpaque
   create image "picture"
   set the text of image "picture" to pData
   if the text of image "picture" is empty then
      delete image "picture"
      return "not taken"
   end if
   put the width of image "picture" & "x" & the height of image "picture" into tOut
   put the imageData of image "picture" into tData
   put the alphaData of image "picture" into tAlpha
   delete image "picture"
   put true into tOpaque
   repeat with tPixel = 1 to the number of bytes of tAlpha
      put space & byteToNum(byte (tPixel * 4 - 2) of tData) & "," & byteToNum(byte (tPixel * 4 - 1) of tData) \
            & "," & byteToNum(byte (tPixel * 4) of tData) after tOut
      if byte tPixel of tAlpha is not numToByte(255) then
         put false into tOpaque
      end if
   end repeat
   if not tOpaque then
      put " alpha" after tOut
      repeat with tPixel = 1 to the number of bytes of tAlpha
         put space & byteToNum(byte tPixel of tAlpha) after tOut
      end repeat
   end if
   return tOut
end _Outcome

-- Asserts that pActual is pExpected, and shows what it is when it is not
private command _Check pDescription, pActual, pExpected
   TestAssert pDescription, pActual is pExpected
   if pActual is not pExpected then
      TestDiagnostic "it is:" && pActual
   end if
end _Check

-- An outcome whose pixels are black and white, with a letter for each
private function _InBlackAndWhite pOutcome
   replace " 0,0,0" with "b" in pOutcome
   replace " 255,255,255" with "w" in pOutcome
   return pOutcome
end _InBlackAndWhite

on TestXBM
   -- a pixel is a bit, the first of them a byte's lowest, and each row starts
   -- at a new byte. A bit that is set is white here
   _Check "an XBM", _InBlackAndWhite(_Outcome("#define two_width 9" & lf & "#define two_height 2" & lf & \
         "static char two_bits[] = {" & lf & "   0x05, 0x01," & lf & "   0xf0, 0x00};" & lf)), \
         "9x2wbwbbbbbwbbbbwwwwb"
   _Check "an XBM with all its numbers on a line, and none at the end of it", \
         _InBlackAndWhite(_Outcome("#define two_width 8" & lf & "#define two_height 3" & lf & \
         "static unsigned char two_bits[] = {" & lf & "0x01,0x2,0xFF" & lf & "};" & lf)), \
         "8x3wbbbbbbbbwbbbbbbwwwwwwww"
end TestXBM

-- The image that the import command makes of pData, in a file
private function _Imported pData
   local tPath
   put the tempName into tPath
   put pData into url ("binfile:" & tPath)
   import paint from file tPath
   delete file tPath
   return the long id of the last image
end _Imported

on TestXBMGivesItsImageAHotspotAndAName
   local tImage
   TestSkipIfNot "write"
   put _Imported("#define arrow_width 8" & lf & "#define arrow_height 4" & lf & \
         "#define arrow_x_hot 5" & lf & "#define arrow_y_hot 2" & lf & \
         "static char arrow_bits[] = {" & lf & "0x18, 0x3c, 0x7e, 0xff};" & lf) into tImage
   _Check "the hotspot of an XBM", the hotspot of tImage, "5,2"
   _Check "and its name", the short name of tImage, "arrow"
   delete tImage
end TestXBMGivesItsImageAHotspotAndAName

on TestXPM
   _Check "an XPM with one character a pixel", _Outcome("/* XPM */" & lf & "static char *four[] = {" & lf & \
         "/* columns rows colors chars-per-pixel */" & lf & quote & "3 2 4 1" & quote & "," & lf & \
         quote & "  c #FF0000" & quote & "," & lf & quote & ". c #00FF00" & quote & "," & lf & \
         quote & "X c blue" & quote & "," & lf & quote & "o c #010203" & quote & "," & lf & \
         "/* pixels */" & lf & quote & " .X" & quote & "," & lf & quote & "oX." & quote & lf & "};" & lf), \
         "3x2 255,0,0 0,255,0 0,0,255 1,2,3 0,0,255 0,255,0"
   _Check "an XPM with two characters a pixel, and colours that are named or have 12 digits", \
         _Outcome("/* XPM */" & lf & "static char *four[] = {" & lf & quote & "4 1 4 2" & quote & "," & lf & \
         quote & "aa c white" & quote & "," & lf & quote & "ab" & tab & "c black" & quote & "," & lf & \
         quote & "ba c #FFFF80800000" & quote & "," & lf & quote & "bb c red" & quote & "," & lf & \
         quote & "bbbaabaa" & quote & "};" & lf), "4x1 255,0,0 255,128,0 0,0,0 255,255,255"
end TestXPM

on TestXPMWithNoColourForAPixel
   -- a pixel of "none" is transparent
   _Check "an XPM with pixels that have no colour", _Outcome("/* XPM */" & lf & "static char *hole[] = {" & lf & \
         quote & "3 1 2 1" & quote & "," & lf & quote & ". c none" & quote & "," & lf & \
         quote & "x c #0A141E" & quote & "," & lf & quote & "x.x" & quote & "};" & lf), \
         "3x1 10,20,30 0,0,0 10,20,30 alpha 255 0 255"
end TestXPMWithNoColourForAPixel

on TestXPMWithManyColours
   -- 300 colours, of two characters each, and a pixel of each: the first's
   -- red is 0, and every next one's 1 more
   local tColour, tKey, tLines, tPixels, tExpected, tOut
   repeat with tColour = 0 to 299
      put numToChar(97 + tColour div 26) & numToChar(97 + tColour mod 26) into tKey
      put quote & tKey && "c" && "#" & format("%02X%02X%02X", tColour mod 256, tColour div 256, 9) & quote & "," & lf \
            after tLines
      put tKey after tPixels
      put space & (tColour mod 256) & "," & (tColour div 256) & ",9" after tExpected
   end repeat
   put _Outcome("/* XPM */" & lf & "static char *many[] = {" & lf & quote & "300 1 300 2" & quote & "," & lf & \
         tLines & quote & tPixels & quote & "};" & lf) into tOut
   _Check "an XPM with 300 colours", tOut, "300x1" & tExpected
end TestXPMWithManyColours

-- An XWD of a window named "window". pMasks says which bits of a pixel are
-- red, green and blue, pColours has 6 bytes for each colour (16 bits of red,
-- green and blue), and pPixels the rows, all three in hexadecimal
private function _XWD pWidth, pHeight, pBits, pBytesPerLine, pMasks, pColours, pPixels
   local tColours, tTable, tCount, tHeader
   put _Bytes(pColours) into tColours
   put 0 into tCount
   repeat while tColours is not empty
      put binaryEncode("N", tCount) & byte 1 to 6 of tColours & numToByte(7) & numToByte(0) after tTable
      delete byte 1 to 6 of tColours
      add 1 to tCount
   end repeat
   -- (100 bytes and the name, version 7, the pixels' format (planes of bits
   -- for one bit, else whole pixels), and then the size and the pixels)
   put binaryEncode("N12", 107, 7, item (min(pBits, 2)) of "1,2", pBits, pWidth, pHeight, 0, 1, 32, 1, 32, pBits) & \
         binaryEncode("N2", pBytesPerLine, 4) & _Bytes(pMasks) & \
         binaryEncode("N8", 8, 256, tCount, pWidth, pHeight, 0, 0, 0) into tHeader
   return tHeader & "window" & numToByte(0) & tTable & _Bytes(pPixels)
end _XWD

on TestXWDWithColours
   -- (red, green, blue and yellow)
   constant kColours = "ffff00000000 0000ffff0000 00000000ffff ffffffff0000"
   _Check "an XWD of 8 bits a pixel", _Outcome(_XWD(3, 2, 8, 4, "00000000 00000000 00000000", kColours, \
         "00010200 03020100")), "3x2 255,0,0 0,255,0 0,0,255 255,255,0 0,0,255 0,255,0"
   -- (the first of two pixels in the lower half of a byte)
   _Check "an XWD of 4 bits a pixel", _Outcome(_XWD(3, 1, 4, 4, "00000000 00000000 00000000", kColours, \
         "10320000")), "3x1 255,0,0 0,255,0 0,0,255"
end TestXWDWithColours

on TestXWDOfOneBit
   -- a bit that is set is white, whatever the colours are
   _Check "an XWD of 1 bit a pixel", _InBlackAndWhite(_Outcome(_XWD(9, 2, 1, 4, "00000000 00000000 00000000", \
         "", "a5800000 0f000000"))), "9x2wbwbbwbwwbbbbwwwwb"
end TestXWDOfOneBit

on TestXWDOf32Bits
   -- the bytes of a pixel are taken as red, green, blue and one not used
   _Check "an XWD of 32 bits a pixel", _Outcome(_XWD(2, 2, 32, 8, "000000ff 0000ff00 00ff0000", "", \
         "0a141e00 28323c00" && "ff000000 00ff00ff")), "2x2 10,20,30 40,50,60 255,0,0 0,255,0"
end TestXWDOf32Bits

on TestXWDOf16Bits
   -- 5, 6 and 5 bits: a colour's own are its highest, and the rest are 0
   _Check "an XWD of 16 bits a pixel", _Outcome(_XWD(4, 1, 16, 8, "0000f800 000007e0 0000001f", "", \
         "00f8 e007 1f00 2108")), "4x1 248,0,0 0,252,0 0,0,248 8,4,8"
end TestXWDOf16Bits

on TestXWDGivesItsImageAName
   local tImage
   TestSkipIfNot "write"
   put _Imported(_XWD(1, 1, 8, 4, "00000000 00000000 00000000", "0a0a14141e1e", "00000000")) into tImage
   _Check "the name of an XWD", the short name of tImage, "window"
   delete tImage
end TestXWDGivesItsImageAName
