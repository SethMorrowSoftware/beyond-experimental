script "CoreInterfaceDestroyStack"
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

-- A stack whose destroyStack is true leaves the memory when it is closed: not at once,
-- but when no script runs any more, which is when a test is over. So another engine
-- (_destroystack.livecodescript) does these steps, and says which stacks are there after
-- each.

private function WhatIsThere pSteps
   local tStack, tFile, tReport
   put the effective filename of me into tStack
   set the itemDelimiter to slash
   put "_destroystack.livecodescript" into item -1 of tStack
   put the temporary folder & slash & "destroystack-" & random(1000000) & ".txt" into tFile
   TestRunStack "-ui", tStack, pSteps && quote & tFile & quote
   TestDiagnostic "the engine said:" && it && the result
   put URL ("file:" & tFile) into tReport
   delete file tFile
   if there is a file (tFile & ".oxtstack") then
      delete file (tFile & ".oxtstack")
   end if
   return tReport
end WhatIsThere

on TestDestroyStack
   TestSkipIfNot "shell"
   TestSkipIf "standalone"
   local tReport, tExpected, tLine, tNumber
   put WhatIsThere("close") into tReport
   put "closed, in the same handler: Gone" & return & \
         "and then: none" & return & \
         "with destroyStack false: Kept" & return & \
         "opened again: Again, mode 1" & return & \
         "and closed again: none" & return & \
         "set to false, and set to true, after closing: Late" & return & \
         "in a wait with messages: Waits" & return & \
         "and then: none" & return & \
         "with a substack that is open: Main,Sub" & return & \
         "which is closed: none" & return & \
         "only a substack is closed: Main,Sub" & return & \
         "deleted by the script: none" & return & \
         "and then: none" & return & \
         "with cantDelete true: none" & return & \
         "three of them: none" & return & \
         "a message: closeStack" & return & \
         "one that hears its messages: none" & return & \
         "in use: none, 0" & return & \
         "of a file: none" & return & \
         "deleted and opened again: File, mode 1" & return & \
         "a dialog, in the handler that opened it: Dialog" & return & \
         "and then: none" & return & \
         "its copy has true" & return & \
         "it and its copy: none" & return & \
         "end" into tExpected
   repeat for each line tLine in tExpected
      add 1 to tNumber
      TestAssertIs "destroyStack," && tLine, line tNumber of tReport, tLine
   end repeat
end TestDestroyStack

-- Reverting takes the stack out of the memory at once, and brings one from the file. The
-- engine ended with a crash after such a handler
on TestRevertClosedStack
   TestSkipIfNot "shell"
   TestSkipIf "standalone"
   local tReport
   put WhatIsThere("revert") into tReport
   TestAssertIs "a stack that is closed and reverted, in the same handler", line 1 of tReport, \
         "in the same handler: File, mode 0"
   TestAssertIs "and when it is over", line 2 of tReport, "and then: File, mode 0"
end TestRevertClosedStack
