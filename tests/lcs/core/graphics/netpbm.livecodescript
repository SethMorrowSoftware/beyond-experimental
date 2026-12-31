script "CoreGraphicsNetPBM"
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

-- NetPBM pictures (PBM, PGM and PPM, each as text, P1 to P3, or as bytes,
-- P4 to P6), which the import command, a file and the text of an image can
-- give the engine (engine/src/ibmp.cpp, OXTNetPBMImageLoader). The values
-- of a picture go from 0 to the highest value its header names, and the
-- engine makes them 0 to 255. Every assertion holds what OXT-Beyond 0.2.9
-- gave: they were written with the fix for a picture whose highest value
-- is 0 (damaged-images.livecodescript), to show that the pictures that
-- loaded before it load the same.

-- What an image makes of pData: "not taken" when it keeps no data, as for
-- any data the engine cannot read; else its size and the colour of each
-- pixel
private function _Outcome pData
   local tData, tOut, tPixel
   create image "netpbm"
   set the text of image "netpbm" to pData
   if the text of image "netpbm" is empty then
      delete image "netpbm"
      return "not taken"
   end if
   put the width of image "netpbm" & "x" & the height of image "netpbm" into tOut
   put the imageData of image "netpbm" into tData
   delete image "netpbm"
   repeat with tPixel = 0 to (the number of bytes of tData div 4) - 1
      put space & byteToNum(byte (tPixel * 4 + 2) of tData) & "," & byteToNum(byte (tPixel * 4 + 3) of tData) \
            & "," & byteToNum(byte (tPixel * 4 + 4) of tData) after tOut
   end repeat
   return tOut
end _Outcome

-- The bytes of the numbers in pNumbers, which spaces or line ends separate
private function _Bytes pNumbers
   local tNumber, tOut
   repeat for each word tNumber in pNumbers
      put numToByte(tNumber) after tOut
   end repeat
   return tOut
end _Bytes

on TestPlainPBM
   -- 1 is black in a PBM, and 0 white
   TestAssert "a PBM of text is read", _Outcome("P1" & lf & "3 2" & lf & "1 0 1" & lf & "0 0 1" & lf) is \
         "3x2 0,0,0 255,255,255 0,0,0 255,255,255 255,255,255 0,0,0"
end TestPlainPBM

on TestPlainPGM
   TestAssert "a PGM of text is read", \
         _Outcome("P2" & lf & "3 2" & lf & "255" & lf & "0 1 2" & lf & "100 254 255" & lf) \
         is "3x2 0,0,0 1,1,1 2,2,2 100,100,100 254,254,254 255,255,255"
end TestPlainPGM

on TestPlainPPM
   TestAssert "a PPM of text is read", \
         _Outcome("P3" & lf & "2 2" & lf & "255" & lf & "255 0 0  0 255 0" & lf & "0 0 255  1 20 254" & lf) \
         is "2x2 255,0,0 0,255,0 0,0,255 1,20,254"
end TestPlainPPM

on TestBinaryPBM
   -- a pixel is a bit, the first of them a byte's highest, and each row
   -- starts at a new byte
   TestAssert "a PBM of bytes is read", _Outcome("P4" & lf & "9 2" & lf & _Bytes("165 128 1 127")) is "9x2" && \
         "0,0,0 255,255,255 0,0,0 255,255,255 255,255,255 0,0,0 255,255,255 0,0,0 0,0,0" && \
         "255,255,255 255,255,255 255,255,255 255,255,255 255,255,255 255,255,255 255,255,255 0,0,0 255,255,255"
end TestBinaryPBM

on TestBinaryPGM
   TestAssert "a PGM of bytes is read", _Outcome("P5" & lf & "3 2" & lf & "255" & lf & _Bytes("0 1 2 100 254 255")) \
         is "3x2 0,0,0 1,1,1 2,2,2 100,100,100 254,254,254 255,255,255"
end TestBinaryPGM

