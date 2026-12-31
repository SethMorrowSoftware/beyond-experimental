script "OXTBuildCheckup"
-- OXT-Beyond: makes the stack of Beyond Checkup from the scripts beside this
-- one. tools/checkup/build_checkup.py runs it, with a folder that it has
-- filled:
--
--    <development engine> -ui build-checkup.livecodescript
--
--    $CHECKUP_WORK   the folder: kit/ holds the files that go into the stack
--                    for the hidden engines, and files.txt, known.txt,
--                    compile.txt, benchmarks.txt and version.txt what the
--                    stack knows (see build_checkup.py)
--    $CHECKUP_OUT    the stack to write
--
-- It ends with "DONE" on stdout, or "FAILED <why>" and status 1.

local sWork

on startup
   local tBeside, tError
   set the itemDelimiter to "/"
   put item 1 to -2 of the effective filename of me into tBeside
   put $CHECKUP_WORK into sWork
   try
      buildStack tBeside, $CHECKUP_OUT
      write "DONE" & return to stdout
   catch tError
      write "FAILED" && tError & return to stdout
      quit 1
   end try
   quit 0
end startup

private function buildText pFile
   local tText
   put url ("binfile:" & pFile) into tText
   if the result is not empty then
      throw "cannot read" && pFile
   end if
   put textDecode(tText, "UTF-8") into tText
   replace numToChar(13) with empty in tText
   if the last char of tText is return then
      delete the last char of tText
   end if
   return tText
end buildText

-- A script-only stack's script, without the line that names the stack
private function buildScript pFile
   return line 2 to -1 of buildText(pFile)
end buildScript

private command buildSetScript pObject, pFile
   set the script of pObject to buildScript(pFile)
   if the result is not empty then
      throw pFile && "does not compile:" && line 1 of the result
   end if
end buildSetScript

private command buildStack pHere, pOut
   local tStack, tKit, tPath, tKnown, tLine, tFiles, tCount, tRunner
   -- (what the hidden engines run is compiled here too: a script that does
   -- not compile would leave an engine waiting there without a word)
   create invisible stack "Try"
   repeat for each item tRunner in "runner.livecodescript,ide-compile-check.livecodescript"
      buildSetScript the long id of stack "Try", sWork & "/kit/" & tRunner
   end repeat
   delete stack "Try"

   lock messages
   create invisible stack "Beyond Checkup"
   put the long id of stack "Beyond Checkup" into tStack
   set the defaultStack to "Beyond Checkup"
   buildSetScript tStack, pHere & "/checkup.livecodescript"
   buildSetScript the long id of card 1 of stack "Beyond Checkup", pHere & "/card.livecodescript"

   put buildText(sWork & "/files.txt") into tFiles
   set the uTestFiles of tStack to tFiles
   set the itemDelimiter to tab
   repeat for each line tLine in tFiles
      add item 2 of tLine to tCount
   end repeat
   set the uTestCount of tStack to tCount
   set the uMadeFor of tStack to buildText(sWork & "/version.txt")
   set the uKnownCompile of tStack to buildText(sWork & "/compile.txt")
   set the uBenchmarks of tStack to buildText(sWork & "/benchmarks.txt")
   repeat for each line tLine in buildText(sWork & "/known.txt")
      put item 2 of tLine & return after tKnown[item 1 of tLine]
   end repeat
   set the uKnownTests of tStack to tKnown
   repeat for each line tPath in buildText(sWork & "/kit.txt")
      put url ("binfile:" & sWork & "/kit/" & tPath) into tKit[tPath]
   end repeat
   set the uKit of tStack to compress(arrayEncode(tKit))

   send "cwBuild" to card 1 of stack "Beyond Checkup"
   set the title of tStack to "Beyond Checkup"
   set the destroyStack of tStack to true
   set the cantModify of tStack to true
   set the visible of tStack to true
   save stack "Beyond Checkup" as pOut
   if the result is not empty then
      throw "cannot save:" && the result
   end if
   unlock messages
end buildStack
