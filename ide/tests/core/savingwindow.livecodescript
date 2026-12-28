script "CoreSavingWindow"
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

-- OXT-Beyond: the window that shows while a stack is saved. Two or three
-- tabs stood between its labels and the names beside them, and "Main
-- stack:" is wider than two of them on Linux, on a Mac and in the web IDE,
-- so the names did not stand below each other.

constant kMain = "TestSavingWindowStack"
constant kSubs = "TestSavingWindowOne,TestSavingWindowTwo,TestSavingWindowThree"
constant kLabels = "Stack:,Main stack:,Sub stacks:,File name:"

local sWords, sFolder

on TestSetup
   local tFile
   set the itemDelimiter to slash
   put item 1 to -3 of the filename of this me & slash & "_windowwords.livecodescript" into tFile
   put the long id of stack tFile into sWords
   insert the script of sWords into back
   put specialFolderPath("temporary") & slash & "oxt-saving-window-" & the milliseconds into sFolder
   create folder sFolder
   -- the stack's file
   get the number of cards of stack (revEnvironmentToolsetPath() & "/palettes/revsaving.livecode")
end TestSetup

on TestTeardown
   if there is a stack kMain then
      lock messages
      delete stack kMain
      unlock messages
   end if
   if there is a file (sFolder & slash & kMain & ".oxtstack") then delete file (sFolder & slash & kMain & ".oxtstack")
   delete folder sFolder
   if sWords is not empty then remove the script of sWords from back
end TestTeardown

private command __MakeStack pSubs
   local tSub
   lock messages
   create stack kMain
   repeat for each item tSub in pSubs
      create stack tSub
      set the mainStack of stack tSub to kMain
   end repeat
   save stack kMain as (sFolder & slash & kMain & ".oxtstack")
   unlock messages
end __MakeStack

-- What the window says for the stack kMain, and where the words after each
-- tab begin: one line for each, its left edge and the words
private function __Names
   local tField, tLine, tNames, tChar, i
   openUnseen "revSaving"
   set the cSavingStack of card 1 of stack "revSaving" to kMain
   put the long id of field 1 of card 1 of stack "revSaving" into tField
   repeat with i = 1 to the number of lines of the text of tField
      put line i of the text of tField into tLine
      put the number of chars of tLine into tChar
      repeat while tChar > 0 and char tChar of tLine is not tab
         subtract 1 from tChar
      end repeat
      if tChar is 0 or tChar is the number of chars of tLine then next repeat
      put item 1 of the formattedRect of char tChar + 1 of line i of tField && char tChar + 1 to -1 of tLine & return after tNames
   end repeat
   closeUnseen "revSaving"
   return line 1 to -1 of tNames
end __Names

private command __StandBelowEachOther pWhat, pCount
   local tNames, tName, tLeft, tStraight
   put __Names() into tNames
   TestDiagnostic pWhat & ":" && replaceText(tNames, return, " | ")
   TestAssert "each name is there:" && pWhat, the number of lines of tNames is pCount
   put true into tStraight
   put word 1 of line 1 of tNames into tLeft
   repeat for each line tName in tNames
      if word 1 of tName is not tLeft then put false into tStraight
   end repeat
   TestAssert "the names stand below each other:" && pWhat, tStraight and tLeft is a number
end __StandBelowEachOther

on TestTheNamesStandBelowEachOther
   __MakeStack kSubs
   -- the stack, its main stack, three substacks and the file
   __StandBelowEachOther "with substacks", 6
end TestTheNamesStandBelowEachOther

on TestTheNamesOfAStackWithoutSubstacks
   __MakeStack empty
   __StandBelowEachOther "without substacks", 3
end TestTheNamesOfAStackWithoutSubstacks

on TestTheNamesAreBesideTheirLabels
   local tField, tLabel, tLine, tRight, tLeft, tFont, i
   __MakeStack kSubs
   openUnseen "revSaving"
   set the cSavingStack of card 1 of stack "revSaving" to kMain
   put the long id of field 1 of card 1 of stack "revSaving" into tField
   repeat for each line tFont in fontsToMeasureIn("revSaving")
      set the itemDelimiter to tab
      setWindowFont "revSaving", item 1 of tFont, item 2 of tFont
      set the itemDelimiter to comma
      repeat for each item tLabel in kLabels
         put lineOffset(tLabel, the text of tField) into i
         if tLabel is "Stack:" then put lineOffset(return & "Stack:", return & the text of tField) into i
         put line i of the text of tField into tLine
         put item 3 of the formattedRect of char 1 to (offset(tab, tLine) - 1) of line i of tField into tRight
         put item 1 of the formattedRect of char (offset(tab, tLine) + 1) of line i of tField into tLeft
         TestAssert tLabel && "ends before its name in" && the effective textFont of stack "revSaving" && "(" & tRight & "," && tLeft & ")", tRight is a number and tRight < tLeft
      end repeat
   end repeat
   closeUnseen "revSaving"
end TestTheNamesAreBesideTheirLabels