on TestBinaryPPM
   TestAssert "a PPM of bytes is read", \
         _Outcome("P6" & lf & "2 2" & lf & "255" & lf & _Bytes("255 0 0  0 255 0  0 0 255  1 20 254")) \
         is "2x2 255,0,0 0,255,0 0,0,255 1,20,254"
end TestBinaryPPM

on TestOtherHighestValues
   -- each value times 255, divided by the highest, and rounded down
   TestAssert "a PGM of text whose highest value is 3", \
         _Outcome("P2" & lf & "2 2" & lf & "3" & lf & "0 1 2 3" & lf) is "2x2 0,0,0 85,85,85 170,170,170 255,255,255"
   TestAssert "a PPM of text whose highest value is 100", \
         _Outcome("P3" & lf & "1 2" & lf & "100" & lf & "0 50 99  100 1 25" & lf) is "1x2 0,127,252 255,2,63"
   TestAssert "a PGM of bytes whose highest value is 100", \
         _Outcome("P5" & lf & "2 2" & lf & "100" & lf & _Bytes("0 50 99 100")) is \
         "2x2 0,0,0 127,127,127 252,252,252 255,255,255"
   TestAssert "a PPM of bytes whose highest value is 254", \
         _Outcome("P6" & lf & "1 2" & lf & "254" & lf & _Bytes("0 1 127  253 254 128")) is "1x2 0,1,127 253,255,128"
end TestOtherHighestValues

on TestHighestValuesOver255
   -- a value is 16 bits then, its high byte first in a picture of bytes
   TestAssert "a PGM of text whose highest value is 256", \
         _Outcome("P2" & lf & "2 2" & lf & "256" & lf & "0 1 255 256" & lf) is \
         "2x2 0,0,0 0,0,0 254,254,254 255,255,255"
   TestAssert "a PPM of text whose highest value is 65535", \
         _Outcome("P3" & lf & "1 2" & lf & "65535" & lf & "0 256 257  32768 65534 65535" & lf) is \
         "1x2 0,0,1 127,254,255"
   TestAssert "a PGM of bytes whose highest value is 1000", \
         _Outcome("P5" & lf & "2 2" & lf & "1000" & lf & _Bytes("0 0  1 244  3 231  3 232")) is \
         "2x2 0,0,0 127,127,127 254,254,254 255,255,255"
   TestAssert "a PPM of bytes whose highest value is 65535", \
         _Outcome("P6" & lf & "1 2" & lf & "65535" & lf & _Bytes("0 0  1 0  1 1  128 0  255 254  255 255")) is \
         "1x2 0,0,1 127,254,255"
end TestHighestValuesOver255

on TestCommentsAndLineEnds
   TestAssert "comments in a header and among its values are left out", _Outcome("P2 # a PGM" & lf & "2 # wide" & lf & \
         "2 # high" & lf & "255" & lf & "0 # black" & lf & "85 170" & lf & "# white" & lf & "255" & lf) is \
         "2x2 0,0,0 85,85,85 170,170,170 255,255,255"
   TestAssert "a comment in the header of a picture of bytes is left out", \
         _Outcome("P5" & lf & "# made by hand" & lf & "2 1" & lf & "255" & lf & _Bytes("35 255")) is \
         "2x1 35,35,35 255,255,255"
   TestAssert "a picture of text can end its lines with CR and LF", \
         _Outcome("P2" & numToByte(13) & lf & "2 1" & numToByte(13) & lf & "255" & numToByte(13) & lf & "7 8" & \
         numToByte(13) & lf) is "2x1 7,7,7 8,8,8"
   TestAssert "a picture of text can end its lines with CR, and end without one", \
         _Outcome("P2" & numToByte(13) & "2 1" & numToByte(13) & "255" & numToByte(13) & "7 8") is "2x1 7,7,7 8,8,8"
   TestAssert "a picture can be all on one line", _Outcome("P3 1 1 255 7 8 9") is "1x1 7,8,9"
end TestCommentsAndLineEnds

