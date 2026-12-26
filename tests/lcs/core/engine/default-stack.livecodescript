script "CoreEngineDefaultStack"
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

-- The defaultStack: the stack that "this stack", "card 1" and "field 1" are of when
-- a script names no stack. While a handler of an object in another stack runs it can
-- be that stack, and "go", "open" and "pop card" change it. What it is then, and
-- what it is afterwards, is written down here.

local sSeen, sButton

private function _Script
   local tScript, i
   repeat with i = 1 to the paramCount
      put param(i) & return after tScript
   end repeat
   return tScript
end _Script

-- Three stacks of two cards. "DefaultA" is the default. Card 1 of each has a button
-- whose handlers tell this script what the defaultStack is
private command _Setup
   local tName
   _TearDown
   lock messages
   repeat for each item tName in "DefaultC,DefaultB,DefaultA"
      create stack tName
      set the defaultStack to tName
      create card
      go card 1
      create button "Tell"
      set the script of button "Tell" to _Script( \
            "on tell pWhere", \
            "send" && quote & "Told" && quote & "&& the short name of this stack to" && the long id of me, \
            "end tell", \
            "on setTo pStack", "set the defaultStack to pStack", "tell", "end setTo", \
            "on goes pStack", "go stack pStack", "tell", "end goes", \
            "on deletes pStack", "delete stack pStack", "tell", "end deletes", \
            "function told pStack", "if pStack is not empty then set the defaultStack to pStack", "tell", "return 1", "end told", \
            "getProp uTold", "tell", "return 1", "end uTold", \
            "getProp uSet", "set the defaultStack to" && quote & "DefaultC" & quote, "tell", "return 1", "end uSet", \
            "setProp uTold", "tell", "end uTold", \
            "setProp uSet pStack", "set the defaultStack to pStack", "tell", "end uSet")
   end repeat
   put the long id of button "Tell" of card 1 of stack "DefaultB" into sButton
   unlock messages
   put empty into sSeen
end _Setup

private command _TearDown
   local tName
   lock messages
   repeat for each item tName in "DefaultD,DefaultC,DefaultB,DefaultA"
      repeat while there is a stack tName
         delete stack tName
      end repeat
   end repeat
   unlock messages
end _TearDown

on Told pStack
   put char -1 of pStack after sSeen
end Told

-- What the handlers saw, and what it is now: "B,A" is DefaultB in the handler, DefaultA after it
private function _Seen
   local tSeen
   put sSeen & comma & char -1 of the short name of this stack into tSeen
   put empty into sSeen
   return tSeen
end _Seen

on TestWhatHasNoStack
   -- These are looked for in the defaultStack
   _Setup
   set the name of card 2 of stack "DefaultB" to "Only in B"
   TestAssertIs "this stack", the short name of this stack, "DefaultA"
   TestAssertIs "the property", the short name of the defaultStack, "DefaultA"
   TestAssert "this card", the long id of this card is the long id of card 1 of stack "DefaultA"
   TestAssert "a card by number", the long id of card 2 is the long id of card 2 of stack "DefaultA"
   TestAssertIs "a card by name", there is a card "Only in B", false
   set the defaultStack to "DefaultB"
   TestAssertIs "this stack when another is the default", the short name of this stack, "DefaultB"
   TestAssert "a card by number then", the long id of card 2 is the long id of card 2 of stack "DefaultB"
   TestAssertIs "a card by name then", there is a card "Only in B", true
   _TearDown
end TestWhatHasNoStack

on TestInAMessage
   _Setup
   send "tell" to sButton
   TestAssertIs "send", _Seen(), "B,A"
   dispatch "tell" to sButton
   TestAssertIs "dispatch", _Seen(), "B,A"
   dispatch function "told" to sButton
   TestAssertIs "dispatch function", _Seen(), "B,A"
   call "tell" of sButton
   TestAssertIs "call: it stays the caller's", _Seen(), "A,A"
   get value("told()", sButton)
   TestAssertIs "value: it stays the caller's", _Seen(), "A,A"
   get the uTold of sButton
   TestAssertIs "getProp", _Seen(), "B,A"
   set the uTold of sButton to 1
   TestAssertIs "setProp", _Seen(), "B,A"
   do "get value(" & quote & "the short name of this stack" & quote & ")"
   TestAssertIs "do and value of an expression", it, "DefaultA"
   global gDefaultStackTest
   send "global gDefaultStackTest; put the short name of this stack into gDefaultStackTest" to sButton
   TestAssertIs "send of statements: it stays the caller's", gDefaultStackTest, "DefaultA"
   _TearDown
end TestInAMessage

