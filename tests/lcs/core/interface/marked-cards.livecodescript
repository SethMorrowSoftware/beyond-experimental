script "CoreInterfaceMarkedCards"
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
The commands that mark cards: a card, all of them, those where something is so, and those
where a text is found. (Going from one marked card to the next is in show-cards.)
*/

constant kStack = "CoreInterfaceMarkedCardsTest"

on TestSetup
   create invisible stack kStack
   set the defaultStack to kStack
   set the name of this card to "one"
   __AddIntro "apple pie"
   create card "two"
   __AddIntro "banana split"
   create card "three"
   __AddIntro "apple tart"
   go to card "two"
end TestSetup

on TestTearDown
   if there is a stack kStack then
      delete stack kStack
   end if
end TestTearDown

private command __AddIntro pText
   create field "Intro"
   put pText into field "Intro"
end __AddIntro

private function __Marked
   local tCard, tMarked
   repeat with tCard = 1 to the number of cards
      if the mark of card tCard then
         put the short name of card tCard & space after tMarked
      end if
   end repeat
   return word 1 to -1 of tMarked
end __Marked

on TestMarkACard
   local tError
   set the defaultStack to kStack
   mark card "three"
   TestAssertIs "a card by its name", __Marked(), "three"
   TestAssertIs "the number of marked cards", the number of marked cards, 1
   mark this card
   mark card 1
   TestAssertIs "others stay marked", __Marked(), "one two three"
   unmark card "two"
   unmark card "two"
   TestAssertIs "unmark, twice", __Marked(), "one three"
   TestAssertIs "marked cards have numbers", the short name of marked card 2, "three"

   try
      mark card "nowhere"
   catch tError
   end try
   TestAssert "a card that is not there", TestErrorMatches(tError, "EE_CHUNK_NOCARD")
   put empty into tError
   try
      unmark field "Intro" of card 1
   catch tError
   end try
   TestAssert "a field is no card", TestErrorMatches(tError, "EE_MARK_BADCARD")
   TestAssertIs "which leaves the marks", __Marked(), "one three"
end TestMarkACard

on TestMarkAllCards
   set the defaultStack to kStack
   mark all cards
   TestAssertIs "mark", __Marked(), "one two three"
   unmark all cards
   TestAssertIs "unmark", __Marked(), empty
   TestAssertIs "the number of marked cards", the number of marked cards, 0
end TestMarkAllCards

on TestMarkWhere
   set the defaultStack to kStack
   mark cards where field "Intro" contains "apple"
   TestAssertIs "what a field has", __Marked(), "one three"
   TestAssertIs "the card that is shown stays", the short name of this card, "two"
   unmark cards where the number of this card is 3
   TestAssertIs "each card is this card in turn", __Marked(), "one"
   mark cards where the short name of this card is "two"
   TestAssertIs "those that were marked stay so", __Marked(), "one two"
   mark cards where "neither true nor false"
   TestAssertIs "what is not true marks none", __Marked(), "one two"
end TestMarkWhere

-- A card without the field that the condition is about is left out. The condition is not
-- looked at any more for the cards after it
on TestMarkWhereACardHasNoSuchField
   set the defaultStack to kStack
   delete field "Intro" of card "two"
   mark cards where field "Intro" contains "apple"
   TestAssertBroken "the cards after one without the field", __Marked() is "one three", \
         "an error for one card ends the marking for all the cards after it"
   unmark all cards
   mark cards where there is a field "Intro" and field "Intro" contains "apple"
   TestAssertIs "when the condition asks for the field first", __Marked(), "one three"
end TestMarkWhereACardHasNoSuchField

on TestMarkByFinding
   set the defaultStack to kStack
   mark cards by finding "apple"
   TestAssertIs "a word", __Marked(), "one three"
   TestAssertIs "the card that is shown stays", the short name of this card, "two"
   TestAssertIs "nothing is found after it", the foundText, empty
   unmark cards by finding "tart"
   TestAssertIs "unmark", __Marked(), "one"
   unmark all cards

   mark cards by finding "ap ta"
   TestAssertIs "the starts of two words", __Marked(), "three"
   unmark all cards
   mark cards by finding chars "an"
   TestAssertIs "chars, anywhere in a word", __Marked(), "two"
   unmark all cards
   mark cards by finding word "split"
   TestAssertIs "word, a whole one", __Marked(), "two"
   unmark all cards
   mark cards by finding word "appl"
   TestAssertIs "word, and not its start", __Marked(), empty
   mark cards by finding string "le t"
   TestAssertIs "string, over a space", __Marked(), "three"
   unmark all cards
   mark cards by finding whole "apple pie" in field "Intro"
   TestAssertIs "whole, in a field", __Marked(), "one"
   mark cards by finding "apple" in field "Nowhere"
   TestAssertIs "in a field that is not there", __Marked(), "one"
end TestMarkByFinding

--------------------------------------------------------------------------------
-- Sorting the cards, all of them or the marked ones

private function __Order
   local tCard, tOrder
   repeat with tCard = 1 to the number of cards
      put the short name of card tCard & space after tOrder
   end repeat
   return word 1 to -1 of tOrder
end __Order

on TestSortCards
   set the defaultStack to kStack
   sort cards descending by field "Intro"
   TestAssertIs "by a field", __Order(), "two three one"
   TestAssertIs "it goes to the first card", the short name of this card, "two"
   sort cards by the short name of this card
   TestAssertIs "by their names", __Order(), "one three two"
   sort cards numeric by the number of chars of word 2 of field "Intro"
   TestAssertIs "by a number", __Order(), "one three two"
   mark card "two"
   mark card "three"
   sort marked cards descending by the short name of this card
   TestAssertIs "marked cards, after those that are not", __Order(), "two three one"
end TestSortCards

on TestSortCardsWhenOneHasNoSuchField
   set the defaultStack to kStack
   delete field "Intro" of card "one"
   put "zebra" into field "Intro" of card "two"
   -- (It looks at the card that is shown first, and then at those after it)
   go to card "one"
   sort cards by field "Intro"
   TestAssertBroken "a card without the field comes first, the others in their order", \
         __Order() is "one three two", \
         "after an error for one card, all cards that come after it are taken for empty"
end TestSortCardsWhenOneHasNoSuchField
