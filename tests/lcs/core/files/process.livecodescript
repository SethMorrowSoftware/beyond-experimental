script "CoreFilesProcess"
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


/*
What scripts see of "open process" and the commands that go with it: the
results they set, how much each kind of read takes, how a command line is
split into arguments, what a signal does, and when a program is told that
its input has ended. The answers are those the engine gave before its
process code was moved out of dsklnx.cpp, dskmac.cpp and dskw32.cpp
(engine/src/dsklnxprocess.h and its neighbours).

On Linux and macOS a test runs /bin/sh on a script of its own. The
engine splits a command line there at its spaces, and only double quotes
keep an argument with a space in it together. On Windows it runs cmd.exe,
which gets its command line as it is.

A command that would end at once sleeps for a moment first: on macOS the
engine once took one that ended right after its start for "not opened"
(see TestReadFromProcessUntilEOF in files.livecodescript).
*/

constant kWaitSeconds = 10

-- A command line that runs pScript, which must hold no double quotes
private function _Sh pScript
   return "/bin/sh -c" && quote & pScript & quote
end _Sh

-- (each of the programs has a console window of its own on Windows)
private command _HideConsoles
   set the hideConsoleWindows to true
end _HideConsoles

-- A process that runs for a few seconds, reads nothing and prints nothing.
-- With another pName it is another process.
private function _RunningCommand pName
   if the platform is "Win32" then
      _HideConsoles
      return "cmd.exe /c ping -n 6 127.0.0.1 >nul &rem" && pName
   else
      return _Sh("exec sleep 5") && quote & pName & quote
   end if
end _RunningCommand

private function _Listed pProcess
   return pProcess is among the lines of the openProcesses
end _Listed

-- Empty when pProcess is not listed
private function _IDOf pProcess
   set the wholeMatches to true
   get lineOffset(pProcess, the openProcesses)
   if it is 0 then
      return empty
   end if
   return line it of the openProcessIDs
end _IDOf

-- Waits until pProcess, which was opened for read, has ended. (On Windows it
-- keeps its ID until its output has been read.)
private function _HasEnded pProcess
   if the platform is "Win32" then
      wait 1 second with messages
      return true
   end if
   repeat with tTry = 1 to kWaitSeconds * 20
      if _IDOf(pProcess) is 0 then
         return true
      end if
      wait 50 milliseconds with messages
   end repeat
   return false
end _HasEnded

-- Waits until pProcess has left the openProcesses. "write" of nothing asks
-- the engine to look at its processes again
private function _WaitUntilGone pProcess
   repeat with tTry = 1 to kWaitSeconds * 20
      write empty to process pProcess
      if not _Listed(pProcess) then
         return true
      end if
      wait 50 milliseconds with messages
   end repeat
   return false
end _WaitUntilGone

private function _WaitForFile pFile, pSeconds
   repeat with tTry = 1 to pSeconds * 20
      if url ("binfile:" & pFile) is not empty then
         return true
      end if
      wait 50 milliseconds with messages
   end repeat
   return false
end _WaitForFile

on TestProcessThatIsNotOpen
   TestSkipIfNot "desktop"

   close process "no such process"
   TestAssertIs "close process", the result, "process is not open"
   write "a" to process "no such process"
   TestAssertIs "write to process", the result, "process is not open for write"
   read from process "no such process" for 1 char
   TestAssertIs "read from process", the result, "process is not open for read"
   kill process "no such process"
   TestAssertIs "kill process says nothing", the result, ""
end TestProcessThatIsNotOpen

on TestOpenProcessTwice
   TestSkipIfNot "desktop"

   local tProcess, tFirst, tSecond, tCount
   put _RunningCommand() into tProcess
   open process tProcess for read
   put the result into tFirst
   put the number of lines of the openProcesses into tCount
   open process tProcess for read
   put the result into tSecond
   TestAssertIs "it opens", tFirst, ""
   TestAssertIs "a second time it is open already", tSecond, "process is already open"
   TestAssertIs "and it is listed once", the number of lines of the openProcesses, tCount
   kill process tProcess
   TestAssert "killed, it has left the openProcesses", not _Listed(tProcess)
end TestOpenProcessTwice

