script "CoreFieldFormattedBaseline"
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
"the formattedBaseline of [chunk of] field": the y of the baseline of a
line's text, as the engine draws it (OXTField::GetFormattedBaselineOfCharChunk,
OXTParagraph::indextobaseline). Asked for by neville (openxtalk.org p=27108):
each platform's fonts report different ascents, so text drifts up or down
from one platform to the next, and a script could not find where it went.
"formattedBaseline" is no word of the language: a custom property of that
name is kept (OXTChunk::getformattedbaseline).
*/

private on __makeField pName
   if there is not a stack "FormattedBaseline" then create stack "FormattedBaseline"
   set the defaultStack to "FormattedBaseline"
   create field pName
   set the rect of field pName to 20,20,320,220
   set the dontWrap of field pName to true
   set the textFont of field pName to empty
   set the textSize of field pName to 14
   set the text of field pName to "Ax line one" & return & "Ax line two" & return & "Ax line three"
end __makeField

-- The stack is created in each test, as formattedRect.livecodescript does:
-- the defaultStack a TestSetup sets does not last into the test, so a field
-- made there would go to the runner's own stack, which is not open, and a
-- field that is not open gives 0 for every formatted position
on TestTearDown
   if there is a stack "FormattedBaseline" then delete stack "FormattedBaseline"
end TestTearDown

on TestBaselineIsInsideItsLine
   __makeField "Probe"
   local tTop, tHeight, tBaseline
   repeat with i = 1 to 3
      put the formattedTop of line i of field "Probe" into tTop
      put the formattedHeight of line i of field "Probe" into tHeight
      put the formattedBaseline of line i of field "Probe" into tBaseline
      TestDiagnostic "line" && i & ": top" && tTop & ", height" && tHeight & ", baseline" && tBaseline
      TestAssert "line" && i & "'s baseline is an integer", tBaseline is an integer
      TestAssert "line" && i & "'s baseline is below its top", tBaseline > tTop
      TestAssert "line" && i & "'s baseline is above its bottom", tBaseline < tTop + tHeight
   end repeat
end TestBaselineIsInsideItsLine

on TestBaselinesStepAsTheLinesDo
   __makeField "Probe"
   TestAssert "line 2 is a line lower than line 1", \
         the formattedBaseline of line 2 of field "Probe" - the formattedBaseline of line 1 of field "Probe" \
         is the formattedTop of line 2 of field "Probe" - the formattedTop of line 1 of field "Probe"

   set the fixedLineHeight of field "Probe" to true
   set the textHeight of field "Probe" to 30
   TestAssert "a fixed line height of 30 puts line 2's baseline 30 below line 1's", \
         the formattedBaseline of line 2 of field "Probe" - the formattedBaseline of line 1 of field "Probe" is 30
   TestAssert "and line 3's 30 below line 2's", \
         the formattedBaseline of line 3 of field "Probe" - the formattedBaseline of line 2 of field "Probe" is 30
end TestBaselinesStepAsTheLinesDo

on TestBaselineOfTheFieldAndOfAChunk
   __makeField "Probe"
   TestAssert "the field's baseline is its first line's", \
         the formattedBaseline of field "Probe" is the formattedBaseline of line 1 of field "Probe"
   TestAssert "a word's baseline is its line's", \
         the formattedBaseline of word 2 of line 2 of field "Probe" is the formattedBaseline of line 2 of field "Probe"
   TestAssert "a char's baseline is its line's", \
         the formattedBaseline of char 5 of line 3 of field "Probe" is the formattedBaseline of line 3 of field "Probe"
end TestBaselineOfTheFieldAndOfAChunk

