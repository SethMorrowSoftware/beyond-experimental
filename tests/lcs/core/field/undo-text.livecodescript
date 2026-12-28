script "CoreFieldUndoText"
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

-- What was typed, pasted, cut or deleted last in a field can be undone and
-- done again, wherever the selection has gone in the meantime, and in a field
-- that has not the focus any more.
--
-- To put text back, the engine took out what was selected by then. That is
-- one more thing that can be undone, so it undid that too, and so on without
-- end: a deletion undone while more than one line was selected hung the
-- engine, and other selections put the text back in the wrong place, added a
-- return or crashed. Text that had been typed over came back or not by
-- chance. On 0.2.9 for Linux most of these tests hang or fail.

private command _Make pAutoTab
   create stack "Undo Text"
   set the defaultStack to "Undo Text"
   create field "Other"
   set the text of field "Other" to "other"
   create field "Text"
   set the rect of field "Text" to 10,10,210,120
   set the text of field "Text" to "one two" & return & "three four" & return & "five six" & return & "seven"
   set the textStyle of char 5 to 7 of field "Text" to "bold"
   set the textColor of char 3 to 9 of line 2 of field "Text" to "red"
   set the textStyle of line 3 of field "Text" to "italic"
   set the autoTab of field "Text" to pAutoTab
end _Make

private function _Text
   return replaceText(the text of field "Text", return, "/")
end _Text

-- What the user does in the field
private command _Do pWhat
   switch pWhat
      case "some text is deleted"
         select char 2 to 5 of field "Text"
         delete
         break
      case "text of two lines is deleted"
         select char 5 to 14 of field "Text"
         delete
         break
      case "a line is deleted"
         select line 2 of field "Text"
         delete
         break
      case "a return is deleted"
         select char 8 of field "Text"
         delete
         break
      case "all is deleted"
         select text of field "Text"
         delete
         break
      case "two lines are joined"
         select before char 1 of line 2 of field "Text"
         type numToChar(8)
         break
      case "text is typed"
         select after char 3 of field "Text"
         type "XYZ"
         break
      case "one char is typed over some text"
         select char 2 to 5 of field "Text"
         type "X"
         break
      case "text is typed over text of two lines"
         select char 5 to 14 of field "Text"
         type "XYZ"
         break
      case "a return is typed over text of two lines"
         select char 5 to 14 of field "Text"
         type return
         break
      case "a return and text are typed"
         select after char 3 of field "Text"
         type return
         type "XY"
         break
   end switch
end _Do

-- What is selected when that is undone
private command _Select pWhat
   switch pWhat
      case "the start"
         select before text of field "Text"
         break
      case "some text"
         select char 1 to 2 of field "Text"
         break
      case "two lines"
         select line 2 to 3 of field "Text"
         break
      case "the last lines"
         select line 2 to -1 of field "Text"
         break
      case "all of the text"
         select text of field "Text"
         break
      case "the end of another field"
         select after text of field "Other"
         break
      case "the text of another field"
         select text of field "Other"
         break
      case "another object"
         select field "Other"
         break
      case "nothing"
         select empty
         break
   end switch
end _Select

private command _Check pWhat, pSelections, pAutoTab
   local tSelected, tBefore, tAfter, tSteps
   repeat for each item tSelected in pSelections
      _Make pAutoTab
      put the htmlText of field "Text" into tBefore
      _Do pWhat
      put the htmlText of field "Text" into tAfter
      _Select tSelected
      put tBefore is not tAfter into tSteps
      undo
      put comma & (the htmlText of field "Text" is tBefore) after tSteps
      undo
      put comma & (the htmlText of field "Text" is tAfter) after tSteps
      undo
      put comma & (the htmlText of field "Text" is tBefore) after tSteps
      undo
      put comma & (the htmlText of field "Text" is tAfter) after tSteps
      TestAssertIs pWhat && "and undone with" && tSelected && "selected", tSteps, "true,true,true,true,true"
      delete stack "Undo Text"
   end repeat
end _Check

constant kInTheField = "what is there,the start,some text,two lines,the last lines,all of the text"
constant kElsewhere = "the end of another field,the text of another field,another object,nothing"

on TestTeardown
   if there is a stack "Undo Text" then
      delete stack "Undo Text"
   end if
end TestTeardown

on TestUndoTextDeleted
   local tWhat
   repeat for each item tWhat in "some text is deleted,text of two lines is deleted,a line is deleted,a return is deleted,all is deleted"
      _Check tWhat, kInTheField, false
   end repeat
end TestUndoTextDeleted

on TestUndoLinesJoined
   TestSkipIfNot "wait"
   _Check "two lines are joined", kInTheField, false
end TestUndoLinesJoined

on TestUndoTextTyped
   TestSkipIfNot "wait"
   _Check "text is typed", kInTheField, false
   _Check "a return and text are typed", kInTheField, false
end TestUndoTextTyped

on TestUndoTextTypedOver
   TestSkipIfNot "wait"
   _Check "one char is typed over some text", kInTheField, false
   _Check "text is typed over text of two lines", kInTheField, false
   _Check "a return is typed over text of two lines", kInTheField, false
end TestUndoTextTypedOver

on TestUndoTextOfAFieldWithoutTheFocus
   TestSkipIfNot "wait"
   local tWhat
   repeat for each item tWhat in "some text is deleted,text of two lines is deleted,two lines are joined,text is typed over text of two lines"
      _Check tWhat, kElsewhere, false
   end repeat
