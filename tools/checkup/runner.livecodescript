script "BeyondCheckupRunner"
-- OXT-Beyond: the part of Beyond Checkup (tools/checkup/README.md) that runs
-- in engines of its own, without windows, beside the IDE. A test that ends
-- an engine then ends one of these, and not the IDE with somebody's work in
-- it. The checkup starts it as
--
--    <standalone engine> -ui runner.livecodescript tests LIST LOG
--    <standalone engine> -ui runner.livecodescript bench FOLDER LOG
--
-- and reads LOG while it runs. Each line goes to LOG at once, and a test is
-- named before it begins: when the engine ends or hangs, the last line of
-- the log says in which test.
--
-- LIST has a line for each file of tests, by its path in tests/lcs, and after
-- it, when not all of its tests are to run:
--    path|+TestOne,TestTwo    these only
--    path|-TestOne,TestTwo    all but these
--
-- LOG:
--    ENGINE <version> <milliseconds when the script began>
--    START <path> <test>
--    DONE <path> <test> <ms> PASS|SKIP|KNOWN|FAIL
--    WHY <what failed>          after a DONE with FAIL, a line for each
--    BENCH <name> <median ms>
--    TROUBLE <what stopped the runner>
--    END
--
-- The script is plain LiveCode 9, as all of the checkup is.

local sBegan, sLog, sHere, sFolder, sErrorNames

on startup
   put the milliseconds into sBegan
   send "runnerMain" to me in 0 milliseconds
end startup

private command runnerLog pText
   open file sLog for binary append
   write textEncode(pText & return, "UTF-8") to file sLog
   close file sLog
end runnerLog

on runnerMain
   local tError, tBefore
   set the hideConsoleWindows to true
   set the playLoudness to 0
   set the itemDelimiter to "/"
   put item 1 to -2 of the effective filename of me into sHere
   put $4 into sLog
   try
      runnerLog "ENGINE" && the version && sBegan
      put runnerOwnFolder() into tBefore
      if $2 is "bench" then
         put $3 into sFolder
         runnerBench
      else
         runnerTests $3
      end if
   catch tError
      runnerLog "TROUBLE" && line 1 of tError
   end try
   -- (Windows does not delete a folder that a program is in)
   if tBefore is not empty then
      set the defaultFolder to tBefore
   end if
   runnerLog "END"
   quit 0
end runnerMain

-- Some tests make files in the current folder. At first that is the one the
-- IDE was started in, where nobody may write when it is the IDE's own in
-- Program Files, and where nothing of the checkup's belongs when it is
-- another. So this engine goes into a folder of its own in the checkup's,
-- named like its log. Returns the folder it was in.
private function runnerOwnFolder
   local tBefore, tFolder, tResult
   put the defaultFolder into tBefore
   put sLog & ".files" into tFolder
   create folder tFolder
   put the result into tResult
   if there is not a folder tFolder then
      runnerLog "TROUBLE the tests have no folder of their own:" && tResult
      return empty
   end if
   set the defaultFolder to tFolder
   return tBefore
end runnerOwnFolder

################################################################################
#
# The tests
#

private command runnerTests pList
   local tItems, tItem, tPath, tWhich, tNames, tName, tIndex, tFile
   put url ("binfile:" & pList) into tItems
   replace numToChar(13) with empty in tItems
   set the behavior of me to the long id of stack (sHere & "/tests/_testrunnerbehavior.livecodescript")
   runnerFindEncryption
   TestRunnerInvokeLoadLibraries
   TestOutputToVariable
   start using stack (sHere & "/tests/_testerlib.livecodescript")
   set the itemDelimiter to "|"
   repeat for each line tItem in tItems
      if tItem is empty then
         next repeat
      end if
      put item 1 of tItem into tPath
      put item 2 of tItem into tWhich
      put sHere & "/tests/lcs/" & tPath into tFile
      if there is not a file tFile then
         next repeat
      end if
      put TesterParseTestCommandNames(tFile) into tNames
      repeat with tIndex = 1 to the number of elements of tNames
         put tNames[tIndex] into tName
         if runnerIsAlone() then
            exit runnerTests
         end if
         if runnerWants(tName, tWhich) then
            runnerOneTest tPath, tFile, tName
         end if
      end repeat
   end repeat
end runnerTests

