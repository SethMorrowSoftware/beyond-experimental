script "CoreInterfaceOpenStacks"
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

-- The stacks that are open, in the order of their windows: the openStacks, the stacks,
-- the topStack, and what changes the order

constant kNames = "Open A,Open B,Open C,Open P,Open Q,Open M"

on TestSetup
   local tName
   repeat for each item tName in kNames
      create stack tName
      close stack tName
   end repeat
end TestSetup

on TestTeardown
   local tName
   repeat for each item tName in kNames
      if there is a stack tName then
         delete stack tName
      end if
   end repeat
   set the raisePalettes to true
end TestTeardown

-- The letters of the open stacks of this test, from the front to the back
private function _Order
   local tName, tOrder
   repeat for each line tName in the openStacks
      if tName is among the items of kNames then
         put char -1 of tName after tOrder
      end if
   end repeat
   return tOrder
end _Order

-- The letter of the top stack
private function _Top
   return char -2 of the topStack
end _Top

on TestTheOneThatOpensIsInFront
   topLevel stack "Open A"
   topLevel stack "Open B"
   topLevel stack "Open C"
   TestAssertIs "the last is the first", _Order(), "CBA"
   TestAssertIs "it is the top stack", _Top(), "C"
   topLevel stack "Open A"
   TestAssertIs "one that is open already comes to the front", _Order(), "ACB"
   TestAssertIs "that is the top stack then", _Top(), "A"
   go stack "Open B"
   TestAssertIs "with go too", _Order(), "BAC"
   go card 1 of stack "Open C"
   TestAssertIs "or to a card of it", _Order(), "CBA"
   set the title of stack "Open A" to "Other"
   set the defaultStack to "Open A"
   TestAssertIs "nothing else does that", _Order(), "CBA"
end TestTheOneThatOpensIsInFront

on TestTheOneThatCloses
   topLevel stack "Open A"
   topLevel stack "Open B"
   topLevel stack "Open C"
   close stack "Open B"
   TestAssertIs "one in the middle", _Order(), "CA"
   TestAssertIs "the top stack stays", _Top(), "C"
   close stack "Open C"
   TestAssertIs "the one in front", _Order(), "A"
   TestAssertIs "the next is the top stack", _Top(), "A"
   topLevel stack "Open C"
   delete stack "Open C"
   TestAssertIs "one that is deleted", _Order(), "A"
   TestAssertIs "the next is the top stack again", _Top(), "A"
   hide stack "Open A"
   TestAssertIs "one that is hidden is open", _Order(), "A"
end TestTheOneThatCloses

-- What _top-stacks.livecodescript says, in an engine of its own
private function _InAnotherEngine pWhat
   local tStack
   put the effective filename of me into tStack
   set the itemDelimiter to slash
   put "_top-stacks.livecodescript" into item -1 of tStack
   TestRunStack "-ui", tStack, pWhat
   return it
end _InAnotherEngine

on TestTheTopStack
   local tSaid, tOrders
   TestSkipIfNot "shell"
   TestSkipIf "standalone"
   -- (on Windows a stack that opens is behind the palettes)
   if the platform is "Win32" then
      put "PM,PAM,QPMA,QPM" into tOrders
   else
      put "MP,AMP,MQAP,MQP" into tOrders
   end if
   put _InAnotherEngine("all") into tSaid
   TestAssertIs "a palette, when there is nothing else", line 1 of tSaid, "a palette:P P"
   TestAssertIs "a modeless stack before it", line 2 of tSaid, "a modeless stack too:" & item 1 of tOrders && "M"
   TestAssertIs "a toplevel stack before both", line 3 of tSaid, "a toplevel stack too:" & item 2 of tOrders && "A"
   TestAssertIs "also when they are in front", line 4 of tSaid, "others in front of it:" & item 3 of tOrders && "A"
   TestAssertIs "then the modeless stack", line 5 of tSaid, "it closes:" & item 4 of tOrders && "M"
   TestAssertIs "then the palette in front", line 6 of tSaid, "the modeless stack closes:QP Q"
   TestAssertIs "the last one stays it", line 7 of tSaid, "nothing is open: P"
end TestTheTopStack

on TestWithANumber
   local i, tCount, tNames, tFound, tHowMany, tFiles
   topLevel stack "Open A"
   palette stack "Open P"
   topLevel stack "Open B"
   -- (The stack of the tests can be open too, and then topStack() tells its file)
   put openStacks() into tNames
   put the number of lines of tNames into tCount
   repeat with i = 1 to tCount
      if topStack(i) contains line i of tNames then
         put char -1 of line i of tNames after tFound
      end if
      if topStack(i) is not empty then
         add 1 to tHowMany
      end if
   end repeat
   if the platform is "Win32" then
      TestAssertIs "each, from the front to the back", char 1 to 3 of tFound, "PBA"
   else
      TestAssertIs "each, from the front to the back", char 1 to 3 of tFound, "BPA"
   end if
   TestAssertIs "all of them", tHowMany, tCount
   TestAssertIs "one more than there are", topStack(tCount + 1), empty
   TestAssertIs "the number 0 is the first", topStack(0), topStack(1)
   put stacks() into tFiles
   TestAssertIs "their files, one on a line", the number of lines of (tFiles & "x"), tCount
end TestWithANumber

on TestRaisePalettes
   TestSkipIfNot "platform", "linux"
   palette stack "Open P"
   topLevel stack "Open A"
   palette stack "Open Q"
   modeless stack "Open M"
   topLevel stack "Open B"
   TestAssertIs "before", _Order(), "BMQAP"
   set the raisePalettes to false
   TestAssertIs "when it becomes false", _Order(), "BMQAP"
   set the raisePalettes to true
   TestAssertIs "the palettes are in front, in the same order", _Order(), "QPBMA"
   TestAssertIs "the top stack stays", _Top(), "B"
   hide stack "Open P"
   topLevel stack "Open A"
   set the raisePalettes to true
   TestAssertIs "not one that is hidden", _Order(), "QAPBM"
end TestRaisePalettes

on TestRaisePalettesWithNothingElse
   TestSkipIfNot "shell"
   TestSkipIf "standalone"
   TestAssertIs "it goes on", line 1 of _InAnotherEngine("palettes"), "raised:QP Q"
end TestRaisePalettesWithNothingElse

-- On a Mac a sheet looks for the window that it belongs to
on TestASheetWithNothingElse
   TestSkipIfNot "shell"
   TestSkipIf "standalone"
   TestAssertIs "it opens and closes", line 1 of _InAnotherEngine("sheet"), "it has closed: A"
end TestASheetWithNothingElse

on TestAHandlerClosesOthers
   -- (closeStack and closeCard come while the stack leaves the list)
   local tScript
   topLevel stack "Open A"
   topLevel stack "Open B"
   topLevel stack "Open C"
   put "on closeStack" & return & "close stack" && quote & "Open B" & quote & return & "topLevel stack" && quote & "Open M" & quote & return & "end closeStack" into tScript
   set the script of stack "Open C" to tScript
   close stack "Open C"
   TestAssertIs "what is left", _Order(), "MA"
   TestAssertIs "the top stack", _Top(), "M"
end TestAHandlerClosesOthers
