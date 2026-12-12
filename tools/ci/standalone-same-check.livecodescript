script "oxt_standalone_same"
-- Copyright (C) 2026 OXT-Beyond contributors.
--
-- This file is part of OXT-Beyond.
--
-- OXT-Beyond is free software; you can redistribute it and/or modify it under
-- the terms of the GNU General Public License v3 as published by the Free
-- Software Foundation.
--
-- OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
-- WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
-- FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
-- details.
--
-- You should have received a copy of the GNU General Public License
-- along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.

-- The stacks tools/ci/standalone_same_check.py has the IDE build, once
-- with one Standalone Builder script and once with another, to compare
-- what was built file by file. Started by tools/ci/ui_tour.py --script.
-- $OXT_SAME_WORK is an empty folder (the same path in every run: a
-- build keeps paths) the stacks are saved in and built into, under
-- "built/<case>". None of the stacks has a script marked to stay on a
-- server; "files" has the words of the mark where they mark nothing.
--
--   STARTED, INFO ..., TARGETS <targets>
--   CASE <case> start | end
--   FILES <case> <files> <bytes>
--   STEP <case> ok | FAILED <why>
--   DONE

local sStarted, sLog, sDir

on openStack
   if sStarted is not true and $OXT_TOUR_LOG is not empty then
      put true into sStarted
      put $OXT_TOUR_LOG into sLog
      hide stack "oxt_standalone_same"
      send "ssWhenStarted 0" to me in 1 second
   end if
   pass openStack
end openStack

-- as the tour: until the IDE has finished starting
on ssWhenStarted pTries
   local tLaunching
   put false into tLaunching
   if there is a stack "Home" then put the cREVLaunching of stack "Home" into tLaunching
   if tLaunching is true and pTries < 120 then
      send "ssWhenStarted" && pTries + 1 to me in 500 milliseconds
   else
      send "ssRun" to me in 2 seconds
   end if
end ssWhenStarted

command ssRecord pLine
   put textEncode(pLine & lf, "UTF-8") after URL ("binfile:" & sLog)
end ssRecord

on ssRun
   local tError, tTargets, tCase
   ssRecord "STARTED"
   ssRecord "INFO platform" && the platform && the systemVersion && the processor
   ssRecord "INFO version" && the version && the buildNumber
   put $OXT_SAME_WORK into sDir
   try
      if sDir is empty or there is no folder sDir then throw "no folder OXT_SAME_WORK"
      put ssTargets() into tTargets
      ssRecord "TARGETS" && tTargets
      if tTargets is empty then throw "the IDE has an engine for none of the targets"
      create folder (sDir & "/built")
      repeat for each item tCase in "plain,files"
         try
            ssBuild tCase, tTargets
            ssRecord "STEP" && tCase && "ok"
         catch tError
            ssRecord "STEP" && tCase && "FAILED" && ssJoin(tError)
         end try
      end repeat
   catch tError
      ssRecord "STEP setup FAILED" && ssJoin(tError)
   end try
   ssRecord "DONE"
end ssRun

function ssTargets
   local tTarget, tTargets
   repeat for each item tTarget in "MacOSX x86-64,Windows x86-64,Linux x64"
      if there is a file revSBEnginePath(tTarget) or there is a folder revSBEnginePath(tTarget) then
         put tTarget & comma after tTargets
      end if
   end repeat
   delete the last char of tTargets
   return tTargets
end ssTargets

-- (in two halves: this script is not one that stays on a server)
function ssMark
   return "-- beyond-remote:" && "server-only"
end ssMark

-- The built stack's own script: the words of the mark where they mark
-- nothing, and, in the standalone, when OXT_SAME_REPORT names a file,
-- what the program finds of itself written there (the scripts it has,
-- its substacks, stack files and properties, the files beside it, and a
-- call into its stack file), for the two builds' programs to be compared
-- as they run: the stack a standalone carries is not written the same
-- way twice, so its bytes cannot be
function ssAppScript
   local tScript
   put "on openStack" & return & \
         "   -- the words" && ssMark() && "in a sentence mark nothing" & return & \
         "   local tWords, tReport, tStack, tSet, tFolder, tRule, tProps" & return & \
         "   put " & quote & ssMark() & quote & " into tWords" & return & \
         "   if the environment is " & quote & "development" & quote & " or $OXT_SAME_REPORT is empty then exit openStack" & return & \
         "   put " & quote & "environment " & quote & " & the environment & return into tReport" & return & \
         "   put " & quote & "words " & quote & " & tWords & return after tReport" & return & \
         "   repeat for each line tStack in (the short name of me & return & the substacks of me)" & return & \
         "      if tStack is empty then next repeat" & return & \
         "      put " & quote & "stack " & quote & " & tStack && the number of controls of stack tStack && " & \
         "the number of cards of stack tStack && the mainStack of stack tStack && " & \
         "the number of lines of the script of stack tStack & return after tReport" & return & \
         "      put " & quote & "script " & quote & " & base64Encode(the script of stack tStack) & return after tReport" & return & \
         "      repeat for each line tSet in the customPropertySets of stack tStack" & return & \
         "         put the customProperties[tSet] of stack tStack into tProps" & return & \
         "         put " & quote & "set " & quote & " & tStack && tSet && the keys of tProps & return after tReport" & return & \
         "      end repeat" & return & \
         "   end repeat" & return & \
         "   put " & quote & "button " & quote & " & base64Encode(the script of button 1 of me) & return after tReport" & return & \
         "   put " & quote & "stackFiles " & quote & " & the stackFiles of me & return after tReport" & return & \
         "   put " & quote & "externals " & quote & " & the externals of me & return after tReport" & return & \
         "   put the filename of me into tFolder" & return & \
         "   set the itemDelimiter to slash" & return & \
         "   delete the last item of tFolder" & return & \
         "   put " & quote & "files " & quote & " & files(tFolder) & return & " & quote & "folders " & quote & " & folders(tFolder) & return after tReport" & return & \
         "   try" & return & \
         "      put value(" & quote & "sameRule()" & quote & ", stack " & quote & "SameRules" & quote & ") into tRule" & return & \
         "   catch tRule" & return & \
         "      put " & quote & "no stack file" & quote & " into tRule" & return & \
         "   end try" & return & \
         "   put " & quote & "rule " & quote & " & line 1 of tRule & return after tReport" & return & \
         "   put tReport into url (" & quote & "binfile:" & quote & " & $OXT_SAME_REPORT)" & return & \
         "   quit" & return & \
         "end openStack" into tScript
   return tScript