-- The engine looks for its library of encryption beside itself. The checkup
-- puts one there on Windows and Linux, where it runs a copy of the engine. On
-- a Mac the engine runs where it is installed (a copy would lose its
-- signature), and nothing is put into the installation: the engine is told
-- where its library is. In a package that is the Support folder of its
-- runtime, and in a build's own folder it is beside the engine's app.
private command runnerFindEncryption
   local tFolder, tLibrary
   if the platform is not "MacOS" then
      exit runnerFindEncryption
   end if
   put specialFolderPath("engine") into tFolder
   set the itemDelimiter to "/"
   -- (from <app>/Contents/MacOS to the folder that the app is in)
   delete item -3 to -1 of tFolder
   put tFolder & "/Support/revsecurity" into tLibrary
   if there is not a file (tLibrary & ".dylib") then
      put tFolder & "/revsecurity" into tLibrary
   end if
   if there is a file (tLibrary & ".dylib") then
      set the revLibraryMapping["revsecurity"] to tLibrary
   end if
end runnerFindEncryption

-- Whether the checkup that started this engine is gone: it writes the time
-- into alive.txt every few seconds
private function runnerIsAlone
   local tFile, tTime
   put sHere & "/../alive.txt" into tFile
   if there is not a file tFile then
      return false
   end if
   put url ("binfile:" & tFile) into tTime
   return tTime is an integer and the seconds - tTime > 60
end runnerIsAlone

private function runnerWants pName, pWhich
   local tNames
   if pWhich is empty then
      return true
   end if
   put char 2 to -1 of pWhich into tNames
   if char 1 of pWhich is "+" then
      return pName is among the items of tNames
   end if
   return pName is not among the items of tNames
end runnerWants

private command runnerOneTest pPath, pFile, pName
   local tBegan, tMs, tOutput, tLine, tVerdict, tWhy, tError
   runnerLog "START" && pPath && pName
   put the milliseconds into tBegan
   try
      TestRunnerInvokeTestCommand pFile, pName
      put TestFetchAndClearOutput() into tOutput
   catch tError
      put "not ok - the test stopped:" && line 1 of tError into tOutput
   end try
   put the milliseconds - tBegan into tMs
   put runnerVerdict(tOutput) into tVerdict
   runnerLog "DONE" && pPath && pName && tMs && tVerdict
   if tVerdict is "FAIL" then
      put runnerWhy(tOutput) into tWhy
      repeat for each line tLine in tWhy
         runnerLog "WHY" && tLine
      end repeat
   end if
end runnerOneTest

-- What failed, a line for each. After a script error the test says it in
-- numbers, "# 241,52,1,TestName" a line: they are given in the engine's words
-- for them, so that a report says what went wrong and where. (The line is that
-- of the file, whose first one names the stack and is not in the script)
function runnerWhy pOutput
   local tLine, tWhy, tErrors, tList
   repeat for each line tLine in pOutput
      if tLine begins with "not ok" or tLine begins with "ok" then
         put runnerWhyLine(tWhy, tErrors) after tList
         put empty into tWhy
         put empty into tErrors
         if tLine begins with "not ok" and not (tLine contains "# TODO") then
            put word 3 to -1 of tLine into tWhy
            if word 1 of tWhy is "-" then
               put word 2 to -1 of tWhy into tWhy
            end if
         end if
      else if tWhy is not empty and matchText(tLine, "^# [0-9]+,[1-9][0-9]*,[0-9]+") then
         -- (one with line 0 only names the object)
         put char 3 to -1 of tLine & return after tErrors
      end if
   end repeat
   put runnerWhyLine(tWhy, tErrors) after tList
   return tList
end runnerWhy

private function runnerWhyLine pWhy, pErrors
   local tWords, tNumber, tCode, tText
   if pWhy is empty then
      return empty
   end if
   if pErrors is not empty then
      if pWhy begins with "execute test:" then
         put "execute test:" into pWhy
      end if
      repeat with tNumber = 1 to min(4, the number of lines of pErrors)
         put item 1 of line tNumber of pErrors into tCode
         put runnerErrorName(tCode) into tText
         if tText is empty then
            put "error" && tCode into tText
         end if
         put tText && "(line" && (item 2 of line tNumber of pErrors + 1) & ")" & "; " after tWords
      end repeat
      put pWhy && char 1 to -3 of tWords into pWhy
   end if
   return char 1 to 300 of pWhy & return
