script "CoreFieldFieldInUse"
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

-- Which field has the selection (the selectedField), was clicked last (the
-- clickField) and has the text that find found (the foundField), and when it
-- stops being it. What the functions say about the text in it is in
-- tests/lcs/core/interface/interface and interfaceui.
--
-- The stack "Fields" has the card "one" with the fields "a" to "d", and the
-- card "two" with the field "far".

constant kStack = "Fields"

on TestSetup
   lock messages
   create stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to 100,100,500,400
   set the name of card 1 to "one"
   _MakeField "a", "10,10,190,90", "alpha beta"
   _MakeField "b", "10,100,190,180", "beta gamma"
   _MakeField "c", "200,10,390,90", "gamma" & return & "delta"
   _MakeField "d", "200,100,390,180", "delta epsilon"
   create card "two"
   _MakeField "far", "10,10,190,90", "distant alpha"
   go card "one" of stack kStack
   choose browse tool
   unlock messages
end TestSetup

on TestTeardown
   lock messages
   if there is a stack "In front" then delete stack "In front"
   if there is a stack kStack then delete stack kStack
   unlock messages
end TestTeardown

private command _MakeField pName, pRect, pText
   create field pName
   set the rect of field pName to pRect
   set the text of field pName to pText
end _MakeField

-- The short name of the field that a function gives, or empty
private function _Name pField
   if pField is empty then return empty
   set the defaultStack to kStack
   return the short name of pField
end _Name

private command _CheckSelected pDescription, pName
   TestAssertIs pDescription, _Name(the selectedField), pName
end _CheckSelected

private command _CheckClicked pDescription, pName
   TestAssertIs pDescription, _Name(the clickField), pName
end _CheckClicked

private command _CheckFound pDescription, pName, pText
   TestAssertIs pDescription, _Name(the foundField) & "," & the foundText, pName & "," & pText
end _CheckFound

on TestSelectedFieldIsTheOneWithTheSelection
   set the defaultStack to kStack
   select empty
   _CheckSelected "nothing is selected", empty
   select text of field "a"
   _CheckSelected "all of the text", "a"
   select word 2 of field "b"
   _CheckSelected "a word of another one", "b"
   select after field "a"
   _CheckSelected "an insertion point", "a"
   focus on field "b"
   _CheckSelected "the focus", "b"

   set the lockText of field "a" to true
   select word 1 of field "a"
   _CheckSelected "a locked field", "a"
   set the listBehavior of field "c" to true
   set the lockText of field "c" to true
   select line 2 of field "c"
   _CheckSelected "a line of a list", "c"
   select empty
   _CheckSelected "select empty", empty

   select word 1 of field "b"
   set the traversalOn of field "d" to false
   select word 1 of field "d"
   _CheckSelected "one that cannot have the focus leaves it where it is", "b"
end TestSelectedFieldIsTheOneWithTheSelection

on TestSelectedFieldUntilItGoes
   set the defaultStack to kStack
   select word 1 of field "a"
   set the text of field "a" to "another text"
   _CheckSelected "it stays when its text is replaced", "a"
   hide field "a"
   _CheckSelected "an insertion point goes when it is hidden", empty
   show field "a"
   select word 1 of field "a"
   hide field "a"
   _CheckSelected "selected text does not", "a"
   show field "a"
   select field "b"
   _CheckSelected "not when a field is selected as an object", empty

   choose browse tool
   select word 1 of field "a"
   go card "two" of stack kStack
   _CheckSelected "not on another card", empty
   go card "one" of stack kStack
   _CheckSelected "nor when its card comes back", empty
   select word 1 of field "a"
   delete field "a"
   _CheckSelected "not when it is deleted", empty
   select word 1 of field "b"
   close stack kStack
   _CheckSelected "not when its stack is closed", empty
end TestSelectedFieldUntilItGoes

on TestFoundFieldIsTheOneFoundLast
   set the defaultStack to kStack
   find "alpha"
   _CheckFound "a word", "a", "alpha"
   find "delta"
   _CheckFound "in another field", "c", "delta"
   find "delta"
   _CheckFound "the next one", "d", "delta"
   find "delta"
   _CheckFound "then on the other cards, where there is none", empty, empty
   find "beta" in field "b"
   _CheckFound "in a field that is named", "b", "beta"
   select word 1 of field "c"
   _CheckFound "it stays when another field has the selection", "b", "beta"
   _CheckSelected "which is not the found one", "c"

   find "nowhere"
   _CheckFound "nothing is found", empty, empty
   find "beta" in field "b"
   find empty
   _CheckFound "find empty", empty, empty
   find "beta" in field "b"
   find "distant"
   _CheckFound "on another card", "far", "distant"
   TestAssertIs "find goes to it", the short name of this card of stack kStack, "two"
end TestFoundFieldIsTheOneFoundLast

on TestFoundFieldUntilItGoes
   set the defaultStack to kStack
   find "beta" in field "b"
   set the text of field "b" to "beta again"
   _CheckFound "not when its text is replaced", empty, empty
   find "beta" in field "b"
   hide field "b"
   _CheckFound "it stays when it is hidden", "b", "beta"
   go card "two" of stack kStack
   _CheckFound "not on another card", empty, empty
   go card "one" of stack kStack
   _CheckFound "nor when its card comes back", empty, empty
   find "beta" in field "b"
   delete field "b"
   _CheckFound "not when it is deleted", empty, empty
   find "alpha"
   close stack kStack
   _CheckFound "not when its stack is closed", empty, empty