on TestProcessOpenedForTheOtherWay
   TestSkipIfNot "desktop"

   local tProcess
   put _RunningCommand() into tProcess
   open process tProcess for read
   write "a" to process tProcess
   TestAssertIs "write to one open for read", the result, "process is not open for write"
   kill process tProcess

   open process tProcess for write
   read from process tProcess for 1 char in 1 second
   TestAssertIs "read from one open for write", the result, "process is not open for read"
   kill process tProcess

   open process tProcess for neither
   TestAssertIs "open for neither", the result, ""
   write "a" to process tProcess
   TestAssertIs "write to one open for neither", the result, "process is not open for write"
   read from process tProcess for 1 char in 1 second
   TestAssertIs "read from one open for neither", the result, "process is not open for read"
   close process tProcess
   TestAssertIs "close it", the result, ""
   TestAssert "it is listed until it ends", _Listed(tProcess)
   kill process tProcess
   TestAssert "killed, it has left the openProcesses", not _Listed(tProcess)
end TestProcessOpenedForTheOtherWay

on TestOpenMissingProgram
   TestSkipIfNot "platform", "MacOS,Linux"

   local tProcess
   put "/no/such/program" into tProcess
   open process tProcess for read
   TestAssertIs "open process says nothing", the result, ""
   TestAssert "it is listed", _Listed(tProcess)
   read from process tProcess until empty in kWaitSeconds seconds
   TestAssertIs "it has no output", it, ""
   close process tProcess
   TestAssertIs "it can be closed", the result, ""
   TestAssert "and it has gone", _WaitUntilGone(tProcess)
end TestOpenMissingProgram

on TestOpenMissingProgramInWindows
   TestSkipIfNot "platform", "Win32"

   open process "no-such-program-here.exe" for read
   TestAssertIs "open process says so", the result, "not opened"
   TestAssert "it is not listed", not _Listed("no-such-program-here.exe")
end TestOpenMissingProgramInWindows

on TestReadUnits
   TestSkipIfNot "platform", "MacOS,Linux"

   local tProcess, tResult
   put _Sh("sleep 0.2; printf 'one,two three\nfour\nfive'; sleep 1") into tProcess
   open process tProcess for binary read
   read from process tProcess for 1 item in kWaitSeconds seconds
   put the result into tResult
   TestAssertIs "one item, with its comma", it, "one,"
   TestAssertIs "its result", tResult, ""
   read from process tProcess for 1 word in kWaitSeconds seconds
   TestAssertIs "one word, with its space", it, "two "
   read from process tProcess for 1 line in kWaitSeconds seconds
   TestAssertIs "one line, with its line feed", it, "three" & LF
   read from process tProcess for 2 chars in kWaitSeconds seconds
   TestAssertIs "two characters", it, "fo"
   read from process tProcess until LF in kWaitSeconds seconds
   TestAssertIs "until a line feed, that included", it, "ur" & LF
   read from process tProcess until "zzz" in kWaitSeconds seconds
   put the result into tResult
   TestAssertIs "until text that does not come gives the rest", it, "five"
   TestAssertIs "with the result eof", tResult, "eof"
   read from process tProcess for 1 line in kWaitSeconds seconds
   put the result into tResult
   TestAssertIs "nothing is left", it, ""
   TestAssertIs "which is eof too", tResult, "eof"
   close process tProcess
end TestReadUnits

on TestReadUnitsInWindows
   TestSkipIfNot "platform", "Win32"
   _HideConsoles

   local tProcess, tResult
   put "cmd.exe /c (echo one,two three& echo four)" into tProcess
   open process tProcess for binary read
   read from process tProcess for 1 item in kWaitSeconds seconds
   put the result into tResult
   TestAssertIs "one item, with its comma", it, "one,"
   TestAssertIs "its result", tResult, ""
   read from process tProcess for 1 word in kWaitSeconds seconds
   TestAssertIs "one word, with its space", it, "two "
   read from process tProcess for 1 line in kWaitSeconds seconds
   TestAssertIs "one line, with its line ending", it, "three" & numToChar(13) & LF
   read from process tProcess for 2 chars in kWaitSeconds seconds
   TestAssertIs "two characters", it, "fo"
   read from process tProcess until "zzz" in kWaitSeconds seconds
   put the result into tResult
   TestAssertIs "until text that does not come gives the rest", it, "ur" & numToChar(13) & LF
   TestAssertIs "with the result eof", tResult, "eof"
   close process tProcess
   TestAssert "closed, it has left the openProcesses", not _Listed(tProcess)
end TestReadUnitsInWindows

on TestReadNumbersAndNulls
   TestSkipIfNot "platform", "MacOS,Linux"

   open process "/bin/cat" for binary update
   write numToByte(0) & "ab" to process "/bin/cat"
   read from process "/bin/cat" for 3 bytes in kWaitSeconds seconds
   TestAssert "a null byte is kept", it is (numToByte(0) & "ab") and the number of bytes in it is 3
   write numToByte(1) & numToByte(255) to process "/bin/cat"
   read from process "/bin/cat" for 2 uint1 in kWaitSeconds seconds
   TestAssertIs "two numbers of one byte", it, "1,255"
   write numToByte(255) & numToByte(2) to process "/bin/cat"
   read from process "/bin/cat" for 2 int1 in kWaitSeconds seconds
   TestAssertIs "two signed ones", it, "-1,2"
   close process "/bin/cat"
