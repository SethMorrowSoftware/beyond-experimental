script "CoreInterface_NamesAndIds"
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
The lists of the objects in a stack, a card and a group (the cardNames, the
controlIds, the sharedGroupNames and the others), and the forms of an
object's name and of its owner's. Each list is given twice, once as names
and once as ids, in the order of the objects' layers.

The stack has, from the back to the front of its first card:

   button "First"
   group "Outer"        (a background, so it is on the second card too)
      button "In outer"
      group "Inner"
         field "Deep"
   group "Shared"       (shared, but no background)
      image "In shared"
   group "Own"          (on this card only)
      button "In own"
*/

local sFirst, sOuter, sInOuter, sInner, sDeep, sShared, sInShared, sOwn, sInOwn
local sCard1, sCard2

on TestSetup
   create invisible stack "NamesAndIds"
   set the defaultStack to "NamesAndIds"
   set the name of card 1 to "One"
   put the short id of card 1 into sCard1
   create button "First"
   put the short id of it into sFirst
   create group "Outer"
   put the short id of it into sOuter
   create button "In outer" in group "Outer"
   put the short id of it into sInOuter
   create group "Inner"
   put the short id of it into sInner
   create field "Deep" in group "Inner"
   put the short id of it into sDeep
   relayer group "Inner" to front of group "Outer"
   set the backgroundBehavior of group "Outer" to true
   create group "Shared"
   put the short id of it into sShared
   create image "In shared" in group "Shared"
   put the short id of it into sInShared
   set the sharedBehavior of group "Shared" to true
   create group "Own"
   put the short id of it into sOwn
   create button "In own" in group "Own"
   put the short id of it into sInOwn
   -- (a new card gets the backgrounds of the card that was shown)
   create card "Two"
   put the short id of it into sCard2
end TestSetup

on TestTeardown
   if there is a stack "NamesAndIds" then delete stack "NamesAndIds"
   if there is a stack "NamesAndIdsSub" then delete stack "NamesAndIdsSub"
end TestTeardown

-- One object on each line, from the arguments
private function __Lines
   local tLines, tIndex
   repeat with tIndex = 1 to the paramCount
      put param(tIndex) & return after tLines
   end repeat
   delete char -1 of tLines
   return tLines
end __Lines

on TestCardsOfAStack
   TestAssertIs "the cardNames of a stack", the cardNames of stack "NamesAndIds", __Lines("One", "Two")
   TestAssertIs "the cardIds of a stack", the cardIds of stack "NamesAndIds", __Lines(sCard1, sCard2)
end TestCardsOfAStack

on TestCardsOfAGroup
   go card "One" of stack "NamesAndIds"
   TestAssertIs "the cardNames of a background", the cardNames of group "Outer" of card "One", __Lines("One", "Two")
   TestAssertIs "the cardIds of a background", the cardIds of group "Outer" of card "One", __Lines(sCard1, sCard2)
   TestAssertIs "the cardNames of a group on one card", the cardNames of group "Own" of card "One", "One"
   TestAssertIs "the cardIds of a group on one card", the cardIds of group "Own" of card "One", sCard1

   place group "Shared" onto card "Two"
   TestAssertIs "the cardNames of a group that was placed", \
         the cardNames of group "Shared" of card "One", __Lines("One", "Two")
   TestAssertIs "the cardIds of a group that was placed", \
         the cardIds of group "Shared" of card "One", __Lines(sCard1, sCard2)
end TestCardsOfAGroup

-- A background is a group whose backgroundBehavior is true. A group that is
-- only shared is among the shared groups, and is no background
on TestBackgroundsAndSharedGroups
   set the defaultStack to "NamesAndIds"
   TestAssertIs "the backgroundNames of a stack", the backgroundNames of stack "NamesAndIds", "Outer"
   TestAssertIs "the backgroundIds of a stack", the backgroundIds of stack "NamesAndIds", sOuter
   TestAssertIs "the sharedGroupNames of a stack", \
         the sharedGroupNames of stack "NamesAndIds", __Lines("Outer", "Shared")
   TestAssertIs "the sharedGroupIds of a stack", the sharedGroupIds of stack "NamesAndIds", __Lines(sOuter, sShared)

   TestAssertIs "the backgroundNames of the first card", the backgroundNames of card "One", "Outer"
   TestAssertIs "the backgroundIds of the first card", the backgroundIds of card "One", sOuter
   TestAssertIs "the sharedGroupNames of the first card", \
         the sharedGroupNames of card "One", __Lines("Outer", "Shared")
   TestAssertIs "the sharedGroupIds of the first card", the sharedGroupIds of card "One", __Lines(sOuter, sShared)

   TestAssertIs "the backgroundNames of the second card", the backgroundNames of card "Two", "Outer"
   TestAssertIs "the sharedGroupNames of the second card", the sharedGroupNames of card "Two", "Outer"
   TestAssertIs "the sharedGroupIds of the second card", the sharedGroupIds of card "Two", sOuter