on TestMoreThanTheReaderHoldsAtOnce
   -- the reader keeps 256 bytes of the file at a time. A comment that
   -- started at the last of them made it read one byte past them, which
   -- changed nothing in the picture: valgrind's memcheck, which runs this
   -- test again in the Linux build, reports it
   local tNumbers, tComments, tWanted, tIndex, tNumber
   put "40x3" into tWanted
   repeat with tIndex = 1 to 120
      put (tIndex * 2) && (255 - tIndex) && (tIndex * 7 mod 256) & space after tNumbers
      put space & (tIndex * 2) & "," & (255 - tIndex) & "," & (tIndex * 7 mod 256) after tWanted
   end repeat
   repeat for each word tNumber in tNumbers
      put tNumber && "# one of" && the number of words of tNumbers & lf after tComments
   end repeat
   TestAssert "a PPM of text longer than that is read", \
         _Outcome("P3" & lf & "40 3" & lf & "255" & lf & tNumbers) is tWanted
   TestAssert "a PPM of text longer than that is read, with a comment after each value", \
         _Outcome("P3" & lf & "40 3" & lf & "255" & lf & tComments) is tWanted
   TestAssert "a PPM of bytes longer than that is read", \
         _Outcome("P6" & lf & "40 3" & lf & "255" & lf & _Bytes(tNumbers)) is tWanted
end TestMoreThanTheReaderHoldsAtOnce

on TestHighestValuesThatAreNotTaken
   TestAssert "a highest value over 65535 is not taken", \
         _Outcome("P2" & lf & "1 1" & lf & "65536" & lf & "0" & lf) is "not taken"
   TestAssert "a highest value under 0 is not taken", \
         _Outcome("P2" & lf & "1 1" & lf & "-1" & lf & "0" & lf) is "not taken"
   TestAssert "a highest value that is not a number is not taken", \
         _Outcome("P2" & lf & "1 1" & lf & "x" & lf & "0" & lf) is "not taken"
   TestAssert "a header that ends before its highest value is not taken", \
         _Outcome("P2" & lf & "1 1" & lf) is "not taken"
end TestHighestValuesThatAreNotTaken

on TestValuesThatAreNotTaken
   TestAssert "a PGM of text with a value over its highest is not taken", \
         _Outcome("P2" & lf & "2 1" & lf & "100" & lf & "100 101" & lf) is "not taken"
   TestAssert "a PGM of text with a value over its highest, 0, is not taken", \
         _Outcome("P2" & lf & "2 1" & lf & "0" & lf & "0 1" & lf) is "not taken"
   TestAssert "a PGM of text with too few values is not taken", \
         _Outcome("P2" & lf & "2 1" & lf & "255" & lf & "7" & lf) is "not taken"
   TestAssert "a PGM of bytes with too few values is not taken", \
         _Outcome("P5" & lf & "2 1" & lf & "255" & lf & _Bytes("7")) is "not taken"
end TestValuesThatAreNotTaken

on TestPictureWithNoPixelsIsNotTaken
   TestAssert "a width of 0 is not taken", _Outcome("P2" & lf & "0 1" & lf & "255" & lf) is "not taken"
   TestAssert "a height of 0 is not taken", _Outcome("P2" & lf & "1 0" & lf & "255" & lf) is "not taken"
end TestPictureWithNoPixelsIsNotTaken

on TestPaintThatTheEngineExports
   -- the engine's own PPM (export as paint) reads back as it was
   local tPicture, tPaint, tWanted
   put "P6" & lf & "2 2" & lf & "255" & lf & _Bytes("255 0 0  0 255 0  0 0 255  1 20 254") into tPicture
   put _Outcome(tPicture) into tWanted
   create image "exported"
   set the text of image "exported" to tPicture
   export image "exported" to tPaint as paint
   delete image "exported"
   TestAssert "an image exports as a PPM of bytes", byte 1 to 3 of tPaint is "P6" & lf
   TestAssert "the PPM an image exports is read back the same", _Outcome(tPaint) is tWanted
end TestPaintThatTheEngineExports