end TestReadNumbersAndNulls

on TestReadTimesOutWithWhatCame
   TestSkipIfNot "platform", "MacOS,Linux"

   local tResult
   open process "/bin/cat" for binary update
   write "ab" to process "/bin/cat"
   read from process "/bin/cat" for 5 chars in 500 milliseconds
   put the result into tResult
   TestAssertIs "what came in time is given", it, "ab"
   TestAssertIs "with the result", tResult, "timed out"
   read from process "/bin/cat" for 1 line in 200 milliseconds
   put the result into tResult
   TestAssertIs "nothing more comes", it, ""
   TestAssertIs "which times out too", tResult, "timed out"
   close process "/bin/cat"
end TestReadTimesOutWithWhatCame

on TestReadTimesOutInWindows
   TestSkipIfNot "platform", "Win32"
   _HideConsoles

   local tProcess, tResult
   put "cmd.exe /c echo ab& ping -n 4 127.0.0.1 >nul" into tProcess
   open process tProcess for binary read
   read from process tProcess for 50 chars in 1500 milliseconds
   put the result into tResult
   TestAssertIs "what came in time is given", it, "ab" & numToChar(13) & LF
   TestAssertIs "with the result", tResult, "timed out"
   kill process tProcess
end TestReadTimesOutInWindows

on TestReadsStandardErrorToo
   TestSkipIfNot "platform", "MacOS,Linux"

   local tProcess
   put _Sh("sleep 0.2; echo problem 1>&2; sleep 1") into tProcess
   open process tProcess for binary read
   read from process tProcess for 1 line in kWaitSeconds seconds
   TestAssertIs "what goes to standard error is read", it, "problem" & LF
   close process tProcess
end TestReadsStandardErrorToo

-- What the command line pArguments gives a program, each one in brackets
private function _ArgumentsSeen pFolder, pArguments
   local tProcess, tSeen
   put "/bin/sh" && pFolder & "/args.sh" & pArguments into tProcess
   open process tProcess for binary read
   read from process tProcess for 1 line in kWaitSeconds seconds
   put it into tSeen
   close process tProcess
   get _WaitUntilGone(tProcess)
   delete last char of tSeen
   return tSeen
end _ArgumentsSeen

on TestArguments
   TestSkipIfNot "platform", "MacOS,Linux"

   local tFolder
   put TestMakeFolder() into tFolder
   put "sleep 0.1; for a in " & quote & "$@" & quote & "; do printf '[%s]' " & \
         quote & "$a" & quote & "; done; echo; sleep 0.3" & LF into url ("binfile:" & tFolder & "/args.sh")

   TestAssertIs "words", _ArgumentsSeen(tFolder, " a b"), "[a][b]"
   TestAssertIs "double quotes keep words together", \
         _ArgumentsSeen(tFolder, " a" && quote & "b c" & quote && "d"), "[a][b c][d]"
   TestAssertIs "single quotes do not", _ArgumentsSeen(tFolder, " 'b c'"), "['b][c']"
   TestAssertIs "empty double quotes are an empty argument", \
         _ArgumentsSeen(tFolder, " a" && quote & quote && "b"), "[a][][b]"
   TestAssertIs "more spaces, and a tab, are one space", \
         _ArgumentsSeen(tFolder, "   a" & tab & " b"), "[a][b]"
   TestAssertIs "one space at the end adds nothing", \
         _ArgumentsSeen(tFolder, " a "), "[a]"
   TestAssertIs "two add an empty argument", \
         _ArgumentsSeen(tFolder, " a  "), "[a][]"
   TestAssertIs "and so does one after a quoted argument", \
         _ArgumentsSeen(tFolder, " " & quote & "a" & quote & " "), "[a][]"
   TestAssertIs "a quote inside a word is part of it", \
         _ArgumentsSeen(tFolder, " a" & quote & "b" & quote), "[a" & quote & "b" & quote & "]"
   TestRemoveFolder tFolder
end TestArguments

