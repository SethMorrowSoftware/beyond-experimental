script "CoreFieldOldFieldWords"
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
Properties of a field that few scripts use today, and the forms of its text that have
the word unicode in their name, which hold two bytes for each character.
*/

on TestSetup
   create invisible stack "OldFieldWords"
   set the defaultStack to "OldFieldWords"
   create field "Words"
   set the rect of field "Words" to 10,10,110,60
end TestSetup

on TestTeardown
   if there is a stack "OldFieldWords" then delete stack "OldFieldWords"
end TestTeardown

on TestAutoArmAndTraversal
   set the defaultStack to "OldFieldWords"
   repeat for each item tProperty in "autoArm,traversalOn"
      TestAssertIs tProperty && "at first", the tProperty of field "Words", tProperty is "traversalOn"
      set the tProperty of field "Words" to (tProperty is "autoArm")
      TestAssertIs tProperty && "set", the tProperty of field "Words", tProperty is "autoArm"
   end repeat
end TestAutoArmAndTraversal

on TestWideMargins
   set the defaultStack to "OldFieldWords"
   TestAssertIs "at first", the wideMargins of field "Words", false
   TestAssertIs "the margins at first", the margins of field "Words", 8
   set the wideMargins of field "Words" to true
   TestAssertIs "set", the wideMargins of field "Words", true
   TestAssertIs "the margins then", the margins of field "Words", 14
   set the wideMargins of field "Words" to false
   TestAssertIs "the margins again", the margins of field "Words", 8
end TestWideMargins

on TestLabelIsKeptApartFromTheText
   set the defaultStack to "OldFieldWords"
   set the text of field "Words" to "the text"
   TestAssertIs "at first", the label of field "Words", empty
   set the label of field "Words" to "a label"
   TestAssertIs "set", the label of field "Words", "a label"
   TestAssertIs "the text", the text of field "Words", "the text"
end TestLabelIsKeptApartFromTheText

on TestPageRanges
   local tText, tRanges, tNext, tJoined
   set the defaultStack to "OldFieldWords"
   repeat with i = 1 to 30
      put "line" && i & return after tText
   end repeat
   set the text of field "Words" to tText
   put the pageRanges of field "Words" into tRanges
   TestAssert "it takes several pages", the number of lines of tRanges > 3
   -- each goes on where the one before ends
   put 1 into tNext
   put true into tJoined
   repeat for each line tRange in tRanges
      if item 1 of tRange is not tNext or item 2 of tRange < item 1 of tRange then put false into tJoined
      put item 2 of tRange + 1 into tNext
   end repeat
   TestAssert "each goes on where the one before ends", tJoined
   TestAssert "all of the text", item 2 of the last line of tRanges >= the number of chars of tText - 1
   put char 1 to (item 2 of line 1 of tRanges) of tText into tText
   TestAssertIs "the first page begins", line 1 of tText, "line 1"
end TestPageRanges

on TestUnicodeForms
   local tGreek
   set the defaultStack to "OldFieldWords"
   put numToCodepoint(0x3B1) & numToCodepoint(0x3B2) into tGreek
   set the unicodeText of field "Words" to textEncode(tGreek & return & "x", "UTF-16")
   TestAssertIs "unicodeText set", the text of field "Words", tGreek & return & "x"
   TestAssertIs "unicodeText read", textDecode(the unicodeText of field "Words", "UTF-16"), tGreek & return & "x"
   TestAssertIs "plainText", the plainText of field "Words", tGreek & return & "x"
   TestAssertIs "unicodePlainText", textDecode(the unicodePlainText of field "Words", "UTF-16"), \
         tGreek & return & "x"
   TestAssertIs "unicodeFormattedText", textDecode(the unicodeFormattedText of field "Words", "UTF-16"), \
         tGreek & return & "x"
   set the unicodeFormattedText of field "Words" to textEncode(tGreek, "UTF-16")
   TestAssertIs "unicodeFormattedText set", the text of field "Words", tGreek
   set the formattedText of field "Words" to "plain" && tGreek
   TestAssertIs "formattedText set", the text of field "Words", "plain" && tGreek
end TestUnicodeForms

on TestFormattedText
   -- it has a line for each one that is seen
   local tText
   set the defaultStack to "OldFieldWords"
   set the text of field "Words" to "several words that do not fit into one line of the field"
   put the formattedText of field "Words" into tText
   TestAssert "a wrapped line is several", the number of lines of tText > 1
   replace return with empty in tText
   replace space with empty in tText
   TestAssertIs "with the same words", tText, "severalwordsthatdonotfitintoonelineofthefield"
   set the dontWrap of field "Words" to true
   TestAssertIs "not wrapped", the number of lines of the formattedText of field "Words", 1
end TestFormattedText

on TestStyledForms
   local tStyled, tEffective, tRun
   set the defaultStack to "OldFieldWords"
   set the text of field "Words" to "one two"
   set the textStyle of field "Words" to "italic"
   set the textStyle of word 2 of field "Words" to "bold"
   put the formattedStyledText of field "Words" into tStyled
   put the effective formattedStyledText of field "Words" into tEffective
   put the number of lines of the keys of tStyled[1]["runs"] into tRun
   TestAssertIs "the last run", tStyled[1]["runs"][tRun]["text"], "two"
   TestAssertIs "its own style", tStyled[1]["runs"][tRun]["style"]["textStyle"], "bold"
   TestAssertIs "the run before has no style of its own", tStyled[1]["runs"][1]["style"]["textStyle"], empty
   TestAssertIs "but the field's as the effective one", tEffective[1]["runs"][1]["style"]["textStyle"], "italic"
   TestAssert "the effective one has a font", tEffective[1]["runs"][1]["style"]["textFont"] is not empty
end TestStyledForms

on TestEffectiveTextAlign
   set the defaultStack to "OldFieldWords"
   set the textAlign of field "Words" to "right"
   TestAssertIs "its own", the effective textAlign of field "Words", "right"
   set the textAlign of field "Words" to empty
   TestAssertIs "none is left", the effective textAlign of field "Words", "left"
   -- (a field has one of its own at any time, unlike its font)
   set the textAlign of stack "OldFieldWords" to "center"
   TestAssertIs "it does not take the stack's", the effective textAlign of field "Words", "left"
end TestEffectiveTextAlign
