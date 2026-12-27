script "CoreFieldPutIntoWhatIsFound"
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
Text put into what was found, selected or clicked in a field: "put ... into the foundText"
and its like, where the function is a place and not a text.
*/

constant kStack = "CoreFieldPutIntoFoundTest"

on TestSetup
   create stack kStack
   set the defaultStack to kStack
   create field "F"
   set the rect of field "F" to 10,10,300,110
   put "one two three" & return & "four five six" & return & "seven" into field "F"
   go to stack kStack
   choose browse tool
end TestSetup

on TestTearDown
   if there is a stack kStack then
      delete stack kStack
   end if
end TestTearDown

-- What the field has, with a / for each return
private function __Text
   return replaceText(field "F", return, "/")
end __Text

-- What the error of pStatement is, or empty
private function __ErrorOf pStatement
   local tError
   try
      do pStatement
   catch tError
      if TestErrorMatches(tError, "EE_CHUNK_NOTARGET") then
         return "nowhere"
      end if
      return tError
   end try
   return empty
end __ErrorOf

on TestPutIntoWhatIsFound
   set the defaultStack to kStack
   find "five"
   put "5" into the foundText
   TestAssertIs "the foundText", __Text(), "one two three/four 5 six/seven"
   TestAssertIs "it is not found any more", the foundText, empty
   find "six"
   set the textStyle of the foundChunk to "italic"
   TestAssertIs "a style of the foundChunk", the textStyle of word 3 of line 2 of field "F", "italic"
   TestAssertIs "and of nothing else", the textStyle of word 1 of line 2 of field "F", empty
   -- (On the card that is shown, it is looked for after what was found last)
   find empty
   find "three"
   put "123" into the foundLine
   TestAssertIs "the foundLine", __Text(), "123/four 5 six/seven"
   find empty
   TestAssertIs "when nothing is found", __ErrorOf("put 1 into the foundText"), "nowhere"
   TestAssertIs "which changes nothing", __Text(), "123/four 5 six/seven"
end TestPutIntoWhatIsFound

on TestPutIntoWhatIsSelected
   set the defaultStack to kStack
   select word 2 of field "F"
   put "2" into the selectedText
   TestAssertIs "the selectedText", __Text(), "one 2 three/four five six/seven"
   select word 2 of field "F"
   put "-" after the selectedChunk
   TestAssertIs "after the selectedChunk", __Text(), "one 2- three/four five six/seven"
   select word 1 of line 2 of field "F"
   put "456" into word 1 to 2 of the selectedLine
   TestAssertIs "a part of the selectedLine", __Text(), "one 2- three/456 six/seven"
   select word 1 of field "F"
   delete the selectedText
   TestAssertIs "delete", __Text(), " 2- three/456 six/seven"
   select empty
   TestAssertIs "when nothing is selected", __ErrorOf("put 1 into the selectedText"), "nowhere"
end TestPutIntoWhatIsSelected

-- Where in the field's line 2 the word with that number is: its middle, or its first char
private function __PlaceOfWord pNumber, pPart
   local tRect, tAcross
   put the formattedRect of word pNumber of line 2 of field "F" into tRect
   if pPart is "middle" then
      put (item 1 of tRect + item 3 of tRect) div 2 into tAcross
   else
      put item 1 of tRect + 2 into tAcross
   end if
   return tAcross & "," & (item 2 of tRect + item 4 of tRect) div 2
end __PlaceOfWord

on TestPutIntoWhatIsClicked
   TestSkipIfNot "ui"
   TestSkipIf "platform", "Web"

   set the defaultStack to kStack
   set the lockText of field "F" to true
   click at __PlaceOfWord(2, "middle")
   TestAssertIs "what is clicked", the clickText, "five"
   put "5" into the clickText
   TestAssertIs "the clickText", __Text(), "one two three/four 5 six/seven"
   click at __PlaceOfWord(1, "start")
   put "F" into the clickCharChunk
   TestAssertIs "the clickCharChunk", __Text(), "one two three/Four 5 six/seven"
   click at __PlaceOfWord(3, "middle")
   put "456" into the clickLine
   TestAssertIs "the clickLine", __Text(), "one two three/456/seven"
end TestPutIntoWhatIsClicked
