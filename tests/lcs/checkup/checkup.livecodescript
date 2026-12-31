script "TestBeyondCheckup"
-- OXT-Beyond: tests of what Beyond Checkup (tools/checkup/checkup.livecodescript)
-- says and does not say: names are taken out of a report, a part that the
-- user leaves out is not in it, and what is private is in it only when they
-- ask. tools/ci/checkup_check.py runs the checkup itself, from its beginning
-- to its report.

local sCheckup

on TestSetup
   put TestGetEngineRepositoryPath() & "/tools/checkup/checkup.livecodescript" into sCheckup
   if there is not a file sCheckup then
      return "SKIP the checkup's scripts are not here"
   end if
   get the short name of stack sCheckup
end TestSetup

private function __Ask pFunction, pOne, pTwo, pThree
   dispatch function pFunction to stack sCheckup with pOne, pTwo, pThree
   return the result
end __Ask

on TestHomeFolderIsTakenOut
   TestAssertIs "a path in the home folder", \
         __Ask("ckRedact", "file" & tab & "C:/Users/ada/Stacks/My Game.oxtstack", "C:/Users/ada", "ADAS-PC"), \
         "file" & tab & "~/Stacks/My Game.oxtstack"
   TestAssertIs "with the slashes of Windows", \
         __Ask("ckRedact", "file" & tab & "C:\Users\ada\Stacks", "C:/Users/ada", "ADAS-PC"), \
         "file" & tab & "~\Stacks"
   TestAssertIs "the user's folder on another disk", \
         __Ask("ckRedact", "file" & tab & "/media/ada/disk/x", "/home/ada", "ADAS-PC"), \
         "file" & tab & "/media/(user)/disk/x"
end TestHomeFolderIsTakenOut

on TestComputerIsTakenOut
   TestAssertIs "the computer's name", \
         __Ask("ckRedact", "address" & tab & "ADAS-PC:/opt/oxt", "/home/ada", "ADAS-PC"), \
         "address" & tab & "(computer):/opt/oxt"
end TestComputerIsTakenOut

on TestOrdinaryWordsStay
   -- (a user called "text" or "script" must not lose those words)
   TestAssertIs "a user's name that is a word", \
         __Ask("ckRedact", "text" & tab & "all text passed", "/home/text", "abc"), \
         "text" & tab & "all text passed"
   TestAssertIs "the name of a line", \
         __Ask("ckRedact", "speed" & tab & "on speed", "/home/ada", "speed"), \
         "speed" & tab & "on (computer)"
end TestOrdinaryWordsStay

on TestLinesAreKept
   TestAssertIs "lines", __Ask("ckRedact", "a" & tab & "1" & return & "b" & tab & "2" & return, "/home/ada", "ADAS-PC"), \
         "a" & tab & "1" & return & "b" & tab & "2" & return
   TestAssertIs "tabs in a value", __Ask("ckRedact", "a" & tab & "1" & tab & "2", "/home/ada", "ADAS-PC"), "a" & tab & "1" & tab & "2"
end TestLinesAreKept

on TestReportHasWhatIsAskedFor
   local tOptions, tReport
   put "It froze" & return & "twice" into tOptions["words"]
   put "  Ada  " into tOptions["name"]
   put __Ask("ckReport", tOptions) into tReport
   TestAssertIs "its first line", line 1 of tReport, "Beyond Checkup report"
   TestAssert "the name", ("from" & tab & "Ada") is among the lines of tReport
   TestAssert "the words, as they were typed", tReport contains "[words]" & return & "It froze" & return & "twice"
   put __Ask("ckReport", empty) into tReport
   TestAssert "no name when there is none", not (tReport contains return & "from" & tab)
   TestAssert "no words when there are none", not (tReport contains "[words]")
end TestReportHasWhatIsAskedFor

private function __Computer pProgram
   return "program" & tab & pProgram & return & "version" & tab & "0.2.10" & return & "build" & tab & "202612310019" & return & \
         "system" & tab & "Windows 11 26H2 build 26300" & return & "processor" & tab & "x86_64"
end __Computer