on TestBaselineMovesWithMarginScrollAndSize
   __makeField "Probe"
   local tBefore
   put the formattedBaseline of line 1 of field "Probe" into tBefore

   set the topMargin of field "Probe" to the topMargin of field "Probe" + 10
   TestAssert "a top margin 10 more puts the baseline 10 lower", \
         the formattedBaseline of line 1 of field "Probe" is tBefore + 10
   set the topMargin of field "Probe" to the topMargin of field "Probe" - 10

   set the top of field "Probe" to the top of field "Probe" + 7
   TestAssert "the field 7 lower puts the baseline 7 lower", \
         the formattedBaseline of line 1 of field "Probe" is tBefore + 7
   set the top of field "Probe" to the top of field "Probe" - 7

   -- a bigger font on the first line moves its baseline down, from the
   -- same top, by more than the line below it (a new field has a fixed
   -- line height, where every line has the field's ascent)
   set the fixedLineHeight of field "Probe" to false
   local tLine2Before
   put the formattedBaseline of line 2 of field "Probe" - the formattedTop of line 2 of field "Probe" into tLine2Before
   set the textSize of line 1 of field "Probe" to 40
   TestAssert "a 40 point line sits lower in its line", \
         the formattedBaseline of line 1 of field "Probe" - the formattedTop of line 1 of field "Probe" > tLine2Before

   set the text of field "Probe" to "a" & return & "b" & return & "c" & return & "d" & return & "e" & return & "f" & return & "g" & return & "h" & return & "i" & return & "j" & return & "k" & return & "l"
   set the height of field "Probe" to 60
   set the vScrollbar of field "Probe" to true
   put the formattedBaseline of line 5 of field "Probe" into tBefore
   set the vScroll of field "Probe" to 12
   TestAssert "a scroll of 12 puts the baseline 12 higher", \
         the formattedBaseline of line 5 of field "Probe" is tBefore - 12
end TestBaselineMovesWithMarginScrollAndSize

on TestBaselineLinesUpTwoFields
   -- the use it was asked for: line the baselines of two fields up
   __makeField "Label"
   __makeField "Value"
   set the textSize of field "Value" to 24
   set the topMargin of field "Value" to 4
   local tShift
   put the formattedBaseline of field "Label" - the formattedBaseline of field "Value" into tShift
   set the topMargin of field "Value" to the topMargin of field "Value" + tShift
   TestAssert "moving the top margin by the difference lines the baselines up", \
         the formattedBaseline of field "Value" is the formattedBaseline of field "Label"
end TestBaselineLinesUpTwoFields

on TestBaselineKeepsACustomPropertyOfItsName
   __makeField "Probe"
   create button "Probe"

   -- an object that is not a field: the custom property, as it was
   TestAssert "a button has no formattedBaseline", the formattedBaseline of button "Probe" is empty
   set the formattedBaseline of button "Probe" to "mine"
   TestAssert "a button keeps its custom property", the formattedBaseline of button "Probe" is "mine"

   -- a field with a custom property of that name keeps it
   local tBaseline
   put the formattedBaseline of field "Probe" into tBaseline
   TestAssert "a field with no such property gives its baseline", tBaseline is an integer and tBaseline > 0
   set the formattedBaseline of field "Probe" to "kept"
   TestAssert "setting it makes the custom property, as before", "formattedBaseline" is among the keys of the customProperties of field "Probe"
   TestAssert "and the field then gives its custom property", the formattedBaseline of field "Probe" is "kept"

   -- a field whose custom property set is not the default: its custom property
   create field "Other"
   set the customPropertySet of field "Other" to "special"
   TestAssert "a field in another custom property set gives its custom property", the formattedBaseline of field "Other" is empty

   -- a variable of the name is a variable
   local formattedBaseline
   put 5 into formattedBaseline
   TestAssert "a variable of the name is a variable", formattedBaseline + 1 is 6
end TestBaselineKeepsACustomPropertyOfItsName

on TestBaselineSendsGetProp
   __makeField "Probe"
   set the script of field "Probe" to "getProp formattedBaseline" & return & "return 4242" & return & "end formattedBaseline"
   TestAssert "a getProp handler answers first", the formattedBaseline of field "Probe" is 4242
   set the script of field "Probe" to "getProp formattedBaseline" & return & "pass formattedBaseline" & return & "end formattedBaseline"
   TestAssert "one that passes leaves the baseline", the formattedBaseline of field "Probe" is the formattedBaseline of line 1 of field "Probe"
end TestBaselineSendsGetProp