end runnerWhyLine

-- The engine's words for an error's number, from the list of them that comes
-- with the tests: "// {EE-0241} Handler: error in statement"
private function runnerErrorName pCode
   local tLine, tMark
   if sErrorNames is empty then
      put url ("binfile:" & sHere & "/engine/src/executionerrors.h") into sErrorNames
      replace numToChar(13) with empty in sErrorNames
   end if
   put "{EE-" & format("%04d", pCode) & "} " into tMark
   put lineOffset(tMark, sErrorNames) into tLine
   if tLine is 0 then
      return empty
   end if
   return char (offset(tMark, line tLine of sErrorNames) + 10) to -1 of line tLine of sErrorNames
end runnerErrorName

-- A test's result, as tools/ci/run_engine_tests.py counts them: the worst of
-- its lines, and SKIP when nothing but "script compiles" was tried
private function runnerVerdict pOutput
   local tLine, tPassed, tSkipped, tKnown, tFailed
   put 0 into tPassed
   put 0 into tSkipped
   put 0 into tKnown
   put 0 into tFailed
   repeat for each line tLine in pOutput
      if tLine begins with "not ok" then
         if tLine contains "# TODO" then
            add 1 to tKnown
         else
            add 1 to tFailed
         end if
      else if tLine begins with "ok" then
         if tLine contains "# SKIP" then
            add 1 to tSkipped
         else
            add 1 to tPassed
         end if
      end if
   end repeat
   if tFailed > 0 then
      return "FAIL"
   end if
   if tKnown > 0 then
      return "KNOWN"
   end if
   if tSkipped > 0 and tPassed <= 1 then
      return "SKIP"
   end if
   if tPassed is 0 then
      return "FAIL"
   end if
   return "PASS"
end runnerVerdict

################################################################################
#
# The benchmarks
#
# Each does a fixed piece of work, small enough that five of them take well
# under a second on an ordinary computer; the median of the five is reported.
# A change to one makes its times incomparable with those of older reports:
# give it a new name then.
#

private command runnerBench
   local tName
   repeat for each item tName in "adds,comparisons,calls,joining,words,items,arrays,sorting,replacing,patterns,digests,numbers,longField,bigFile,smallFiles,saveStack,openStack"
      runnerTime tName
   end repeat
end runnerBench

private command runnerTime pName
   local tTimes, tBegan, tError
   try
      dispatch "benchReady" to me with pName
      repeat 5 times
         put the long seconds into tBegan
         dispatch ("bench_" & pName) to me
         put (the long seconds - tBegan) * 1000 & comma after tTimes
      end repeat
      delete the last char of tTimes
      sort items of tTimes ascending numeric
      runnerLog "BENCH" && pName && format("%.1f", item 3 of tTimes)
   catch tError
      runnerLog "BENCH" && pName && "none"
   end try
end runnerTime

local sText, sList, sArray, sBytes

-- What the benchmarks work on, made before the clock starts
on benchReady pName
   local tIndex
   if sText is empty then
      repeat 4000 times
         put "alpha beta gamma delta epsilon zeta eta theta iota kappa " after sText
      end repeat
      set the randomSeed to 1931
      repeat with tIndex = 1 to 20000
         put random(1000000) & comma & "name" & tIndex & return after sList
      end repeat
   end if
   if pName is "bigFile" and sBytes is empty then
      put sText into sBytes
      repeat while the number of bytes of sBytes < 16000000
         put sBytes after sBytes
      end repeat
   end if
   if pName is among the items of "saveStack,openStack" and there is not a stack "Checkup Bench" then
      lock messages
      create invisible stack "Checkup Bench"
      set the defaultStack to "Checkup Bench"
      repeat with tIndex = 1 to 400
         create button ("Button" && tIndex)
         set the script of it to "on mouseUp" & return & "   beep" && tIndex & return & "end mouseUp"
      end repeat
      unlock messages
      save stack "Checkup Bench" as (sFolder & "/bench-open.livecode")
      set the name of stack "Checkup Bench" to "Checkup Bench Saved"
      set the filename of stack "Checkup Bench Saved" to empty
   end if
end benchReady

on bench_adds
   local tIndex, tSum
   repeat with tIndex = 1 to 1500000
      add tIndex to tSum
   end repeat
