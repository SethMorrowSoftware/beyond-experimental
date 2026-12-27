script "SearchColumns"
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

-- OXT-Beyond: Find and Replace. The column that the results are sorted by
-- has an arrow after its heading. It was the button's highlight that showed
-- it, a bar of the accent colour with two black edges on Windows and Linux
-- and nothing on a Mac. And its check boxes have room for all of their
-- words, with "cards only" right behind the menu before it.

constant kFound = "TestSearchColumnsFound"
constant kWord = "aWordOfTheTestSearchColumns"

local sStack, sCard, sHelp

on TestSetup
   local tFile
   set the itemDelimiter to slash
   put item 1 to -3 of the filename of this me & "/_windowwords.livecodescript" into tFile
   put the long id of stack tFile into sHelp
   insert the script of sHelp into back
   put revIDEPaletteToStackName("search") into sStack
   if sStack is among the lines of the mainStacks then delete stack sStack
   revIDEOpenPalette "search"
   wait 300 milliseconds with messages
   put the long id of card 1 of stack sStack into sCard
end TestSetup

on TestTeardown
   if sHelp is not empty then remove the script of sHelp from back
   if sStack is not empty and there is a stack sStack then close stack sStack
   if there is a stack kFound then
      revIDESetUnedited kFound
      delete stack kFound
   end if
end TestTeardown

-- The headings as they are read
private function __Headings
   local tName, tHeadings
   repeat for each item tName in "Type,Name,Card,Stack"
      put the label of button tName of group "Tabs" of sCard & comma after tHeadings
   end repeat
   delete the last char of tHeadings
   return tHeadings
end __Headings

private function __With pChosen
   local tArrow
   put space & numToCodepoint(9650) into tArrow
   return replaceText("Type,Name,Card,Stack", pChosen, pChosen & tArrow)
end __With

on TestAnArrowAtTheChosenColumn
   local tName, tLines
   TestAssert "it opens with the arrow at Name", __Headings() is __With("Name")
   global gREVFinalResult
   put "button" & tab & "b" & tab & "z" & tab & "s2" & tab & "x" & return & \
         "field" & tab & "a" & tab & "y" & tab & "s3" & tab & "x" & return & \
         "card" & tab & "c" & tab & "x" & tab & "s1" & tab & "x" into gREVFinalResult
   repeat for each item tName in "Card,Type,Stack,Name"
      send "mouseUp" to button tName of group "Tabs" of sCard
      TestAssert "a click on" && tName && "brings it there", __Headings() is __With(tName)
      put the text of field tName of sCard into tLines
      sort lines of tLines
      TestAssert "and the results are sorted by it", tLines is the text of field tName of sCard and the number of lines of tLines is 3
   end repeat
   -- (the empty heading over the scrollbar is none)
   send "mouseUp" to button "Card" of group "Tabs" of sCard
   send "mouseUp" to button id 1183 of sCard
   TestAssert "a click on the empty end of the headings changes nothing", __Headings() is __With("Card")
   put empty into gREVFinalResult
end TestAnArrowAtTheChosenColumn

on TestTheHighlightIsNotSeen
   local tName
   repeat for each item tName in "Type,Name,Card,Stack"
      TestAssert tName && "is not filled when it is chosen", not the hiliteFill of button tName of group "Tabs" of sCard
      TestAssert tName && "has no black edge then", not the hiliteBorder of button tName of group "Tabs" of sCard
   end repeat
end TestTheHighlightIsNotSeen

-- A search has its results sorted by name, whatever was chosen before
on TestASearchBringsTheArrowBackToName
   local tName, tTime
   create stack kFound
   set the defaultStack to kFound
   repeat for each item tName in "melon,zebra,apple"
      create button tName
      set the script of button tName of card 1 of stack kFound to "--" && kWord
   end repeat
   send "mouseUp" to button "Stack" of group "Tabs" of sCard
   TestAssert "another column is chosen", __Headings() is __With("Stack")
   put kWord into field "Search Term" of sCard
   put lineOffset("This stack", the text of button "Search In" of sCard) into tTime
   TestAssert "a stack can be searched", tTime > 0
   set the menuHistory of button "Search In" of sCard to tTime
   enable button "Search" of sCard
   set the defaultStack to kFound
   send "mouseUp" to button "Search" of sCard
   put the milliseconds into tTime
   repeat until field "Name" of sCard is not empty or the milliseconds - tTime > 20000
      wait 50 milliseconds with messages
   end repeat
   TestDiagnostic replaceText(the text of field "Name" of sCard, return, "|") && replaceText(the text of field "Stack" of sCard, return, "|")
   TestAssert "it found the three", the number of lines of field "Name" of sCard is 3
   TestAssert "the arrow is at Name again", __Headings() is __With("Name")
   TestAssert "and the results are sorted by it", replaceText(the text of field "Name" of sCard, return, comma) begins with "apple,melon,zebra"
end TestASearchBringsTheArrowBackToName

on TestTheCheckBoxesHaveRoom
   local tFont, tBox, tFrom
   keepWindowFont sStack
   repeat for each line tFont in fontsToMeasureIn(sStack)
      set the itemDelimiter to tab
      setWindowFont sStack, item 1 of tFont, item 2 of tFont
      -- (as it is done when the window opens)
      send "openStack" to stack sStack
      get wordsWithoutRoom(sStack)
      TestDiagnostic item 1 of tFont & ":" && replaceText(it, return, "|")
      TestAssert "in" && item 1 of tFont && "every word has its room", it is empty
      put the long id of button "Search Marked Cards Only" of sCard into tBox
      TestAssert "in" && item 1 of tFont && "the check box says what it is for", \
            word 1 of the label of tBox is "Search" and word 2 to -1 of the label of tBox is "cards only"
      -- (where "cards only" starts: after the box and the words before it)
      set the label of tBox to char 1 to -11 of the label of tBox
      put the left of tBox + the formattedWidth of tBox - 4 - the right of button "Marked or Unmarked" of sCard into tFrom
      TestDiagnostic "it starts" && tFrom && "points behind the menu"
      TestAssert "in" && item 1 of tFont && "the last two words are right behind their menu", tFrom >= 6 and tFrom < 12
   end repeat
   giveBackWindowFont sStack
   send "openStack" to stack sStack
end TestTheCheckBoxesHaveRoom
