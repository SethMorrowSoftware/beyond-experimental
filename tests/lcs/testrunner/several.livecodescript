script "TestRunnerSeveral"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

-- "_testrunner.livecodescript invoke FILE TEST TEST..." has one engine run
-- several tests, and says where each begins (tools/ci/memcheck_tests.py)

on TestSetup
   -- (a standalone runs its own stack, and no other)
   TestSkipIf "standalone"
end TestSetup

-- What an engine prints that runs the tests pTests of a file of two: its lines
-- that are the result of something or say which test it is
private function linesOf pTests
   local tFile, tOutput, tLines
   put specialFolderPath("temporary") & "/oxt-several-" & the milliseconds & "-" & random(1000000) & ".livecodescript" into tFile
   put "script" && quote & "TestRunnerSeveralInner" & quote & return & \
         "global gSeen" & return & \
         "on TestFirst" & return & \
         "   put" && quote & "first" & quote && "into gSeen" & return & \
         "   TestAssert" && quote & "the first" & quote & ", true" & return & \
         "end TestFirst" & return & \
         "on TestSecond" & return & \
         "   TestAssert" && quote & "the second sees" & quote && "&& gSeen, true" & return & \
         "end TestSecond" & return into url ("file:" & tFile)
   TestRunStack "-ui", TestGetEngineRepositoryPath() & "/tests/_testrunner.livecodescript", \
         "invoke" && quote & tFile & quote && pTests
   put it into tOutput
   delete file tFile
   repeat for each line tLine in tOutput
      if tLine begins with "ok" or tLine begins with "not ok" or tLine begins with "###" then
         put word 1 to -1 of tLine & return after tLines
      end if
   end repeat
   delete the last char of tLines
   return tLines
end linesOf

on TestSeveralTestsInOneEngine
   TestAssertIs "two tests", linesOf("TestFirst TestSecond"), "### TestFirst" & return & \
         "ok - script compiles" & return & "ok - the first" & return & \
         "### TestSecond" & return & \
         "ok - script compiles" & return & "ok - the second sees first" & return & "###"
end TestSeveralTestsInOneEngine

-- As before: what one test prints is all there is
on TestOneTestInAnEngine
   TestAssertIs "one test", linesOf("TestSecond"), \
         "ok - script compiles" & return & "ok - the second sees"
end TestOneTestInAnEngine
