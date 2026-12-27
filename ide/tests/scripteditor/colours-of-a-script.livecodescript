script "ScriptEditorColoursOfAScript"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

-- OXT-Beyond: what the engine does for the Script Editor. "_internal script
-- colorize" gives the words of a script their colors, "_internal script
-- replace" changes a part of it and colors what is new, and both remember
-- where a comment of more than one line begins and ends.
--
-- Here each kind of word has a color of its own number, so that a line's
-- colors can be written as a line of letters, one below each character.

-- none, error, whitespace, continuation, separator, a comment of one line,
-- of more lines, identifier, literal, number, operator, keyword, and "put"
constant kKinds = ".e \scmilnokp"
constant kClasses = "none,error,whitespace,continuation,separator,singlecomment,multicomment,identifier,literal,number,operator,keyword"

local sStack

on TestSetup
   local tClasses, tKeywords, tNumber
   repeat for each item tClass in kClasses
      add 1 to tNumber
      put tNumber & "," & tNumber & "," & tNumber into tClasses[tClass && "color"]
   end repeat
   put "bold" into tClasses["keyword attributes"]
   put "13,13,13" into tKeywords["put color"]
   _internal script configure classes tClasses
   _internal script configure keywords tKeywords

   -- (only a field that is on an open card is colored)
   create stack "ColoursOfAScript"
   put the long id of it into sStack
   set the defaultStack to the short name of it
   create field "Script"
   open sStack
end TestSetup

on TestTeardown
   local tClasses, tKeywords
   _internal script flush field "Script" of sStack
   delete sStack

   -- the Script Editor's own colors again, if it has set them
   if there is no stack "revSEUtilities" then exit TestTeardown
   dispatch function "seColorizationConfigClasses" to stack "revSEUtilities"
   put the result into tClasses
   dispatch function "seColorizationConfigKeywords" to stack "revSEUtilities"
   put the result into tKeywords
   if tClasses is an array and tKeywords is an array then
      _internal script configure classes tClasses
      _internal script configure keywords tKeywords
   end if
end TestTeardown

-- Letters for the colors of a line
private function __Kinds pLine
   local tKinds, tNumber
   repeat with i = 1 to the number of chars of line pLine of field "Script" of sStack
      put item 1 of the foregroundColor of char i of line pLine of field "Script" of sStack into tNumber
      if tNumber is empty then
         put "?" after tKinds
      else
         put char tNumber of kKinds after tKinds
      end if
   end repeat
   return tKinds
end __Kinds

private command __SetScript pScript
   set the text of field "Script" of sStack to pScript
   _internal script flush field "Script" of sStack
   _internal script colorize char 1 to (the number of chars of pScript) of field "Script" of sStack
end __SetScript

private command __AssertLine pDescription, pLine, pKinds
   TestAssertIs pDescription, __Kinds(pLine), pKinds
end __AssertLine

on TestKindsOfWords
   __SetScript "on mouseUp pOne, pTwo -- a comment" & return & \
         "   put 12.5 + tOne && 'a text' into tTwo # and one" & return & \
         "   get the width of me // three" & return & \
         "   set the cProp of me to .5 \" & return & \
         "end mouseUp" & return & \
         "put 'open"
   __AssertLine "a handler", 1,             "kk iiiiiii iiiio iiii cccccccccccc"
   __AssertLine "without quotes", 2,        "   ppp nnnn o iiii oo ii iiiii kkkk iiii ccccccccc"
   __AssertLine "a property", 3,            "   kkk kkk kkkkk kk kk cccccccc"
   __AssertLine "a line that goes on", 4,   "   kkk kkk iiiii kk kk kk nn \"
   __AssertLine "its end", 5,               "kkk iiiiiii"
end TestKindsOfWords

on TestTexts
   local tScript
   put "put 'a text' & 'end if -- no' && 'open" & return & \
         "put 'AB' into B -- AB" into tScript
   replace "'" with quote in tScript
   -- (letters that are not ASCII: one of two bytes, one of three)
   replace "A" with numToCodepoint(233) in tScript
   replace "B" with numToCodepoint(0x263A) in tScript
   __SetScript tScript
   __AssertLine "words in a text, and one that does not end", 1, "ppp llllllll o llllllllllllll oo eeeee"
   __AssertLine "letters that are not ASCII", 2, "ppp llll kkkk i ccccc"
end TestTexts

on TestStylesOfKinds
   __SetScript "on foo" & return & "put 1"
   TestAssertIs "a kind of word", the textStyle of word 1 of field "Script" of sStack, "bold"
   TestAssertIs "another kind", the textStyle of word 2 of field "Script" of sStack, empty
   TestAssertIs "a word with a color of its own, and no style", the textStyle of word 3 of field "Script" of sStack, empty
end TestStylesOfKinds

