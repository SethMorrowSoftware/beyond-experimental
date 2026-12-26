script "CoreFieldUndoTypedOver"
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

-- Undo after typing over selected text takes out what was typed and brings
-- the selected text back. Whether it did depended on what the memory had
-- held before: in the first test here, OXT-Beyond 0.2.10 left the text out
-- about 30 times of 40, and LiveCode 9.6.3 3 or 4 times. So each test does it
-- often.

constant kText = "The quick brown fox jumps over the lazy dog"

private command setUpField
   set the typingRate to 0
   create stack "TestStack"
   set the defaultStack to "TestStack"
   create field "Test"
   focus on field "Test"
end setUpField

on TestTeardown
   if there is a stack "TestStack" then delete stack "TestStack"
end TestTeardown

on TestUndoTypedOverASelection
   TestSkipIfNot "wait"
   local tFrom, tTo, tWrongText, tWrongSelection, tWrongAgain
   setUpField
   put 0 into tWrongText
   put 0 into tWrongSelection
   put 0 into tWrongAgain
   repeat with tFrom = 1 to 40
      put tFrom + tFrom mod 7 into tTo
      put kText into field "Test"
      select char tFrom to tTo of field "Test"
      type "x"
      if tFrom mod 2 is 0 then type "y"
      undo
      if the text of field "Test" is not kText then add 1 to tWrongText
      if the selectedText is not char tFrom to tTo of kText then add 1 to tWrongSelection
      undo
      if char tFrom of field "Test" is not "x" or the length of field "Test" >= the length of kText + 2 then add 1 to tWrongAgain
   end repeat
   TestAssertIs "Undo that did not bring the text back", tWrongText, 0
   TestAssertIs "Undo that did not select it", tWrongSelection, 0
   TestAssertIs "a second Undo that did not put the typed text back", tWrongAgain, 0
end TestUndoTypedOverASelection

on TestUndoTypedOverMoreLines
   TestSkipIfNot "wait"
   local tText, tFrom, tWrong
   setUpField
   put "The quick" & return & "brown fox jumps" & return & "over the lazy dog" into tText
   put 0 into tWrong
   repeat with tFrom = 1 to 9
      put tText into field "Test"
      select char tFrom to 28 + tFrom of field "Test"
      type "x"
      if the number of lines of field "Test" is not 1 then add 1 to tWrong
      undo
      if the text of field "Test" is not tText then add 1 to tWrong
   end repeat
   TestAssertIs "Undo that did not bring the lines back", tWrong, 0
end TestUndoTypedOverMoreLines

-- A char that Backspace takes out comes back with what is typed after it
on TestUndoTypedAfterBackspace
   TestSkipIfNot "wait"
   local tAt, tWrong
   setUpField
   put 0 into tWrong
   repeat with tAt = 1 to 30
      put kText into field "Test"
      select after char tAt of field "Test"
      type numToChar(8)
      type "x"
      undo
      if the text of field "Test" is not kText then add 1 to tWrong
   end repeat
   TestAssertIs "Undo that did not bring the char back", tWrong, 0
end TestUndoTypedAfterBackspace

-- What is typed right after the text that Undo brought back is typing of its
-- own: Undo took that text with it, and what was typed first came back
on TestUndoTypedAfterAnUndo
   TestSkipIfNot "wait"
   local tTime, tWrong
   setUpField
   put 0 into tWrong
   repeat with tTime = 1 to 20
      put kText into field "Test"
      select char 5 to 9 of field "Test"
      type "x"
      undo
      select after char 9 of field "Test"
      type "y"
      if the text of field "Test" is not "The quicky brown fox jumps over the lazy dog" then add 1 to tWrong
      undo
      if the text of field "Test" is not kText then add 1 to tWrong
   end repeat
   TestAssertIs "Undo that took out more than was typed", tWrong, 0
end TestUndoTypedAfterAnUndo

-- (and what is typed after a second Undo goes on with the first typing)
on TestUndoTypedAfterARedo
   TestSkipIfNot "wait"
   setUpField
   put kText into field "Test"
   select char 5 to 9 of field "Test"
   type "x"
   undo
   undo
   TestAssertIs "typed again", the text of field "Test", "The x brown fox jumps over the lazy dog"
   select after char 5 of field "Test"
   type "y"
   undo
   TestAssertIs "Undo takes out both", the text of field "Test", kText
end TestUndoTypedAfterARedo
