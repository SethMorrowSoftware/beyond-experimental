script "CoreFieldTextOfAChunk"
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
What a part of a field gives in each form that text has: htmlText, rtfText,
styledText and formattedStyledText, and those with what the part inherits
("the effective ...").
*/

on TestSetup
   create stack "TextOfAChunk"
   set the defaultStack to "TextOfAChunk"
   create field "F"
   set the textFont of field "F" to "Helvetica"
   set the textSize of field "F" to 14
   put "one two three" & return & "four" into field "F"
   set the textStyle of word 2 of field "F" to "bold"
   set the foregroundColor of word 3 of field "F" to "255,0,0"
end TestSetup

on TestTearDown
   if there is a stack "TextOfAChunk" then
      delete stack "TextOfAChunk"
   end if
end TestTearDown

-- The runs of a styledText that have any text, as "text[key=value ...]",
-- with "/" between paragraphs
private function __Runs pStyled
   local tGiven, tRun, tStyle, tKeys
   repeat with p = 1 to the number of elements of pStyled
      if p > 1 then put "/" after tGiven
      repeat with r = 1 to the number of elements of pStyled[p]["runs"]
         put pStyled[p]["runs"][r] into tRun
         if tRun["text"] is empty then next repeat
         put tRun["style"] into tStyle
         put the keys of tStyle into tKeys
         sort lines of tKeys
         put tRun["text"] & "[" after tGiven
         repeat for each line tKey in tKeys
            put tKey & "=" & tStyle[tKey] & ";" after tGiven
         end repeat
         put "]" after tGiven
      end repeat
   end repeat
   return tGiven
end __Runs

on TestStyledTextOfAChunk
   local tStyled
   set the defaultStack to "TextOfAChunk"
   TestAssertIs "a word that is bold", __Runs(the styledText of word 2 of field "F"), "two[textStyle=bold;]"
   TestAssertIs "a word in a color", __Runs(the styledText of word 3 of field "F"), "three[textColor=255,0,0;]"
   TestAssertIs "a part of two words", __Runs(the styledText of char 6 to 10 of field "F"), \
         "wo[textStyle=bold;] []th[textColor=255,0,0;]"
   TestAssertIs "two paragraphs", __Runs(the styledText of char 12 to 16 of field "F"), \
         "ee[textColor=255,0,0;]/fo[]"
   TestAssertIs "all of it", __Runs(the styledText of char 1 to -1 of field "F"), __Runs(the styledText of field "F")

   put the styledText of word 2 of field "F" into tStyled
   TestAssert "a paragraph with nothing of its own says nothing of its style", tStyled[1]["style"] is empty
end TestStyledTextOfAChunk

on TestEffectiveStyledTextOfAChunk
   local tStyled, tRuns
   set the defaultStack to "TextOfAChunk"
   put the effective styledText of word 2 of field "F" into tStyled
   put __Runs(tStyled) into tRuns
   TestAssert "its text", tRuns begins with "two["
   TestAssert "its own style", tRuns contains "textStyle=bold;"
   TestAssert "the field's font", tRuns contains "textFont=Helvetica;"
   TestAssert "the field's size", tRuns contains "textSize=14;"
   TestAssertIs "the paragraph's alignment", tStyled[1]["style"]["textAlign"], "left"
   TestAssertIs "the paragraph's indent", tStyled[1]["style"]["leftIndent"], 0
end TestEffectiveStyledTextOfAChunk

on TestFormattedStyledTextOfAChunk
   -- (where the lines wrap, it has a break)
   local tFormatted, tEffective
   set the defaultStack to "TextOfAChunk"
   set the width of field "F" to the formattedWidth of word 1 of field "F" + the formattedWidth of word 2 of field "F" div 2 + 20
   set the height of field "F" to 200
   put __Runs(the formattedStyledText of char 1 to 13 of field "F") into tFormatted
   put __Runs(the effective formattedStyledText of char 1 to 13 of field "F") into tEffective
   -- (a break that is only drawn is a vertical tab)
   replace numToChar(11) with "|" in tFormatted
   TestAssertIs "with the breaks of its lines", tFormatted, "one |[]two[textStyle=bold;] |[]three[textColor=255,0,0;]"
   TestAssert "the effective one has the font too", tEffective contains "textFont=Helvetica;"
end TestFormattedStyledTextOfAChunk

on TestRtfTextOfAChunk
   local tRtf
   set the defaultStack to "TextOfAChunk"
   put the rtfText of word 2 of field "F" into tRtf
   TestAssert "it is RTF", tRtf begins with "{\rtf1"
   TestAssert "the word, bold", tRtf contains "\b two"
   TestAssert "no other word", not (tRtf contains "one") and not (tRtf contains "three")
   put the rtfText of word 3 of field "F" into tRtf
   TestAssert "its color", tRtf contains "\red255\green0\blue0"
   -- and back
   create field "G"
   set the rtfText of field "G" to the rtfText of word 2 of field "F"
   TestAssertIs "read again", the text of field "G" & "/" & the textStyle of word 1 of field "G", "two/bold"
end TestRtfTextOfAChunk

on TestHtmlTextOfAChunk
   local tHtml
   set the defaultStack to "TextOfAChunk"
   TestAssertIs "a word that is bold", the htmlText of word 2 of field "F", "<p><b>two</b></p>"
   TestAssertIs "a word in a color", the htmlText of word 3 of field "F", \
         "<p><font color=" & quote & "#FF0000" & quote & ">three</font></p>"
   put the effective htmlText of word 2 of field "F" into tHtml
   TestAssert "effective: the paragraph's alignment", tHtml contains "align=" & quote & "left" & quote
   TestAssert "effective: the font", tHtml contains "face=" & quote & "Helvetica" & quote
   TestAssert "effective: the size", tHtml contains "size=" & quote & "14" & quote
   TestAssert "effective: its own style", tHtml contains "<b>two</b>"
end TestHtmlTextOfAChunk
