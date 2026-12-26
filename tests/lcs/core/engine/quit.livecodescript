script "CoreEngineQuit"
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


/*
What becomes of the handlers that run, and of those that wait, when one says
quit; and the engine's exit status. Each test starts engines of its own, on
_quit.livecodescript, which says where it is. The messages that stacks get as
an engine ends are in lifecycle.livecodescript.
*/

on TestSetup
   TestSkipIfNot "shell"
   if the environment is "server" then
      throw "SKIP test runs a stack with -ui, which the server engine does not"
   end if
   set the hideConsoleWindows to true
end TestSetup

-- Runs _quit.livecodescript in an engine of its own, to do pScenario with
-- pArgument. Returns an array: the exit "status", what it said ("said", on one
-- line), what is on its stderr ("errors") and the "seconds" that it took. It
-- has windows if pWindows is true
private function _Run pScenario, pArgument, pWindows
   local tEngine, tStack, tOptions, tErrorFile, tStart, tRan
   set the itemDelimiter to slash
   put the effective filename of me into tStack
   put "_quit.livecodescript" into item -1 of tStack
   set the itemDelimiter to ":"
   -- The address is <host>:<engine path>
   put item 2 to -1 of the address into tEngine
   if pWindows is not true then put "-ui" into tOptions
   put the tempName into tErrorFile
   put the milliseconds into tStart
   put shell(quote & tEngine & quote && tOptions && quote & tStack & quote && \
         quote & pScenario & quote && quote & pArgument & quote && \
         "2>" & quote & tErrorFile & quote) into tRan["said"]
   put the result into tRan["status"]
   if tRan["status"] is empty then put 0 into tRan["status"]
   put (the milliseconds - tStart) / 1000 into tRan["seconds"]
   put url ("file:" & tErrorFile) into tRan["errors"]
   delete file tErrorFile
   put word 1 to -1 of tRan["said"] into tRan["said"]
   replace numToChar(13) with empty in tRan["said"]
   replace return with ", " in tRan["said"]
   TestDiagnostic pScenario && pArgument & ": status" && tRan["status"] & "," && \
         tRan["seconds"] && "s, said:" && tRan["said"] & ", errors:" && tRan["errors"]
   return tRan
end _Run

on TestQuitFromInside
   local tHow, tRan
   -- Every handler that runs ends where it is: nothing more is said, but for
   -- what a finally says
   repeat for each item tHow in "call,function,send,dispatch,do,repeat"
      put _Run(tHow) into tRan
      TestAssertIs tHow & ": nothing after it runs", tRan["said"], "before"
      TestAssertIs tHow & ": the status", tRan["status"], 4
   end repeat
   put _Run("try") into tRan
   TestAssertIs "try: it is no error, and finally runs", tRan["said"], "before, finally"
   TestAssertIs "try: the status", tRan["status"], 4
end TestQuitFromInside

on TestQuitWhileAHandlerWaits
   local tHow, tRan
   -- (Each would wait for a minute)
   repeat for each item tHow in "wait,wait until,wait for messages,wait twice"
      put _Run(tHow) into tRan
      TestAssertIs tHow & ": what waits does not go on", tRan["said"], "before"
      TestAssertIs tHow & ": the status", tRan["status"], 4
      TestAssert tHow & ": it ends at once", tRan["seconds"] < 30
      -- (It is the error of a wait that is stopped)
      TestAssert tHow & ": stderr says that it was stopped", tRan["errors"] contains "Script execution error at line"
   end repeat
   -- A script that catches the error goes on, although the engine ends after it
   put _Run("wait in try") into tRan
   TestAssertIs "wait in try: it goes on", tRan["said"], "before, an error, finally, after it"
   TestAssertIs "wait in try: the status", tRan["status"], 4
end TestQuitWhileAHandlerWaits

on TestQuitWithADialogOpen
   local tRan
   TestSkipIfNot "ui"
   -- The dialog closes, and the handler that opened it goes on to its end
   put _Run("modal", empty, true) into tRan
   TestAssertIs "modal: the handler goes on", tRan["said"], "before, after the dialog, after it"
   TestAssertIs "modal: the status", tRan["status"], 4
   TestAssert "modal: it ends at once", tRan["seconds"] < 30
   put _Run("popup", empty, true) into tRan
   TestAssertIs "popup: the status", tRan["status"], 4
   TestAssert "popup: it ends at once", tRan["seconds"] < 30
end TestQuitWithADialogOpen

on TestExitStatus
   local tStatus, tRan
   repeat for each item tStatus in "0,1,42,127"
      put _Run("status", tStatus) into tRan
      TestAssertIs "quit" && tStatus, tRan["status"], tStatus
   end repeat
   put _Run("no status") into tRan
   TestAssertIs "quit", tRan["status"], 0

   -- An error, and no quit
   put _Run("not a number") into tRan
   TestAssertIs "quit with a text", tRan["said"], "before, an error, went on"
   TestAssertIs "quit with a text: the status is that of the next quit", tRan["status"], 6
end TestExitStatus

-- Of the statuses that a system has no room for, it keeps the last eight bits
on TestExitStatusOfUnix
   local tRan
   TestSkipIf "platform", "Win32"
   put _Run("status", 256 + 7) into tRan
   TestAssertIs "quit 263", tRan["status"], 7
   put _Run("status", -1) into tRan
   TestAssertIs "quit -1", tRan["status"], 255
end TestExitStatusOfUnix