end bench_adds

on bench_comparisons
   local tIndex, tA, tB, tCount
   put "the quick brown fox jumps over the lazy dog" into tA
   put "the quick brown fox jumps over the lazy cat" into tB
   repeat with tIndex = 1 to 120000
      if tIndex mod 7 is 3 then add 1 to tCount
      if tA < tB then add 1 to tCount
   end repeat
end bench_comparisons

on bench_calls
   local tIndex, tSum
   repeat with tIndex = 1 to 100000
      put benchTwice(tIndex) into tSum
   end repeat
end bench_calls

private function benchTwice pNumber
   return pNumber + pNumber
end benchTwice

on bench_joining
   local tIndex, tOut
   repeat with tIndex = 1 to 150000
      put "line" && tIndex & return after tOut
   end repeat
end bench_joining

on bench_words
   local tCount
   repeat 20 times
      put the number of words of sText into tCount
   end repeat
end bench_words

on bench_items
   local tLine, tSum
   repeat for each line tLine in sList
      add item 1 of tLine to tSum
   end repeat
   repeat for each line tLine in sList
      add the number of chars of item 2 of tLine to tSum
   end repeat
end bench_items

on bench_arrays
   local tIndex, tArray, tKey, tSum
   repeat with tIndex = 1 to 40000
      put tIndex into tArray["key" & tIndex]
   end repeat
   repeat for each key tKey in tArray
      add tArray[tKey] to tSum
   end repeat
end bench_arrays

on bench_sorting
   local tList
   put sList into tList
   sort lines of tList ascending numeric by item 1 of each
   sort lines of tList ascending text by item 2 of each
end bench_sorting

on bench_replacing
   local tText
   repeat 30 times
      put sText into tText
      replace "gamma" with "GAMMA RAY" in tText
      replace "GAMMA RAY" with "gamma" in tText
   end repeat
end bench_replacing

on bench_patterns
   local tLine, tNumber, tName, tCount
   repeat for each line tLine in line 1 to 15000 of sList
      if matchText(tLine, "^([0-9]+),(name[0-9]*7)$", tNumber, tName) then
         add 1 to tCount
      end if
   end repeat
end bench_patterns

on bench_digests
   local tDigest
   repeat 40 times
      put md5Digest(sText) into tDigest
      put base64Encode(sText) into tDigest
   end repeat
end bench_digests

on bench_numbers
   local tIndex, tText
   repeat with tIndex = 1 to 60000
      put tIndex / 7 into tText
      put char 1 to 3 of tText into tText
   end repeat
end bench_numbers

on bench_longField
   local tHeight
   lock messages
   create invisible stack "Checkup Bench Field"
   set the defaultStack to "Checkup Bench Field"
   create field "Long"
   set the rect of field "Long" to 10,10,390,390
   put line 1 to 4000 of sList into field "Long"
   put the formattedHeight of field "Long" into tHeight
   set the scroll of field "Long" to tHeight div 2
   delete stack "Checkup Bench Field"
   unlock messages
end bench_longField

on bench_bigFile
   local tPath, tData
   put sFolder & "/bench-big.bin" into tPath
   put sBytes into url ("binfile:" & tPath)
   put url ("binfile:" & tPath) into tData
   if the number of bytes of tData is not the number of bytes of sBytes then
      throw "the file came back with another length"
   end if
   delete file tPath
end bench_bigFile

on bench_smallFiles
   local tIndex, tPath, tText
   repeat with tIndex = 1 to 60
      put sFolder & "/bench-small-" & tIndex & ".txt" into tPath
      put "small file" && tIndex into url ("file:" & tPath)
      put url ("file:" & tPath) into tText
      delete file tPath
   end repeat
end bench_smallFiles

on bench_saveStack
   lock messages
   save stack "Checkup Bench Saved" as (sFolder & "/bench-save.livecode")
   if the result is not empty then
      throw the result
   end if
   unlock messages
end bench_saveStack

on bench_openStack
   local tCount
   lock messages
   repeat 15 times
      put the number of controls of card 1 of stack (sFolder & "/bench-open.livecode") into tCount
      delete stack "Checkup Bench"
   end repeat
   unlock messages
   if tCount is not 400 then
      throw "the stack came back with" && tCount && "controls"
   end if
end bench_openStack
