script "oxt_window_shape_check"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

-- A stack larger than the picture of its windowShape, with another window
-- moved over it, for tools/ci/window_shape_check.py (see there). It runs as
-- the standalone engine's stack on Linux ("<engine> <this file>").
--
-- Environment variable OXT_WS_DIR: a folder. The script appends its lines
-- to log.txt there, fields separated by tabs:
--    MOVED   number
--    PIXEL   name  expected  red,green,blue
--            expected is "stack" (the stack's colour) or "clear" (not it)
--    ERROR   text
--    DONE

constant kStack = "oxt_window_shape"
constant kOver = "oxt_window_shape_over"
-- The stack is 300 by 300 and the picture 100 by 100, its right 20 clear
constant kLeft = 100
constant kTop = 100

local sDir

on startup
   put $OXT_WS_DIR into sDir
   if sDir is empty then
      write "OXT_WS_DIR is not set" & return to stdout
      quit 2
   end if
   try
      makeWindows
      moveOver
      close stack kOver
      wait 500 milliseconds with messages
      lookAtPixels
      logLine "DONE"
   catch tError
      replace return with " / " in tError
      logLine "ERROR" & tab & tError
      quit 3
   end try
   quit 0
end startup

private command logLine pLine
   open file (sDir & "/log.txt") for append
   write pLine & linefeed to file (sDir & "/log.txt")
   close file (sDir & "/log.txt")
end logLine

private command makeWindows
   local tPixels, tAlpha
   create invisible stack kStack
   set the rect of stack kStack to kLeft, kTop, kLeft + 300, kTop + 300
   set the backgroundColor of stack kStack to "0,255,0"
   set the defaultStack to kStack
   create image "shape"
   set the rect of image "shape" to 0,0,100,100
   repeat 10000 times
      put numToByte(255) & numToByte(255) & numToByte(0) & numToByte(0) after tPixels
   end repeat
   repeat 100 times
      repeat 80 times
         put numToByte(255) after tAlpha
      end repeat
      repeat 20 times
         put numToByte(0) after tAlpha
      end repeat
   end repeat
   set the imageData of image "shape" to tPixels
   set the alphaData of image "shape" to tAlpha
   hide image "shape"
   set the windowShape of stack kStack to the id of image "shape"
   show stack kStack
   wait 500 milliseconds with messages

   create invisible stack kOver
   set the rect of stack kOver to kLeft + 280, kTop + 280, kLeft + 380, kTop + 380
   set the backgroundColor of stack kOver to "0,0,255"
   show stack kOver
   wait 500 milliseconds with messages
end makeWindows

-- What the other window leaves is drawn again, a piece at a time: right of
-- the picture, below it, both, and across its edges
private command moveOver
   local tPlace, tCount
   repeat 6 times
      repeat for each line tPlace in "250,20" & return & "280,150" & return & "150,250" & return & "20,280" & return & "270,270" & return & "90,90" & return & "20,20"
         set the loc of stack kOver to kLeft + item 1 of tPlace, kTop + item 2 of tPlace
         wait 50 milliseconds with messages
         add 1 to tCount
      end repeat
   end repeat
   logLine "MOVED" & tab & tCount
end moveOver

private command lookAtPixels
   local tLine, tData, tStart, tColor
   set the defaultStack to kStack
   import snapshot from rect (kLeft, kTop, kLeft + 300, kTop + 300)
   put the imageData of last image into tData
   repeat for each line tLine in "in the picture,40,50,stack" & return & "at its corner,79,99,stack" & return & \
         "where it is clear,90,50,clear" & return & "right of it,200,50,clear" & return & \
         "below it,40,200,clear" & return & "right and below,280,280,clear"
      put (item 3 of tLine * 300 + item 2 of tLine) * 4 into tStart
      put byteToNum(byte tStart + 2 of tData), byteToNum(byte tStart + 3 of tData), byteToNum(byte tStart + 4 of tData) into tColor
      logLine "PIXEL" & tab & item 1 of tLine & tab & item 4 of tLine & tab & tColor
   end repeat
end lookAtPixels
