script "CoreInterfaceRecentCards"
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
The cards that were visited (the recentCards, go back, go forth, go recent
card) and those that a script puts aside (push card, pop card). Only a stack
in a window of its own is in the first: an invisible one is, a palette is not.
*/

constant kStack = "RecentCardsTest"
constant kOther = "RecentCardsOther"
constant kFirst = "RecentCardsFirst"

on TestSetup
   __OnlyOneIsThere
   create invisible stack kStack
   set the defaultStack to kStack
   set the name of this card to "one"
   create card "two"
   create card "three"
end TestSetup

on TestTeardown
   unlock recent
   if there is a stack kOther then delete stack kOther
   if there is a stack kStack then delete stack kStack
   if there is a stack kFirst then delete stack kFirst
end TestTeardown

-- One card from before is in the list, which start goes to: "zero". (On a phone and in a
-- web page all test files run in one engine. When others have filled the list, start is
-- somewhere in it, and not its end)
private command __OnlyOneIsThere
   local tCard, tStart
   create invisible stack kFirst
   set the defaultStack to kFirst
   repeat 40 times
      create card
   end repeat
   go start
   set the name of this card of stack kFirst to "zero"
   put the id of card "zero" of stack kFirst into tStart
   repeat with tCard = the number of cards of stack kFirst down to 1
      if the id of card tCard of stack kFirst is not tStart then delete card tCard of stack kFirst
   end repeat
end __OnlyOneIsThere

private function __Recent
   local tNames
   put the recentNames of stack kStack into tNames
   replace return with comma in tNames
   return tNames
end __Recent

-- Does what it says, and returns the card that it comes to
private function __Go pWhere
   do "go" && pWhere
   return the short name of this card of the defaultStack
end __Go

private command __Visit pCards
   local tCard
   repeat for each item tCard in pCards
      go card tCard of stack kStack
   end repeat
end __Visit

-- The stack and the card that start goes to
private function __First
   return kFirst & ",zero"
end __First

on TestTheNewestIsFirst
   local tCards
   set the defaultStack to kStack
   TestAssertIs "a card is there when it is made", __Recent(), "three,two,one"
   __Visit "one,three"
   TestAssertIs "every visit counts", __Recent(), "three,one,three,two,one"
   __Visit "three"
   TestAssertIs "but not to the card that it is at", __Recent(), "three,one,three,two,one"

   put the recentCards of stack kStack into tCards
   TestAssertIs "the recentCards are as many", the number of lines of tCards, 5
   TestAssertIs "with the long ids", line 1 of tCards, the long id of card "three" of stack kStack
   TestAssertIs "the first one", line -1 of tCards, the long id of card "one" of stack kStack

   -- The recentCards of all stacks
   create invisible stack kOther
   set the name of card 1 of stack kOther to "other"
   TestAssertIs "another stack's is in the list", line 1 of the recentNames, "other"
   TestAssertIs "by its long id", line 1 of the recentCards, the long id of card 1 of stack kOther
   TestAssertIs "and not in the first one's", __Recent(), "three,one,three,two,one"
   TestAssertIs "but in its own", the recentNames of stack kOther, "other"
end TestTheNewestIsFirst

on TestGoBackAndForth
   set the defaultStack to kStack
   __Visit "one,two,three"
   -- (visits: one two three one two three, after what was there before)
   TestAssertIs "back", __Go("back"), "two"
   TestAssertIs "back again", __Go("back"), "one"
   TestAssertIs "forth", __Go("forth"), "two"
   TestAssertIs "back by two", __Go("back 2"), "three"
   TestAssertIs "forth by three", __Go("forth 3"), "three"
   go forth
   TestAssertIs "forth from the last is the first", \
         the short name of this stack & comma & the short name of this card, __First()
   TestAssertIs "back from the first is the last", __Go("back"), "three"
   go start
   TestAssertIs "start", the short name of this stack & comma & the short name of this card, __First()
   TestAssertIs "the first one of this stack", __Go("forth"), "one"
   TestAssertIs "forth from there", __Go("forth"), "two"
   TestAssertIs "finish", __Go("finish"), "three"
   TestAssertIs "back by none", __Go("back 0"), "three"
