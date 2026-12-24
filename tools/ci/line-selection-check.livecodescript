script "oxt_line_selection_check"
-- Copyright (C) 2026 OXT-Beyond contributors.
--
-- This file is part of OXT-Beyond.
--
-- OXT-Beyond is free software; you can redistribute it and/or modify it under
-- the terms of the GNU General Public License v3 as published by the Free
-- Software Foundation.
--
-- OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
-- WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
-- FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
-- details.
--
-- You should have received a copy of the GNU General Public License
-- along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

-- The stack of tools/ci/line_selection_check.py: one field of 26 lines,
-- whose selection that script makes with the system's mouse and keyboard. F5
-- puts a known text on the clipboard, copies the selection, and writes what
-- the selection and the clipboard then are; F9 quits.
--
-- Environment: OXT_LINE_SELECTION_LOG (the file the lines go to). The window
-- is at 100,100 on the screen, the field fills it, and every line is 20
-- pixels high (the READY line gives where the first one starts).

on startup
   local tText
   insert the script of me into back
   create stack "LineSelection"
   set the rect of stack "LineSelection" to 100,100,500,720
   set the defaultStack to "LineSelection"
   create field "Lines"
   set the rect of field "Lines" to 0,0,400,620
   set the dontWrap of field "Lines" to true
   set the fixedLineHeight of field "Lines" to true
   set the textSize of field "Lines" to 12
   set the textHeight of field "Lines" to 20
   repeat with tLine = 1 to 26
      put "this is line" && tLine & return after tText
   end repeat
   delete the last char of tText
   put tText into field "Lines"
   go stack "LineSelection"
   focus on field "Lines"
   logLine "READY" && item 2 of the formattedRect of line 1 of field "Lines"
end startup

on functionKey pKey
   local tChunk, tSelected
   if pKey is 5 then
      put the selectedChunk into tChunk
      if tChunk is not empty then
         put char (word 2 of tChunk) to (word 4 of tChunk) of field "Lines" into tSelected
         if word 4 of tChunk < word 2 of tChunk then put empty into tSelected
      end if
      set the clipboardData["text"] to "(as before)"
      copy
      logLine "COPY" && urlEncode(tSelected) && urlEncode(the clipboardData["text"])
   else if pKey is 9 then
      quit
   else
      pass functionKey
   end if
end functionKey

on logLine pLine
   open file $OXT_LINE_SELECTION_LOG for append
   write pLine & linefeed to file $OXT_LINE_SELECTION_LOG
   close file $OXT_LINE_SELECTION_LOG
end logLine
