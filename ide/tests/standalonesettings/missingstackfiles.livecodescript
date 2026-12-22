script "StandaloneSettingsMissingStackFiles"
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

-- OXT-Beyond: the Standalone Settings' Stacks card and stack files whose
-- file is not there (openxtalk.org p=27796, issue #774). The card left
-- them out, so they could not be removed there, and removing any other
-- stack file dropped them from the stackFiles without a word. Now the
-- card lists them, marked, removes one when asked, and keeps it when
-- another is removed. The builders' list (revSBGetStackFilesList) is as
-- it was: they are not in it.

constant kMain = "OXTMissingStackFilesMain"
constant kLibA = "OXTMissingStackFilesLibA"
constant kLibB = "OXTMissingStackFilesLibB"

local sFolder

on TestSetup
   start using stack "revSBLibrary"
   put specialFolderPath("temporary") & slash & "oxt-missing-stackfiles-" & \
         the milliseconds into sFolder
   create folder sFolder
end TestSetup

on TestTeardown
   if there is a stack "revStandaloneSettings" then
      close stack "revStandaloneSettings"
   end if
   repeat for each item tStack in kMain, kLibA, kLibB
      if tStack is among the lines of the mainStacks then
         revIDESetUnedited tStack
         delete stack tStack
      end if
      if there is a file (sFolder & slash & tStack & ".oxtstack") then
         delete file (sFolder & slash & tStack & ".oxtstack")
      end if
   end repeat
   delete folder sFolder
end TestTeardown

-- A main stack whose stackFiles name kLibA (there) and kLibB (whose file
-- has been deleted)
private command __MakeStacks
   repeat for each item tStack in kLibA, kLibB
      create stack tStack
      save stack tStack as (sFolder & slash & tStack & ".oxtstack")
      delete stack tStack
   end repeat
   delete file (sFolder & slash & kLibB & ".oxtstack")
   create stack kMain
   save stack kMain as (sFolder & slash & kMain & ".oxtstack")
   set the stackFiles of stack kMain to \
         kLibA & comma & kLibA & ".oxtstack" & return & \
         kLibB & comma & kLibB & ".oxtstack"
end __MakeStacks

on TestStackFilePath
   TestAssert "a relative path is in the folder of the stack", \
         revSBStackFilePath("/a/b/main.oxtstack", "lib.oxtstack") is "/a/b/lib.oxtstack"
   TestAssert "a path in a subfolder", \
         revSBStackFilePath("/a/b/main.oxtstack", "libs/lib.oxtstack") is "/a/b/libs/lib.oxtstack"
   TestAssert "an absolute path is kept", \
         revSBStackFilePath("/a/b/main.oxtstack", "/c/lib.oxtstack") is "/c/lib.oxtstack"
   TestAssert "a Windows drive path is kept", \
         revSBStackFilePath("C:/a/main.oxtstack", "D:/lib.oxtstack") is "D:/lib.oxtstack"
end TestStackFilePath

on TestListsMissingStackFiles
   local tList, tBuilder, tMissing
   __MakeStacks
   put sFolder & slash & kLibB & ".oxtstack" into tMissing

   -- the builders' list is as it was: no missing file in it
   revSBGetStackFilesList kMain, tBuilder
   TestDiagnostic tBuilder
   TestAssert "the builders' list has the main stack and the stack file that is there", \
         the number of lines of tBuilder is 2 and \
         line 2 of tBuilder ends with (kLibA & ".oxtstack")
   revSBRelativeStackFilesList kMain, tList
   TestAssert "without pListMissing the list is the builders'", \
         tList["full"] is tBuilder and tList["missing"] is empty

   -- the Stacks card's list has it, last, and says it is missing
   revSBRelativeStackFilesList kMain, tList, true
   TestDiagnostic tList["full"]
   TestAssert "the card's list has the missing stack file too", \
         the number of lines of tList["full"] is 3 and line 3 of tList["full"] is tMissing
   TestAssert "it is the one missing", tList["missing"] is tMissing
   TestAssert "its relative path is listed", \
         line 3 of tList["relative"] is (kLibB & ".oxtstack")
end TestListsMissingStackFiles

on TestRemoveKeepsMissingStackFile
   local tList
   __MakeStacks
   revSBRelativeStackFilesList kMain, tList, true
   -- remove the stack file that is there: the missing one stays
   dispatch "revRemoveStackFiles" to __StacksCard() with line 2 of tList["full"]
   TestDiagnostic the stackFiles of stack kMain
   TestAssert "the stack file that was removed is gone, the missing one stays", \
         the stackFiles of stack kMain is kLibB & comma & kLibB & ".oxtstack"
end TestRemoveKeepsMissingStackFile

on TestRemoveMissingStackFile
   local tList
   __MakeStacks
   revSBRelativeStackFilesList kMain, tList, true
   dispatch "revRemoveStackFiles" to __StacksCard() with line 3 of tList["full"]
   TestDiagnostic the stackFiles of stack kMain
   TestAssert "the missing stack file is removed, the other stays", \
         the stackFiles of stack kMain is kLibA & comma & kLibA & ".oxtstack"
end TestRemoveMissingStackFile

-- A missing stack file whose stack is open from another file (a library
-- that was moved, and opened from its new place): the card lists the line
-- by its path, so Remove takes that line away, though a stack of its name
-- is there (found on beyond-experimental's pull request 142)
on TestRemoveMissingStackFileWhoseStackIsOpenElsewhere
   local tList, tElsewhere
   __MakeStacks
   put sFolder & slash & "moved-" & kLibB & ".oxtstack" into tElsewhere
   create stack kLibB
   save stack kLibB as tElsewhere
   revSBRelativeStackFilesList kMain, tList, true
   TestDiagnostic tList["full"]
   TestAssert "the line is listed as missing by its path", \
         tList["missing"] is (sFolder & slash & kLibB & ".oxtstack")
   dispatch "revRemoveStackFiles" to __StacksCard() with tList["missing"]
   TestDiagnostic the stackFiles of stack kMain
   TestAssert "the missing line is removed, the other stays", \
         the stackFiles of stack kMain is kLibA & comma & kLibA & ".oxtstack"
   TestAssert "the stack open from its new place is still open", \
         there is a stack kLibB and the effective fileName of stack kLibB is tElsewhere
   revIDESetUnedited kLibB
   delete stack kLibB
   delete file tElsewhere
end TestRemoveMissingStackFileWhoseStackIsOpenElsewhere

-- A missing stack file's name may have commas: everything after the
-- first comma of its line is its file, as the engine reads the stackFiles
on TestMissingStackFileNameWithCommas
   local tList
   __MakeStacks
   set the stackFiles of stack kMain to \
         kLibA & comma & kLibA & ".oxtstack" & return & \
         "OXTMissingC,lib,c.oxtstack" & return & \
         "OXTMissingD,lib,d.oxtstack"
   revSBRelativeStackFilesList kMain, tList, true
   TestDiagnostic tList["missing"]
   TestAssert "two missing stack files, each with its whole name", \
         tList["missing"] is sFolder & "/lib,c.oxtstack" & return & sFolder & "/lib,d.oxtstack"
   dispatch "revRemoveStackFiles" to __StacksCard() with sFolder & "/lib,c.oxtstack"
   TestDiagnostic the stackFiles of stack kMain
   TestAssert "removing one keeps the other", \
         the stackFiles of stack kMain is kLibA & comma & kLibA & ".oxtstack" & return & \
         "OXTMissingD,lib,d.oxtstack"
end TestMissingStackFileNameWithCommas

-- Adding a stack file on the card keeps the missing one listed
on TestAddKeepsMissingStackFileListed
   local tCard, tField
   __MakeStacks
   set the stackFiles of stack kMain to kLibB & comma & kLibB & ".oxtstack"
   put __StacksCard() into tCard
   put the long id of field "stackfiles" of tCard into tField
   TestAssert "the card lists the missing stack file", \
         the number of lines of the text of tField is 2
   dispatch "revIncludeStackFiles" to tCard with sFolder & slash & kLibA & ".oxtstack"
   TestDiagnostic the text of tField
   TestAssert "after adding one, the card lists three files", \
         the number of lines of the text of tField is 3
   TestAssert "the missing one is still listed, marked", \
         the text of tField contains "not found"
end TestAddKeepsMissingStackFileListed

-- The Stacks card itself: lists the missing file, and its Remove button
-- removes it
on TestStacksCardRemovesMissingStackFile
   local tCard, tField
   __MakeStacks
   put __StacksCard() into tCard
   TestAssert "the Standalone Settings are open", there is a stack "revStandaloneSettings"
   put the long id of field "stackfiles" of tCard into tField
   TestDiagnostic the text of tField
   TestAssert "the card lists three files", the number of lines of the text of tField is 3
   TestAssert "the missing one is marked", line 3 of the text of tField contains "not found"

   set the hilitedLines of tField to 3
   send "mouseUp" to tField
   TestAssert "a missing file can be selected without an error", \
         the enabled of group "Advanced Options" of tCard is false
   send "mouseUp" to button "Remove Stack File" of tCard
   wait 100 milliseconds with messages
   TestDiagnostic the stackFiles of stack kMain
   TestAssert "Remove takes the missing stack file out of the stackFiles", \
         the stackFiles of stack kMain is kLibA & comma & kLibA & ".oxtstack"
   TestAssert "and out of the list", the number of lines of the text of tField is 2
end TestStacksCardRemovesMissingStackFile

-- The Standalone Settings' Stacks card, for kMain
private function __StacksCard
   revIDEStandaloneSettingsForStack the long id of stack kMain
   wait 500 milliseconds with messages
   dispatch "navigateToCard" to stack "revStandaloneSettings" with "Stacks"
   wait 200 milliseconds with messages
   return the long id of card "Stacks" of stack "revStandaloneSettings"
end __StacksCard
