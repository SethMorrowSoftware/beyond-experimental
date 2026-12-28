script "CoreFieldUndoChanged"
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

-- undoChanged is sent as something is done that can be undone, and before a
-- selection goes. A handler of it can do anything: close the stack, go to
-- another card, delete the field, select something else, or undo. The engine
-- went on with what the field had been before that: most of these ended it,
-- or hung it, or undid what had never been done. (0.2.9 for Linux)

-- What the user does
private command _Do pWhat
   switch pWhat
      case "one line"
         select char 2 to 5 of field "Text"
         delete
         break
      case "two lines"
         select char 5 to 14 of field "Text"
         delete
         break
      case "a joined line"
         select before char 1 of line 2 of field "Text"
         type numToChar(8)
         break
      case "typing"
         select after char 3 of field "Text"
         type "X"
         break
      case "typing over lines"
         select char 5 to 14 of field "Text"
         type "X"
         break
      case "a return over lines"
         select char 5 to 14 of field "Text"
         type return
         break
      case "lines pasted over lines"
         select char 5 to 14 of field "Text"
         paste
         break
      case "lines cut"
         select char 5 to 14 of field "Text"
         cut
         break
   end switch
end _Do

-- (The engine keeps nothing on a clipboard on Android, so nothing is pasted there)
private function _What
   if the platform is "android" then
      return "one line,two lines,a joined line,typing,typing over lines,a return over lines,lines cut"
   end if
   return "one line,two lines,a joined line,typing,typing over lines,a return over lines,lines pasted over lines,lines cut"
end _What

private command _Make pHandler
   create stack "Undo Changed"
   set the defaultStack to "Undo Changed"
   create field "Text"
   set the rect of field "Text" to 10,10,210,120
   set the text of field "Text" to "one two" & return & "three four" & return & "five six"
   create field "Other"
   set the text of field "Other" to "other"
   create card
   go card 1
   set the uDone of stack "Undo Changed" to 0
   set the script of stack "Undo Changed" to \
         "on undoChanged" & return & \
         "   set the uDone of stack" && quote & "Undo Changed" & quote && "to 1 + the uDone of stack" && quote & "Undo Changed" & quote & return & \
         "   if the uDone of stack" && quote & "Undo Changed" & quote && "is 1 then" & return & \
         pHandler & return & \
         "   end if" & return & \
         "end undoChanged"
   lock the clipboard
   if "lines pasted over lines" is among the items of _What() then
      set the clipboardData["text"] to "PASTED" & return & "TEXT"
   end if
end _Make

private command _Remove
   unlock the clipboard
   set the defaultStack to the short name of me
   if there is a stack "Undo Changed" then
      delete stack "Undo Changed"
   end if
end _Remove

private function _Text
   return replaceText(the text of field "Text" of card 1 of stack "Undo Changed", return, "/")
end _Text

on TestTeardown
   if there is a stack "Undo Changed" then
      delete stack "Undo Changed"
   end if
end TestTeardown

on TestUndoChangedGoesToAnotherCard
   TestSkipIfNot "wait"
   local tWhat
   repeat for each item tWhat in _What()
      _Make "go card 2 of stack" && quote & "Undo Changed" & quote
      _Do tWhat
      TestAssertIs "the card can be left in undoChanged of" && tWhat, the number of this card, 2
      undo
      TestAssert "   and the field is still there", the number of lines of field "Text" of card 1 > 1
      _Remove
   end repeat
end TestUndoChangedGoesToAnotherCard

on TestUndoChangedClosesTheStack
   TestSkipIfNot "wait"
   local tWhat
   repeat for each item tWhat in _What()
      _Make "close stack" && quote & "Undo Changed" & quote
      _Do tWhat
      TestAssert "the stack can be closed in undoChanged of" && tWhat, "Undo Changed" is not among the lines of the openStacks
      undo
      TestAssert "   and is still there", the number of lines of field "Text" of card 1 of stack "Undo Changed" > 1
      _Remove
   end repeat
end TestUndoChangedClosesTheStack