on TestWriteMoreThanAPipeHoldsInWindows
   TestSkipIfNot "platform", "Win32"
   _HideConsoles

   local tProcess, tText, tFolder, tOut, tNative
   put TestMakeFolder() into tFolder
   put tFolder & "/lines" into tOut
   put tOut into tNative
   replace "/" with "\" in tNative
   put "cmd.exe /c findstr e >" & quote & tNative & ".new" & quote & "& move" && \
         quote & tNative & ".new" & quote && quote & tNative & quote into tProcess
   put "0123456789abcdef0123456789abcde" & LF into tText
   repeat 13 times
      put tText after tText
   end repeat
   open process tProcess for binary write
   write tText to process tProcess
   TestAssertIs "the write says nothing", the result, ""
   close process tProcess
   TestAssert "the program ends", _WaitForFile(tOut, kWaitSeconds)
   put url ("binfile:" & tOut) into tText
   replace numToChar(13) with empty in tText
   replace LF with empty in tText
   TestAssertIs "all of it arrived", the number of chars in tText, 8192 * 31
   TestRemoveFolder tFolder
end TestWriteMoreThanAPipeHoldsInWindows

-- More than a pipe holds, to a program that is slow to read
on TestWriteMoreThanAPipeHolds
   TestSkipIfNot "platform", "MacOS,Linux"

   local tProcess, tText, tFolder, tOut
   put TestMakeFolder() into tFolder
   put "sleep 0.5; wc -c > " & quote & "$1.new" & quote & "; mv " & quote & "$1.new" & quote && \
         quote & "$1" & quote & LF into url ("binfile:" & tFolder & "/count.sh")
   put tFolder & "/count" into tOut
   put "/bin/sh" && tFolder & "/count.sh" && tOut into tProcess
   put "0123456789abcdef" into tText
   repeat 14 times
      put tText after tText
   end repeat
   open process tProcess for binary write
   write tText to process tProcess
   TestAssertIs "the write says nothing", the result, ""
   close process tProcess
   TestAssert "the program ends", _WaitForFile(tOut, kWaitSeconds)
   TestAssertIs "all of it arrived", word 1 of url ("binfile:" & tOut), "262144"
   TestRemoveFolder tFolder
end TestWriteMoreThanAPipeHolds

on TestWriteToProcessThatHasEnded
   TestSkipIfNot "platform", "MacOS,Linux"

   local tProcess
   put _Sh("sleep 0.1") into tProcess
   open process tProcess for binary update
   wait 500 milliseconds with messages
   write "abc" to process tProcess
   if the platform is "MacOS" then
      TestAssertIs "the write says that it failed", the result, "error writing to process"
   else
      TestAssertIs "the write says nothing", the result, ""
   end if
   close process tProcess
   TestAssertIs "and it can be closed", the result, ""
   TestAssert "after which it has gone", not _Listed(tProcess)
end TestWriteToProcessThatHasEnded

-- A program that reads its input to the end is told of the end by "close
-- process", whatever else the engine has started since
on TestCloseProcessEndsItsInput
   TestSkipIfNot "desktop"

   local tProcess, tOther, tFolder, tOut
   put TestMakeFolder() into tFolder
   put tFolder & "/ended" into tOut
   if the platform is "Win32" then
      _HideConsoles
      put tOut into tProcess
      replace "/" with "\" in tProcess
      put "cmd.exe /c findstr x >nul & echo ended>" & quote & tProcess & quote into tProcess
   else
      put "cat > /dev/null; echo ended > " & quote & "$1" & quote & LF into url ("binfile:" & tFolder & "/end.sh")
      put "/bin/sh" && tFolder & "/end.sh" && tOut into tProcess
   end if
   put _RunningCommand() into tOther

   open process tProcess for binary write
   wait 200 milliseconds with messages
   close process tProcess
   TestAssert "alone, it ends", _WaitForFile(tOut, kWaitSeconds)
   get _WaitUntilGone(tProcess)
   delete file tOut

   open process tProcess for binary write
   open process tOther for read
   wait 200 milliseconds with messages
   close process tProcess
   TestAssert "it ends too while a program opened after it still runs", \
         _WaitForFile(tOut, kWaitSeconds)
   kill process tOther
   TestRemoveFolder tFolder
end TestCloseProcessEndsItsInput

on TestKillProcess
   TestSkipIfNot "desktop"

   local tProcess
   repeat for each item tSignal in ",15,-15,term,TERM,9,kill"
      put _RunningCommand("kill" & tSignal) into tProcess
      open process tProcess for read
      wait 200 milliseconds with messages
      if tSignal is empty then
         kill process tProcess
      else
         kill tSignal process tProcess
      end if
      TestAssertIs "kill" && tSignal && "says nothing", the result, ""
      TestAssert "and the process has gone", not _Listed(tProcess)
   end repeat