on TestAnIssueSaysWhatFailed
   local tFound, tIssue
   put "bad" into tFound["engine"]["state"]
   put "1 of 1,701 tests failed." into tFound["engine"]["headline"]
   put "failed" & tab & "1" & return & "   core/math/math.livecodescript TestSum" & tab & "fails: two and two" & return & \
         "   core/math/math.livecodescript TestOther" & tab & "passes by itself, and fails after other tests: x" & return into tFound["engine"]["lines"]
   put __Ask("ckIssue", tFound, __Computer("OXT-Beyond Experimental")) into tIssue
   TestAssertIs "its title", tIssue["title"], "Checkup: TestSum fails on Windows"
   TestAssert "the test and why", tIssue["body"] contains "  - core/math/math.livecodescript TestSum fails: two and two"
   TestAssert "not one that passes by itself", not (tIssue["body"] contains "TestOther")
   TestAssert "the program and the system", tIssue["body"] contains "OXT-Beyond Experimental 0.2.10, build 202612310019" & return & "Windows 11 26H2 build 26300, x86_64"
   TestAssert "Experimental's repository", tIssue["address"] begins with "https://github.com/SethMorrowSoftware/beyond-experimental/issues/new?title=Checkup"
   put __Ask("ckIssue", tFound, __Computer("OXT-Beyond")) into tIssue
   TestAssert "OXT-Beyond's own", tIssue["address"] begins with "https://github.com/SethMorrowSoftware/OpenXTalk-Beyond/issues/new?title=Checkup"
   TestAssertIs "none for another program", __Ask("ckIssue", tFound, __Computer("OpenXTalk Lite")), empty
end TestAnIssueSaysWhatFailed

on TestAnAddressIsNotTooLong
   local tFound, tIssue, tIndex, tWords
   put "bad" into tFound["engine"]["state"]
   put "300 of 1,701 tests failed." into tFound["engine"]["headline"]
   repeat with tIndex = 1 to 300
      put "   core/interface/some-long-name-of-a-file.livecodescript TestNumber" & tIndex & tab & "fails: what it says, at some length" & return after tFound["engine"]["lines"]
   end repeat
   repeat 200 times
      put "words " after tWords
   end repeat
   put __Ask("ckIssue", tFound, __Computer("OXT-Beyond"), tWords) into tIssue
   TestDiagnostic the number of chars of tIssue["address"]
   TestAssert "short enough for Windows", the number of chars of tIssue["address"] <= 1900
   TestAssert "it says how many more there are", tIssue["body"] contains "more, in the report"
   TestAssertIs "its title", tIssue["title"], "Checkup: 300 engine tests fail on Windows (TestNumber1, TestNumber2, ...)"
end TestAnAddressIsNotTooLong

on TestAnIssueInTheUsersWords
   local tIssue
   put __Ask("ckIssue", empty, __Computer("OXT-Beyond"), "The mouse stops" & return & "when two games run") into tIssue
   TestAssertIs "its title", tIssue["title"], "Checkup: The mouse stops (Windows)"
   TestAssert "the words", tIssue["body"] contains "when two games run"
end TestAnIssueInTheUsersWords

on TestAnErrorIsInWords
   -- (the engine's names for the numbers come with a checkup's tests, and are
   -- not here)
   local tRunner, tWhy
   put TestGetEngineRepositoryPath() & "/tools/checkup/runner.livecodescript" into tRunner
   if there is not a file tRunner then
      return "SKIP the checkup's scripts are not here"
   end if
   get the short name of stack tRunner
   dispatch function "runnerWhy" to stack tRunner with "ok - script compiles" & return & \
         "not ok - execute test: 241,52,1,TestOne" & return & "# 241,52,1,TestOne" & return & "# 353,0,0,x" & return & "# 573,272,1" & return & \
         "not ok - two and two" & return & "# expected: 4" & return & \
         "not ok - known # TODO later" & return & "# 241,9,1,TestOne" & return
   put the result into tWhy
   TestAssertIs "a script error, with the lines of the file", line 1 of tWhy, "execute test: error 241 (line 53); error 573 (line 273)"
   TestAssertIs "another", line 2 of tWhy, "two and two"
   TestAssertIs "none that is known", the number of lines of tWhy, 2
end TestAnErrorIsInWords

on TestTheDayIsRight
   -- (the report's own calendar, against the engine's)
   local tReport, tMade, tDate
   put __Ask("ckReport", empty) into tReport
   put line 3 of tReport into tMade
   put the seconds into tDate
   convert tDate from seconds to dateItems
   TestAssert "made at a time in UTC", matchText(tMade, "^made\t20[0-9]{2}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2} UTC$")
   TestAssert "in this year, or the one beside it", abs(char 6 to 9 of tMade - item 1 of tDate) <= 1
end TestTheDayIsRight
