script "CoreInterfaceCardsOfABackground"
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

-- "card 1 of background X", and what cards a script counts afterwards, or in a
-- function that is called for it. The stack has five cards: background "Two" is on
-- the second and the fourth, background "One" on the fifth.

local sCounted

private command _Setup
   _TearDown
   create stack "BackgroundCards"
   set the defaultStack to "BackgroundCards"
   set the name of card 1 to "First"
   create card "Second"
   _MakeBackground "Two"
   -- (A new card has the shared groups of the card before it)
   create card "Third"
   remove group "Two" from this card
   create card "Fourth"
   place background "Two" onto this card
   create card "Fifth"
   remove group "Two" from this card
   _MakeBackground "One"
   go card 1
   put empty into sCounted
end _Setup

private command _MakeBackground pName
   create button "Button"
   select button "Button"
   group
   set the name of it to pName
   set the backgroundBehavior of group pName to true
   choose browse tool
end _MakeBackground

private command _TearDown
   if there is a stack "BackgroundCards" then
      delete stack "BackgroundCards"
   end if
   choose browse tool
end _TearDown

-- What the script sees when it counts all cards
private function _Cards
   return the number of cards && the short name of card 2 && the short name of last card
end _Cards

function Counting pValue
   put _Cards() into sCounted
   return pValue
end Counting

function AnotherBackground pValue
   put the short name of card 1 of background "One" into sCounted
   return pValue
end AnotherBackground

function Failing
   throw "failing"
end Failing

on TestCardsOfABackground
   _Setup
   TestAssertIs "number of cards of a background", the number of cards of background "Two", 2
   TestAssertIs "its first card", the short name of card 1 of background "Two", "Second"
   TestAssertIs "its second card", the short name of card 2 of background "Two", "Fourth"
   TestAssertIs "its last card", the short name of last card of background "Two", "Fourth"
   TestAssertIs "its card by name", the short name of card "Fourth" of background "Two", "Fourth"
   TestAssertIs "its card by id", the short name of card id (the short id of card "Fourth") of background "Two", "Fourth"
   TestAssertIs "a background by number", the short name of card 1 of background 2, "Fifth"
   TestAssertIs "a background by id", the short name of card 1 of background id (the short id of background "One"), "Fifth"
   TestAssertIs "a card of another background", there is a card "First" of background "Two", false
   TestAssertIs "a number too high", there is a card 3 of background "Two", false
   mark card "Fourth"
   TestAssertIs "the marked card", the short name of marked card 1 of background "Two", "Fourth"
   TestAssertIs "all cards are there afterwards", _Cards(), "5 Second Fifth"
   _TearDown
end TestCardsOfABackground

on TestABackgroundByItsPlace
   _Setup
   TestAssertIs "the first background", the short name of first background, "Two"
   TestAssertIs "the second background", the short name of second background, "One"
   TestAssertIs "the last background", the short name of last background of stack "BackgroundCards", "One"
   TestAssertIs "the middle background", the short name of middle background, the short name of background 2
   TestAssertIs "any background", the short name of any background is among the words of "One Two", true
   TestAssertIs "a background that is not there", there is a third background, false
   TestAssertIs "a card of the first background", the short name of card 2 of first background, "Fourth"
   TestAssertIs "a card of the last background", the short name of card 1 of last background, "Fifth"
   TestAssertIs "a card that the last background does not have", there is a card 2 of last background, false
   go card 1 of last background
   TestAssertIs "go to a card of the last background", the short name of this card, "Fifth"
   TestAssertIs "all cards are there afterwards", _Cards(), "5 Second Fifth"
   _TearDown
   create stack "BackgroundCards"
   set the defaultStack to "BackgroundCards"
   TestAssertIs "the first background of a stack that has none", there is a first background, false
   TestAssertIs "the last background of a stack that has none", there is a last background, false
   _TearDown
end TestABackgroundByItsPlace

