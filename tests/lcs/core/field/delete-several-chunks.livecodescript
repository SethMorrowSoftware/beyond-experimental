script "CoreFieldDeleteSeveralChunks"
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

-- In "delete line 1 of field 1 and line 2 of field 1", where each of them is, is
-- worked out before the first is deleted. When the second then ends beyond the end of
-- the text that is left, it is deleted up to the end, as in a variable. Only a field
-- of one line differs: it loses as many characters from its start.

local sText

on TestSetup
   create stack "Several Chunks"
   set the defaultStack to "Several Chunks"
   create field "Text"
   create button "Text"
   set the style of button "Text" to "menu"
   create card "Two"
   create field "Other"
   go card 1
   put "one two three" & return & "four five six" & return & "x" into sText
end TestSetup

on TestTeardown
   if there is a stack "Several Chunks" then
      delete stack "Several Chunks"
   end if
end TestTeardown

-- What "delete pFirst of it and pSecond of it" leaves of the text: in a variable and in
-- a button, and in a field and in a field of a card that is not open (pLeftOfField, when
-- that is something else)
private command _Check pFirst, pSecond, pLeft, pLeftOfField
   local tWhat, tWhere, tText, tStatement, tLeft
   set the defaultStack to "Several Chunks"
   put pFirst && "and" && pSecond into tWhat
   repeat for each line tWhere in ("tText" & return & "button 'Text' of card 1" & return & "field 'Text' of card 1" & return & "field 'Other' of card 2")
      replace "'" with quote in tWhere
      put pLeft into tLeft
      if word 1 of tWhere is "field" and the paramCount is 4 then
         put pLeftOfField into tLeft
      end if
      put sText into tText
      do "put tText into" && tWhere
      put "delete" && pFirst && "of" && tWhere && "and" && pSecond && "of" && tWhere into tStatement
      do tStatement
      do "put" && tWhere && "into tText"
      TestAssertIs tWhat && "of" && tWhere, tText, tLeft
   end repeat
end _Check

on TestTheSecondIsBeyondTheEnd
   _Check "line 1", "line 2", "four five six" & return
   _Check "line 1 to 2", "line 3", "x"
   _Check "line 1", "line 1 to 3", empty
   _Check "line 2", "word 6 to 7", "one two three" & return & "x"
   _Check "char 1 to 20", "char 5 to 29", "ive "
   _Check "char 1 to 20", "char 21 to 29", "ive six" & return & "x"
end TestTheSecondIsBeyondTheEnd

on TestTheSecondIsInTheText
   _Check "line 2", "line 1", "x"
   _Check "word 7", "word 4", "one two three" & return & "five six"
   _Check "word 1", "word 2", "two e" & return & "four five six" & return & "x"
end TestTheSecondIsInTheText

on TestAFieldOfOneLine
   put "one two" into sText
   _Check "word 1", "word 2", "two", empty
   _Check "char 1 to 5", "char 5 to 7", "wo"
   put "abcdefgh" into sText
   _Check "char 1 to 3", "char 4 to 6", "def"
   _Check "char 1 to 3", "char 4 to 7", "def", "ef"
   _Check "char 1 to 3", "char 4 to 8", "def", "f"
   put "one two three" into sText
   _Check "word 1", "word 2", "two e"
   put empty into sText
   _Check "word 1", "char 1 to 5", empty
end TestAFieldOfOneLine

on TestAFieldOfOneLineHasNoMore
   put "abcdefgh" into sText
   _Check "char 1 to 4", "char 2 to 8", "e", empty
   _Check "char 1 to 7", "char 1 to 8", empty
end TestAFieldOfOneLineHasNoMore

on TestAFunctionEmptiesTheField
   -- (The function in the second takes the text away that the first is in)
   local tText
   set the defaultStack to "Several Chunks"
   put sText into field "Text"
   delete line 2 of field "Text" and line _Emptied(1) of field "Text"
   put field "Text" into tText
   TestAssertIs "there is nothing left to delete", tText, empty
   put sText into field "Text"
   delete word 5 to 6 of field "Text" and word 1 of field _Emptied("Text")
   put field "Text" into tText
   TestAssertIs "also when it gives the name", tText, empty
end TestAFunctionEmptiesTheField

private function _Emptied pValue
   set the text of field "Text" of card 1 of stack "Several Chunks" to empty
   return pValue
end _Emptied
