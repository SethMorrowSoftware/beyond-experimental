script "CoreInterfaceLockScreen"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */


/*
The lockScreen: how the locks of a script are counted, and when they end by themselves.
*/

local sSeen

on TestTeardown
   repeat while the lockScreen
      unlock screen
   end repeat
   if there is a stack "Lock" then
      delete stack "Lock"
   end if
   put empty into sSeen
end TestTeardown

on TestLocksAreCounted
   TestAssertIs "at the start", the lockScreen, false
   lock screen
   TestAssertIs "locked", the lockScreen, true
   lock screen
   unlock screen
   TestAssertIs "locked twice, unlocked once", the lockScreen, true
   unlock screen
   TestAssertIs "unlocked twice", the lockScreen, false
   unlock screen
   TestAssertIs "unlocked once more", the lockScreen, false
   lock screen
   TestAssertIs "which does not count: it is locked again", the lockScreen, true
   unlock screen
   TestAssertIs "and unlocked again", the lockScreen, false

   set the lockScreen to true
   lock screen
   set the lockScreen to false
   TestAssertIs "the property counts too", the lockScreen, true
   set the lockScreen to false
   TestAssertIs "with the statements", the lockScreen, false
end TestLocksAreCounted

on TestLocksOfAStack
   -- A stack has none of its own: its lockScreen is that of all
   create invisible stack "Lock"
   TestAssertIs "at the start", the lockScreen of stack "Lock", false
   lock screen
   TestAssertIs "locked", the lockScreen of stack "Lock", true
   set the lockScreen of stack "Lock" to true
   unlock screen
   TestAssertIs "once more, by the stack's property", the lockScreen, true
   set the lockScreen of stack "Lock" to false
   TestAssertIs "unlocked by it", the lockScreen, false
   TestAssertIs "for the stack too", the lockScreen of stack "Lock", false
end TestLocksOfAStack

on _LockAndEnd
   lock screen
   lock screen
   put the lockScreen after sSeen
end _LockAndEnd

on _Look
   put "," & the lockScreen after sSeen
end _Look

on TestLocksEndWithTheirScript
   send "_LockAndEnd" to me in 0 milliseconds
   send "_Look" to me in 20 milliseconds
   wait until the number of items of sSeen is 2 or the pendingMessages is empty with messages
   TestAssertIs "in the message, and in the next one", sSeen, "true,false"
   TestAssertIs "and here", the lockScreen, false
end TestLocksEndWithTheirScript

on TestLocksAreKeptAsAStackOpens
   create invisible stack "Lock"
   close stack "Lock"
   lock screen
   lock screen
   go invisible stack "Lock"
   TestAssertIs "two locks are still there", the lockScreen, true
   unlock screen
   TestAssertIs "one is left", the lockScreen, true
   unlock screen
   TestAssertIs "none is left", the lockScreen, false
end TestLocksAreKeptAsAStackOpens

on TestLocksAndWaits
   lock screen
   lock screen
   wait 1 millisecond
   TestAssertIs "a wait keeps the locks", the lockScreen, true
   unlock screen
   TestAssertIs "both of them", the lockScreen, true
   unlock screen
   TestAssertIs "and no more", the lockScreen, false
end TestLocksAndWaits