on TestGoToACardOfABackground
   _Setup
   go card 2 of background "Two"
   TestAssertIs "go to a card of a background", the short name of this card, "Fourth"
   go first card of background "Two"
   TestAssertIs "go to its first card", the short name of this card, "Second"
   go next card of background "Two"
   TestAssertIs "go to its next card", the short name of this card, "Fourth"
   go card "Second" of background "Two"
   TestAssertIs "go to its card by name", the short name of this card, "Second"
   go card 3 of background "Two"
   put the result into sCounted
   TestAssertIs "go to a card that it does not have", sCounted && the short name of this card, "No such a card Second"
   TestAssertIs "all cards are there afterwards", _Cards(), "5 Second Fifth"
   _TearDown
end TestGoToACardOfABackground

on TestCountingAfterAGroupInAVariable
   local tGroup, tStack
   _Setup
   put the long id of background "Two" into tGroup
   TestAssertIs "the first card of a group in a variable", the short name of card 1 of tGroup, "Second"
   TestAssertIs "all cards are there afterwards", _Cards(), "5 Second Fifth"
   TestAssertIs "its card by name", the short name of card "Fourth" of tGroup, "Fourth"
   TestAssertIs "all cards are there after a name", _Cards(), "5 Second Fifth"
   TestAssertIs "its card by id", the short name of card id (the short id of card "Fourth") of tGroup, "Fourth"
   TestAssertIs "all cards are there after an id", _Cards(), "5 Second Fifth"
   TestAssertIs "its number of cards", the number of cards of tGroup, 2
   TestAssertIs "all cards are there after a number", _Cards(), "5 Second Fifth"
   _TearDown
end TestCountingAfterAGroupInAVariable

on TestCountingAfterAnError
   _Setup
   try
      get the short name of card Failing() of background "Two"
   catch tError
   end try
   TestAssertIs "after an error in the card", _Cards(), "5 Second Fifth"
   get the short name of card 1 of background "Two"
   try
      get the short name of button Failing() of card 1 of background "Two"
   catch tError
   end try
   TestAssertIs "after an error in an object of the card", _Cards(), "5 Second Fifth"
   get the short name of card 1 of background "Two"
   try
      get the short name of card 9 of background "Two"
   catch tError
   end try
   TestAssertIs "after a card that is not there", _Cards(), "5 Second Fifth"
   get the short name of card 1 of background "Two"
   try
      go card Failing() of background "Two"
   catch tError
   end try
   TestAssertIs "after an error in go", _Cards(), "5 Second Fifth"
   _TearDown
end TestCountingAfterAnError

on TestCountingInAFunction
   local tGroup
   _Setup
   put the long id of background "Two" into tGroup
   TestAssertIs "a card by a function", the short name of card Counting(2) of background "Two", "Fourth"
   TestAssertIs "all cards are there in it", sCounted, "5 Second Fifth"
   put empty into sCounted
   TestAssertIs "a card by a function, of a group in a variable", the short name of card Counting(2) of tGroup, "Fourth"
   TestAssertIs "all cards are there in it", sCounted, "5 Second Fifth"
   put empty into sCounted
   go card Counting(2) of background "Two"
   TestAssertIs "go to a card by a function", the short name of this card, "Fourth"
   TestAssertIs "all cards are there in it", sCounted, "5 Second Fifth"
   _TearDown
end TestCountingInAFunction

on TestAnotherBackgroundInAFunction
   _Setup
   TestAssertIs "a card by a function", the short name of card AnotherBackground(1) of background "Two", "Second"
   TestAssertIs "the card of the other background in it", sCounted, "Fifth"
   put empty into sCounted
   go card AnotherBackground(2) of background "Two"
   TestAssertIs "go to a card by a function", the short name of this card, "Fourth"
   TestAssertIs "the card of the other background in it", sCounted, "Fifth"
   TestAssertIs "all cards are there afterwards", _Cards(), "5 Second Fifth"
   _TearDown
end TestAnotherBackgroundInAFunction