end TestGoBackAndForth

on TestGoRecentCard
   set the defaultStack to kStack
   __Visit "one"
   -- (the card before this one)
   TestAssertIs "recent card", the short name of recent card, "three"
   TestAssertIs "go to it", __Go("recent card"), "three"
end TestGoRecentCard

-- (to go back is not a visit)
on TestGoBackIsInAnotherStack
   set the defaultStack to kStack
   create invisible stack kOther
   set the name of card 1 of stack kOther to "other"
   go back
   TestAssertIs "back to the first stack", the short name of this stack, kStack
   TestAssertIs "at its card", the short name of this card, "three"
   go forth
   TestAssertIs "forth to the other", the short name of this stack, kOther
end TestGoBackIsInAnotherStack

on TestPushAndPop
   local tCard
   set the defaultStack to kStack
   __Visit "one"
   push card
   __Visit "two"
   push this card
   push card "three"
   push recent card
   pop card into tCard
   TestAssertIs "the last one is the first", tCard, the long id of card "one"
   TestAssertIs "into a container it stays where it is", the short name of this card, "two"
   pop card
   TestAssertIs "pop goes there", the short name of this card, "three"
   pop card
   TestAssertIs "and to the one before", the short name of this card, "two"
   pop card
   TestAssertIs "to the first", the short name of this card, "one"
end TestPushAndPop

on TestLockRecent
   set the defaultStack to kStack
   TestAssertIs "it is false", the lockRecent, false
   lock recent
   TestAssertIs "after lock recent", the lockRecent, true
   __Visit "one,two"
   TestAssertIs "no visit counts", __Recent(), "three,two,one"
   unlock recent
   TestAssertIs "after unlock recent", the lockRecent, false
   __Visit "one"
   TestAssertIs "it does again", __Recent(), "one,three,two,one"
   set the lockRecent to true
   __Visit "two"
   TestAssertIs "with the property", __Recent(), "one,three,two,one"
   set the lockRecent to false
   TestAssertIs "that is false again", the lockRecent, false
end TestLockRecent

on TestTheLast32
   local i, tBefore
   set the defaultStack to kStack
   put the number of lines of the recentNames into tBefore
   repeat with i = 1 to 40
      create card ("c" & i)
   end repeat
   TestAssertIs "how many are kept", the number of lines of the recentNames of stack kStack, 32
   TestAssertIs "the newest", line 1 of the recentNames of stack kStack, "c40"
   TestAssertIs "the oldest", line -1 of the recentNames of stack kStack, "c9"
   -- (Not to the oldest one: when the list is cut, start becomes the card that was
   -- the newest then, until that is cut in turn)
   TestAssertIs "where start goes", __Go("start"), "c" & (33 - tBefore)
end TestTheLast32

on TestDeletedCards
   set the defaultStack to kStack
   __Visit "two,one"
   push card "three"
   push card "two"
   push card "two"
   delete card "two"
   TestAssertIs "it is not in the list", __Recent(), "one,three,one"
   TestAssertIs "back goes past it", __Go("back"), "three"
   pop card
   TestAssertIs "and so does pop", the short name of this card, "three"
end TestDeletedCards

on TestDeletedStacks
   local tBefore
   set the defaultStack to kStack
   __Visit "two"
   push card
   put the recentCards into tBefore
   create invisible stack kOther
   push card 1 of stack kOther
   TestAssertIs "its card is in the list", line 1 of the recentCards, the long id of card 1 of stack kOther
   delete stack kOther
   TestAssertIs "and is no longer", the recentCards, tBefore
   set the defaultStack to kStack
   TestAssertIs "back goes past the deleted one", __Go("back"), "three"
   pop card
   TestAssertIs "and so does pop", the short name of this card, "two"

   -- The same without a look at the list
   create invisible stack kOther
   delete stack kOther
   TestAssertIs "back without a look at the list", __Go("back"), "three"
   create invisible stack kOther
   delete stack kOther
   TestAssertIs "recent card", the short name of recent card, "two"
