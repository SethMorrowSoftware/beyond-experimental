script "CoreGraphicsBMP"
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

-- BMP pictures, which the import command, a file and the text of an image
-- can give the engine (engine/src/ibmp.cpp, OXTBitmapImageLoader): of 1, 4
-- and 8 bits a pixel, with a table of colours, and of 16, 24 and 32, with
-- the colours in the pixels; run length encoded, or with the header saying
-- which bits are which colour's; from the bottom row up, or from the top
-- down. Every assertion holds what OXT-Beyond 0.2.9 gave: they were written
-- with the fixes for damaged ones (damaged-images.livecodescript), to show
-- that the pictures that loaded before them load the same.

-- The bytes given in hexadecimal in pHex, which can have spaces
private function _Bytes pHex
   replace space with empty in pHex
   return binaryEncode("H*", pHex)
end _Bytes

-- A number as pCount bytes, the lowest first, as a BMP has its numbers
private function _Number pNumber, pCount
   local tOut
   repeat pCount times
      put numToByte(pNumber mod 256) after tOut
      put pNumber div 256 into pNumber
   end repeat
   return tOut
end _Number

-- A BMP. pColours is the table of its colours and pPixels its rows, both in
-- hexadecimal; pMore is what its header has after the usual 40 bytes
private function _BMP pWidth, pHeight, pBits, pCompression, pColours, pPixels, pMore
   local tHeader, tColours, tPixels, tMore, tOffset
   put _Bytes(pColours) into tColours
   put _Bytes(pPixels) into tPixels
   put _Bytes(pMore) into tMore
   if pHeight < 0 then
      -- (rows from the top down)
      add 4294967296 to pHeight
   end if
   put _Number(40 + the number of bytes of tMore, 4) & _Number(pWidth, 4) & _Number(pHeight, 4) & \
         _Number(1, 2) & _Number(pBits, 2) & _Number(pCompression, 4) & _Number(the number of bytes of tPixels, 4) & \
         _Number(2835, 4) & _Number(2835, 4) & _Number(the number of bytes of tColours div 4, 4) & _Number(0, 4) & \
         tMore into tHeader
   put 14 + the number of bytes of tHeader + the number of bytes of tColours into tOffset
   return "BM" & _Number(tOffset + the number of bytes of tPixels, 4) & _Number(0, 4) & _Number(tOffset, 4) & \
         tHeader & tColours & tPixels
end _BMP

-- What an image makes of pData: "not taken" when it keeps no data, as for
-- any data the engine cannot read; else its size, the colour of each pixel
-- and, when any is not opaque, how opaque each is
private function _Outcome pData
   local tData, tAlpha, tOut, tPixel, tOpaque
   create image "bmp"
   set the text of image "bmp" to pData
   if the text of image "bmp" is empty then
      delete image "bmp"
      return "not taken"
   end if
   put the width of image "bmp" & "x" & the height of image "bmp" into tOut
   put the imageData of image "bmp" into tData
   put the alphaData of image "bmp" into tAlpha
   delete image "bmp"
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

-- (A colour is blue, green and red in a BMP, and each row is a multiple of 4
-- bytes)

on TestBMPOf24Bits
   _Check "a BMP of 24 bits a pixel", _Outcome(_BMP(3, 2, 24, 0, "", \
         "0a141e 28323c 46505a 000000" && "0000ff 00ff00 ff0000 000000")), \
         "3x2 255,0,0 0,255,0 0,0,255 30,20,10 60,50,40 90,80,70"
   _Check "one with no bytes at the end of its rows", _Outcome(_BMP(4, 1, 24, 0, "", \
         "010203 040506 070809 0a0b0c")), "4x1 3,2,1 6,5,4 9,8,7 12,11,10"
   _Check "one with its rows from the top down", _Outcome(_BMP(1, -2, 24, 0, "", \
         "0000ff 00" && "ff0000 00")), "1x2 255,0,0 0,0,255"
end TestBMPOf24Bits

on TestBMPOf32Bits
   -- the fourth byte of a pixel is not used: 0 is no less opaque
   _Check "a BMP of 32 bits a pixel", _Outcome(_BMP(2, 2, 32, 0, "", \
         "0a141e00 28323cff" && "0000ff80 00ff0001")), "2x2 255,0,0 0,255,0 30,20,10 60,50,40"
end TestBMPOf32Bits

on TestBMPOf16Bits
   -- 5 bits a colour, red the highest, and the highest of the 16 not used
   _Check "a BMP of 16 bits a pixel", _Outcome(_BMP(5, 1, 16, 0, "", \
         "007c e003 1f00 ff7f 4208" && "0000")), "5x1 255,0,0 0,255,0 0,0,255 255,255,255 16,16,16"