end TestKillProcess

-- One that has ended stays listed until its output is read or it is closed:
-- there is nothing left to send a signal to
on TestKillProcessThatHasEnded
   TestSkipIfNot "desktop"

   local tProcess, tOther, tSignals
   put _RunningCommand() into tOther
   open process tOther for neither
   put "term,kill" into tSignals
   if the platform is "Win32" then
      put "cmd.exe /c echo out" into tProcess
   else
      put _Sh("echo out") into tProcess
      -- (HUP, by its number: see TestKillWithOtherSignals)
      put ",1" after tSignals
   end if
   repeat for each item tSignal in tSignals
      open process tProcess for read
      TestAssert "it has ended", _HasEnded(tProcess)
      kill tSignal process tProcess
      TestAssertIs "kill" && tSignal && "says nothing", the result, ""
      TestAssertIs "it is still listed only after another signal", _Listed(tProcess), \
            (tSignal is 1)
      TestAssert "other processes go on", _IDOf(tOther) > 0
   end repeat
   close process tProcess
   kill process tOther
end TestKillProcessThatHasEnded

-- Signals a program can catch, sent to one that prints which one came.
-- The engine knows their names on Linux only; on macOS it takes a name for
-- TERM, so there they go by number
on TestKillWithOtherSignals
   TestSkipIfNot "platform", "MacOS,Linux"

   local tProcess, tFolder, tSignals, tSignal, tName
   put TestMakeFolder() into tFolder
   put "for s in HUP INT QUIT USR1 ALRM; do trap " & quote & "echo $s; exit" & quote & \
         " $s; done; echo ready; while :; do sleep 0.1; done" & LF into url ("binfile:" & tFolder & "/trap.sh")
   put "/bin/sh" && tFolder & "/trap.sh" into tProcess
   put "1 HUP,2 INT,-3 QUIT" into tSignals
   if the platform is "Linux" then
      put ",HUP HUP,int INT,quit QUIT,usr1 USR1,alrm ALRM" after tSignals
   end if
   repeat for each item tPair in tSignals
      put word 1 of tPair into tSignal
      put word 2 of tPair into tName
      open process tProcess for binary read
      read from process tProcess for 1 line in kWaitSeconds seconds
      kill tSignal process tProcess
      TestAssertIs "kill" && tSignal && "says nothing", the result, ""
      read from process tProcess for 1 line in kWaitSeconds seconds
      TestAssertIs "the program gets" && tName, it, tName & LF
      TestAssert "it stays listed until it is closed", _Listed(tProcess)
      close process tProcess
      get _WaitUntilGone(tProcess)
   end repeat
   TestRemoveFolder tFolder
end TestKillWithOtherSignals

-- A signal sent as soon as the program is started reaches the program, not
-- the copy of the engine that is about to become it
on TestKillProcessAtOnce
   TestSkipIfNot "desktop"

   local tProcess, tFailed
   put 0 into tFailed
   repeat with i = 1 to 10
      put _RunningCommand(i) into tProcess
      open process tProcess for neither
      kill process tProcess
      if the result is not empty then add 1 to tFailed
   end repeat
   TestAssertIs "ten killed at once all ended", tFailed, 0
end TestKillProcessAtOnce

on TestKillByProcessID
   TestSkipIfNot "desktop"

   local tProcess, tID
   put _RunningCommand() into tProcess
   open process tProcess for write
   put _IDOf(tProcess) into tID
   wait 200 milliseconds with messages
   if the platform is not "Win32" then
      -- (the shell's own kill: a small system has no ps)
      TestAssertIs "the processID it is given is the system's", \
            word 1 of shell("kill -0" && tID && "&& echo there"), "there"
   end if
   kill process tID
   TestAssert "killed by its ID, the process goes", _WaitUntilGone(tProcess)
end TestKillByProcessID

-- Messages wait while a script waits for a process
on TestNoMessagesWhileReading
   TestSkipIfNot "platform", "MacOS,Linux"

   global gProcessTestMessages
   put 0 into gProcessTestMessages
   open process "/bin/cat" for binary update
   send "ProcessTestMessage" to me in 50 milliseconds
   read from process "/bin/cat" for 1 char in 400 milliseconds
   TestAssertIs "none came during the read", gProcessTestMessages, 0
   close process "/bin/cat"
   wait 100 milliseconds with messages
   TestAssertIs "it comes after it", gProcessTestMessages, 1
end TestNoMessagesWhileReading

on ProcessTestMessage
   global gProcessTestMessages
   add 1 to gProcessTestMessages
end ProcessTestMessage
