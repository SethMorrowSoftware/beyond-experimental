script "CoreEngineLockMessages"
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

-- What the lockMessages keeps back, what it does not, and how long it stays on

-- What was told since the last time
local sTold

on Told pMessage
   put pMessage & space after sTold
end Told

private function _Handler pType, pMessage, pMore
   return pType && pMessage && "pWhat, pMore" & return & \
         "send" && quote & "Told" && pMessage & quote && "to" && the long id of me & return & pMore & return & \
         "pass" && pMessage & return & "end" && pMessage & return
end _Handler

private command _Make
   local tScript, tMessage
   _Unmake
   create stack "Lock Messages"
   set the defaultStack to "Lock Messages"
   set the name of card 1 to "one"
   create card "two"
   go card "one"
   repeat for each item tMessage in "openCard,closeCard,openStack,closeStack,preOpenStack,newButton,newCard,deleteButton,deleteCard,nameChanged,selectedObjectChanged,rawKeyDown,mouseUp,moveStopped,getURL,putURL,deleteURL,resizeStack,moveControl,backgroundColorChanged"
      put _Handler("on", tMessage) after tScript
   end repeat
   put _Handler("setProp", "uColor") & _Handler("getProp", "uColor") after tScript
   set the script of stack "Lock Messages" to tScript
   put empty into sTold
end _Make

private command _Unmake
   if there is a stack "Lock Messages" then
      lock messages
      delete stack "Lock Messages"
      unlock messages
   end if
end _Unmake

private command _Check pDescription, pExpected
   TestAssertIs pDescription, word 1 to -1 of sTold, pExpected
   put empty into sTold
end _Check

-- Until something is told: a phone that is busy takes its time for a move
private command _WaitForIt
   local tEnd
   put the milliseconds + 5000 into tEnd
   repeat until sTold is not empty or the milliseconds > tEnd
      wait 20 milliseconds with messages
   end repeat
   wait 50 milliseconds with messages
end _WaitForIt

on TestTeardown
   unlock messages
   _Unmake
end TestTeardown

------------------------------------------------------------------------------

on TestTheStatementsAndTheProperty
   TestAssertIs "messages are not locked", the lockMessages, false
   lock messages
   TestAssertIs "lock messages", the lockMessages, true
   lock messages
   unlock messages
   TestAssertIs "they are not counted", the lockMessages, false
   set the lockMessages to true
   TestAssertIs "the lockMessages", the lockMessages, true
   set the lockMessages to false
   TestAssertIs "   and off", the lockMessages, false
end TestTheStatementsAndTheProperty

private command _DoThings
   local tColor
   set the uColor of button "b" of card "two" to "red"
   put the uColor of button "b" of card "two" into tColor
   go card "two"
   create button "new"
   set the name of button "new" to "newer"
   delete button "newer"
   create card "three"
   delete card "three"
   go card "one"
   close stack "Lock Messages"
   go stack "Lock Messages"
end _DoThings

on TestWhatIsKeptBack
   _Make
   create button "b" in card "two"
   put empty into sTold
   _DoThings
   _Check "without the lock", \
         "uColor uColor closeCard openCard newButton nameChanged nameChanged deleteButton closeCard openCard newCard nameChanged closeCard deleteCard openCard closeCard closeStack preOpenStack openStack openCard"
   lock messages
   _DoThings
   _Check "with the lock", empty
   TestAssertIs "   and the property is set", the uColor of button "b" of card "two", "red"
   unlock messages
end TestWhatIsKeptBack

-- What a script sends is handled, and with the lock off in the handler. Afterwards the
-- lock is as it was, whatever the handler does with it
on TestWhatAScriptSends
   local tScript, tLock, tFirst, tCall
   _Make
   put "on tell pLock" & return & "_send the lockMessages" & return & \
         "if pLock is not empty then set the lockMessages to pLock" & return & "end tell" & return & \
         "function tellMe pLock" & return & "tell pLock" & return & "return 1" & return & "end tellMe" & return & \
         "command _send pWhat" & return & "send" && quote & "Told" && quote && "& pWhat to" && the long id of me & return & "end _send" into tScript
   set the script of stack "Lock Messages" to tScript
   repeat for each item tLock in "empty,true,false"
      repeat for each item tFirst in "true,false"
         set the lockMessages to tFirst
         do "dispatch" && quote & "tell" & quote && "to stack" && quote & "Lock Messages" & quote && "with" && tLock
         _CheckTheLock "dispatch", tFirst, tLock
         do "dispatch function" && quote & "tellMe" & quote && "to stack" && quote & "Lock Messages" & quote && "with" && tLock
         _CheckTheLock "dispatch function", tFirst, tLock
         put "tell" && tLock into tCall
         if tLock is "empty" then
            put "tell" into tCall
         end if
         send tCall to stack "Lock Messages"
         _CheckTheLock "send", tFirst, tLock
         do "call" && quote & tCall & quote && "of stack" && quote & "Lock Messages" & quote
         _CheckTheLock "call", tFirst, tLock
         send "get 1" & return & tCall to stack "Lock Messages"
         _CheckTheLock "send of statements", tFirst, tLock
      end repeat
   end repeat
   unlock messages