on TestUndoChangedDeletesTheField
   TestSkipIfNot "wait"
   local tWhat
   repeat for each item tWhat in _What()
      _Make "delete field" && quote & "Text" & quote
      _Do tWhat
      TestAssert "the field can be deleted in undoChanged of" && tWhat, there is no field "Text"
      undo
      TestAssert "   and stays so", there is no field "Text"
      _Remove
   end repeat
end TestUndoChangedDeletesTheField

on TestUndoChangedDeletesTheCard
   TestSkipIfNot "wait"
   local tWhat
   repeat for each item tWhat in _What()
      _Make "delete card 1 of stack" && quote & "Undo Changed" & quote
      _Do tWhat
      TestAssertIs "the card can be deleted in undoChanged of" && tWhat, the number of cards, 1
      undo
      TestAssert "   and the field with it", there is no field "Text"
      _Remove
   end repeat
end TestUndoChangedDeletesTheCard

-- The text comes back before it has gone. (That is how it is with one line)
on TestUndoChangedUndoes
   TestSkipIfNot "wait"
   local tWhat
   repeat for each item tWhat in "one line,two lines,a joined line,typing,lines cut"
      _Make "undo"
      _Do tWhat
      TestAssertIs tWhat && "can be undone in undoChanged", _Text(), "one two/three four/five six"
      _Remove
   end repeat
end TestUndoChangedUndoes

-- What is deleted is what is selected then, and that comes back
on TestUndoChangedSelectsSomethingElse
   TestSkipIfNot "wait"
   local tWhat, tAfter
   repeat for each item tWhat in _What()
      _Make "select char 2 to 9 of field" && quote & "Text" & quote
      _Do tWhat
      put _Text() into tAfter
      if tWhat is among the items of "one line,two lines,lines cut" then
         TestAssertIs "what is selected in undoChanged of" && tWhat && "is what goes", tAfter, "ohree four/five six"
      end if
      undo
      TestAssertIs tWhat && "comes back when something else was selected in undoChanged", _Text(), "one two/three four/five six"
      undo
      TestAssertIs "   and can be done again", _Text(), tAfter
      _Remove
   end repeat

   repeat for each item tWhat in "one line,two lines,lines cut"
      _Make "select empty"
      _Do tWhat
      TestAssertIs "nothing goes when undoChanged of" && tWhat && "selects nothing", _Text(), "one two/three four/five six"
      undo
      TestAssertIs "   and nothing comes back", _Text(), "one two/three four/five six"
      _Remove
   end repeat
end TestUndoChangedSelectsSomethingElse

-- It is sent once for each of them, with the text still there when a
-- selection goes
on TestUndoChangedIsSentOnce
   TestSkipIfNot "wait"
   local tWhat
   repeat for each item tWhat in _What()
      _Make "set the uText of stack" && quote & "Undo Changed" & quote && "to the text of field" && quote & "Text" & quote
      _Do tWhat
      TestAssertIs "undoChanged is sent once for" && tWhat, the uDone of stack "Undo Changed", 1
      if tWhat is not among the items of "a joined line,typing" then
         TestAssertIs "   before the text goes", replaceText(the uText of stack "Undo Changed", return, "/"), "one two/three four/five six"
      end if
      undo
      undo
      TestAssertIs "   and not when it is undone and done again", the uDone of stack "Undo Changed", 1
      _Remove
   end repeat
end TestUndoChangedIsSentOnce

-- Undo sends textChanged too, when the text is back. Its handler can make the
-- text shorter than it was when it was changed, and the next undo then goes as
-- far as there is text
on TestUndoTextThatHasBecomeShorter
   TestSkipIfNot "wait"
   local tWhat, tText
   repeat for each item tText in "x,,"
      repeat for each item tWhat in _What()
         _Make ""
         set the script of field "Text" of stack "Undo Changed" to \
               "on textChanged" & return & \
               "   lock messages" & return & \
               "   set the text of me to" && quote & tText & quote & return & \
               "end textChanged"
         _Do tWhat
         undo
         undo
         undo
         TestAssert tWhat && "can be undone in" && the number of chars of tText && "characters", there is a field "Text"
         _Remove
      end repeat
   end repeat
end TestUndoTextThatHasBecomeShorter
