script "CoreFieldListStyle"
-- Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
-- (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
-- Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

/*
Copyright (C) 2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

on TestStyledTextResetsListStyle

open this stack
create fld "myFld"
put "This is some text & return & this is some more text" into fld "myFld"
put "disc,circle,square,decimal,lower latin,upper latin,lower roman,upper roman,skip" into tListStyles
repeat for each item tListStyle in tListStyles
  set the listStyle of char 1 to -1 of fld "myFld" to tListStyle
  put the styledText of fld "myFld" into tStyledText
  set the styledText of fld "myFld" to tStyledText

  TestAssert "setting styledText respects listStyle for '" & tListStyle & "'", the listStyle of char 1 to -1 of fld "myFld" is tListStyle
end repeat

set the listStyle of char 1 to -1 of fld "myFld" to empty
put the styledText of fld "myFld" into tStyledText
set the styledText of fld "myFld" to tStyledText
TestAssert "setting styledText respects listStyle for empty", the listStyle of char 1 to -1 of fld "myFld" is empty

delete fld "myFld"
end TestStyledTextResetsListStyle

-- What the lines of the field begin with, up to the tab
private function _Labels pText
   local tLine, tLabels
   set the itemDelimiter to tab
   repeat for each line tLine in pText
      put item 1 of tLine & space after tLabels
   end repeat
   return char 1 to -2 of tLabels
end _Labels

private command _MakeList pStyle, pCount, pFirst
   local tLine, tText
   if there is a stack "Lists" then delete stack "Lists"
   create stack "Lists"
   set the defaultStack to "Lists"
   create field "List"
   set the dontWrap of field "List" to true
   repeat with tLine = 1 to pCount
      put "line" && tLine & return after tText
   end repeat
   set the text of field "List" to char 1 to -2 of tText
   set the listStyle of line 1 to pCount of field "List" to pStyle
   if pFirst is not empty then set the listIndex of line 1 of field "List" to pFirst
end _MakeList

-- OXT-Beyond: what stood in the engine's memory was taken for the label of a list
-- with letters: "2." where the field shows "a.", say, or nothing at all.
on TestLettersOfAListInItsText
   local tKind, tShould
   repeat for each item tKind in "lower latin,upper latin"
      _MakeList tKind, 3
      put "a. b. c." into tShould
      if tKind is "upper latin" then put toUpper(tShould) into tShould
      set the caseSensitive to true
      TestAssertIs "the formattedText of a list with the listStyle" && tKind, _Labels(the formattedText of field "List"), tShould
      TestAssertIs "the plainText of it", _Labels(the plainText of field "List"), tShould
      TestAssertIs "the formattedText of its second line", _Labels(the formattedText of line 2 of field "List"), word 2 of tShould
   end repeat

   _MakeList "decimal", 4
   set the listStyle of line 3 to 4 of field "List" to "lower latin"
   TestAssertIs "after a list with numbers", _Labels(the formattedText of field "List"), "1. 2. a. b."
end TestLettersOfAListInItsText

-- OXT-Beyond: the 26th was "az.", and then came "aa.".
on TestLettersOfALongList
   local tText
   _MakeList "lower latin", 6, 24
   TestAssertIs "what comes after x", _Labels(the plainText of field "List"), "x. y. z. aa. ab. ac."
   put the rtfText of field "List" into tText
   TestAssert "the rtfText has it too", tText contains " z.\tab" and not (tText contains "az.")
   set the listIndex of line 1 of field "List" to 51
   TestAssertIs "what comes after ay", _Labels(the plainText of field "List"), "ay. az. ba. bb. bc. bd."
   set the listIndex of line 1 of field "List" to 701
   TestAssertIs "what comes after zy", _Labels(the plainText of field "List"), "zy. zz. aaa. aab. aac. aad."
end TestLettersOfALongList

-- OXT-Beyond: the formattedText counted on after a bullet, and a part of a field began to
-- count one line too late
on TestNumbersOfAListInItsText
   local tText, tShould, tLine, tKind, tKinds
   put "decimal,decimal,disc,decimal,decimal,skip,decimal,upper roman,upper roman,decimal,,decimal" into tKinds
   _MakeList "decimal", 12
   repeat with tLine = 1 to 12
      set the listStyle of line tLine of field "List" to item tLine of tKinds
   end repeat
   set the listDepth of line 8 to 9 of field "List" to 2
   put "1.,2.,,1.,2.,,3.,I.,II.,4.,,1." into tShould

   put the formattedText of field "List" into tText
   repeat for each item tLine in "1,2,4,5,7,8,9,10,12"
      TestAssertIs "the number of line" && tLine, word 1 of line tLine of tText, item tLine of tShould
      TestAssertIs "the number of line" && tLine && "when only that line is asked for", \
            word 1 of the formattedText of line tLine of field "List", item tLine of tShould
   end repeat
   TestAssertIs "two lines in the middle", \
         _Labels(the formattedText of line 4 to 5 of field "List"), "1. 2."
end TestNumbersOfAListInItsText

-- The numbers in the text are the ones that the field shows: when they are set as the
-- listIndex of their lines, it looks the same
on TestNumbersOfAListAreTheOnesShown
   TestSkipIfNot "ui"

   local tText, tLine, tKind, tKinds, tDepths, tBefore
   put "decimal,disc,decimal,decimal,skip,decimal,decimal,,decimal,decimal,disc,decimal" into tKinds
   put "1,1,1,2,2,2,1,1,2,1,2,2" into tDepths
   _MakeList "decimal", 12
   set the rect of field "List" to 0,0,300,300
   repeat with tLine = 1 to 12
      set the listStyle of line tLine of field "List" to item tLine of tKinds
      if item tLine of tKinds is not empty then set the listDepth of line tLine of field "List" to item tLine of tDepths
   end repeat
   put _Picture() into tBefore
   put the formattedText of field "List" into tText
   repeat with tLine = 1 to 12
      if item tLine of tKinds is "decimal" then
         set the listIndex of line tLine of field "List" to char 1 to -2 of word 1 of line tLine of tText
      end if
   end repeat
   TestAssert "the field looks the same", _Picture() is tBefore

   set the listIndex of line 4 of field "List" to 7
   TestAssert "and another number would be seen", _Picture() is not tBefore
end TestNumbersOfAListAreTheOnesShown

private function _Picture
   local tPicture
   import snapshot from field "List"
   put the imageData of the last image into tPicture
   delete the last image
   return tPicture
end _Picture