end TestWhatAScriptSends

private command _CheckTheLock pStatement, pFirst, pLock
   TestAssertIs "with the lockMessages" && pFirst && "after" && pStatement && "that sets it to" && pLock, the lockMessages, pFirst
   _Check "   it is off in the handler", "false"
end _CheckTheLock

-- A handler that is called has the lock as it is
private command _Locks pLock
   put the lockMessages & space after sTold
   set the lockMessages to pLock
end _Locks

on TestWhatAScriptCalls
   lock messages
   _Locks true
   TestAssertIs "a handler that is called", the lockMessages, true
   _Locks false
   TestAssertIs "a handler that is called ends the lock", the lockMessages, false
   _Locks true
   TestAssertIs "a handler that is called locks them", the lockMessages, true
   unlock messages
   _Check "   what each has seen", "true true false"
end TestWhatAScriptCalls

-- The handlers for a URL are asked with the lock on too
on TestURLs
   local tScript
   _Make
   put _Handler("on", "getURL", "put the lockMessages into sSeen[1]") into tScript
   put _Handler("on", "putURL") & _Handler("on", "deleteURL") after tScript
   replace "pass getURL" with "return 1" in tScript
   replace "pass putURL" with "return 1" in tScript
   replace "pass deleteURL" with "return 1" in tScript
   put "local sSeen" & return & tScript & "on tryThem" & return & "lock messages" & return & \
         "get URL" && quote & "test:one" & quote & return & "put 1 into URL" && quote & "test:one" & quote & return & \
         "delete URL" && quote & "test:one" & quote & return & \
         "send" && quote & "Told" && quote && "& sSeen[1] && the lockMessages to" && the long id of me & return & "end tryThem" into tScript
   set the script of stack "Lock Messages" to tScript
   send "tryThem" to stack "Lock Messages"
   _Check "getURL, putURL and deleteURL", "getURL putURL deleteURL false true"
end TestURLs

-- What comes while a script waits is sent. So is moveStopped, when messages are locked as
-- the move ends
on TestWhatComesInAWait
   _Make
   lock messages
   send "Told later" to me in 0 milliseconds
   wait 0 milliseconds with messages
   _Check "what is sent in some time", "later"
   TestAssertIs "   and the lock is still on", the lockMessages, true
   lock messages
   create button "b"
   move button "b" to 200,200 in 20 milliseconds without waiting
   _WaitForIt
   _Check "a move that ends with the lock on", "moveStopped"
   TestAssertIs "   and the lock is still on", the lockMessages, true
   unlock messages
   move button "b" to 100,200 in 20 milliseconds without waiting
   _WaitForIt
   _Check "a move that ends without it", "moveStopped"
end TestWhatComesInAWait

-- A stack that opens as a dialog or a palette hears of it, and the lock is on again when it
-- is open
on TestAStackThatOpensAsADialog
   local tMode
   _Make
   lock messages
   close stack "Lock Messages"
   repeat for each item tMode in "topLevel,modeless,palette"
      do tMode && "stack" && quote & "Lock Messages" & quote
      if tMode is "topLevel" then
         _Check "the stack opens as" && tMode, empty
      else
         _Check "the stack opens as" && tMode, "preOpenStack openStack openCard"
      end if
      TestAssertIs "   and the lock is on", the lockMessages, true
      close stack "Lock Messages"
      _Check "   the stack closes", empty
   end repeat
   unlock messages
end TestAStackThatOpensAsADialog

on TestAPropertyThatTheEngineKeeps
   _Make
   set the script of stack "Lock Messages" to _Handler("setProp", "hyperTalkCompatible") & _Handler("getProp", "hyperTalkCompatible")
   set the hyperTalkCompatible of stack "Lock Messages" to true
   get the hyperTalkCompatible of stack "Lock Messages"
   _Check "the hyperTalkCompatible of a stack", empty
   TestAssertIs "   which leaves the lock off", the lockMessages, false
end TestAPropertyThatTheEngineKeeps
