script "StandaloneSettingsPages"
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

-- OXT-Beyond: what the pages of the Standalone Settings show, and the
-- builder's question about a library that Android has built in. The page for
-- the Mac showed the settings of another stack on Windows and Linux; a new
-- stack's identifier was "com..name"; the button for the build folder was
-- two dots; words were cut off in a wide font; and the question was a hidden
-- window, and one as large as a page.

-- (not the name of this script's own stack, which a test cannot delete)
constant kStack = "OXTSettingsPagesProbe"
-- (Inclusions' rows are as wide as their words: a data grid makes them. Bug
-- Reports has no button, so nobody comes to it)
constant kCards = "General,Stacks,Copy Files,OS X,Windows,Unix,Android,Emscripten"

local sFolder, sWords, sOrganisation, sSeen, sAnswer

on TestSetup
   -- (the builder's library, which another test may have loaded already)
   if there is not a stack "revSBLibrary" then
      get the short name of stack (TestGetEngineRepositoryPath() & "/ide-support/revsblibrary.livecodescript")
   end if
   start using stack "revSBLibrary"
   put specialFolderPath("temporary") & slash & "oxt-settings-pages-" & the milliseconds into sFolder
   create folder sFolder
   create stack kStack
   -- (the Standalone Settings ask to save a stack that has no file)
   save stack kStack as (sFolder & slash & kStack & ".oxtstack")
   put __Shared("_windowwords") into sWords
   insert the script of sWords into back
   put the cUserOrganisation of stack "Home" into sOrganisation
   set the cUserOrganisation of stack "Home" to empty
end TestSetup

on TestTeardown
   dispatch "revSBAskAboutInclusions" with false
   set the cUserOrganisation of stack "Home" to sOrganisation
   if sWords is not empty then remove the script of sWords from back
   if there is a stack "revStandaloneSettings" then close stack "revStandaloneSettings"
   if kStack is among the lines of the mainStacks then
      revIDESetUnedited kStack
      delete stack kStack
   end if
   if there is a file (sFolder & slash & kStack & ".oxtstack") then delete file (sFolder & slash & kStack & ".oxtstack")
   delete folder sFolder
end TestTeardown

private function __Shared pName
   local tFile
   set the itemDelimiter to slash
   put item 1 to -3 of the filename of this me & slash & pName & ".livecodescript" into tFile
   return the long id of stack tFile
end __Shared

private command __Open pStack
   if there is a stack "revStandaloneSettings" then close stack "revStandaloneSettings"
   revIDEStandaloneSettingsForStack the long id of stack pStack
   wait 200 milliseconds with messages
end __Open

private command __GoTo pCard
   dispatch "navigateToCard" to stack "revStandaloneSettings" with pCard
   wait 200 milliseconds with messages
end __GoTo

on TestTheWordsOfThePagesHaveRoom
   local tCard, tFont, tCut, tLow, tName
   __Open kStack
   keepWindowFont "revStandaloneSettings"
   repeat for each line tFont in fontsToMeasureIn("revStandaloneSettings")
      set the itemDelimiter to tab
      setWindowFont "revStandaloneSettings", item 1 of tFont, item 2 of tFont
      set the itemDelimiter to comma
      put the effective textFont of stack "revStandaloneSettings" into tName
      repeat for each item tCard in kCards
         __GoTo tCard
         TestAssert "the page" && tCard && "is shown", the short name of this card of stack "revStandaloneSettings" is tCard
         put wordsWithoutRoom("revStandaloneSettings", tCard) into tCut
         if tCut is not empty then TestDiagnostic tCard && tName & ":" && tCut
         TestAssert "the words of" && tCard && "have room in" && tName, tCut is empty
         put buttonsTooLow("revStandaloneSettings", tCard) into tLow
         if tLow is not empty then TestDiagnostic tCard & ":" && tLow
         TestAssert "the buttons of" && tCard && "are high enough in" && tName, tLow is empty
      end repeat
   end repeat
   giveBackWindowFont "revStandaloneSettings"
end TestTheWordsOfThePagesHaveRoom

-- The headings of the Windows page have a font of their own, which is not on
-- every Linux: another takes its place there, a wide one on Ubuntu's
on TestTheHeadingsHaveRoomInAnotherFont
   local tCard, tField, tFonts, tHeadings, tCut, i
   if "DejaVu Sans" is not among the lines of the fontNames then exit TestTheHeadingsHaveRoomInAnotherFont
   __Open kStack
   __GoTo "Windows"
   put the long id of card "Windows" of stack "revStandaloneSettings" into tCard
   put 0 into tHeadings
   repeat with i = 1 to the number of fields of tCard
      put the long id of field i of tCard into tField
      if the textFont of tField is empty then next repeat
      put the textFont of tField into tFonts[tField]
      set the textFont of tField to "DejaVu Sans"
      if the style of tField is "transparent" and the number of chars of the text of tField > 1 then add 1 to tHeadings
   end repeat
   put wordsWithoutRoom("revStandaloneSettings", "Windows") into tCut
   repeat for each key tField in tFonts
      set the textFont of tField to tFonts[tField]
   end repeat
   TestAssert "the page has its four headings", tHeadings is 4
   if tCut is not empty then TestDiagnostic tCut
   TestAssert "and they have room", tCut is empty
end TestTheHeadingsHaveRoomInAnotherFont

-- The button for the build folder is one of the page's others
on TestTheButtonForTheBuildFolder
   local tButton, tOther
   __Open kStack
   put the long id of button "Browse" of card "General" of stack "revStandaloneSettings" into tButton
   put the long id of button "Choose..." of card "Windows" of stack "revStandaloneSettings" into tOther
   TestAssert "it is called as those of the other pages", the label of tButton is the short name of tOther
   TestAssert "and looks as they do", the style of tButton is the style of tOther and the height of tButton is the height of tOther
   TestAssert "beside the folder", the left of tButton > the right of field "Default Build Folder" of card "General" of stack "revStandaloneSettings"
end TestTheButtonForTheBuildFolder

-- The page for the Mac has the stack's own settings on every system
on TestThePageForTheMacShowsTheStacksOwn
   local tSettings, tKey, tCard
   put "org.example.probe" into tSettings["OSX,identifier"]
   put "Probe" into tSettings["OSX,name"]
   put "7.1" into tSettings["OSX,shortVersion"]
   put "Probe 7.1" into tSettings["OSX,longVersion"]
   put "Probe, version 7.1" into tSettings["OSX,info"]
   put "2026 Probe" into tSettings["OSX,copyright"]
   put "PRBE" into tSettings["OSX,signature"]
   put "Probe Document" into tSettings["OSX,documentType"]
   put "prb" into tSettings["OSX,documentExtension"]
   put "/tmp/probe.icns" into tSettings["OSX,iconFile"]
   put "/tmp/probedoc.icns" into tSettings["OSX,documentIconFile"]
   set the customProperties["cRevStandaloneSettings"] of stack kStack to tSettings
   __Open kStack
   __GoTo "OS X"
   put the long id of card "OS X" of stack "revStandaloneSettings" into tCard
   repeat for each key tKey in tSettings
      TestDiagnostic tKey & ":" && the text of field (item 2 of tKey) of tCard
      TestAssert "the page shows the stack's" && item 2 of tKey, the text of field (item 2 of tKey) of tCard is tSettings[tKey]
   end repeat
   TestAssert "the fields for the application's list are shown", the visible of group "enter" of tCard and not the visible of group "choose" of tCard
   
   -- (a stack with a property list of its own)
   put "/tmp/probe.plist" into tSettings["OSX,plist"]
   set the customProperties["cRevStandaloneSettings"] of stack kStack to tSettings
   __GoTo "General"
   __GoTo "OS X"
   TestAssert "and the file, when the stack has a list of its own", the visible of group "choose" of tCard and not the visible of group "enter" of tCard
   TestAssert "with its name", the text of field "plist" of tCard is "/tmp/probe.plist"
end TestThePageForTheMacShowsTheStacksOwn

-- The note beside the box for 32-bit Macs, on a Mac: the script's own
-- function, in a button, as a behavior's private handlers cannot be called
on TestTheNoteOnAMac
   local tScript, tNote, tFile, tFrom, tTo
   put revEnvironmentToolsetPath() & "/palettes/standalone settings/revstandalonesettingsmacbehavior.livecodescript" into tFile
   put textDecode(url ("binfile:" & tFile), "UTF-8") into tScript
   put lineOffset("private function macNoteOf32Bit", tScript) into tFrom
   put lineOffset("end macNoteOf32Bit", tScript) into tTo
   put line tFrom to tTo of tScript into tScript
   replace "private function" with "function" in tScript
   lock messages
   set the defaultStack to kStack
   create button "Note"
   set the script of button "Note" of stack kStack to tScript
   unlock messages
   dispatch function "macNoteOf32Bit" to button "Note" of stack kStack with "     Disabled, as lipo and" & return & "     other tools."
   put the result into tNote
   TestDiagnostic tNote
   TestAssert "it says why the box is disabled there", tNote contains "no" & return & "     32-bit Mac engine"
   TestAssert "and keeps the room for its picture", char 1 to 13 of tNote is "     Disabled"
end TestTheNoteOnAMac

-- What a stack without settings starts with. The library's own words are
-- what scripts have had from it
on TestTheIdentifierOfANewStack
   local tSettings, tLibrary
   set the customProperties["cRevStandaloneSettings"] of stack kStack to empty
   revSBDefaultStandaloneSettings kStack, tLibrary
   TestAssert "the library gives scripts what it gave them", tLibrary["OSX,identifier"] is "com.." & toLower(kStack)
   __Open kStack
   put the customProperties["cRevStandaloneSettings"] of stack kStack into tSettings
   TestDiagnostic tSettings["OSX,identifier"] && "|" && tSettings["OSX,copyright"] && "|" && tSettings["Windows,LegalCopyright"]
   TestAssert "a new stack's identifier has no gap", tSettings["OSX,identifier"] is "com.yourcompany." & toLower(kStack)
   TestAssert "nor have its copyright notices", tSettings["OSX,copyright"] ends with " All rights reserved worldwide" and tSettings["OSX,copyright"] is tSettings["Windows,LegalCopyright"] and not (tSettings["OSX,copyright"] contains "  ")
   
   -- what a stack has is kept, that older one too
   put "com..kept" into tSettings["OSX,identifier"]
   put "2019  All rights reserved worldwide" into tSettings["OSX,copyright"]
   set the customProperties["cRevStandaloneSettings"] of stack kStack to tSettings
   __Open kStack
   TestAssert "an identifier that a stack has is kept", the cRevStandaloneSettings["OSX,identifier"] of stack kStack is "com..kept"
   TestAssert "and its copyright notice", the cRevStandaloneSettings["OSX,copyright"] of stack kStack is "2019  All rights reserved worldwide"
   
   -- and a company's name goes where it always did
   set the customProperties["cRevStandaloneSettings"] of stack kStack to empty
   set the cUserOrganisation of stack "Home" to "Ex Ample"
   __Open kStack
   TestAssert "a company's name is in the identifier", the cRevStandaloneSettings["OSX,identifier"] of stack kStack is "com.example." & toLower(kStack)
   set the cUserOrganisation of stack "Home" to empty
end TestTheIdentifierOfANewStack

-- Somebody who sees the question, and answers it
on answerTheQuestion
   local tQuestion
   put "revStandaloneInclusionWarning" into tQuestion
   if there is not a stack tQuestion or the mode of stack tQuestion is 0 then exit answerTheQuestion
   put the visible of stack tQuestion into sSeen["visible"]
   put the width of stack tQuestion & comma & the height of stack tQuestion into sSeen["size"]
   put the text of field "Warning" of stack tQuestion into sSeen["words"]
   put wordsWithoutRoom(tQuestion) into sSeen["cut"]
   send "mouseUp" to button sAnswer of stack tQuestion
end answerTheQuestion

private function __Ask pAnswer, pLibraries
   local tSettings
   put empty into sSeen
   put pAnswer into sAnswer
   put "select" into tSettings["inclusions"]
   put pLibraries into tSettings["scriptLibraries"]
   send "answerTheQuestion" to me in 500 milliseconds
   revSBRemoveInclusions kStack, "android", true, tSettings
   wait 700 milliseconds with messages
   return tSettings["scriptLibraries"]
end __Ask

on TestTheQuestionAboutALibraryIsSeen
   local tLibraries
   __Open kStack
   
   -- a script that builds is never asked
   put __Ask("Include", "Animation" & return & "Internet") into tLibraries
   TestAssert "a script that builds is not asked", sSeen["visible"] is empty
   TestAssert "and the library is left out for it, as it was", tLibraries is "Animation"
   
   -- the IDE's own command is
   dispatch "revSBAskAboutInclusions" with true
   put __Ask("Include", "Animation" & return & "Internet") into tLibraries
   TestDiagnostic "size" && sSeen["size"] && "words" && sSeen["words"]
   TestAssert "the question is seen", sSeen["visible"] is true
   TestAssert "about the library", word 1 to 3 of sSeen["words"] is "The Internet inclusion"
   TestAssert "in a window as large as it needs", item 1 of sSeen["size"] < 600 and item 2 of sSeen["size"] < 250
   if sSeen["cut"] is not empty then TestDiagnostic sSeen["cut"]
   TestAssert "whose words have room", sSeen["cut"] is empty
   TestAssert "the library stays when that is the answer", tLibraries is "Animation" & return & "Internet"
   put __Ask("Remove", "Animation" & return & "Internet") into tLibraries
   TestAssert "and goes when that is", sSeen["visible"] is true and tLibraries is "Animation"
   
   put __Ask("Include", "Animation") into tLibraries
   TestAssert "nothing is asked about a library that was not chosen", sSeen["visible"] is empty and tLibraries is "Animation"
   dispatch "revSBAskAboutInclusions" with false
end TestTheQuestionAboutALibraryIsSeen
