script "CoreInterfaceGroup"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

/*
Copyright (C) 2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

on TestGroupSelection
   create stack "Test"
   set the defaultStack to "Test"

   select empty
   get "ThisIsNotEmpty"
   group
   TestAssert "Group empty selection sets it to empty", it is empty

   create button "A"
   create button "B"
   select button "A" and button "B"
   set the name of the templateGroup to "NewGroup"
   get "ThisIsNotEmpty"
   group
   TestAssert "Group selection sets it to new group", the short name of it is "NewGroup"

   delete stack "Test"
end TestGroupSelection

private command __ErrorOfCopy pFrom, pTo
   local tError
   try
      do "copy" && pFrom && "to" && pTo
   catch tError
   end try
   return tError
end __ErrorOfCopy

-- A group can hold a copy of anything but of what it is in. (It crashed)
on TestCopyGroupIntoItself
   create stack "Test"
   set the defaultStack to "Test"

   create group "outer"
   create group "inner" in group "outer"
   create button "b" in group "inner"

   __ErrorOfCopy "group outer", "group outer"
   TestAssert "to itself", TestErrorMatches(the result, "EE_CLIPBOARD_BADDEST")
   __ErrorOfCopy "group outer", "group inner"
   TestAssert "to a group in it", TestErrorMatches(the result, "EE_CLIPBOARD_BADDEST")
   TestAssertIs "groups", the number of groups of group "outer", 1
   TestAssertIs "buttons", the number of buttons of group "inner", 1

   copy group "inner" to group "outer"
   TestAssertIs "beside itself", the number of groups of group "outer", 2
   TestAssertIs "with what is in it", the number of buttons of group "outer", 2
   copy group "outer" to this card
   TestAssertIs "to the card", the number of groups of this card, 6

   delete stack "Test"
end TestCopyGroupIntoItself

on TestGroupByScript
   create stack "Test"
   set the defaultStack to "Test"

   create button "A"
   create button "B"
   set the name of the templateGroup to "NewGroup"
   get "ThisIsNotEmpty"
   group button "A" and button "B"
   TestAssert "Group objects sets it to new group", the short name of it is "NewGroup"

   delete stack "Test"
end TestGroupByScript

on TestGroupUndo_Bug20642
   create stack "Test"
   set the defaultStack to "Test"

   repeat for each item tControlType in "button,graphic,image,scrollbar,eps,player,field,group"
      do format("create %s \"A\"", tControlType)
      select control "A"
      group
      select it
      delete
      undo
      TestAssert format("Undo grouped %s deletion does not crash", tControlType), the short name of control "A" is "A"
      delete the first group
   end repeat
end TestGroupUndo_Bug20642

-- A new group goes below a group that was there before it, and above other objects.
-- (The layers of LiveCode 9.6.3, which scripts can depend on.)
on TestGroupLayer
   create stack "Test"
   set the defaultStack to "Test"

   create button "A"
   create button "B"
   group button "B"
   set the name of last group to "First"
   TestAssertIs "Layer of a group above a button", the layer of group "First", 2
   create button "C"
   group button "C"
   set the name of the owner of button "C" to "Second"
   TestAssertIs "Layer of the next group", the layer of group "Second", 2
   TestAssertIs "Layer of the group before it", the layer of group "First", 4

   delete stack "Test"
end TestGroupLayer

-- A group on a card that is not there. The stack was taken for a group then, so
-- the engine crashed ("last group of card 99"), or the group of that name on
-- another card was taken. LiveCode 9.6.3 gives an error, and so it is again.
function groupTestName
   return "both"
end groupTestName

private function _GroupsOfMissingCards
   local tNames
   repeat for each item tCard in "card 99,card `NoSuch`,card id 5,card 99 of stack `Test`,card `NoSuch` of this stack"
      repeat for each item tGroup in "first group,last group,middle group,any group,group 1,group 5," & \
               "group `both`,group `NoSuch`,group id 5,group (the short id of group `both`)," & \
               "group groupTestName()"
         put tGroup && "of" && tCard & return after tNames
      end repeat
      put "last button of last group of" && tCard & return after tNames
      put "group `inner` of group `both` of" && tCard & return after tNames
      put "last group of group `both` of" && tCard & return after tNames
   end repeat
   return tNames
end _GroupsOfMissingCards

private command _MakeGroups
   create invisible stack "Test"
   set the defaultStack to "Test"
   create group "both"
   create button "one" in group "both"
   create group "inner" in group "both"
   create card
   go invisible card 1 of stack "Test"
   set the defaultStack to "Test"
end _MakeGroups

on TestGroupOfMissingCard
   local tStatement, tError, tWrong, tFound, tExpected

   _MakeGroups
   try
      get the short name of field "one" of card 99
   catch tError
   end try
   put item 1 of line 1 of tError into tExpected
   TestAssert "a field of a card that is not there is an error", tExpected is a number

   repeat for each line tName in _GroupsOfMissingCards()
      replace "`" with quote in tName
      repeat for each item tForm in "get the short name of @,set the visible of @ to false," & \
               "set the cNote of @ to 1,delete @,hide @"
         put tForm into tStatement
         replace "@" with tName in tStatement
         put empty into tError
         try
            do tStatement
         catch tError
         end try
         if item 1 of line 1 of tError is not tExpected then
            put tStatement & ":" && line 1 of tError & return after tWrong
         end if
      end repeat
      do "put there is a" && tName && "into tFound"
      if tFound is not false then
         put "there is a" && tName & return after tWrong
      end if
   end repeat
   repeat for each line tLine in line 1 to 10 of tWrong
      TestDiagnostic tLine
   end repeat
   TestAssert "a group of a card that is not there is the same error", tWrong is empty
   TestAssert "the groups are as they were", there is a button "one" of group "both" and \
         there is a group "inner" of group "both" and the visible of group "both"

   delete stack "Test"
end TestGroupOfMissingCard

-- The same names on a card that is there
on TestGroupOfCard
   _MakeGroups
   TestAssertIs "last group", the short name of last group of card 1, "inner"
   TestAssertIs "first group", the short name of first group of card 1 of stack "Test", "both"
   TestAssertIs "a name from a function", the short name of group groupTestName() of card 1, "both"
   TestAssertIs "a group in a group", the short name of last group of group "both" of card 1, "inner"
   TestAssertIs "a group in a group by its name", the short name of group "inner" of group "both" of card 1, "inner"
   TestAssert "a group that is not in it", there is not a group "both" of group "both" of card 1
   delete stack "Test"
end TestGroupOfCard
-- A group scrolls as its properties are set, and a handler of scrollbarDrag can
-- delete it or ungroup it. (The engine went on with the next property of it)
on TestGroupGoesAsItsPropertiesAreSet
   TestSkipIfNot "wait"
   local tHandler, tProperties
   repeat for each item tHandler in "delete,ungroup"
      create stack "Test"
      set the defaultStack to "Test"
      go stack "Test"
      create button "A"
      set the rect of button "A" to 10,10,50,50
      create button "B"
      set the rect of button "B" to 210,210,250,250
      group button "A" and button "B"
      set the name of the last group to "Scrolled"
      set the lockLocation of group "Scrolled" to true
      set the rect of group "Scrolled" to 10,10,110,110
      set the vScrollbar of group "Scrolled" to true
      set the hScrollbar of group "Scrolled" to true
      put the properties of group "Scrolled" into tProperties
      put 20 into tProperties["scroll"]
      put 30 into tProperties["hScroll"]
      set the script of stack "Test" to "on scrollbarDrag" & return & \
            "   if there is a group" && quote & "Scrolled" & quote && "then" && tHandler && "group" && quote & "Scrolled" & quote & return & \
            "end scrollbarDrag"

      set the properties of group "Scrolled" to tProperties
      TestAssert "a group can go as its properties are set:" && tHandler, there is no group "Scrolled"
      if tHandler is "ungroup" then
         TestAssertIs "   and what it had is on the card", the number of buttons, 2
      else
         TestAssertIs "   and what it had went with it", the number of buttons, 0
      end if
      create button "After"
      TestAssert "   and the card goes on", there is a button "After"
      delete stack "Test"
   end repeat
end TestGroupGoesAsItsPropertiesAreSet

// A group scrolls back when it no longer may be scrolled beyond what is in it. It did
// so from left to right only
on TestGroupScrollsBack
   local tMost
   create invisible stack "Unbounded"
   set the defaultStack to "Unbounded"
   create group "g"
   create button "b" in group "g"
   set the lockLocation of group "g" to true
   set the rect of group "g" to 0, 0, 100, 100
   set the rect of button "b" of group "g" to 0, 0, 300, 400
   go invisible stack "Unbounded"

   set the vScroll of group "g" to 5000
   set the hScroll of group "g" to 5000
   put (the hScroll of group "g") & comma & (the vScroll of group "g") into tMost
   TestAssert "a group scrolls to the end of what is in it", item 1 of tMost < 300 and item 2 of tMost < 400

   set the unboundedHScroll of group "g" to true
   set the unboundedVScroll of group "g" to true
   set the hScroll of group "g" to 900
   set the vScroll of group "g" to 900
   TestAssertIs "an unbounded one goes on", \
         (the hScroll of group "g") & comma & (the vScroll of group "g"), "900,900"

   set the unboundedVScroll of group "g" to false
   TestAssertIs "it comes back up", \
         (the hScroll of group "g") & comma & (the vScroll of group "g"), "900," & item 2 of tMost
   set the unboundedHScroll of group "g" to false
   TestAssertIs "   and to the left", \
         (the hScroll of group "g") & comma & (the vScroll of group "g"), tMost
end TestGroupScrollsBack