end TestUndoTextOfAFieldWithoutTheFocus

-- (Such a field selects all of its text when it gets the focus)
on TestUndoTextOfAFieldWithAutoTab
   TestSkipIfNot "wait"
   local tWhat
   repeat for each item tWhat in "some text is deleted,text of two lines is deleted,two lines are joined,text is typed over text of two lines"
      _Check tWhat, kElsewhere, true
   end repeat
end TestUndoTextOfAFieldWithAutoTab

on TestUndoTextPasted
   -- (The engine keeps nothing on a clipboard on Android)
   TestSkipIf "platform", "android"
   local tBefore, tSelected
   lock the clipboard
   set the clipboardData["text"] to "PASTED" & return & "TEXT"
   repeat for each item tSelected in "what is there,two lines,another object"
      _Make false
      put the htmlText of field "Text" into tBefore
      select char 5 to 14 of field "Text"
      paste
      TestAssertIs "lines are pasted over lines", _Text(), "one PASTED/TEXTfour/five six/seven"
      _Select tSelected
      undo
      TestAssert "   and undone with" && tSelected && "selected", the htmlText of field "Text" is tBefore
      undo
      TestAssertIs "   and pasted again", _Text(), "one PASTED/TEXTfour/five six/seven"
      delete stack "Undo Text"
   end repeat
   unlock the clipboard
end TestUndoTextPasted

on TestUndoTextCut
   lock the clipboard
   _Make false
   select char 5 to 14 of field "Text"
   cut
   TestAssertIs "text of two lines is cut", _Text(), "one four/five six/seven"
   select line 1 to 2 of field "Text"
   undo
   TestAssertIs "   and comes back", _Text(), "one two/three four/five six/seven"
   undo
   TestAssertIs "   and goes again", _Text(), "one four/five six/seven"
   unlock the clipboard
end TestUndoTextCut

-- What is selected after it
on TestUndoSelectsTheText
   TestSkipIfNot "wait"
   local tSelected
   repeat for each item tSelected in kInTheField & comma & kElsewhere
      _Make false
      _Do "text of two lines is deleted"
      _Select tSelected
      undo
      TestAssertIs "with" && tSelected && "selected, the text that is back is selected", the selectedText, "two" & return & "three "
      undo
      TestAssertIs "   and the caret is where it was when that goes again", the selectedChunk, "char 5 to 4 of field 2"
      delete stack "Undo Text"
   end repeat
end TestUndoSelectsTheText

-- Typing after an undo is a new start. The text that had been undone came
-- back when it was undone.
on TestUndoTypingAfterAnUndo
   TestSkipIfNot "wait"
   _Make false
   select after char 3 of field "Text"
   type "XY"
   undo
   type "ab"
   TestAssertIs "text is typed, undone, and other text typed", _Text(), "oneab two/three four/five six/seven"
   undo
   TestAssertIs "   which can be undone", _Text(), "one two/three four/five six/seven"
   undo
   TestAssertIs "   and done again", _Text(), "oneab two/three four/five six/seven"

   -- (What is typed where text was deleted belongs to that)
   _Do "some text is deleted"
   undo
   undo
   TestAssertIs "text is deleted, is back and goes again", _Text(), "o two/three four/five six/seven"
   type "Z"
   TestAssertIs "   and other text typed in its place", _Text(), "oZ two/three four/five six/seven"
   undo
   TestAssertIs "   which are undone together", _Text(), "oneab two/three four/five six/seven"
   undo
   TestAssertIs "   and done again", _Text(), "oZ two/three four/five six/seven"
end TestUndoTypingAfterAnUndo

-- What is typed in the place of text that went belongs to it. (That was so by chance, as
-- the record of the text did not say that nothing was typed there yet)
on TestUndoTypingWhereTextWent
   TestSkipIfNot "wait"
   _Make false
   select after char 3 of field "Text"
   type numToChar(8)
   type "XY"
   TestAssertIs "a char goes, and text is typed", _Text(), "onXY two/three four/five six/seven"
   undo
   TestAssertIs "   which are undone together", _Text(), "one two/three four/five six/seven"
   undo
   TestAssertIs "   and done again", _Text(), "onXY two/three four/five six/seven"

   put "one two" & return & "three four" into field "Text"
   lock the clipboard
   select char 5 to 7 of field "Text"
   cut
   unlock the clipboard
   type "XY"
   TestAssertIs "text is cut, and other text typed", _Text(), "one XY/three four"
   undo
   TestAssertIs "   which are undone together", _Text(), "one two/three four"

   -- (No text went with this)
   put "one" & return & "two" into field "Text"
   select before line 2 of field "Text"
   type numToChar(8)
   type "XY"
   TestAssertIs "two lines are joined, and text is typed", _Text(), "oneXYtwo"
   undo
   TestAssertIs "   which is undone", _Text(), "onetwo"
end TestUndoTypingWhereTextWent

-- Whether the field shows is not undone
on TestUndoLeavesAHiddenFieldHidden
   TestSkipIfNot "wait"
   local tWhat
   repeat for each item tWhat in "two lines are joined,text of two lines is deleted,text is typed over text of two lines"
      _Make false
      _Do tWhat
      hide field "Text"
      undo
      TestAssertIs tWhat && "and undone in a hidden field", _Text(), "one two/three four/five six/seven"
      TestAssertIs "   which stays hidden", the visible of field "Text", false
      delete stack "Undo Text"
   end repeat
end TestUndoLeavesAHiddenFieldHidden