end TestDeletedStacks

-- The text of a send can delete the stack that it is sent to, and that stays in memory
-- until all of the text is done
private command __DeletedAndThen pHow, pWhere
   global gRecentCardsTest
   set the defaultStack to kStack
   __Visit "one,two"
   push card
   create invisible stack kOther
   push card 1 of stack kOther
   put empty into gRecentCardsTest
   send "global gRecentCardsTest;delete stack" && quote & kOther & quote & ";" & pHow & \
         ";put the short name of this stack & comma & the short name of this card into gRecentCardsTest" \
         to card 1 of stack kOther
   TestAssertIs pHow, gRecentCardsTest, pWhere
   TestAssert pHow & ": the stack is deleted", there is no stack kOther
end __DeletedAndThen

on TestInAStackThatDeletesItself
   __DeletedAndThen "go back", kStack & ",one"
   __DeletedAndThen "go recent card", kStack & ",one"
   __DeletedAndThen "go finish", kStack & ",two"
   __DeletedAndThen "pop card", kStack & ",two"
   __DeletedAndThen "push recent card;pop card", kStack & ",one"
   __DeletedAndThen "get the recentCards", kStack & ",two"
   -- (After the newest comes the first one)
   __DeletedAndThen "go forth", __First()
   __DeletedAndThen "go start", __First()
end TestInAStackThatDeletesItself

-- In a handler that runs while another one waits (wait with messages, an answer dialog), a
-- stack that was there before is gone when it is deleted, but its cards keep their places
-- in the list until the wait is over: from there, back is the newest one that is left
command __DeleteAndGo pHow
   global gRecentCardsTest
   delete stack kOther
   do pHow
   put the short name of this stack & comma & the short name of this card into gRecentCardsTest
end __DeleteAndGo

private command __DeletedInAWait pHow, pWhere
   local tEnd
   global gRecentCardsTest
   set the defaultStack to kStack
   __Visit "one,two"
   push card
   create invisible stack kOther
   push card 1 of stack kOther
   put empty into gRecentCardsTest
   send "__DeleteAndGo" && quote & pHow & quote to me in 0 milliseconds
   put the milliseconds + 5000 into tEnd
   wait until gRecentCardsTest is not empty or the milliseconds > tEnd with messages
   TestAssertIs "in a wait," && pHow, gRecentCardsTest, pWhere
   TestAssert pHow & ": the stack is deleted", there is no stack kOther
end __DeletedInAWait

on TestAStackThatIsDeletedInAWait
   __DeletedInAWait "go back", kStack & ",two"
   __DeletedInAWait "go recent card", kStack & ",two"
   __DeletedInAWait "push recent card;pop card", kStack & ",two"
   __DeletedInAWait "go forth", __First()
   __DeletedInAWait "go start", __First()
end TestAStackThatIsDeletedInAWait

-- (The engine crashed at the first, and the second was an error)
on TestTheLastOneIsDeletedInAWait
   __DeletedInAWait "go finish", kStack & ",two"
   __DeletedInAWait "pop card", kStack & ",two"
end TestTheLastOneIsDeletedInAWait

-- One that is no window of its own
on TestPalettesAreNotRecent
   set the defaultStack to kStack
   create invisible stack kOther
   close stack kOther
   TestAssertIs "before", the number of lines of the recentNames of stack kOther, 1
   create card in stack kOther
   go card 1 of stack kOther as palette
   go card 2 of stack kOther as modeless
   TestAssertIs "after two visits", the number of lines of the recentNames of stack kOther, 1
end TestPalettesAreNotRecent
