script "CoreStringsNaturalText"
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
Text by its paragraphs, sentences, true words, codepoints, codeunits and bytes: whether
something is among them, where it is, and what a character is by the tables of Unicode.
*/

private function __Text
   -- a letter that is not ASCII, and one that takes two codeunits
   return "One two. Three four." & return & "F" & numToCodepoint(0xFC) & "nf" && \
         numToCodepoint(0x1F44D) && "sechs"
end __Text

on TestAmongTheParagraphsAndSentences
   local tText
   put __Text() into tText
   TestAssert "a paragraph", "One two. Three four." is among the paragraphs of tText
   TestAssert "a part of one is none", "One two." is not among the paragraphs of tText
   TestAssert "a paragraph is not not there", not ("One two. Three four." is not among the paragraphs of tText)

   -- a sentence goes to the start of the next one
   TestAssert "a sentence", "One two. " is among the sentences of tText
   TestAssert "a sentence without the space after it", "One two." is not among the sentences of tText
   TestAssert "nothing like it", not ("Two one. " is among the sentences of tText)
end TestAmongTheParagraphsAndSentences

on TestAmongTheTrueWords
   local tText
   put __Text() into tText
   TestAssert "a word", "two" is among the trueWords of tText
   TestAssert "in capitals", "TWO" is among the trueWords of tText
   TestAssert "a word with its full stop is none", "two." is not among the trueWords of tText
   TestAssert "a part of a word is none", not ("tw" is among the trueWords of tText)
   TestAssert "a word is not not there", not ("two" is not among the trueWords of tText)
end TestAmongTheTrueWords

on TestAmongTheUnitsOfText
   local tText, tThumb
   put __Text() into tText
   put numToCodepoint(0x1F44D) into tThumb
   TestAssert "a char", "o" is among the chars of tText
   TestAssert "not a char", "q" is not among the chars of tText
   TestAssert "a char of two codeunits", tThumb is among the chars of tText
   TestAssert "a codepoint", tThumb is among the codepoints of tText
   TestAssert "not a codepoint", "q" is not among the codepoints of tText
   TestAssert "a codeunit", numToCodepoint(0xFC) is among the codeunits of tText
   TestAssert "not a codeunit", "q" is not among the codeunits of tText
   TestAssert "a codeunit is not not there", not ("o" is not among the codeunits of tText)
end TestAmongTheUnitsOfText

on TestAmongTheBytes
   TestAssert "a byte", "a" is among the bytes of "abc"
   TestAssert "a byte is not the same in capitals", not ("A" is among the bytes of "abc")
   TestAssert "not a byte", "z" is not among the bytes of "abc"
   TestAssert "a byte is not not there", not ("a" is not among the bytes of "abc")
end TestAmongTheBytes

on TestOffsetsOfParagraphsAndSentences
   local tText
   put __Text() into tText
   TestAssertIs "a paragraph", paragraphOffset("One two. Three four.", tText), 1
   TestAssertIs "a part of one", paragraphOffset("sechs", tText), 2
   TestAssertIs "no paragraph", paragraphOffset("nothing", tText), 0
   TestAssertIs "some left out", paragraphOffset("sechs", tText, 1), 1
   TestAssertIs "a sentence", sentenceOffset("Three four.", tText), 2
   TestAssertIs "a part of one", sentenceOffset("four", tText), 2
   TestAssertIs "no sentence", sentenceOffset("nothing", tText), 0
   TestAssertIs "some left out", sentenceOffset("sechs", tText, 1), 2
end TestOffsetsOfParagraphsAndSentences

-- In LiveCode the number is too low when the text has a letter that is not ASCII
on TestOffsetsAfterParagraphsLeftOut
   local tText
   put "one" & numToCodepoint(0x3B1) & return & "two" & return & "three" & return & "four" & return & "five" into tText
   TestAssertIs "none left out", paragraphOffset("five", tText), 5
   TestAssertIs "one left out", paragraphOffset("five", tText, 1), 4
   TestAssertIs "two left out", paragraphOffset("five", tText, 2), 3
   TestAssertIs "three left out", paragraphOffset("five", tText, 3), 2
   TestAssertIs "the first that is looked at", paragraphOffset("three", tText, 2), 1
   TestAssertIs "one that is left out", paragraphOffset("two", tText, 2), 0
end TestOffsetsAfterParagraphsLeftOut

on TestOffsetsOfTrueWords
   local tText
   put __Text() into tText
   TestAssertIs "a word", trueWordOffset("two", tText), 2
   TestAssertIs "a part of one", trueWordOffset("tw", tText), 2
   TestAssertIs "no word", trueWordOffset("nothing", tText), 0
   TestAssertIs "some left out", trueWordOffset("four", tText, 1), 3
end TestOffsetsOfTrueWords

on TestDirectionOfText
   local tAleph
   put numToCodepoint(0x5D0) into tAleph
   TestAssertIs "Latin", bidiDirection("abc"), "ltr"
   TestAssertIs "Hebrew", bidiDirection(tAleph), "rtl"
   TestAssertIs "the first letter says it", bidiDirection(tAleph & "abc"), "rtl"
   TestAssertIs "digits say nothing", bidiDirection("123" && tAleph), "rtl"
   TestAssertIs "nothing but digits", bidiDirection("123"), "ltr"
   TestAssertIs "empty", bidiDirection(empty), "ltr"
end TestDirectionOfText

private command __AssertRefused pLine, pName, pWhat
   local tError
   try
      do pLine
   catch tError
   end try
   TestAssert pWhat, TestErrorMatches(tError, pName)
end __AssertRefused

on TestWhatACharacterIs
   TestAssertIs "Script", codepointProperty("a", "Script"), "Latin"
   TestAssertIs "Script of a letter that is not ASCII", \
         codepointProperty(numToCodepoint(0x3B1), "Script"), "Greek"
   TestAssertIs "General Category", codepointProperty("a", "General Category"), "Lowercase_Letter"
   TestAssertIs "Bidi Class", codepointProperty("a", "Bidi Class"), "Left_To_Right"
   TestAssertIs "Uppercase", codepointProperty("A", "Uppercase"), true
   TestAssertIs "Lowercase", codepointProperty("A", "Lowercase"), false
   TestAssertIs "White Space", codepointProperty(space, "White Space"), true
   TestAssertIs "Uppercase Mapping", codepointProperty("a", "Uppercase Mapping"), "A"
   TestAssertIs "Numeric Value", codepointProperty("5", "Numeric Value"), 5
   __AssertRefused "get codepointProperty(" & quote & "ab" & quote & ", " & quote & "Script" & quote & ")", \
         "EE_CODEPOINTPROPERTY_BADCODEPOINT", "two characters"
   __AssertRefused "get codepointProperty(" & quote & "a" & quote & ", " & quote & "Colour" & quote & ")", \
         "EE_CODEPOINTPROPERTY_BADPROPERTY", "a property that is none"
end TestWhatACharacterIs
