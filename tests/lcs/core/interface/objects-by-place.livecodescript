script "CoreInterfaceObjectsByPlace"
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
Objects that a script names by where they are: the cards of a background, the parts of
a group by their order, a stack made with a group of another one, what is selected, and
a control that goes out of its group.
*/

constant kStacks = "ObjectsByPlace,ObjectsByPlace2"

on TestSetup
   create invisible stack "ObjectsByPlace"
   set the defaultStack to "ObjectsByPlace"
   create group "Shared"
   set the backgroundBehavior of group "Shared" to true
   create button "First" in group "Shared"
   create field "Words" in group "Shared"
   create button "Second" in group "Shared"
   set the sharedText of field "Words" to true
   set the name of this card to "One"
   create card "Two"
   create card "Three"
   remove group "Shared" from this card
   create button "Alone"
end TestSetup

on TestTeardown
   repeat for each item tStack in kStacks
      if there is a stack tStack then delete stack tStack
   end repeat
end TestTeardown

private command __AssertRefused pLine, pName, pWhat
   local tError
   try
      do pLine
   catch tError
   end try
   TestAssert pWhat, TestErrorMatches(tError, pName)
end __AssertRefused

on TestCardsOfABackground
   set the defaultStack to "ObjectsByPlace"
   TestAssertIs "by name", the name of card "Two" of background "Shared", "card" && quote & "Two" & quote
   TestAssertIs "by id", the name of card id (the short id of card "Two") of background "Shared", \
         "card" && quote & "Two" & quote
   TestAssertIs "by number", the name of card 1 of background "Shared", "card" && quote & "One" & quote
   TestAssertIs "the last", the name of the last card of background "Shared", "card" && quote & "Two" & quote
   TestAssertIs "how many", the number of cards of background "Shared", 2
   TestAssertIs "of a background by number", the name of card 2 of background 1, "card" && quote & "Two" & quote
   TestAssertIs "of the first background of a stack", \
         the name of card 2 of the first background of stack "ObjectsByPlace", "card" && quote & "Two" & quote
   TestAssertIs "of a background by id", \
         the name of card 2 of background id (the short id of group "Shared" of card 1), \
         "card" && quote & "Two" & quote
   __AssertRefused "get the name of card 3 of background" && quote & "Shared" & quote, \
         "EE_CHUNK_NOCARD", "more than it has"
   -- (by its name or id a card is found whether it has the background or not)
   TestAssertIs "a card without the background", the name of card "Three" of background "Shared", \
         "card" && quote & "Three" & quote
end TestCardsOfABackground

on TestPartsOfAGroupByOrder
   set the defaultStack to "ObjectsByPlace"
   TestAssertIs "the first button", the short name of the first button of group "Shared" of card 1, "First"
   TestAssertIs "the last button", the short name of the last button of group "Shared" of card 1, "Second"
   TestAssertIs "any field", the short name of any field of group "Shared" of card 1, "Words"
end TestPartsOfAGroupByOrder

on TestAStackMadeWithAGroup
   set the text of field "Words" of group "Shared" of card 1 of stack "ObjectsByPlace" to "of the group"
   create invisible stack "ObjectsByPlace2" with group "Shared" of card 1 of stack "ObjectsByPlace"
   TestAssertIs "its group", the short name of group 1 of stack "ObjectsByPlace2", "Shared"
   TestAssertIs "what is in it", the number of controls of group 1 of stack "ObjectsByPlace2", 3
   TestAssertIs "the text", the text of field 1 of stack "ObjectsByPlace2", "of the group"
   TestAssertIs "it is not visible", the visible of stack "ObjectsByPlace2", false
   TestAssertIs "the other stack keeps the group", \
         the number of controls of group "Shared" of card 1 of stack "ObjectsByPlace", 3
end TestAStackMadeWithAGroup

on TestTextPutIntoAButton
   set the defaultStack to "ObjectsByPlace"
   put "two" into button "Alone"
   TestAssertIs "into", the text of button "Alone", "two"
   put "one " before button "Alone"
   put " three" after button "Alone"
   TestAssertIs "before and after", button "Alone", "one two three"
   put "2" into word 2 of button "Alone"
   TestAssertIs "into a word", button "Alone", "one 2 three"
   put empty into button "Alone"
   TestAssertIs "empty", the text of button "Alone", empty
end TestTextPutIntoAButton

-- In LiveCode "put unicode" into a whole field frees the text twice, which ends the
-- engine or damages what is in its memory
on TestUnicodePutIntoAField
   local tAlpha, tBeta
   put numToCodepoint(0x3B1) into tAlpha
   put numToCodepoint(0x3B2) into tBeta
   set the defaultStack to "ObjectsByPlace"
   create field "Greek"
   repeat 20 times
      put unicode textEncode(tAlpha & "bc", "UTF-16") into field "Greek"
   end repeat
   TestAssertIs "into", field "Greek", tAlpha & "bc"
   put unicode textEncode(tBeta, "UTF-16") after field "Greek"
   put unicode textEncode(tBeta, "UTF-16") before field "Greek"
   TestAssertIs "before and after", field "Greek", tBeta & tAlpha & "bc" & tBeta
   put unicode textEncode(tAlpha, "UTF-16") into char 3 to 4 of field "Greek"
   TestAssertIs "into a part", field "Greek", tBeta & tAlpha & tAlpha & tBeta
end TestUnicodePutIntoAField

on TestSelectedObjects
   set the defaultStack to "ObjectsByPlace"
   go card "Three"
   choose pointer tool
   select empty
   __AssertRefused "get the name of the selectedObject", "EE_CHUNK_NOTARGET", "nothing is selected"
   select button "Alone"
   TestAssertIs "a button", the short name of the selectedObject, "Alone"
   create image "Picture"
   select image "Picture"
   TestAssertIs "an image", the short name of the selectedObject, "Picture"
   select empty
   choose browse tool
end TestSelectedObjects

on TestRelayerBesideTheGroup
   set the defaultStack to "ObjectsByPlace"
   go card "Three"
   create group "Box"
   create button "Inside" in group "Box"
   create button "Behind"
   create button "InFront"
   relayer button "InFront" after group "Box"
   relayer button "Behind" before group "Box"

   relayer button "Inside" before owner
   TestAssertIs "before: its owner is the card", the short name of the owner of button "Inside", "Three"
   TestAssertIs "before: just below the group", the layer of button "Inside", the layer of group "Box" - 1

   relayer button "Inside" to front of group "Box"
   TestAssertIs "in the group again", the short name of the owner of button "Inside", "Box"
   relayer button "Inside" after owner
   TestAssertIs "after: its owner is the card", the short name of the owner of button "Inside", "Three"
   TestAssertIs "after: just above the group", the layer of button "Inside", the layer of group "Box" + 1

   __AssertRefused "relayer button" && quote & "Inside" & quote && "before owner", \
         "EE_RELAYER_TARGETNOTCONTROL", "a control of the card stays"
end TestRelayerBesideTheGroup
