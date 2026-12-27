script "CoreEngineUserSignals"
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

-- The signals USR1 and USR2 of Unix: the current card of the defaultStack gets
-- "signal" for each that comes, with 1 or 2.

global gSignals

on TestSetup
   TestSkipIfNot "shell"
   TestSkipIf "platform", "win32"
   put empty into gSignals
   create stack "Signals"
   set the script of stack "Signals" to "global gSignals" & return & \
         "on signal pWhich" & return & \
         "put pWhich & space & the short name of the target & return after gSignals" & return & \
         "end signal"
end TestSetup

on TestTeardown
   if there is a stack "Signals" then delete stack "Signals"
   if there is a stack "Other Signals" then
      remove the script of stack "Other Signals" from front
      delete stack "Other Signals"
   end if
end TestTeardown

-- Signals for this engine, which it gets one after the other
private command _Send pSignals
   local tSignal, tCommand
   repeat for each item tSignal in pSignals
      put "kill -" & tSignal && the processId & "; sleep 0.05; " after tCommand
   end repeat
   get shell(tCommand)
end _Send

-- Waits until p lines have come, two seconds at most
private command _WaitFor pCount
   local tEnd
   put the milliseconds + 2000 into tEnd
   repeat while the number of lines of gSignals < pCount and the milliseconds < tEnd
      wait 10 milliseconds with messages
   end repeat
end _WaitFor

on TestEachSignalIsOneMessage
   set the defaultStack to "Signals"
   set the name of this card of stack "Signals" to "First"
   _Send "USR1,USR2,USR2,USR1"
   _WaitFor 4
   sort lines of gSignals
   TestAssertIs "one message for each signal, to the card that is open", gSignals, \
         "1 First" & return & "1 First" & return & "2 First" & return & "2 First" & return
end TestEachSignalIsOneMessage

-- The next one goes to the stack that is the defaultStack then
on TestAHandlerDeletesTheStack
   create stack "Other Signals"
   set the script of stack "Other Signals" to "global gSignals" & return & \
         "on signal pWhich" & return & \
         "put pWhich && (there is a stack " & quote & "Signals" & quote & ") & return after gSignals" & return & \
         "if there is a stack " & quote & "Signals" & quote & " then delete stack " & quote & "Signals" & quote & return & \
         "end signal"
   insert the script of stack "Other Signals" into front
   set the defaultStack to "Signals"
   _Send "USR1,USR1,USR2"
   _WaitFor 3
   remove the script of stack "Other Signals" from front
   TestAssert "the stack is gone", there is not a stack "Signals"
   TestAssertIs "the first one was its own", line 1 of gSignals, "1 true"
   TestAssertIs "the others came too", the number of lines of gSignals, 3
end TestAHandlerDeletesTheStack
