script "CoreGraphicsJPEGColour"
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

-- JPEGs with an embedded colour profile (lcs-input-files/colour, made by
-- make-jpegs.py there): four flat patches each, the same in every file,
-- only the profile differing. The forum's report of 2026-11-30 (Skids,
-- p=27113): on a Mac a JPEG with a ROMM RGB profile, as sips writes, had a
-- colour cast, because the colour transform read the engine's RGBA pixels
-- as BGRA (engine/src/mac-color.mm, engine/src/lnxcolor.cpp).
--
-- These tests run with -ui, where the engine does no colour management,
-- so they hold what must be true with or without it: every file decodes,
-- and an sRGB-tagged JPEG shows exactly as the same JPEG with no profile.
-- The colours a profile gives are checked with the UI on a Mac and on
-- Linux by tools/ci/jpeg_colour_check.py, in the build workflows.

-- the values make-jpegs.py writes, as the decoder reads them back
constant kWritten = "151,100,81 101,130,86 94,105,150 128,128,128"

private function _Patches pFile
   local tData, tWidth, tPatch, tAt, tRed, tGreen, tBlue, tResult
   create image pFile
   set the text of it to url ("binfile:" & TestGetInputFile("colour/" & pFile))
   put the imageData of image pFile into tData
   put the width of image pFile into tWidth
   repeat with tPatch = 1 to 4
      put ((8 * tWidth) + (16 * (tPatch - 1) + 8)) * 4 into tAt
      put byteToNum(byte (tAt + 2) of tData) into tRed
      put byteToNum(byte (tAt + 3) of tData) into tGreen
      put byteToNum(byte (tAt + 4) of tData) into tBlue
      put tRed & "," & tGreen & "," & tBlue & space after tResult
   end repeat
   delete image pFile
   return word 1 to -1 of tResult
end _Patches

private function _Near pA, pB, pTolerance
   local tWord, tItem, tA, tB
   if the number of words of pA is not the number of words of pB then return false
   repeat with tWord = 1 to the number of words of pA
      repeat with tItem = 1 to 3
         -- (item of word is no chunk order the engine takes)
         put word tWord of pA into tA
         put item tItem of tA into tA
         put word tWord of pB into tB
         put item tItem of tB into tB
         if abs(tA - tB) > pTolerance then
            return false
         end if
      end repeat
   end repeat
   return true
end _Near

on TestJPEGsWithProfilesDecode
   local tFile
   repeat for each item tFile in "romm-v4.jpg,p3.jpg,srgb.jpg,untagged.jpg"
      create image tFile
      set the text of it to url ("binfile:" & TestGetInputFile("colour/" & tFile))
      TestAssert tFile && "decodes at its size", the width of image tFile is 64 and the height of image tFile is 16
      delete image tFile
   end repeat
end TestJPEGsWithProfilesDecode

on TestUntaggedJPEGShowsTheValuesWritten
   local tPatches
   put _Patches("untagged.jpg") into tPatches
   TestDiagnostic "untagged.jpg:" && tPatches
   TestAssert "a JPEG with no profile shows the values written", _Near(tPatches, kWritten, 1)
end TestUntaggedJPEGShowsTheValuesWritten

on TestSRGBJPEGLooksLikeUntagged
   local tSRGB, tPlain
   put _Patches("srgb.jpg") into tSRGB
   put _Patches("untagged.jpg") into tPlain
   TestDiagnostic "srgb.jpg:" && tSRGB
   TestAssert "an sRGB JPEG shows as the same JPEG with no profile", _Near(tSRGB, tPlain, 1)
end TestSRGBJPEGLooksLikeUntagged