end TestBackgroundsAndSharedGroups

on TestGroupsOfACard
   set the defaultStack to "NamesAndIds"
   TestAssertIs "the groupNames of the first card", the groupNames of card "One", __Lines("Outer", "Shared", "Own")
   TestAssertIs "the groupIds of the first card", the groupIds of card "One", __Lines(sOuter, sShared, sOwn)
   TestAssertIs "the groupNames of the second card", the groupNames of card "Two", "Outer"
   TestAssertIs "the groupIds of the second card", the groupIds of card "Two", sOuter
end TestGroupsOfACard

on TestControls
   set the defaultStack to "NamesAndIds"
   TestAssertIs "the controlNames of a card, the ones in groups too", the controlNames of card "One", \
         __Lines("First", "Outer", "In outer", "Inner", "Deep", "Shared", "In shared", "Own", "In own")
   TestAssertIs "the controlIds of a card, the ones in groups too", the controlIds of card "One", \
         __Lines(sFirst, sOuter, sInOuter, sInner, sDeep, sShared, sInShared, sOwn, sInOwn)
   TestAssertIs "the childControlNames of a card, without the ones in groups", \
         the childControlNames of card "One", __Lines("First", "Outer", "Shared", "Own")
   TestAssertIs "the childControlIds of a card, without the ones in groups", \
         the childControlIds of card "One", __Lines(sFirst, sOuter, sShared, sOwn)

   go card "One" of stack "NamesAndIds"
   TestAssertIs "the controlNames of a group", the controlNames of group "Outer", __Lines("In outer", "Inner", "Deep")
   TestAssertIs "the controlIds of a group", the controlIds of group "Outer", __Lines(sInOuter, sInner, sDeep)
   TestAssertIs "the childControlNames of a group", the childControlNames of group "Outer", __Lines("In outer", "Inner")
   TestAssertIs "the childControlIds of a group", the childControlIds of group "Outer", __Lines(sInOuter, sInner)
   TestAssertIs "the controlNames of a group in a group", the controlNames of group "Inner", "Deep"

   delete field "Deep"
   TestAssertIs "the controlNames of an empty group", the controlNames of group "Inner", empty
   TestAssertIs "the controlIds of an empty group", the controlIds of group "Inner", empty
   TestAssertIs "the childControlNames of an empty group", the childControlNames of group "Inner", empty
end TestControls

-- An object without a name is listed by its kind and its id
on TestObjectsWithoutAName
   go card "One" of stack "NamesAndIds"
   set the name of button "First" to empty
   set the name of group "Inner" to empty
   set the name of group "Shared" to empty
   set the name of group "Outer" to empty
   set the name of card "One" to empty

   TestAssertIs "the cardNames of a stack", the cardNames of stack "NamesAndIds", __Lines("card id" && sCard1, "Two")
   TestAssertIs "the cardNames of a group", the cardNames of group id sOuter, __Lines("card id" && sCard1, "Two")
   TestAssertIs "the backgroundNames", the backgroundNames of stack "NamesAndIds", "group id" && sOuter
   TestAssertIs "the sharedGroupNames", the sharedGroupNames of card 1, __Lines("group id" && sOuter, "group id" && sShared)
   TestAssertIs "the groupNames", the groupNames of card 1, __Lines("group id" && sOuter, "group id" && sShared, "Own")
   TestAssertIs "the childControlNames of a card", the childControlNames of card 1, \
         __Lines("button id" && sFirst, "group id" && sOuter, "group id" && sShared, "Own")
   TestAssertIs "the controlNames of a group", the controlNames of group id sOuter, \
         __Lines("In outer", "group id" && sInner, "Deep")
end TestObjectsWithoutAName

