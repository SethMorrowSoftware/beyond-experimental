script "_saveStackLimited"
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

-- Run by stack-files.livecodescript in an engine of its own, which the shell
-- lets write no file longer than a few kilobytes (ulimit -f, with SIGXFSZ
-- ignored, so that a write past the limit fails as a full disk's would).
-- Stacks of many sizes, short of the limit, just past it and well past it,
-- are saved as the file $OXT_SAVE_TEST_FILE, over what was there. A line goes
-- to stdout for each: what the save said, and what the file is then. (One
-- just past it fails only when the last of it, held back till then, is
-- written as the file is closed.)

constant kStack = "SaveStackLimited"

on startup
   local tPath, tData, tSize, tResult, tSeen
   put $OXT_SAVE_TEST_FILE into tPath
   repeat with tSize = 500 to 20000 step 30
      put format("%0" & tSize & "d", 7) into tData
      put "as it was" into url ("binfile:" & tPath)
      create stack kStack
      set the cData of stack kStack to tData
      save stack kStack as tPath
      -- (taken at once, before another command can change it)
      put the result into tResult
      delete stack kStack
      if tResult is empty then
         put "saved" into tResult
         if there is a stack tPath and the cData of stack tPath is tData then
            put "opens" into tSeen
         else
            put "does not open, with" && tSize && "bytes of data" into tSeen
         end if
         if there is a stack kStack then
            delete stack kStack
         end if
      else if url ("binfile:" & tPath) is "as it was" then
         put "as it was" into tSeen
      else
         put "not as it was, with" && tSize && "bytes of data" into tSeen
      end if
      write tResult & "," && tSeen & lf to stdout
   end repeat
   quit 0
end startup
