script "CoreChunksNaturalChunks"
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
Paragraphs, sentences, true words, tokens, codepoints, codeunits and bytes of a
variable, by their number, by their order (first, middle, last) and by a range: what
they are, and what is left of the text when they are changed.
*/

local sText

private command __Assert pLines, pExpected
   repeat for each line tLine in pLines
      do tLine
   end repeat
   TestAssertIs pLines, replaceText(sText, return, "/"), pExpected
end __Assert

private function __Text
   return "One two. Three four." & return & "Five six." & return & "Seven"
end __Text

on TestParagraphs
   put __Text() into sText
   TestAssertIs "by number", paragraph 2 of sText, "Five six."
   TestAssertIs "past the end", paragraph 9 of sText, empty
   TestAssertIs "the first", the first paragraph of sText, "One two. Three four."
   TestAssertIs "the middle", the middle paragraph of sText, "Five six."
   TestAssertIs "the last", the last paragraph of sText, "Seven"
   TestAssertIs "a range", paragraph 1 to 2 of sText, "One two. Three four." & return & "Five six."
   TestAssertIs "how many", the number of paragraphs of sText, 3
   __Assert "put" && quote & "5" & quote && "into paragraph 2 of sText", "One two. Three four./5/Seven"
   __Assert "put" && quote & "7" & quote && "into the last paragraph of sText", "One two. Three four./5/7"
   __Assert "put" && quote & "1" & quote && "into paragraph 1 to 2 of sText", "1/7"
   __Assert "delete paragraph 1 of sText", "7"
end TestParagraphs

on TestSentences
   put __Text() into sText
   TestAssertIs "by number", sentence 1 of sText, "One two. "
   TestAssertIs "with the end of its line", sentence 2 of sText, "Three four." & return
   TestAssertIs "the last", the last sentence of sText, "Seven"
   TestAssertIs "a range", sentence 1 to 2 of sText, "One two. Three four." & return
   TestAssertIs "how many", the number of sentences of sText, 4
   __Assert "put" && quote & "3." & quote && "into sentence 2 of sText", "One two. 3.Five six./Seven"
   __Assert "put" && quote & "7" & quote && "into the last sentence of sText", "One two. 3.Five six./7"
end TestSentences

on TestTrueWords
   put __Text() into sText
   TestAssertIs "by number", trueWord 2 of sText, "two"
   TestAssertIs "the last", the last trueWord of sText, "Seven"
   TestAssertIs "a range", trueWord 2 to 3 of sText, "two. Three"
   TestAssertIs "how many", the number of trueWords of sText, 7
   __Assert "put" && quote & "1" & quote && "into the first trueWord of sText", \
         "1 two. Three four./Five six./Seven"
   __Assert "put" && quote & "2" & quote && "into trueWord 2 to 3 of sText", \
         "1 2 four./Five six./Seven"
   __Assert "delete the last trueWord of sText", "1 2 four./Five six./"
end TestTrueWords

on TestTokens
   put "a + b * c" into sText
   TestAssertIs "by number", token 2 of sText, "+"
   TestAssertIs "from the end", token -2 of sText, "*"
   TestAssertIs "the last", the last token of sText, "c"
   TestAssertIs "a range", token 2 to 3 of sText, "+ b"
   __Assert "put" && quote & "x" & quote && "into token 1 of sText", "x + b * c"
   __Assert "put" && quote & "y" & quote && "into the last token of sText", "x + b * y"
   __Assert "put" && quote & "-" & quote && "into token 2 to 3 of sText", "x - * y"
end TestTokens

on TestUnits
   put "abcdef" into sText
   __Assert "put" && quote & "X" & quote && "into the last byte of sText", "abcdeX"
   __Assert "put" && quote & "Y" & quote && "into the first codepoint of sText", "YbcdeX"
   __Assert "put" && quote & "Z" & quote && "into the middle codeunit of sText", "YbcZeX"
   __Assert "put" && quote & "QQ" & quote && "into codeunit 2 to 4 of sText", "YQQeX"
   __Assert "put" && quote & "W" & quote && "into codepoint 2 to 3 of sText", "YWeX"
   __Assert "put" && quote & "V" & quote && "before the last codepoint of sText", "YWeVX"
   __Assert "put" && quote & "U" & quote && "after the first byte of sText", "YUWeVX"
   __Assert "delete the last codeunit of sText", "YUWeV"
   __Assert "delete byte 1 to 2 of sText", "WeV"
end TestUnits
