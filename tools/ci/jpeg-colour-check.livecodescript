script "oxt_jpeg_colour_check"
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

-- JPEGs with an embedded colour profile, as an image shows them, for
-- tools/ci/jpeg_colour_check.py (see there). The forum's report of
-- 2026-11-30 (Skids, p=27113): on a Mac a JPEG that sips made from a DNG
-- (a ROMM / ProPhoto profile) showed a colour cast. The colour transform
-- read the engine's RGBA pixels as BGRA (engine/src/mac-color.mm; the
-- same on Linux, engine/src/lnxcolor.cpp).
--
-- It runs as the development engine's home stack (copied to
-- <folder>/Startup.rev with REV_TOOLS_PATH set to <folder>), with the UI:
-- with -ui the engine has no colour management at all.
--
-- Environment variables: OXT_JC_DIR, a folder, where the script writes
-- log.txt; OXT_JC_INPUT, the folder of the JPEGs
-- (tests/lcs-input-files/colour). Lines, fields separated by tabs:
--    INFO    name  value
--    PIXEL   file  patch  red,green,blue  width,height
--            the middle pixel of each 16 x 16 patch, as the imageData has it
--    ERROR   where  text
--    DONE
-- Exit code 0 when it ran to its end, 2 when a variable is not set, 3 on
-- a script error.

constant kStack = "oxt_jpeg_colour"
constant kFiles = "romm-v4.jpg,p3.jpg,srgb.jpg,untagged.jpg"
constant kPatches = 4

local sDir
local sInput

on startup
   put $OXT_JC_DIR into sDir
   put $OXT_JC_INPUT into sInput
   replace "\" with "/" in sDir
   replace "\" with "/" in sInput
   if the last char of sDir is "/" then delete the last char of sDir
   if the last char of sInput is "/" then delete the last char of sInput
   if sDir is empty or sInput is empty then
      write "OXT_JC_DIR or OXT_JC_INPUT is not set" & return to stdout
      quit 2
   end if
   try
      runColourCheck
      logLine "DONE"
   catch tError
      logLine "ERROR" & tab & "script" & tab & oneLine(tError)
      quit 3
   end try
   quit 0
end startup

on errorDialog pError
   logLine "ERROR" & tab & "errorDialog" & tab & oneLine(pError)
   quit 3
end errorDialog

command runColourCheck
   local tFile, tData, tWidth, tPatch, tAt, tRGB, tRed, tGreen, tBlue
   logLine "INFO" & tab & "version" & tab & the version && "build" && the buildNumber
   logLine "INFO" & tab & "platform" & tab & the platform && the systemVersion && the processor
   create invisible stack kStack
   set the defaultStack to kStack
   repeat for each item tFile in kFiles
      if there is not a file (sInput & "/" & tFile) then
         logLine "ERROR" & tab & tFile & tab & "no such file in" && sInput
         next repeat
      end if
      create image tFile
      set the text of image tFile to url ("binfile:" & sInput & "/" & tFile)
      put the imageData of image tFile into tData
      put the width of image tFile into tWidth
      if tWidth is not 64 or the height of image tFile is not 16 then
         logLine "ERROR" & tab & tFile & tab & "decoded as" && tWidth & "x" & the height of image tFile
         next repeat
      end if
      repeat with tPatch = 1 to kPatches
         -- the middle of patch tPatch: x = 16 * (tPatch - 1) + 8, y = 8;
         -- four bytes a pixel, the first not a colour
         put ((8 * tWidth) + (16 * (tPatch - 1) + 8)) * 4 into tAt
         put byteToNum(byte (tAt + 2) of tData) into tRed
         put byteToNum(byte (tAt + 3) of tData) into tGreen
         put byteToNum(byte (tAt + 4) of tData) into tBlue
         put tRed & "," & tGreen & "," & tBlue into tRGB
         logLine "PIXEL" & tab & tFile & tab & tPatch & tab & tRGB & tab & tWidth & "," & the height of image tFile
      end repeat
   end repeat
   delete stack kStack
end runColourCheck

private command logLine pText
   put pText & return after url ("binfile:" & sDir & "/log.txt")
end logLine

private function oneLine pText
   replace return with " / " in pText
   return pText
end oneLine
