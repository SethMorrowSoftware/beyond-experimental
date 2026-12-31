script "TestEngineWords"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

-- OXT-Beyond: the engine's properties that begin with "oxt" and that only
-- the IDE's engine has. Each is one more word for one that begins with
-- "rev". (tests/lcs/core/engine/oxt-words has those of every engine.)

constant kStack = "OXTEngineWords"

on TestSetup
   create invisible stack kStack
   create button "one" in card 1 of stack kStack
end TestSetup

on TestTeardown
   delete stack kStack
end TestTeardown

-- (it is the object that called the handler with this in it that listens)
private command _Listen pObject
   _internal listen to pObject
end _Listen

private command _StopListening pObject
   _internal cancel listener for pObject
end _StopListening

on TestTheUnplacedGroups
   local tGroup
   set the defaultStack to kStack
   create group "placed"
   put the id of group "placed" of stack kStack into tGroup
   TestAssertIs "none is missing from the card", the oxtUnplacedGroupIDs of stack kStack, empty
   remove group "placed" from card 1 of stack kStack
   TestAssertIs "a group that is not on it", the oxtUnplacedGroupIDs of stack kStack, tGroup
   TestAssertIs "   as the old word has it", the revUnplacedGroupIDs of stack kStack, tGroup
end TestTheUnplacedGroups

on TestTheListeners
   local tBefore
   put the revPropertyListenerThrottle into tBefore
   set the oxtPropertyListenerThrottle to 123
   TestAssertIs "the time between two messages", the revPropertyListenerThrottle, 123
   set the revPropertyListenerThrottle to tBefore
   TestAssertIs "   as it was", the oxtPropertyListenerThrottle, tBefore

   _Listen the long id of button "one" of card 1 of stack kStack
   TestAssert "what a script listens to", \
         the long id of button "one" of card 1 of stack kStack is among the lines of the oxtObjectListeners
   TestAssertIs "   as the old word has it", the oxtObjectListeners, the revObjectListeners
   _StopListening the long id of button "one" of card 1 of stack kStack
end TestTheListeners

on TestTheCrashReports
   local tOld, tNew, tNothing
   put the revCrashReportSettings into tOld
   put the oxtCrashReportSettings into tNew
   TestAssert "what is asked of a crash's report", tNew is tOld
   -- (it has no key that the engine reads, so nothing is changed)
   put true into tNothing["nothing"]
   set the oxtCrashReportSettings to tNothing
   TestAssert "can be set", true
end TestTheCrashReports

-- Each old word is there still, and has a new one. The runtime behaviour is a
-- setting that nothing reads any more
on TestOxtWordsBesideTheOldOnes
   local tWord, tNames, tOld
   put the propertyNames into tNames
   put 0 into tOld
   repeat for each line tWord in tNames
      if tWord begins with "rev" and tWord is not "revRuntimeBehaviour" then
         add 1 to tOld
         TestAssert tWord && "has a new word", "oxt" & char 4 to -1 of tWord is among the lines of tNames
      else if tWord begins with "oxt" then
         TestAssert tWord && "has its old word", "rev" & char 4 to -1 of tWord is among the lines of tNames
      end if
   end repeat
   TestAssert "the words are found", tOld >= 11
end TestOxtWordsBesideTheOldOnes