on TestAHandlerSetsIt
   -- After "send" and "dispatch" it stays what the handler set. After the others it
   -- is the caller's again
   _Setup
   send "setTo DefaultC" to sButton
   TestAssertIs "send", _Seen(), "C,C"
   _Setup
   send "setTo DefaultB" to sButton
   TestAssertIs "send, to the stack that it was for the handler", _Seen(), "B,A"
   dispatch "setTo" to sButton with "DefaultC"
   TestAssertIs "dispatch", _Seen(), "C,C"
   _Setup
   dispatch function "told" to sButton with "DefaultC"
   TestAssertIs "dispatch function", _Seen(), "C,C"
   _Setup
   call "setTo DefaultC" of sButton
   TestAssertIs "call", _Seen(), "C,A"
   get value("told(" & quote & "DefaultC" & quote & ")", sButton)
   TestAssertIs "value: it stays as set", _Seen(), "C,C"
   _Setup
   get the uSet of sButton
   TestAssertIs "getProp", _Seen(), "C,A"
   set the uSet of sButton to "DefaultC"
   TestAssertIs "setProp", _Seen(), "C,A"
   _TearDown
end TestAHandlerSetsIt

on TestAHandlerGoes
   _Setup
   send "goes DefaultC" to sButton
   TestAssertIs "send", _Seen(), "C,C"
   _Setup
   dispatch "goes" to sButton with "DefaultC"
   TestAssertIs "dispatch", _Seen(), "C,C"
   _Setup
   call "goes DefaultC" of sButton
   TestAssertIs "call", _Seen(), "C,A"
   _TearDown
end TestAHandlerGoes

on TestAHandlerDeletesIt
   -- The caller's can't come back when it is gone
   _Setup
   send "deletes DefaultA" to sButton
   TestAssertIs "send", _Seen(), "B,B"
   _Setup
   dispatch "deletes" to sButton with "DefaultA"
   TestAssertIs "dispatch", _Seen(), "B,B"
   _Setup
   call "deletes DefaultA" of sButton
   get _Seen()
   TestAssert "call: another stack takes its place", char 1 of it is char -1 of it and char 1 of it is not "A"
   _Setup
   send "deletes DefaultC" to sButton
   TestAssertIs "send, and a third stack goes", _Seen(), "B,A"
   _TearDown
end TestAHandlerDeletesIt

-- What it is after a statement: "A" when it did not change
private function _After pStatement
   _Setup
   do pStatement
   return char -1 of the short name of this stack
end _After

on TestGoing
   local tB
   put "stack" && quote & "DefaultB" & quote into tB
   TestAssertIs "go", _After("go" && tB), "B"
   TestAssertIs "go to a card", _After("go card 2 of" && tB), "B"
   TestAssertIs "go invisible", _After("go invisible" && tB), "B"
   TestAssertIs "open", _After("open" && tB), "B"
   TestAssertIs "go in the window of another", _After("go" && tB && "in window" && quote & "DefaultA" & quote), "B"
   TestAssertIs "go as modeless", _After("go" && tB && "as modeless"), "A"
   TestAssertIs "go as palette", _After("go" && tB && "as palette"), "A"
   TestAssertIs "topLevel", _After("topLevel" && tB), "A"
   TestAssertIs "modeless", _After("modeless" && tB), "A"
   TestAssertIs "palette", _After("palette" && tB), "A"
   TestAssertIs "go, then close", _After("go" && tB & return & "close" && tB), "B"
   TestAssertIs "pop card", _After("push card 2 of" && tB & return & "pop card"), "B"
   TestAssertIs "pop card into", _After("push card 2 of" && tB & return & "pop card into tCard"), "A"
   _TearDown
end TestGoing

on TestWhatLeavesItAsItIs
   local tB
   put "stack" && quote & "DefaultB" & quote into tB
   TestAssertIs "create stack", _After("create stack" && quote & "DefaultD" & quote), "A"
   TestAssertIs "clone stack", _After("clone" && tB & return & "delete it"), "A"
   TestAssertIs "clone card", _After("clone card 1 of" && tB), "A"
   TestAssertIs "copy card", _After("copy card 1 of" && tB && "to stack" && quote & "DefaultC" & quote), "A"
   TestAssertIs "sort cards", _After("sort cards of" && tB && "by the short name of this stack"), "A"
   TestAssertIs "find", _After("find" && quote & "x" & quote && "in" && tB), "A"
   TestAssertIs "show cards", _After("show 2 cards"), "A"
   TestAssertIs "revert", _After("revert" && tB), "A"
   TestAssertIs "delete another stack", _After("delete" && tB), "A"
   TestAssertIs "subwindow and close", _After("topLevel" && tB & return & "close" && tB), "A"
   _TearDown
end TestWhatLeavesItAsItIs

function Seeing pWhat
   put char -1 of the short name of this stack after sSeen
   return pWhat
end Seeing