on TestListsCannotBeSet
   local tProperty, tError
   repeat for each item tProperty in "cardNames,cardIds,backgroundNames,backgroundIds,sharedGroupNames,sharedGroupIds"
      put "none" into tError
      try
         do "set the" && tProperty && "of stack" && quote & "NamesAndIds" & quote && "to 1"
      catch tError
      end try
      -- (361: cannot set this property)
      TestAssertIs "the" && tProperty && "of a stack", item 1 of tError, 361
   end repeat
   repeat for each item tProperty in "groupNames,groupIds,controlNames,controlIds,childControlNames,childControlIds"
      put "none" into tError
      try
         do "set the" && tProperty && "of card 1 of stack" && quote & "NamesAndIds" & quote && "to 1"
      catch tError
      end try
      TestAssertIs "the" && tProperty && "of a card", item 1 of tError, 361
   end repeat
end TestListsCannotBeSet

on TestFormsOfAName
   go card "One" of stack "NamesAndIds"
   TestAssertIs "the name of a button", the name of button "First", "button" && quote & "First" & quote
   TestAssertIs "its abbreviated name", the abbreviated name of button "First", "button" && quote & "First" & quote
   TestAssertIs "its abbrev name", the abbrev name of button "First", "button" && quote & "First" & quote
   TestAssertIs "its short name", the short name of button "First", "First"
   TestAssertIs "its long name", the long name of button "First", \
         format("button \"First\" of card \"One\" of stack \"NamesAndIds\"")
   TestAssertIs "the long name of a field in two groups", the long name of field "Deep", \
         format("field \"Deep\" of group \"Inner\" of group \"Outer\" of card \"One\" of stack \"NamesAndIds\"")
   TestAssertIs "the abbreviated name of a card", the abbreviated name of card "Two", "card" && quote & "Two" & quote
   TestAssertIs "the abbreviated name of a stack", the abbreviated name of stack "NamesAndIds", \
         "stack" && quote & "NamesAndIds" & quote

   set the name of button "First" to empty
   TestAssertIs "the short name of a button without one", the short name of button 1, "button id" && sFirst
   TestAssertIs "the abbreviated name of a button without one", the abbreviated name of button 1, "button id" && sFirst
end TestFormsOfAName

on TestFormsOfAnOwner
   go card "One" of stack "NamesAndIds"
   TestAssertIs "the owner of a button", the owner of button "First", "card" && quote & "One" & quote
   TestAssertIs "its abbreviated owner", the abbreviated owner of button "First", "card" && quote & "One" & quote
   TestAssertIs "its short owner", the short owner of button "First", "One"
   TestAssertIs "its long owner", the long owner of button "First", format("card \"One\" of stack \"NamesAndIds\"")
   TestAssertIs "the short owner of a field in a group", the short owner of field "Deep", "Inner"
   TestAssertIs "the abbreviated owner of a field in a group", the abbreviated owner of field "Deep", \
         "group" && quote & "Inner" & quote
   TestAssertIs "the short owner of a card", the short owner of card "Two", "NamesAndIds"
   TestAssertIs "the owner of a stack that is no substack", the owner of stack "NamesAndIds", empty

   create invisible stack "NamesAndIdsSub"
   set the mainStack of stack "NamesAndIdsSub" to "NamesAndIds"
   TestAssertIs "the short owner of a substack", the short owner of stack "NamesAndIdsSub", "NamesAndIds"
   TestAssertIs "the abbreviated owner of a substack", the abbreviated owner of stack "NamesAndIdsSub", \
         "stack" && quote & "NamesAndIds" & quote
end TestFormsOfAnOwner

-- The number of a stack is that of its place among the substacks of its
-- mainstack, and 0 for the mainstack
on TestSubstacks
   create invisible stack "NamesAndIdsSub"
   set the substacks of stack "NamesAndIds" to "NamesAndIdsSub"
   TestAssertIs "the substacks of a stack, once they are set", the substacks of stack "NamesAndIds", "NamesAndIdsSub"
   TestAssertIs "the mainStack of the new substack", the mainStack of stack "NamesAndIdsSub", "NamesAndIds"
   TestAssertIs "the number of a mainstack", the number of stack "NamesAndIds", 0
   TestAssertIs "the number of its first substack", the number of stack "NamesAndIdsSub", 1

   set the substacks of stack "NamesAndIds" to empty
   TestAssertIs "the substacks of a stack that has none", the substacks of stack "NamesAndIds", empty
   TestAssert "the stack that was one is still there", there is a stack "NamesAndIdsSub"
   TestAssertIs "and is its own mainstack", the mainStack of stack "NamesAndIdsSub", "NamesAndIdsSub"
end TestSubstacks
