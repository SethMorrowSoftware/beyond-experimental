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

on TestTheDayIsRight
   -- (the report's own calendar, against the engine's)
   local tReport, tMade, tDate
   put __Ask("ckReport", empty) into tReport
   put line 3 of tReport into tMade
   put the seconds into tDate
   convert tDate from seconds to dateItems
   TestAssert "made at a time in UTC", tMade matches regex "^made\t20[0-9]{2}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2} UTC$"
   TestAssert "in this year, or the one beside it", abs(char 6 to 9 of tMade - item 1 of tDate) <= 1
end TestTheDayIsRight