on TestWhileCardsAreSorted
   -- The function is called with the stack whose cards they are, and with its card
   local tB
   _Setup
   sort cards of stack "DefaultB" by Seeing(the short id of this card)
   TestAssertIs "sort cards", _Seen(), "BB,A"
   set the defaultStack to "DefaultB"
   mark cards where Seeing(true)
   TestAssertIs "mark cards", _Seen(), "BB,B"
   _TearDown
end TestWhileCardsAreSorted

on TestInTheMessagesOfTheEngine
   -- openCard, closeStack and so on: the stack that they are sent to
   local tScript
   _Setup
   put _Script("on openCard", "send" && quote & "Told" && quote & "&& the short name of this stack to" && the long id of me, "end openCard") into tScript
   close stack "DefaultB"
   set the script of stack "DefaultB" to tScript
   topLevel stack "DefaultB"
   TestAssertIs "openCard of a stack that opens", _Seen(), "B,A"
   close stack "DefaultB"
   put _Script("on newButton", "send" && quote & "Told" && quote & "&& the short name of this stack to" && the long id of me, "end newButton") into tScript
   set the script of stack "DefaultB" to tScript
   create button in card 1 of stack "DefaultB"
   TestAssertIs "newButton in another stack", _Seen(), "B,A"
   _TearDown
end TestInTheMessagesOfTheEngine

on TestTheTopStack
   -- The topStack is the stack in front, not the default one
   _Setup
   set the defaultStack to "DefaultC"
   topLevel stack "DefaultB"
   TestAssertIs "the topStack", char -1 of the short name of the topStack, "B"
   topLevel stack "DefaultA"
   TestAssertIs "when another opens", char -1 of the short name of the topStack, "A"
   topLevel stack "DefaultB"
   TestAssertIs "when one that is open comes to the front", char -1 of the short name of the topStack, "B"
   close stack "DefaultB"
   TestAssertIs "when it closes", char -1 of the short name of the topStack, "A"
   delete stack "DefaultA"
   TestAssertIs "the default stack is the same", _Seen(), ",C"

   -- When the default stack is deleted, the stack in front is the default one
   _Setup
   topLevel stack "DefaultA"
   topLevel stack "DefaultB"
   topLevel stack "DefaultC"
   set the defaultStack to "DefaultC"
   delete stack "DefaultC"
   TestAssertIs "the topStack is the next one", char -1 of the short name of the topStack, "B"
   TestAssertIs "and it is the default stack", _Seen(), ",B"
   delete stack "DefaultA"
   TestAssertIs "another one goes: the topStack", char -1 of the short name of the topStack, "B"
   TestAssertIs "and the default stack", _Seen(), ",B"
   _TearDown
end TestTheTopStack

-- Tries to make a stack in DefaultB, which is in another stack itself. With DefaultC in
-- front and DefaultA as the default stack
private function _MakeOneThatCannotBe pHandler, pStatement
   local tError
   _Setup
   if pHandler is not empty then
      set the script of button 1 of card 1 of stack "DefaultC" to _Script("on" && pHandler, pStatement, \
            "send" && quote & "Told" && quote & "&& the short name of this stack to" && the long id of me, "pass" && pHandler, "end" && pHandler)
      insert the script of button 1 of card 1 of stack "DefaultC" into front
   end if
   set the mainStack of stack "DefaultB" to "DefaultA"
   topLevel stack "DefaultC"
   set the defaultStack to "DefaultA"
   put "no error" into tError
   try
      create stack "DefaultD" in stack "DefaultB"
   catch tError
   end try
   if pHandler is not empty then
      remove the script of button 1 of card 1 of stack "DefaultC" from front
   end if
   return tError
end _MakeOneThatCannotBe

on TestAStackThatCannotBeMade
   local tOpen
   TestAssert "a stack in a stack that is in another one", TestErrorMatches(_MakeOneThatCannotBe(), "EE_STACK_NOTMAINSTACK")
   put the openStacks into tOpen
   TestAssertIs "the default stack is the same", char -1 of the short name of this stack, "A"
   TestAssertIs "there is no new stack", there is a stack "DefaultD", false
   TestAssertIs "and none is left open", line 1 of tOpen, "DefaultC"
   _TearDown
end TestAStackThatCannotBeMade

on TestAHandlerDeletesAStackThatCannotBeMade
   local tHandler
   repeat for each item tHandler in "openStack,openCard,closeCard,closeStack"
      get _MakeOneThatCannotBe(tHandler, "delete this stack")
      TestAssertIs tHandler && "deletes it", there is a stack "DefaultD", false
      TestAssertIs tHandler & ": the default stack is the same", char -1 of the short name of this stack, "A"
      TestAssertIs tHandler & ": what is in front", line 1 of the openStacks, "DefaultC"
   end repeat
   _TearDown
end TestAHandlerDeletesAStackThatCannotBeMade
