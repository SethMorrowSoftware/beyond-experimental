script "_writeFileLimited"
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

-- Run by file-reading.livecodescript in an engine of its own, which the shell
-- lets write no file longer than a few kilobytes (ulimit -f, with SIGXFSZ
-- ignored, so that a write past the limit fails as a full disk's would).
-- Files of many sizes, short of the limit, just past it and well past it, are
-- written as $OXT_WRITE_TEST_FILE, by each way there is to. A line goes to
-- stdout for each: the way, what it said, and whether the file is whole. (What
-- is held back till the file is closed fails only then.)

private function __Write pWay, pPath, pData
   local tResult
   if pWay is not "open file" then
      put pData into url (pWay & ":" & pPath)
      -- (taken at once, before another command can change it)
      return the result
   end if
   open file pPath for binary write
   write pData to file pPath
   put the result into tResult
   close file pPath
   if tResult is empty then
      put the result into tResult
   end if
   return tResult
end __Write

on startup
   local tPath, tData, tSize, tResult, tSeen
   put $OXT_WRITE_TEST_FILE into tPath
   repeat for each item tWay in "binfile,file,open file"
      repeat with tSize = 1000 to 20000 step 500
         put format("%0" & tSize & "d", 7) into tData
         put __Write(tWay, tPath, tData) into tResult
         if tResult is empty then
            put "written" into tResult
         end if
         if url ("binfile:" & tPath) is tData then
            put "whole" into tSeen
         else
            put "cut short" into tSeen
         end if
         write tWay & "," & tResult & "," & tSeen & lf to stdout
      end repeat
   end repeat
   quit 0
end startup