end ssAppScript

command ssWrite pFile, pText
   put textEncode(pText, "UTF-8") into url ("binfile:" & pFile)
end ssWrite

command ssBuild pCase, pTargets
   global gREVStackStatus
   local tStack, tFile, tOut, tSet, tTarget, tResult, tCount, tBytes, tSub
   put "Same" & toUpper(char 1 of pCase) & char 2 to -1 of pCase into tStack
   put sDir & slash & tStack & ".oxtstack" into tFile
   put sDir & "/built/" & pCase into tOut
   create folder tOut
   create stack tStack
   set the defaultStack to tStack
   create button "Go"
   set the script of button "Go" of stack tStack to "on mouseUp" & return & "   answer the date" & return & "end mouseUp"
   set the script of stack tStack to ssAppScript()
   -- (with a stack file the builder is given one target: for a second
   -- one it loads the stack file again from the first one's folder and
   -- asks what to do with the one already open, with either script)
   if pCase is "files" then put the last item of pTargets into pTargets
   put tStack into tSet["name"]
   repeat for each item tTarget in revSBDesktopTargets()
      put tTarget is among the items of pTargets into tSet[tTarget]
   end repeat
   put "search" into tSet["inclusions"]
   if pCase is "files" then
      -- a substack, a script-only stack among the stackFiles, and Copy
      -- Files: a file, a folder with a folder in it, a script that has
      -- the mark's words after code, a text file and bytes that are no text
      put tStack & "Sub" into tSub
      create stack tSub
      set the mainStack of stack tSub to tStack
      set the script of stack tSub to "on closeStack" & return & "   beep" & return & "end closeStack"
      create folder (sDir & "/same-assets")
      create folder (sDir & "/same-assets/deep")
      ssWrite sDir & "/same-rules.livecodescript", "script " & quote & "SameRules" & quote & return & \
            "function sameRule" & return & "   return 7" & return & "end sameRule" & return
      ssWrite sDir & "/same-assets/notes.txt", "pictures and sounds" & return & "see" && ssMark() && "in the manual" & return
      ssWrite sDir & "/same-assets/deep/after-code.livecodescript", "script " & quote & "SameAfter" & quote & return & \
            "on help" & return & "   beep" && ssMark() & return & "end help" & return
      put numToByte(0) & numToByte(255) & numToByte(137) & "PNG" & numToByte(13) & numToByte(10) & ssMark() \
            into url ("binfile:" & sDir & "/same-assets/deep/bytes.png")
      ssWrite sDir & "/same-alone.txt", "a file listed alone" & return
      set the stackFiles of stack tStack to "SameRules,same-rules.livecodescript"
      put "same-assets" & return & "same-alone.txt" into tSet["files"]
   end if
   put tOut into tSet["defaultBuildFolder"]
   set the customProperties["cRevStandaloneSettings"] of stack tStack to tSet
   save stack tStack as tFile
   delete variable gREVStackStatus[tStack]

   ssRecord "CASE" && pCase && "start"
   -- the builder's dialogs on, as a person has them, with its success
   -- message left out (pSuppressSuccessMsg)
   dispatch "revSetTestEnvironment" to stack "Home" with false
   try
      dispatch "revSaveAsStandalone" to stack "revSaveAsStandalone" with tStack, tOut, false, true
      put the result into tResult
   finally
      dispatch "revSetTestEnvironment" to stack "Home" with true
   end try
   ssRecord "CASE" && pCase && "end"
   if there is a stack "revBuildResults" then close stack "revBuildResults"
   if there is a stack "revStandaloneProgress" then close stack "revStandaloneProgress"

   put 0 into tCount
   put 0 into tBytes
   ssCountFiles tOut, tCount, tBytes
   ssRecord "FILES" && pCase && tCount && tBytes
   if tStack is among the lines of the openStacks then close stack tStack
   if tResult is not empty then throw "the build said" && quote & ssJoin(tResult) & quote
   if tCount is 0 then throw "the build wrote nothing into" && tOut
end ssBuild

command ssCountFiles pFolder, @rCount, @rBytes
   local tLine, tFolder
   repeat for each line tLine in files(pFolder, "detailed")
      add 1 to rCount
      set the itemDelimiter to comma
      add item 2 of tLine to rBytes
   end repeat
   repeat for each line tFolder in folders(pFolder)
      if tFolder is among the items of ".,.." then next repeat
      ssCountFiles pFolder & slash & tFolder, rCount, rBytes
   end repeat
end ssCountFiles

function ssJoin pText
   replace return with " | " in pText
   return pText
end ssJoin