end TestFoundFieldUntilItGoes

-- The handlers of the card messages when find goes to another card
private command _FindWith pMessage, pAction, pName, pText, pCard
   local tScript, tWhat
   put pMessage && pAction into tWhat
   replace return with "; " in tWhat
   if there is a stack "In front" then
      lock messages
      delete stack "In front"
      delete stack kStack
      unlock messages
      TestSetup
   end if
   set the defaultStack to kStack
   create invisible stack "In front"
   put "global gFieldInUseCalled" & return & "on" && pMessage & return & \
         "if the short name of the owner of the target is not" && quote & kStack & quote & \
         "or gFieldInUseCalled then exit" && pMessage & return & \
         "put true into gFieldInUseCalled" & return & pAction & return & "end" && pMessage & return into tScript
   global gFieldInUseCalled
   put false into gFieldInUseCalled
   set the script of stack "In front" to tScript
   insert script of stack "In front" into front
   set the defaultStack to kStack
   find "distant"
   TestAssertIs tWhat & ": the result", the result, empty
   remove script of stack "In front" from front
   TestAssert tWhat & ": the handler was called", gFieldInUseCalled
   _CheckFound tWhat, pName, pText
   if there is a stack kStack then
      TestAssertIs tWhat & ": the card", the short name of this card of stack kStack, pCard
   else
      TestAssertIs tWhat & ": the card", empty, pCard
   end if
end _FindWith

on TestFindWithHandlersThatDoNothingToIt
   local tMessage
   repeat for each item tMessage in "closeCard,preOpenCard,openCard"
      _FindWith tMessage, "get 1", "far", "distant", "two"
      _FindWith tMessage, "find empty", "far", "distant", "two"
      _FindWith tMessage, "find " & quote & "alpha" & quote & " in field " & quote & "far" & quote & \
            " of card " & quote & "two" & quote, "far", "alpha", "two"
   end repeat
   _FindWith "closeCard", "find " & quote & "alpha" & quote & " in field " & quote & "a" & quote & \
         " of card " & quote & "one" & quote, "far", "distant", "two"
end TestFindWithHandlersThatDoNothingToIt

-- These ended the engine: it went on with the field that was found
on TestFindWhoseHandlersDeleteTheField
   local tMessage, tDelete
   put "delete field" && quote & "far" & quote && "of card" && quote & "two" & quote into tDelete
   repeat for each item tMessage in "closeCard,preOpenCard,openCard"
      _FindWith tMessage, tDelete, empty, empty, "two"
      _FindWith tMessage, tDelete & return & "wait 0 with messages", empty, empty, "two"
   end repeat
end TestFindWhoseHandlersDeleteTheField

on TestFindWhoseHandlersGoElsewhere
   local tMessage, tGo
   put "go card" && quote & "one" & quote && "of stack" && quote & kStack & quote into tGo
   repeat for each item tMessage in "preOpenCard,openCard"
      _FindWith tMessage, tGo, empty, empty, "one"
      _FindWith tMessage, tGo & return & "delete card" && quote & "two" & quote, empty, empty, "one"
      _FindWith tMessage, "find" && quote & "gamma" & quote && "in field" && quote & "b" & quote && \
            "of card" && quote & "one" & quote, "b", "gamma", "one"
      _FindWith tMessage, tGo & return & "find" && quote & "gamma" & quote, "b", "gamma", "one"
   end repeat
   _FindWith "closeCard", "create card" && quote & "new" & quote, empty, empty, "new"
end TestFindWhoseHandlersGoElsewhere

on TestFindWhoseHandlersDeleteTheStack
   _FindWith "closeCard", "delete stack" && quote & kStack & quote, empty, empty, empty
end TestFindWhoseHandlersDeleteTheStack

on TestClickFieldIsTheOneClickedLast
   TestSkipIfNot "ui"
   TestSkipIf "platform", "Web"

   set the defaultStack to kStack
   click at the loc of field "a"
   _CheckClicked "a click", "a"
   _CheckSelected "it has the insertion point too", "a"
   set the traversalOn of field "d" to false
   click at the loc of field "d"
   _CheckClicked "in one that cannot have the focus", "d"
   _CheckSelected "which stays where it was", "a"
   click button 3 at the loc of field "b"
   _CheckClicked "with the right button", "b"
   click at 395,295
   _CheckClicked "next to the fields", empty

   click at the loc of field "a"
   set the text of field "a" to "another text"
   _CheckClicked "not when its text is replaced", empty
   click at the loc of field "a"
   go card "two" of stack kStack
   _CheckClicked "not on another card", empty
   go card "one" of stack kStack
   click at the loc of field "a"
   delete field "a"
   _CheckClicked "not when it is deleted", empty
   click at the loc of field "b"
   close stack kStack
   _CheckClicked "not when its stack is closed", empty
end TestClickFieldIsTheOneClickedLast