on TestCommentOfMoreLines
   local tField
   put the long id of field "Script" of sStack into tField
   __SetScript "put 1 /* here" & return & "put 2" & return & "there */ put 3" & return & "put 4"
   __AssertLine "it begins", 1, "ppp n mmmmmmm"
   __AssertLine "it goes on", 2, "mmmmm"
   __AssertLine "it ends", 3, "mmmmmmmm ppp n"
   __AssertLine "after it", 4, "ppp n"

   -- (only the first line is given: those below it follow)
   _internal script replace char 7 to 8 of tField with empty
   TestAssertIs "it is no comment any more", line 1 of the text of tField, "put 1  here"
   __AssertLine "its first line", 1, "ppp n  iiii"
   __AssertLine "the line below", 2, "ppp n"
   __AssertLine "the line that ended it", 3, "kkkkk oo ppp n"

   _internal script replace char 7 to 6 of tField with "/*"
   TestAssertIs "it is one again", line 1 of the text of tField, "put 1 /* here"
   __AssertLine "the line below it", 2, "mmmmm"
   __AssertLine "the line that ends it", 3, "mmmmmmmm ppp n"
   __AssertLine "the line after it", 4, "ppp n"

   put "put 2 */ put 5" into line 2 of field "Script" of sStack
   _internal script colorize line 2 to 2 of tField
   __AssertLine "it ends one line before", 2, "mmmmmmmm ppp n"
   __AssertLine "the line below is a script again", 3, "kkkkk oo ppp n"
end TestCommentOfMoreLines

on TestReplace
   local tField
   put the long id of field "Script" of sStack into tField
   __SetScript "put 1" & return & "put 2"
   _internal script replace char 5 to 5 of tField with "tOne"
   TestAssertIs "in a line", the text of tField, "put tOne" & return & "put 2"
   __AssertLine "its colors", 1, "ppp iiii"
   _internal script replace char 9 to 9 of tField with return & "get 3" & return
   TestAssertIs "a line end becomes lines", the text of tField, "put tOne" & return & "get 3" & return & "put 2"
   __AssertLine "the new line's colors", 2, "kkk n"
   _internal script replace char 1 to 15 of tField with empty
   TestAssertIs "more than one line", the text of tField, "put 2"
   _internal script replace char 1 to 0 of tField with "-- "
   TestAssertIs "at the beginning", the text of tField, "-- put 2"
   _internal script replace char 9 to 8 of tField with " or 3"
   TestAssertIs "at the end", the text of tField, "-- put 2 or 3"
end TestReplace

on TestReplacePastTheEnd
   -- the last line was joined to the first one, which was deleted, and the
   -- field went on with it
   local tField, tText, tReplaced
   put the long id of field "Script" of sStack into tField
   put "one" & return & "two" & return & "three" into tText
   repeat for each item tEnd in "13,14,15,20,200"
      __SetScript tText
      _internal script replace char 9 to tEnd of tField with "3"
      TestAssertIs "in the last line, to" && tEnd, the text of tField, "one" & return & "two" & return & "3"
      __SetScript tText
      _internal script replace char 5 to tEnd of tField with empty
      TestAssertIs "from the line before, to" && tEnd, the text of tField, "one" & return
      __SetScript tText
      _internal script replace char 1 to tEnd of tField with "all"
      TestAssertIs "all of it, to" && tEnd, the text of tField, "all"
   end repeat
end TestReplacePastTheEnd

on TestColorizePastTheEnd
   local tField
   put the long id of field "Script" of sStack into tField
   __SetScript "put 1" & return & "put 2"
   _internal script colorize line 2 to 20 of tField
   _internal script colorize char 7 to 200 of tField
   _internal script colorize line 20 to 21 of tField
   _internal script colorize char 200 to 201 of tField
   TestAssertIs "the script is as it was", the text of tField, "put 1" & return & "put 2"
   __AssertLine "its first line", 1, "ppp n"
   __AssertLine "its last line", 2, "ppp n"
end TestColorizePastTheEnd

on TestColorizeLineZero
   -- (it is taken for the first line; the engine crashed)
   local tField
   put the long id of field "Script" of sStack into tField
   __SetScript "put 1 /*" & return & "put 2" & return & "*/ put 3"
   _internal script colorize line 0 to 0 of tField
   __AssertLine "the first line", 1, "ppp n mm"
   __AssertLine "the line below, in the comment", 2, "mmmmm"
   __AssertLine "the line that ends it", 3, "mm ppp n"
   put "put 1" into line 1 of field "Script" of sStack
   _internal script colorize line 0 to 1 of tField
   __AssertLine "the first line without the comment", 1, "ppp n"
   __AssertLine "the line below", 2, "ppp n"
   _internal script colorize char 0 to 0 of tField
   TestAssertIs "the script is as it was", the text of tField, "put 1" & return & "put 2" & return & "*/ put 3"
end TestColorizeLineZero