end TestBMPOf16Bits

on TestBMPOfBitFields
   -- the header has a mask for each colour: 5, 6 and 5 bits, then 8 bits in
   -- another order
   _Check "a BMP of 16 bits, 6 of them green", _Outcome(_BMP(4, 1, 16, 3, "", \
         "00f8 e007 1f00 2108", "00f80000 e0070000 1f000000")), "4x1 255,0,0 0,255,0 0,0,255 8,4,8"
   _Check "a BMP of 32 bits with red in its first byte", _Outcome(_BMP(3, 1, 32, 3, "", \
         "ff000000 00ff0000 01020300", "ff000000 00ff0000 0000ff00")), "3x1 255,0,0 0,255,0 1,2,3"
   _Check "a BMP with a mask for how opaque a pixel is", _Outcome(_BMP(3, 1, 32, 3, "", \
         "0000ffff 00ff0080 ff000000", "0000ff00 00ff0000 ff000000 000000ff")), \
         "3x1 255,0,0 0,255,0 0,0,255 alpha 255 128 0"
end TestBMPOfBitFields

on TestBMPWithColours
   -- (red, green, blue and yellow)
   constant kColours = "0000ff00 00ff0000 ff000000 00ffff00"
   _Check "a BMP of 1 bit a pixel", _Outcome(_BMP(9, 2, 1, 0, char 1 to 17 of kColours, \
         "ff800000 aa000000")), "9x2 0,255,0 255,0,0 0,255,0 255,0,0 0,255,0 255,0,0 0,255,0 255,0,0 255,0,0" && \
         "0,255,0 0,255,0 0,255,0 0,255,0 0,255,0 0,255,0 0,255,0 0,255,0 0,255,0"
   _Check "a BMP of 4 bits a pixel", _Outcome(_BMP(5, 1, 4, 0, kColours, "01232000")), \
         "5x1 255,0,0 0,255,0 0,0,255 255,255,0 0,0,255"
   _Check "a BMP of 8 bits a pixel", _Outcome(_BMP(3, 2, 8, 0, kColours, "03020100 00010200")), \
         "3x2 255,0,0 0,255,0 0,0,255 255,255,0 0,0,255 0,255,0"
end TestBMPWithColours

on TestBMPOfRuns
   -- run length encoded, 8 bits a pixel: a run of 3, pixels as they are (3,
   -- and a byte for a multiple of 2), and the ends of lines and picture
   constant kColours = "0000ff00 00ff0000 ff000000 00ffff00"
   _Check "a BMP of 8 bits, run length encoded", _Outcome(_BMP(4, 2, 8, 1, kColours, \
         "0301 0102 0000" && "0003 00010300 0101 0001")), \
         "4x2 255,0,0 0,255,0 255,255,0 0,255,0 0,255,0 0,255,0 0,255,0 0,0,255"
   -- 4 bits a pixel: a run has two colours in turn
   _Check "a BMP of 4 bits, run length encoded", _Outcome(_BMP(6, 2, 4, 2, kColours, \
         "0501 0120 0000" && "0004 0123 0212 0001")), \
         "6x2 255,0,0 0,255,0 0,0,255 255,255,0 0,255,0 0,0,255" && \
         "255,0,0 0,255,0 255,0,0 0,255,0 255,0,0 0,0,255"
end TestBMPOfRuns

on TestBMPWithARunMissing
   -- a delta goes 2 pixels right and a row up; the pixels it passes are not
   -- set
   constant kColours = "0000ff00 00ff0000 ff000000 00ffff00"
   _Check "a BMP with a delta", _Outcome(_BMP(4, 2, 8, 1, kColours, "0101 0002 0201 0102 0001")), \
         "4x2 0,0,0 0,0,0 0,0,0 0,0,255 0,255,0 0,0,0 0,0,0 0,0,0 alpha 0 0 0 255 255 0 0 0"
end TestBMPWithARunMissing

on TestBMPOfOS2
   -- OS/2's header is 12 bytes, and its colours are 3
   local tData
   put "BM" & _Number(26 + 6 + 8, 4) & _Number(0, 4) & _Number(26 + 6, 4) & _Number(12, 4) & _Number(3, 2) & \
         _Number(2, 2) & _Number(1, 2) & _Number(1, 2) & _Bytes("0000ff ff0000" && "40000000 a0000000") into tData
   _Check "an OS/2 BMP of 1 bit a pixel", _Outcome(tData), \
         "3x2 0,0,255 255,0,0 0,0,255 255,0,0 0,0,255 255,0,0"
end TestBMPOfOS2
