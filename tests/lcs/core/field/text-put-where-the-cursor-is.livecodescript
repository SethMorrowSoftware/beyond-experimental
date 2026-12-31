script "CoreFieldTextPutWhereTheCursorIs"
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
A script changes the text of a field that has the cursor. The engine puts the cursor
behind what it has put there before the field is laid out again, so the lines are still
those of the text before (engine/src/fields.cpp, OXTField::settextindex, and paragraf.cpp).
It asked them where their text begins and ends, although the text that they knew was
gone: the engine read memory that it had freed. That shows in an engine that checks its
memory (BUILDING.md); elsewhere it mostly went well.
*/

private command _MakeField pText
   if there is a stack "FieldWithTheCursor" then delete stack "FieldWithTheCursor"
   create invisible stack "FieldWithTheCursor"
   set the defaultStack to "FieldWithTheCursor"
   create field "Text"
   set the rect of field "Text" to 10, 10, 160, 200
   set the dontWrap of field "Text" to false
   set the text of field "Text" to pText
end _MakeField

on TestStyleAtTheStart
   _MakeField "one two three four"
   set the textStyle of char 1 to 3 of field "Text" to "bold"
   select after char 3 of field "Text"
   put "TWO" into char 1 to 9 of field "Text"
   TestAssertIs "the text", the text of field "Text", "TWOhree four"
   TestAssertIs "the cursor is behind what was put there", the selectedChunk, "char 4 to 3 of field 1"
   put "o" after char 3 of field "Text"
   TestAssertIs "the text after another edit", the text of field "Text", "TWOohree four"
   TestAssertIs "the cursor is behind that", the selectedChunk, "char 5 to 4 of field 1"
end TestStyleAtTheStart

on TestStyleAtTheEnd
   _MakeField "one two three four"
   set the textStyle of char 15 to 18 of field "Text" to "italic"
   select after char 1 of field "Text"
   put "4" into char 12 to 18 of field "Text"
   TestAssertIs "the text", the text of field "Text", "one two thr4"
   TestAssertIs "the cursor is behind what was put there", the selectedChunk, "char 13 to 12 of field 1"
   delete char 10 to 12 of field "Text"
   TestAssertIs "the text after something was deleted", the text of field "Text", "one two t"
   TestAssertIs "the cursor is where it was", the selectedChunk, "char 10 to 9 of field 1"
end TestStyleAtTheEnd

on TestLineThatWraps
   local tLine
   put "The quick brown fox jumps over the lazy dog and runs away from the farm; then it comes back." into tLine
   _MakeField "first" & return & tLine & return & "last"
   select after line 3 of field "Text"
   put "short" into line 2 of field "Text"
   TestAssertIs "the text", the text of field "Text", "first" & return & "short" & return & "last"
   TestAssertIs "the cursor is behind what was put there", the selectedChunk, "char 12 to 11 of field 1"
   put tLine into line 2 of field "Text"
   put tLine into word 3 to 9 of line 2 of field "Text"
   TestAssertIs "the text after more edits", line 2 of field "Text", \
         "The quick" && tLine && "and runs away from the farm; then it comes back."
end TestLineThatWraps

on TestEveryChunkOfStyles
   local tText, tExpected, tGood
   put "aabbccdd" into tText
   put true into tGood
   repeat with tFrom = 1 to 8
      repeat with tTo = tFrom to 8
         _MakeField tText
         set the textStyle of char 1 to 2 of field "Text" to "bold"
         set the textStyle of char 3 to 4 of field "Text" to "italic"
         set the textStyle of char 7 to 8 of field "Text" to "underline"
         select after char 5 of field "Text"
         put "X" into char tFrom to tTo of field "Text"
         put tText into tExpected
         put "X" into char tFrom to tTo of tExpected
         if the text of field "Text" is not tExpected or \
               the selectedChunk is not "char" && tFrom + 1 && "to" && tFrom && "of field 1" then
            TestDiagnostic tFrom & comma & tTo && the text of field "Text" && the selectedChunk
            put false into tGood
         end if
      end repeat
   end repeat
   TestAssert "whatever is replaced, the text and the cursor are right", tGood
end TestEveryChunkOfStyles

on TestTeardown
   if there is a stack "FieldWithTheCursor" then delete stack "FieldWithTheCursor"
end TestTeardown
