script "BeyondCheckup"
-- OXT-Beyond: Beyond Checkup, a stack people run to find out how OXT-Beyond
-- does on their computer, and to tell us (tools/checkup/README.md).
--
-- This is the stack's script: what is checked, and the report. The window is
-- card.livecodescript, which this script tells when something has changed
-- (ckChanged), and the tests and most benchmarks run in engines of their
-- own (runner.livecodescript).
--
-- Rules it keeps:
--    - Nothing is sent anywhere. The report is a file the user saves. When
--      they choose to report a problem on GitHub, their browser opens with an
--      issue filled in, and they read it and send it there, or do not.
--    - Nothing of the user's is opened, changed or read: not their stacks,
--      not their files. What it writes is in a folder of its own in the
--      temporary folder, which it takes away again.
--    - A report has no name in it: not the user's, not the computer's, and
--      no path below their home folder. Names of their stacks and fonts go
--      in only when they ask for that (ckReport).
--    - It is plain LiveCode 9 script, so that it opens in LiveCode Community
--      9 and OpenXTalk Lite too. What OXT-Beyond alone has is asked for with
--      ckValue, which gives empty where there is no such thing.
--
-- It can run by itself, for tools/ci/checkup_check.py: with a folder in
-- $OXT_CHECKUP_OUT it starts as it opens, writes report.txt there and quits.

constant kCheckupVersion = "1"
constant kParts = "install,engine,text,response,speed"
-- A hidden engine that has written nothing for so long is stuck
constant kStuckMs = 40000
-- At most so many failed tests are tried again by themselves
constant kMostAgain = 20
constant kTick = 20
constant kWatchMs = 3000

-- What runs now: the parts still to do, the part being done, what was asked
local sQueue, sPart, sOptions, sRunning, sStarted
-- What was found: sFound[part]["state" | "headline" | "lines" | "private"]
local sFound
-- The folder for this run, and the engines started: sJobs is a numbered
-- array of what is still to be started, sLanes of what runs
local sFolder, sJobs, sLanes, sLeftFolders, sAliveAt
-- The tests: sTests[path && name] is PASS, SKIP, KNOWN, FAIL, CRASH or STUCK,
-- sWhy what failed, sAgain those tried again by themselves
local sTests, sWhy, sAgain, sAgainWhy, sTestEngine
-- The watch on the messages
local sTickLast, sTickLate, sTickCount, sTickOver, sTickWho, sTickUntil
-- The benchmarks: sTimes[name] in ms
local sTimes, sBenchObjects
-- What the report says of the computer (ckComputer), looked up once a run
local sComputer, sNoted, sNotedAt

################################################################################
#
# Asked of it
#

function ckParts
   return kParts
end ckParts

function ckPartName pPart
   switch pPart
      case "install"
         return "Installation"
      case "engine"
         return "Engine tests"
      case "text"
         return "Text and fonts"
      case "response"
         return "Responsiveness"
      case "speed"
         return "Speed"
   end switch
   return pPart
end ckPartName

function ckRunning
   return sRunning is true
end ckRunning

function ckPartNow
   return sPart
end ckPartNow

-- What was found of a part: "state" (empty, running, good, look, bad or
-- skipped), "headline", "lines" or "private"
function ckFound pPart, pWhat
   if pPart is not among the items of kParts then
      return empty
   end if
   return sFound[pPart][pWhat]
end ckFound

-- Starts a run. pOptions may hold "parts" (items; all of them when empty),
-- "root" (the folder with Toolset in it), "ideEngine", "standalone" (the
-- engines' files) and "anyVersion" (true: run the tests of another version)
command ckStart pOptions
   local tPart
   if ckRunning() then
      exit ckStart
   end if
   put pOptions into sOptions
   if sOptions["parts"] is empty then
      put kParts into sOptions["parts"]
   end if
   if sOptions["root"] is empty then
      put ckRoot() into sOptions["root"]
   end if
   put empty into sFound
   put empty into sTests
   put empty into sWhy
   put empty into sAgain
   put empty into sAgainWhy
   put empty into sTimes
   put empty into sJobs
   put empty into sLanes
   put empty into sTestEngine
   put empty into sPart
   put sOptions["parts"] into sQueue
   put the milliseconds into sStarted
   put ckComputer() into sComputer
   put specialFolderPath("temporary") & "/beyond-checkup-" & the milliseconds into sFolder
   ckRemoveOld
   create folder sFolder
   if the result is not empty then
      put empty into sFolder
      repeat for each item tPart in sQueue
         ckConclude tPart, "bad", "The temporary folder cannot be written to, so nothing could run."
      end repeat
      ckChanged
      exit ckStart
   end if
   put true into sRunning
   ckChanged
   send "ckNextPart" to me in 20 milliseconds
end ckStart

-- Ends the run where it is
command ckStop
   local tPart, tLane
   if not ckRunning() then
      exit ckStop
   end if
   repeat for each key tLane in sLanes
      ckKill sLanes[tLane]["command"]
   end repeat
   put empty into sLanes
   put empty into sJobs
   repeat for each item tPart in kParts
      if sFound[tPart]["state"] is "running" or tPart is among the items of sQueue then
         ckConclude tPart, "skipped", "Stopped before it was done."
      end if
   end repeat
   put empty into sQueue
   ckRunDone
end ckStop

################################################################################
#
# One part after the other
#

on ckNextPart
   if not ckRunning() then
      exit ckNextPart
   end if
   if sQueue is empty then
      ckRunDone
      exit ckNextPart
   end if
   put item 1 of sQueue into sPart
   delete item 1 of sQueue
   put "running" into sFound[sPart]["state"]
   put "Working..." into sFound[sPart]["headline"]
   ckChanged
   -- (after the window has shown that this one runs)
   send "ckBeginPart" to me in 50 milliseconds
end ckNextPart

on ckBeginPart
   local tError
   if not ckRunning() then
      exit ckBeginPart
   end if
   try
      switch sPart
         case "install"
            ckInstallBegin
            break
         case "engine"
            ckEngineBegin
            break
         case "text"
            ckTextRun
            break
         case "response"
            ckResponseBegin
            break
         case "speed"
            ckSpeedBegin
            break
      end switch
   catch tError
      ckConclude sPart, "bad", "This check itself stopped with an error."
      ckLine sPart, "error", line 1 to 5 of tError
      ckNote "ERROR" && tError
      ckAfterPart
   end try
end ckBeginPart

private command ckAfterPart
   ckChanged
   send "ckNextPart" to me in 20 milliseconds
end ckAfterPart

private command ckRunDone
   local tIssue
   put false into sRunning
   put empty into sPart
   put the milliseconds - sStarted into sFound["took"]
   ckRemoveFolder
   ckChanged
   dispatch "ckFinished" to card 1 of me
   if $OXT_CHECKUP_OUT is not empty then
      put textEncode(ckReport(empty), "UTF-8") into url ("binfile:" & $OXT_CHECKUP_OUT & "/report.txt")
      put textEncode(ckSummary(), "UTF-8") into url ("binfile:" & $OXT_CHECKUP_OUT & "/summary.txt")
      if ckHasProblem() then
         put ckIssueNow() into tIssue
         put textEncode(tIssue["title"] & return & return & tIssue["body"] & return & tIssue["address"] & return, "UTF-8") into \
               url ("binfile:" & $OXT_CHECKUP_OUT & "/issue.txt")
      end if
      if ckTextPicture() is not empty then
         put ckTextPicture() into url ("binfile:" & $OXT_CHECKUP_OUT & "/text.png")
      end if
      -- (pictures of the window, for whoever looks at a run nobody saw)
      ckPictureOfCard "window.png"
      dispatch "cwSeeReport" to card 1 of me
      ckPictureOfCard "window-report.png"
      send "ckQuit" to me in 3 seconds
   end if
end ckRunDone

private command ckPictureOfCard pName
   local tPicture
   export snapshot from the current card of me to tPicture as PNG
   put tPicture into url ("binfile:" & $OXT_CHECKUP_OUT & "/" & pName)
end ckPictureOfCard

on ckQuit
   lock messages
   quit 0
end ckQuit

private command ckChanged
   dispatch "ckShow" to card 1 of me
   ckNote sPart && sFound[sPart]["state"] && sFound[sPart]["headline"]
end ckChanged

-- When it runs by itself: what it does, a line each time that changes, in
-- progress.txt beside the report
private command ckNote pText
   if $OXT_CHECKUP_OUT is empty or pText is sNoted then
      exit ckNote
   end if
   -- (the count of the tests goes up many times a second)
   if word 1 to 2 of pText is word 1 to 2 of sNoted and the milliseconds - sNotedAt < 5000 then
      exit ckNote
   end if
   put the milliseconds into sNotedAt
   put pText into sNoted
   open file ($OXT_CHECKUP_OUT & "/progress.txt") for append
   write (the milliseconds - sStarted) && pText & return to file ($OXT_CHECKUP_OUT & "/progress.txt")
   close file ($OXT_CHECKUP_OUT & "/progress.txt")
end ckNote

on errorDialog pError
   if $OXT_CHECKUP_OUT is empty then
      pass errorDialog
   end if
   ckNote "ERROR" && pError
   send "ckQuit" to me in 100 milliseconds
end errorDialog

private command ckConclude pPart, pState, pHeadline
   put pState into sFound[pPart]["state"]
   put pHeadline into sFound[pPart]["headline"]
end ckConclude

-- A line of the report: a name and what there is to say, with a tab between
private command ckLine pPart, pName, pValue
   put pName & tab & ckOneLine(pValue) & return after sFound[pPart]["lines"]
end ckLine

-- A line that is in the report only when the user asks for it. pKind is
-- "stacks" or "fonts"
private command ckPrivateLine pPart, pKind, pName, pValue
   put pName & tab & ckOneLine(pValue) & return after sFound[pPart]["private"][pKind]
end ckPrivateLine

private function ckOneLine pText
   replace return with " / " in pText
   replace tab with " " in pText
   return pText
end ckOneLine

################################################################################
#
# The computer and the installation
#

-- The value of an expression that not every engine has
private function ckValue pExpression
   local tValue, tError
   try
      put value(pExpression) into tValue
   catch tError
      put empty into tValue
   end try
   return tValue
end ckValue

-- The folder with the IDE's Toolset, or empty outside an IDE
private function ckRoot
   local tFile, tError
   if $OXT_CHECKUP_ROOT is not empty then
      return $OXT_CHECKUP_ROOT
   end if
   try
      put the effective filename of stack "revIDELibrary" into tFile
   catch tError
      put empty into tFile
   end try
   set the itemDelimiter to "/"
   if item -3 of tFile is "Toolset" then
      return item 1 to -4 of tFile
   end if
   put specialFolderPath("engine") into tFile
   if there is a folder (tFile & "/Toolset") then
      return tFile
   end if
   return empty
end ckRoot

private function ckRootLine pName
   local tFile
   put sOptions["root"] & "/" & pName into tFile
   if sOptions["root"] is empty or there is not a file tFile then
      return empty
   end if
   return word 1 to -1 of line 1 of url ("binfile:" & tFile)
end ckRootLine

-- This program's own file
private function ckThisEngine
   local tAddress
   if sOptions["ideEngine"] is not empty then
      return sOptions["ideEngine"]
   end if
   if $OXT_CHECKUP_IDE_ENGINE is not empty then
      return $OXT_CHECKUP_IDE_ENGINE
   end if
   put the address into tAddress
   set the itemDelimiter to ":"
   return item 2 to -1 of tAddress
end ckThisEngine

private function ckShell pCommand
   local tOut, tError
   try
      put word 1 to -1 of shell(pCommand) into tOut
      if the result is not empty then
         put empty into tOut
      end if
   catch tError
      put empty into tOut
   end try
   return tOut
end ckShell

private function ckFileText pFile
   if there is a file pFile then
      return url ("binfile:" & pFile)
   end if
   -- (the files of /proc and /etc can be missing from "there is a file")
   return empty
end ckFileText

-- What the report says about the computer: a line each, a name, a tab and
-- the value
function ckComputer
   local tOut, tKey, tText, tLine, tVersion, tKept
   put ckRootLine(".version") into tVersion
   put "program" & tab & ckProgram() & return into tOut
   if tVersion is not empty then
      put "version" & tab & tVersion & return after tOut
      put "build" & tab & ckRootLine(".buildnumber") & return after tOut
      put "commit" & tab & char 1 to 10 of ckRootLine(".commit") & return after tOut
   end if
   put "engine" & tab & the version && "build" && the buildNumber && the environment & return after tOut
   put "processor" & tab & the processor & return after tOut
   switch the platform
      case "Win32"
         put "HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows NT\CurrentVersion\" into tKey
         -- (Windows 11 calls itself 10 there, and is told by its build)
         put queryRegistry(tKey & "CurrentBuild") into tText
         if tText >= 22000 then
            put "11" into tLine
         else if tText >= 10240 then
            put "10" into tLine
         else
            put queryRegistry(tKey & "CurrentVersion") into tLine
         end if
         put "system" & tab & "Windows" && tLine && queryRegistry(tKey & "DisplayVersion") && "build" && tText & return after tOut
         put "cpu" & tab & word 1 to -1 of queryRegistry("HKEY_LOCAL_MACHINE\HARDWARE\DESCRIPTION\System\CentralProcessor\0\ProcessorNameString") & return after tOut
         break
      case "MacOS"
         put "system" & tab & "macOS" && the systemVersion & return after tOut
         put "cpu" & tab & ckShell("sysctl -n machdep.cpu.brand_string") & return after tOut
         break
      case "Linux"
         repeat for each line tLine in ckShell("cat /etc/os-release")
            if tLine begins with "PRETTY_NAME=" then
               put char 13 to -1 of tLine into tText
               replace quote with empty in tText
            end if
         end repeat
         put "system" & tab & "Linux" && tText & return after tOut
         put "kernel" & tab & ckShell("uname -r") & return after tOut
         put "desktop" & tab & $XDG_CURRENT_DESKTOP && $XDG_SESSION_TYPE & return after tOut
         put empty into tText
         repeat for each line tLine in ckShell("cat /proc/cpuinfo")
            if tLine begins with "model name" then
               set the itemDelimiter to ":"
               put word 1 to -1 of item 2 of tLine into tText
               exit repeat
            end if
         end repeat
         put "cpu" & tab & tText & return after tOut
         break
      default
         put "system" & tab & the platform && the systemVersion & return after tOut
   end switch
   put "cores" & tab & ckCores() & return after tOut
   put "screens" & tab & ckScreens() & return after tOut
   put "appearance" & tab & ckValue("the systemAppearance") & return after tOut
   put "dates" & tab & the short system date && the short system time & return after tOut
   put "fonts" & tab & the number of lines of the fontNames & return after tOut
   repeat for each line tLine in tOut
      if word 2 to -1 of tLine is not empty then
         put tLine & return after tKept
      end if
   end repeat
   return line 1 to -1 of tKept
end ckComputer

-- What the IDE calls itself: the first words of its about.dat
private function ckProgram
   local tName
   set the itemDelimiter to "%"
   put item 1 of ckRootLine("about.dat") into tName
   if tName is empty then
      if the version contains "Beyond" then
         return "OXT-Beyond"
      end if
      return "another program"
   end if
   return tName
end ckProgram

private function ckScreens
   local tOut, tIndex, tRects, tScales, tRect
   put the screenRects into tRects
   put ckValue("the screenPixelScales") into tScales
   repeat with tIndex = 1 to the number of lines of tRects
      put line tIndex of tRects into tRect
      if tOut is not empty then
         put "; " after tOut
      end if
      put (item 3 of tRect - item 1 of tRect) && "x" && (item 4 of tRect - item 2 of tRect) after tOut
      if line tIndex of tScales is a number then
         put " at" && round(100 * line tIndex of tScales) & "%" after tOut
      end if
   end repeat
   return tOut
end ckScreens

private function ckCores
   local tCores
   switch the platform
      case "Win32"
         put $NUMBER_OF_PROCESSORS into tCores
         break
      case "MacOS"
         put ckShell("sysctl -n hw.ncpu") into tCores
         break
      case "Linux"
         put ckShell("getconf _NPROCESSORS_ONLN") into tCores
         break
   end switch
   if tCores is not an integer or tCores < 1 then
      return 2
   end if
   return tCores
end ckCores

-- Every script of the IDE is compiled, by the check that the builds use
-- (tools/ci/ide-compile-check.livecodescript), in a second copy of this
-- engine: the scripts of the IDE that runs are left alone
private command ckInstallBegin
   local tRoot, tItem, tItems, tMissing, tEngine, tLine
   put sOptions["root"] into tRoot
   if tRoot is empty then
      ckConclude "install", "skipped", "This is not running in OXT-Beyond's IDE, so there is no installation to look at."
      ckAfterPart
      exit ckInstallBegin
   end if
   put ".version,Toolset,Toolset/home.livecodescript,Toolset/libraries,Toolset/palettes,Extensions,Toolchain" into tItems
   if ckInRepository() then
      -- (the compiler is among what was built)
      delete the last item of tItems
      ckLine "install", "runs from", "a checkout of the repository"
   end if
   repeat for each item tItem in tItems
      if there is not a file (tRoot & "/" & tItem) and there is not a folder (tRoot & "/" & tItem) then
         put tItem & comma & space after tMissing
      end if
   end repeat
   if tMissing is not empty then
      ckLine "install", "missing", char 1 to -3 of tMissing
      put true into sFound["install"]["missing"]
   end if
   ckLine "install", "extensions", ckCount(tRoot & "/Extensions")
   ckLine "install", "loaded extensions", the number of lines of ckValue("the loadedExtensions")
   ckUnpack
   put ckIdeEngineCopy() into tEngine
   if tEngine is empty then
      ckConclude "install", "look", "The IDE's scripts could not be checked: no second engine could be started."
      ckAfterPart
      exit ckInstallBegin
   end if
   -- (a program that is started gets the environment as it is then)
   put tRoot into $OXT_CHECK_ROOT
   put sFolder & "/compile.txt" into $OXT_CHECK_OUT
   put sFolder & "/compile.log" into $OXT_CHECK_LOG
   ckAddJob "compile", ckQuoted(tEngine) && "-ui" && ckQuoted(sFolder & "/kit/ide-compile-check.livecodescript"), sFolder & "/compile.log", empty
   ckPump
end ckInstallBegin

private function ckCount pFolder
   local tFolders
   if there is not a folder pFolder then
      return 0
   end if
   put ckFolders(pFolder) into tFolders
   return the number of lines of tFolders
end ckCount

private command ckInstallEnd pLog, pHow
   local tLine, tErrors, tFiles, tScripts, tWord, tCount
   put empty into $OXT_CHECK_ROOT
   put empty into $OXT_CHECK_OUT
   put empty into $OXT_CHECK_LOG
   repeat for each line tLine in pLog
      if tLine begins with "SUMMARY " then
         repeat for each word tWord in tLine
            set the itemDelimiter to "="
            if item 1 of tWord is "files" then put item 2 of tWord into tFiles
            if item 1 of tWord is "scripts" then put item 2 of tWord into tScripts
         end repeat
      end if
   end repeat
   put ckFileText(sFolder & "/compile.txt") into tErrors
   replace numToChar(13) with empty in tErrors
   filter tErrors with "* | *"
   repeat for each line tLine in the uKnownCompile of me
      filter tErrors without ckLiteral(tLine)
   end repeat
   put the number of lines of tErrors into tCount
   if tScripts is empty then
      ckConclude "install", "look", "The check of the IDE's scripts did not end by itself."
      ckLine "install", "compile check", pHow
   else
      ckLine "install", "scripts compiled", tScripts && "in" && tFiles && "files"
      ckLine "install", "scripts that do not compile", tCount
      if tCount > 0 then
         repeat for each line tLine in line 1 to 20 of tErrors
            ckLine "install", "   ", tLine
         end repeat
         ckConclude "install", "bad", tCount && ckPlural(tCount, "script") && "of the IDE" && ckDoes(tCount, "do") && "not compile. Installing it again may mend that."
      else if sFound["install"]["missing"] is true then
         ckConclude "install", "bad", "Parts of the installation are missing. Installing it again may mend that."
      else
         ckConclude "install", "good", "All" && ckThousands(tScripts) && "scripts of the IDE compile."
      end if
   end if
   ckAfterPart
end ckInstallEnd

private function ckLiteral pText
   -- (in a filter pattern [ begins a set of letters)
   replace "[" with "[[]" in pText
   return pText
end ckLiteral

################################################################################
#
# Engines of their own
#

private function ckQuoted pText
   return quote & pText & quote
end ckQuoted

private function ckFolders pFolder
   local tFolders, tKept, tFolder, tDefault, tError
   -- (LiveCode 8.1 and later have folders(path); all of them this)
   put folders(pFolder) into tFolders
   repeat for each line tFolder in tFolders
      if tFolder is not ".." and tFolder is not "." then
         put tFolder & return after tKept
      end if
   end repeat
   return line 1 to -1 of tKept
end ckFolders

private function ckCopy pFrom, pTo
   local tData
   put url ("binfile:" & pFrom) into tData
   if the result is not empty or tData is empty then
      return false
   end if
   put tData into url ("binfile:" & pTo)
   return the result is empty
end ckCopy

-- Writes what the engines need into this run's folder: the tests, their
-- libraries and the scripts that run them (the uKit of this stack, an array
-- of files by their paths, which tools/checkup/build-checkup makes)
private command ckUnpack
   local tKit, tPath, tFolder, tMade, tSoFar, tPart
   if there is a folder (sFolder & "/kit") then
      exit ckUnpack
   end if
   create folder (sFolder & "/kit")
   put arrayDecode(decompress(the uKit of me)) into tKit
   repeat for each key tPath in tKit
      set the itemDelimiter to "/"
      put item 1 to -2 of tPath into tFolder
      if tFolder is not empty and tMade[tFolder] is empty then
         put empty into tSoFar
         repeat for each item tPart in tFolder
            put "/" & tPart after tSoFar
            if tMade[char 2 to -1 of tSoFar] is empty then
               create folder (sFolder & "/kit" & tSoFar)
               put true into tMade[char 2 to -1 of tSoFar]
            end if
         end repeat
      end if
      put tKit[tPath] into url ("binfile:" & sFolder & "/kit/" & tPath)
      if the result is not empty then
         throw "cannot write" && tPath
      end if
   end repeat
end ckUnpack

-- A file of this engine that a second one can run from. On Windows it is a
-- copy: the IDE's own file, started again, hands what it is given to the IDE
-- that runs and ends (engine/src/w32relaunch.cpp).
private function ckIdeEngineCopy
   local tEngine, tCopy
   put ckThisEngine() into tEngine
   if there is not a file tEngine then
      return empty
   end if
   if the platform is not "Win32" then
      return tEngine
   end if
   put sFolder & "/checkup-ide.exe" into tCopy
   if there is not a file tCopy and not ckCopy(tEngine, tCopy) then
      return empty
   end if
   return tCopy
end ckIdeEngineCopy

-- The standalone engine of this installation, which the tests are written
-- for, ready to run; empty when there is none
private function ckStandalone
   local tRoot, tTry, tFile, tFound, tCopy, tLibrary, tName
   if sTestEngine is not empty then
      return sTestEngine
   end if
   put sOptions["root"] into tRoot
   if sOptions["standalone"] is not empty then
      put sOptions["standalone"] into tFound
   else
      switch the platform
         case "Win32"
            if the processor is "x86" then
               put "Runtime/Windows/x86-32/Standalone" into tTry
            else
               put "Runtime/Windows/x86-64/Standalone" into tTry
            end if
            break
         case "MacOS"
            put "Runtime/Mac OS X/x64-ARM64/Standalone-blank.app" & return & \
                  "Runtime/Mac OS X/x86-64/Standalone.app" into tTry
            break
         case "Linux"
            if the processor is "x86" then
               put "Runtime/Linux/x86-32/Standalone" into tTry
            else if the processor contains "arm64" or the processor contains "aarch64" then
               put "Runtime/Linux/arm64/Standalone" into tTry
            else
               put "Runtime/Linux/x86-64/Standalone" into tTry
            end if
            break
      end switch
      repeat for each line tFile in tTry
         put tRoot & "/" & tFile into tFile
         if the platform is "MacOS" and there is a folder (tFile & "/Contents/MacOS") then
            put tFile & "/Contents/MacOS" into tFile
            put "/" & line 1 of ckVisible(files(tFile)) after tFile
         end if
         if there is a file tFile then
            put tFile into tFound
            exit repeat
         end if
      end repeat
      if tFound is empty then
         put ckBuiltStandalone() into tFound
      end if
   end if
   if tFound is empty then
      return empty
   end if
   if the platform is "MacOS" then
      -- (a copy would lose its signature)
      put tFound into sTestEngine
      return sTestEngine
   end if
   put sFolder & "/checkup-engine" into tCopy
   if the platform is "Win32" then
      put ".exe" after tCopy
   end if
   if not ckCopy(tFound, tCopy) then
      return empty
   end if
   if the platform is not "Win32" then
      get ckShell("chmod 755" && ckQuoted(tCopy))
   end if
   -- (the engine looks for its library of encryption beside itself)
   if the platform is "Win32" then
      put "revsecurity.dll" into tName
   else
      put "revsecurity.so" into tName
   end if
   set the itemDelimiter to "/"
   put item 1 to -2 of tFound & "/Support/" & tName into tLibrary
   if there is not a file tLibrary then
      put item 1 to -2 of tFound & "/" & tName into tLibrary
   end if
   if there is a file tLibrary then
      get ckCopy(tLibrary, sFolder & "/" & tName)
   end if
   put tCopy into sTestEngine
   return sTestEngine
end ckStandalone

-- The standalone engine that was built with this one, when the IDE runs from
-- a checkout of the repository: its folders have no runtimes, and the build
-- put both engines into one folder
private function ckBuiltStandalone
   local tFolder, tFile
   if not ckInRepository() then
      return empty
   end if
   put ckThisEngine() into tFolder
   set the itemDelimiter to "/"
   if the platform is "MacOS" then
      -- (LiveCode-Community.app/Contents/MacOS/LiveCode-Community)
      put item 1 to -5 of tFolder & "/Standalone-Community.app/Contents/MacOS/Standalone-Community" into tFile
   else
      put item 1 to -2 of tFolder & "/standalone-community" into tFile
      if the platform is "Win32" then
         put ".exe" after tFile
      end if
   end if
   if there is not a file tFile then
      return empty
   end if
   return tFile
end ckBuiltStandalone

private function ckInRepository
   local tFolder
   put sOptions["root"] into tFolder
   if tFolder is empty then
      return false
   end if
   return there is a file (tFolder & "/../engine/src/object.cpp")
end ckInRepository

private function ckVisible pFiles
   filter pFiles without ".*"
   return pFiles
end ckVisible

-- A job waits for an engine: its kind, the command line, its log, and for
-- tests their list
private command ckAddJob pKind, pCommand, pLog, pItems
   local tJob, tNumber
   put pKind into tJob["kind"]
   put pCommand into tJob["command"]
   put pLog into tJob["log"]
   put pItems into tJob["items"]
   if sJobs is empty then
      put 1 into tNumber
   else
      put the number of elements of sJobs + 1 into tNumber
   end if
   put tJob into sJobs[tNumber]
end ckAddJob

-- Starts jobs while there is room, reads what the engines have written, and
-- comes back until all are done
on ckPump
   local tLane, tBusy
   if not ckRunning() then
      exit ckPump
   end if
   put 0 into tBusy
   repeat with tLane = 1 to ckLaneCount()
      if sLanes[tLane]["command"] is not empty then
         ckReadLane tLane
      end if
      if not ckRunning() then
         exit ckPump
      end if
      if sLanes[tLane]["command"] is empty and sJobs is not empty then
         ckStartJob tLane
      end if
      if sLanes[tLane]["command"] is not empty then
         add 1 to tBusy
      end if
   end repeat
   if tBusy > 0 then
      ckProgress
      -- (the hidden engines end by themselves when this grows old)
      if the seconds - sAliveAt > 4 then
         put the seconds into sAliveAt
         put sAliveAt into url ("binfile:" & sFolder & "/alive.txt")
      end if
      send "ckPump" to me in 150 milliseconds
      exit ckPump
   end if
   switch sPart
      case "engine"
         ckEngineRound
         break
      case "speed"
         ckSpeedEnd
         break
   end switch
end ckPump

-- Room for others is left on the computer: half of its processors, and four
-- at most
private function ckLaneCount
   if sPart is not "engine" then
      return 1
   end if
   return max(1, min(4, ckCores() div 2))
end ckLaneCount

private command ckStartJob pLane
   local tJob, tHide, tNumber, tCount, tTmp, tTemp, tNative
   put the number of elements of sJobs into tCount
   put sJobs[1] into tJob
   repeat with tNumber = 2 to tCount
      put sJobs[tNumber] into sJobs[tNumber - 1]
   end repeat
   delete variable sJobs[tCount]
   if tCount is 1 then
      put empty into sJobs
   end if
   put 0 into tJob["read"]
   put empty into tJob["text"]
   put empty into tJob["test"]
   put 0 into tJob["gone"]
   put the milliseconds into tJob["heard"]
   put the milliseconds into tJob["started"]
   put the seconds into sAliveAt
   put sAliveAt into url ("binfile:" & sFolder & "/alive.txt")
   -- (what the tests put into the temporary folder goes into this run's, and
   -- away with it: a program that is started gets the environment of now)
   put $TMP into tTmp
   put $TEMP into tTemp
   if the platform is "Win32" then
      create folder (sFolder & "/tmp")
      put sFolder & "/tmp" into tNative
      replace "/" with "\" in tNative
      put tNative into $TMP
      put tNative into $TEMP
   end if
   put the hideConsoleWindows into tHide
   set the hideConsoleWindows to true
   open process tJob["command"] for neither
   put the result into tJob["result"]
   set the hideConsoleWindows to tHide
   if the platform is "Win32" then
      put tTmp into $TMP
      put tTemp into $TEMP
   end if
   put tJob into sLanes[pLane]
end ckStartJob

private command ckKill pCommand
   local tError
   if pCommand is not among the lines of the openProcesses then
      exit ckKill
   end if
   try
      kill process pCommand
   catch tError
   end try
end ckKill

private command ckReadLane pLane
   local tLane, tData, tNew, tLine, tEnded, tAlive
   put sLanes[pLane] into tLane
   put pLane into tLane["number"]
   put tLane["command"] is among the lines of the openProcesses into tAlive
   if there is a file tLane["log"] then
      put url ("binfile:" & tLane["log"]) into tData
      if the number of bytes of tData > tLane["read"] then
         put byte (tLane["read"] + 1) to -1 of tData into tNew
         -- (a line that is only half written waits for the next time)
         repeat while tNew is not empty and the last byte of tNew is not numToByte(10)
            delete the last byte of tNew
         end repeat
         if tNew is not empty then
            add the number of bytes of tNew to tLane["read"]
            put the milliseconds into tLane["heard"]
            put textDecode(tNew, "UTF-8") into tNew
            replace numToChar(13) with empty in tNew
            if tLane["kind"] is "tests" then
               repeat for each line tLine in tNew
                  ckHearTest tLane, tLine
               end repeat
            end if
            put tNew after tLane["text"]
            if the last line of tNew is "END" or the last line of tNew begins with "SUMMARY " or the last line of tNew begins with "FATAL " then
               put true into tEnded
            end if
         end if
      end if
   end if
   if tEnded is true then
      put empty into sLanes[pLane]
      ckJobDone tLane, "ended"
   else if not tAlive then
      -- (its last lines may come a moment after it is gone)
      add 1 to tLane["gone"]
      if tLane["gone"] > 4 then
         put empty into sLanes[pLane]
         ckJobDone tLane, "stopped by itself"
      else
         put tLane into sLanes[pLane]
      end if
   else if the milliseconds - tLane["heard"] > kStuckMs then
      ckKill tLane["command"]
      put empty into sLanes[pLane]
      ckJobDone tLane, "did not end"
   else
      put tLane into sLanes[pLane]
   end if
end ckReadLane

private command ckJobDone pJob, pHow
   switch pJob["kind"]
      case "compile"
         ckInstallEnd pJob["text"], pHow
         break
      case "tests"
         if pHow is not "ended" then
            ckTestsBroken pJob, pHow
         end if
         break
      case "bench"
         ckHearTimes pJob
         break
   end switch
end ckJobDone

private command ckProgress
   local tDone, tAll
   if sPart is "engine" then
      put the number of lines of the keys of sTests into tDone
      put the uTestCount of me into tAll
      if sAgain is empty then
         put ckThousands(tDone) && "of" && ckThousands(tAll) && "tests" into sFound["engine"]["headline"]
         put min(1, tDone / max(1, tAll)) into sFound["engine"]["progress"]
      else
         put "Trying" && the number of lines of the keys of sAgain && "again by themselves" into sFound["engine"]["headline"]
      end if
   end if
   ckChanged
end ckProgress

private command ckRemoveFolder
   if sFolder is empty then
      exit ckRemoveFolder
   end if
   ckRemove sFolder
   if there is a folder sFolder then
      -- (Windows keeps an engine's file for a moment after it has ended)
      put sFolder & return after sLeftFolders
      send "ckRemoveLeft 1" to me in 1 second
   end if
   put empty into sFolder
end ckRemoveFolder

on ckRemoveLeft pTimes
   local tFolder, tStill
   repeat for each line tFolder in sLeftFolders
      ckRemove tFolder
      if there is a folder tFolder then
         put tFolder & return after tStill
      end if
   end repeat
   put tStill into sLeftFolders
   if tStill is not empty and pTimes < 8 then
      send "ckRemoveLeft" && (pTimes + 1) to me in 2 seconds
   end if
end ckRemoveLeft

-- The folders of runs that did not come to their end, a day old or more
private command ckRemoveOld
   local tFolder, tMade
   set the itemDelimiter to "-"
   repeat for each line tFolder in ckFolders(specialFolderPath("temporary"))
      put item 3 of tFolder into tMade
      if item 1 to 2 of tFolder is "beyond-checkup" and tMade is an integer and the milliseconds - tMade > 86400000 then
         ckRemove specialFolderPath("temporary") & "/" & tFolder
      end if
   end repeat
end ckRemoveOld

-- Takes away a folder that a run made, and nothing else
private command ckRemove pFolder
   local tFile, tFolder
   if not (pFolder contains "/beyond-checkup-") or pFolder contains ".." then
      exit ckRemove
   end if
   repeat for each line tFile in files(pFolder)
      delete file (pFolder & "/" & tFile)
   end repeat
   repeat for each line tFolder in ckFolders(pFolder)
      ckRemove pFolder & "/" & tFolder
   end repeat
   delete folder pFolder
end ckRemove

################################################################################
#
# The engine's own tests
#

private command ckEngineBegin
   local tVersion, tFor, tEngine, tLanes, tLine, tNumber, tLoads, tLeast, tIndex, tFiles
   put ckRootLine(".version") into tVersion
   put the uMadeFor of me into tFor
   ckLine "engine", "tests of", tFor
   if tVersion is not tFor and sOptions["anyVersion"] is not true then
      if tVersion is empty then
         put "another program" into tVersion
      end if
      ckConclude "engine", "skipped", "These tests are for" && tFor & ", and this is" && tVersion & ". The checkup made for it has its tests."
      ckAfterPart
      exit ckEngineBegin
   end if
   put ckStandalone() into tEngine
   if tEngine is empty then
      ckConclude "engine", "skipped", "This installation has no standalone engine for this computer to run the tests in."
      ckAfterPart
      exit ckEngineBegin
   end if
   ckUnpack
   -- The files that take longest go first, each to the engine with the least
   put ckLaneCount() into tLanes
   set the itemDelimiter to tab
   put the uTestFiles of me into tFiles
   sort lines of tFiles descending numeric by item 3 of each
   repeat with tIndex = 1 to tLanes
      put 0 into tLoads[tIndex]
   end repeat
   repeat for each line tLine in tFiles
      put 1 into tLeast
      repeat with tIndex = 2 to tLanes
         if tLoads[tIndex] < tLoads[tLeast] then
            put tIndex into tLeast
         end if
      end repeat
      add item 3 of tLine + 15 to tLoads[tLeast]
      put item 1 of tLine & return after tLoads["list" & tLeast]
   end repeat
   repeat with tIndex = 1 to tLanes
      ckAddTests tLoads["list" & tIndex]
   end repeat
   ckPump
end ckEngineBegin

private command ckAddTests pItems
   local tNumber, tList, tLog
   add 1 to sFound["jobs"]
   put sFound["jobs"] into tNumber
   put sFolder & "/tests-" & tNumber & ".txt" into tList
   put sFolder & "/tests-" & tNumber & ".log" into tLog
   put pItems into url ("binfile:" & tList)
   ckAddJob "tests", ckQuoted(ckStandalone()) && "-ui" && ckQuoted(sFolder & "/kit/runner.livecodescript") && \
         "tests" && ckQuoted(tList) && ckQuoted(tLog), tLog, pItems
end ckAddTests

-- A line of a test engine's log
private command ckHearTest @xLane, pLine
   local tTest
   switch word 1 of pLine
      case "START"
         put word 2 to 3 of pLine into xLane["test"]
         break
      case "DONE"
         put word 2 to 3 of pLine into tTest
         put word 5 of pLine into sTests[tTest]
         put empty into sWhy[tTest]
         put tTest into xLane["last"]
         put empty into xLane["test"]
         put word 3 of pLine & comma after xLane["done"][word 2 of pLine]
         break
      case "WHY"
         put word 2 to -1 of pLine & return after sWhy[xLane["last"]]
         break
      case "TROUBLE"
         put word 2 to -1 of pLine into xLane["trouble"]
         put word 2 to -1 of pLine into sFound["engine"]["trouble"]
         break
   end switch
end ckHearTest

-- An engine ended or hung in the middle of its tests: that is the finding,
-- and the tests after it go to another engine
private command ckTestsBroken pJob, pHow
   local tTest, tPath, tItem, tRest, tPast
   put pJob["test"] into tTest
   if tTest is empty then
      put pHow into sFound["engine"]["trouble"]
      -- (nothing says which test it was, so nothing says it would go better)
      exit ckTestsBroken
   end if
   put word 1 of tTest into tPath
   if pHow is "did not end" then
      put "STUCK" into sTests[tTest]
      put empty into sWhy[tTest]
   else
      put "CRASH" into sTests[tTest]
      put empty into sWhy[tTest]
   end if
   put word 2 of tTest & comma after pJob["done"][tPath]
   set the itemDelimiter to "|"
   repeat for each line tItem in pJob["items"]
      if tPast is true then
         put tItem & return after tRest
      else if item 1 of tItem is tPath then
         put true into tPast
         if item 2 of tItem is empty then
            put tPath & "|-" & char 1 to -2 of pJob["done"][tPath] & return after tRest
         end if
      end if
   end repeat
   if tRest is not empty then
      ckAddTests tRest
   end if
end ckTestsBroken

-- All engines are done. Tests that failed are tried once more, each in an
-- engine of its own: some fail only because of what a test before them left
private command ckEngineRound
   local tTest, tFailed, tCount
   if sAgain is empty then
      repeat for each key tTest in sTests
         if sTests[tTest] is among the items of "FAIL,CRASH,STUCK" and not ckIsKnown(tTest) then
            put tTest & return after tFailed
         end if
      end repeat
      put the number of lines of tFailed into tCount
      if tCount > 0 and tCount <= kMostAgain then
         sort lines of tFailed
         repeat for each line tTest in tFailed
            put sTests[tTest] into sAgain[tTest]
            put sWhy[tTest] into sAgainWhy[tTest]
            ckAddTests word 1 of tTest & "|+" & word 2 of tTest & return
         end repeat
         ckPump
         exit ckEngineRound
      end if
   end if
   ckEngineEnd
end ckEngineRound

-- Whether the builds know that this test fails (tools/ci/engine-tests-baseline)
private function ckIsKnown pTest
   local tName, tKnown, tKey
   put word 1 of pTest into tName
   if tName ends with ".livecodescript" then
      delete char -15 to -1 of tName
   end if
   put tName & ":" && word 2 of pTest into tName
   put the uKnownTests of me into tKnown
   put "all" into tKey
   if tName is among the lines of tKnown[tKey] then
      return true
   end if
   switch the platform
      case "Win32"
         put "windows" into tKey
         break
      case "MacOS"
         put "mac" into tKey
         break
      default
         put "linux" into tKey
   end switch
   return tName is among the lines of tKnown[tKey]
end ckIsKnown

private command ckEngineEnd
   local tTest, tCounts, tKind, tBad, tAlone, tBadCount, tAll, tLine, tList
   repeat for each item tKind in "PASS,SKIP,KNOWN,FAIL,CRASH,STUCK,ALONE"
      put 0 into tCounts[tKind]
   end repeat
   repeat for each key tTest in sTests
      put sTests[tTest] into tKind
      if tKind is among the items of "FAIL,CRASH,STUCK" and ckIsKnown(tTest) then
         put "KNOWN" into tKind
      else if tKind is among the items of "PASS,SKIP" and sAgain[tTest] is not empty then
         put "ALONE" into tKind
         put tTest & tab & "passes by itself, and" && ckVerdictWord(sAgain[tTest]) && "after other tests" & ckReasons(sAgainWhy[tTest]) & return after tAlone
      else if tKind is among the items of "FAIL,CRASH,STUCK" then
         put tTest & tab & ckVerdictWord(tKind) & ckReasons(sWhy[tTest]) & return after tBad
      end if
      add 1 to tCounts[tKind]
   end repeat
   put tCounts["FAIL"] + tCounts["CRASH"] + tCounts["STUCK"] into tBadCount
   put the number of lines of the keys of sTests into tAll
   ckLine "engine", "tests run", tAll && "of" && the uTestCount of me
   ckLine "engine", "passed", tCounts["PASS"] + tCounts["ALONE"]
   ckLine "engine", "did not apply here", tCounts["SKIP"]
   ckLine "engine", "known to fail", tCounts["KNOWN"]
   ckLine "engine", "failed", tBadCount
   sort lines of tBad
   sort lines of tAlone
   ckTestLines tBad, tBadCount
   ckTestLines tAlone, tCounts["ALONE"]
   if sFound["engine"]["trouble"] is not empty then
      ckLine "engine", "trouble", sFound["engine"]["trouble"]
   end if
   if tBadCount > 0 then
      ckConclude "engine", "bad", ckThousands(tBadCount) && "of" && ckThousands(tAll) && "tests failed."
   else if tAll < 0.95 * the uTestCount of me then
      ckConclude "engine", "look", "Only" && ckThousands(tAll) && "of" && ckThousands(the uTestCount of me) && "tests could be run. None of them failed."
   else
      ckConclude "engine", "good", "All" && ckThousands(tCounts["PASS"] + tCounts["ALONE"]) && "tests that apply here passed."
   end if
   ckAfterPart
end ckEngineEnd

private command ckTestLines pLines, pCount
   local tLine
   set the itemDelimiter to tab
   repeat for each line tLine in line 1 to 40 of pLines
      ckLine "engine", "   " & item 1 of tLine, item 2 of tLine
   end repeat
   if pCount > 40 then
      ckLine "engine", "   and more", pCount - 40
   end if
end ckTestLines

-- The first three things that failed in a test, on one line after a colon
private function ckReasons pWhy
   if pWhy is empty then
      return empty
   end if
   put ":" && line 1 to 3 of pWhy into pWhy
   if the last char of pWhy is return then
      delete the last char of pWhy
   end if
   replace return with "; " in pWhy
   replace tab with " " in pWhy
   return pWhy
end ckReasons

private function ckVerdictWord pKind
   switch pKind
      case "CRASH"
         return "ended the engine"
      case "STUCK"
         return "did not end"
   end switch
   return "fails"
end ckVerdictWord

################################################################################
#
# Text and fonts
#

-- A stack nobody sees, to draw on
private command ckWorkshop
   local tDefault
   if there is a stack "Beyond Checkup Workshop" then
      exit ckWorkshop
   end if
   put the short name of me into tDefault
   lock messages
   create invisible stack "Beyond Checkup Workshop"
   set the destroyStack of stack "Beyond Checkup Workshop" to true
   set the rect of stack "Beyond Checkup Workshop" to 40, 40, 740, 540
   set the defaultStack to "Beyond Checkup Workshop"
   create field "Probe"
   set the rect of field "Probe" to 10, 10, 690, 70
   set the dontWrap of field "Probe" to true
   set the borderWidth of field "Probe" to 0
   set the threeD of field "Probe" to false
   set the opaque of field "Probe" to true
   set the backgroundColor of field "Probe" to "255,255,255"
   set the foregroundColor of field "Probe" to "0,0,0"
   set the textSize of field "Probe" to 24
   set the defaultStack to tDefault
   unlock messages
end ckWorkshop

private command ckWorkshopAway
   if there is a stack "Beyond Checkup Workshop" then
      lock messages
      delete stack "Beyond Checkup Workshop"
      unlock messages
   end if
end ckWorkshopAway

private function ckProbeText pText, pFont, pStyle
   local tProbe
   put the long id of field "Probe" of card 1 of stack "Beyond Checkup Workshop" into tProbe
   lock messages
   set the textFont of tProbe to pFont
   set the textStyle of tProbe to pStyle
   set the text of tProbe to pText
   unlock messages
   return tProbe
end ckProbeText

private function ckPicture pText, pFont, pStyle
   local tProbe, tPicture
   put ckProbeText(pText, pFont, pStyle) into tProbe
   export snapshot from tProbe to tPicture as PNG
   return md5Digest(tPicture)
end ckPicture

-- A letter of each writing system, by its code
private function ckScripts
   return "Latin 233,Greek 937,Cyrillic 1046,Hebrew 1488,Arabic 1576,Armenian 1329,Georgian 4304,Devanagari 2309,Bengali 2437,Tamil 2949,Thai 3585,Ethiopic 4608,Japanese 12354,Chinese 20013,Korean 54620,Emoji 128512,Mathematics 8721,Arrows 8594,Box drawing 9608"
end ckScripts

-- Whether the computer can show each writing system in the system's font (or
-- one the engine takes instead), and whether text is as wide as it is drawn
private command ckTextRun
   local tItem, tCode, tName, tMissing, tNothing, tPicture, tNone, tFont, tFonts, tAbsent, tCount, tStyle, tCut, tMeasured, tSeen
   ckWorkshop
   -- (888 is a place in Unicode where there is no letter: every font draws
   -- its box for it)
   put ckPicture(numToCodepoint(888), empty, empty) into tMissing
   put ckPicture(empty, empty, empty) into tNothing
   put 0 into tCount
   repeat for each item tItem in ckScripts()
      put the last word of tItem into tCode
      put word 1 to -2 of tItem into tName
      put ckPicture(numToCodepoint(tCode), empty, empty) into tPicture
      add 1 to tCount
      if tPicture is tMissing or tPicture is tNothing then
         put tName & comma & space after tNone
      end if
   end repeat
   ckLine "text", "font", ckValue("the effective textFont of field" && quote & "Probe" & quote && "of card 1 of stack" && quote & "Beyond Checkup Workshop" & quote)
   ckLine "text", "writing systems shown", (tCount - the number of items of char 1 to -3 of tNone) && "of" && tCount
   if tNone is not empty then
      ckLine "text", "cannot be shown", char 1 to -3 of tNone
   end if
   put the fontNames into tFonts
   repeat for each item tFont in "Arial,Helvetica,Times New Roman,Times,Courier New,Courier,Verdana,Georgia,Segoe UI,Consolas,Menlo,DejaVu Sans,Liberation Sans,Noto Sans"
      if tFont is not among the lines of tFonts then
         put tFont & comma & space after tAbsent
      end if
   end repeat
   ckLine "text", "common fonts absent", char 1 to -3 of tAbsent
   repeat for each item tStyle in "plain,bold,italic"
      put ckMeasure(tStyle) into tMeasured
      ckLine "text", "width" && tStyle, item 1 of tMeasured && "measured," && item 2 of tMeasured && "drawn"
      -- (an italic letter leans over its end a little)
      if item 2 of tMeasured is a number and \
            (item 2 of tMeasured > item 1 of tMeasured + 6 or item 2 of tMeasured < 0.6 * item 1 of tMeasured) then
         put tStyle & comma & space after tCut
      end if
   end repeat
   sort lines of tFonts
   ckPrivateLine "text", "fonts", "fonts", tFonts
   put ckSample() into sFound["text"]["picture"]
   ckWorkshopAway
   if tCut is not empty then
      ckConclude "text", "bad", "Text is not as wide as OXT-Beyond measures it, so words can be cut off."
      ckLine "text", "measured wrong", char 1 to -3 of tCut
   else if "Latin" is among the words of tNone or "Greek" is among the words of tNone then
      ckConclude "text", "bad", "Some of the most common letters cannot be shown."
   else if tNone is not empty then
      ckConclude "text", "look", "No font here has" && char 1 to -3 of tNone & ". They show as empty boxes."
   else
      ckConclude "text", "good", "All" && tCount && "writing systems tried can be shown."
   end if
   ckAfterPart
end ckTextRun

-- How wide a line of text is said to be, and how far to the right anything
-- of it is drawn, in pixels
private function ckMeasure pStyle
   local tProbe, tSaid, tDefault, tPixels, tWide, tHigh, tX, tY, tInk, tLine
   put ckProbeText("The quick brown fox jumps over a lazy dog", empty, pStyle) into tProbe
   put the formattedWidth of tProbe into tSaid
   put the short name of me into tDefault
   lock messages
   set the defaultStack to "Beyond Checkup Workshop"
   import snapshot from tProbe
   put the imageData of the last image into tPixels
   put the width of the last image into tWide
   put the height of the last image into tHigh
   delete the last image
   set the defaultStack to tDefault
   unlock messages
   if the number of bytes of tPixels is not 4 * tWide * tHigh then
      return tSaid & comma & "unknown"
   end if
   put 0 into tInk
   repeat with tX = tWide - 1 down to 0
      repeat with tY = 4 to tHigh - 5
         put 4 * (tY * tWide + tX) into tLine
         if byteToNum(byte (tLine + 3) of tPixels) < 200 then
            put tX + 1 into tInk
            exit repeat
         end if
      end repeat
      if tInk > 0 then
         exit repeat
      end if
   end repeat
   return tSaid & comma & tInk
end ckMeasure

-- The picture that a user can add to the report
private function ckSample
   local tProbe, tPicture, tItem, tText
   repeat for each item tItem in ckScripts()
      put numToCodepoint(the last word of tItem) & space after tText
   end repeat
   put ckProbeText(tText, empty, empty) into tProbe
   export snapshot from tProbe to tPicture as PNG
   return tPicture
end ckSample

################################################################################
#
# Responsiveness
#
# The engine takes one message after the other. When a stack sends itself a
# message that is always late already, there is no end to them, and the
# engine may not come to what the mouse and the keys do: two such stacks
# stopped the mouse on Windows in 0.2.10-experimental.3. So for some seconds
# this looks how late its own messages come, and what is overdue meanwhile.
#

private command ckResponseBegin
   put empty into sTickLate
   put empty into sTickWho
   put 0 into sTickCount
   put 0 into sTickOver
   put the milliseconds into sTickLast
   put the milliseconds + kWatchMs into sTickUntil
   send "ckWatchTick" to me in kTick milliseconds
end ckResponseBegin

on ckWatchTick
   local tNow, tLine, tOver
   if not ckRunning() then
      exit ckWatchTick
   end if
   put the long seconds into tNow
   put the milliseconds - sTickLast - kTick & comma after sTickLate
   add 1 to sTickCount
   repeat for each line tLine in the pendingMessages
      if item 2 of tLine < tNow - 0.002 then
         put true into tOver
         add 1 to sTickWho[item 3 of tLine & tab & item 4 to -1 of tLine]
      end if
   end repeat
   if tOver is true then
      add 1 to sTickOver
   end if
   if the milliseconds < sTickUntil then
      put the milliseconds into sTickLast
      send "ckWatchTick" to me in kTick milliseconds
   else
      ckResponseEnd
   end if
end ckWatchTick

private command ckResponseEnd
   local tShare, tMiddle, tWorst, tWho, tKey, tMine, tNames
   if the last char of sTickLate is comma then
      delete the last char of sTickLate
   end if
   sort items of sTickLate ascending numeric
   put item (sTickCount + 1) div 2 of sTickLate into tMiddle
   put item -1 of sTickLate into tWorst
   put round(100 * sTickOver / sTickCount) into tShare
   ckLine "response", "messages late by", tMiddle && "ms usually," && tWorst && "ms at worst"
   ckLine "response", "something overdue", tShare & "% of the time"
   repeat for each key tKey in sTickWho
      if sTickWho[tKey] >= 0.2 * sTickCount then
         set the itemDelimiter to tab
         if ckIsOurs(item 2 of tKey) then
            ckLine "response", "keeps it busy", "the IDE:" && item 1 of tKey && "of" && ckLastName(item 2 of tKey)
         else
            put true into tMine
            ckPrivateLine "response", "stacks", "keeps it busy", item 1 of tKey && "of" && ckLastName(item 2 of tKey)
            put ckLastName(item 2 of tKey) & comma & space after tNames
         end if
      end if
   end repeat
   if tMine is true then
      ckLine "response", "keeps it busy", "a stack of the user's"
      put char 1 to -3 of tNames into sFound["response"]["names"]
   end if
   if tShare >= 80 then
      ckConclude "response", "look", "A stack never lets the engine rest, which can stop the mouse and the keys. Close stacks with animations and try again."
   else if tMiddle > 100 or tWorst > 1500 then
      ckConclude "response", "look", "Messages come late. Something slow ran in the IDE while this looked."
   else
      ckConclude "response", "good", "Messages come on time, and the engine gets to rest."
   end if
   ckAfterPart
end ckResponseEnd

-- Whether an object is of the IDE, not of the user
private function ckIsOurs pObject
   local tName
   if sOptions["root"] is not empty and pObject contains (sOptions["root"] & "/Toolset/") then
      return true
   end if
   put ckLastName(pObject) into tName
   if tName begins with "rev" or tName begins with "com.livecode." or tName begins with "org.openxtalk." then
      return true
   end if
   return tName is the short name of me
end ckIsOurs

-- The name of an object's stack, or the name of its file, from its long id
private function ckLastName pObject
   local tName
   set the itemDelimiter to quote
   put item -2 of pObject into tName
   set the itemDelimiter to "/"
   return item -1 of tName
end ckLastName

################################################################################
#
# Speed
#

-- What is timed, a line each: its name in a report, the group it belongs to,
-- what it does, and how many ms it takes on the computer that is 100: a
-- Ryzen 5 3500 (six cores, 2019) with Windows 11, on 0.2.10-experimental.3
private function ckBenchmarks
   return the uBenchmarks of me
end ckBenchmarks

private command ckSpeedBegin
   local tName, tLine
   ckWorkshop
   repeat for each item tName in "redraw,manyObjects,scrolling,bigPicture,databaseWrite,databaseRead"
      ckTime tName
      ckChanged
   end repeat
   ckWorkshopAway
   if ckStandalone() is empty then
      ckSpeedEnd
      exit ckSpeedBegin
   end if
   ckUnpack
   create folder (sFolder & "/bench")
   ckAddJob "bench", ckQuoted(ckStandalone()) && "-ui" && ckQuoted(sFolder & "/kit/runner.livecodescript") && \
         "bench" && ckQuoted(sFolder & "/bench") && ckQuoted(sFolder & "/bench.log"), sFolder & "/bench.log", empty
   ckPump
end ckSpeedBegin

-- The median of five times that a piece of work took
private command ckTime pName
   local tTimes, tBegan, tError, tDefault
   put the defaultStack into tDefault
   lock messages
   try
      dispatch ("ckReady_" & pName) to me
      repeat 5 times
         put the long seconds into tBegan
         dispatch ("ckBench_" & pName) to me
         if it is "unhandled" then
            throw "no such benchmark"
         end if
         put (the long seconds - tBegan) * 1000 & comma after tTimes
      end repeat
      delete the last char of tTimes
      sort items of tTimes ascending numeric
      put item 3 of tTimes into sTimes[pName]
   catch tError
      put "none" into sTimes[pName]
   end try
   try
      dispatch ("ckAway_" & pName) to me
   catch tError
   end try
   set the defaultStack to tDefault
   unlock messages
end ckTime

private command ckHearTimes pJob
   local tLine
   repeat for each line tLine in pJob["text"]
      if word 1 of tLine is "BENCH" then
         put word 3 of tLine into sTimes[word 2 of tLine]
      else if word 1 of tLine is "ENGINE" then
         put word 3 of tLine - pJob["started"] into sTimes["startEngine"]
      end if
   end repeat
end ckHearTimes

private command ckSpeedEnd
   local tLine, tName, tGroup, tMs, tNormal, tIndex, tSum, tCount, tAll, tAllCount, tSaid
   set the itemDelimiter to tab
   repeat for each line tLine in ckBenchmarks()
      put item 1 of tLine into tName
      put item 2 of tLine into tGroup
      put item 4 of tLine into tNormal
      put sTimes[tName] into tMs
      if tMs is a number and tMs > 0 and tNormal > 0 then
         put 100 * tNormal / tMs into tIndex
         -- (a sum of logarithms: one test that is ten times as fast does not
         -- hide nine that are slower)
         add ln(tIndex) to tSum[tGroup]
         add 1 to tCount[tGroup]
         add ln(tIndex) to tAll
         add 1 to tAllCount
         ckLine "speed", tName, format("%.1f", tMs) && "ms," && round(tIndex) && "(" & item 3 of tLine & ")"
      else
         ckLine "speed", tName, "could not be timed (" & item 3 of tLine & ")"
      end if
   end repeat
   if tAllCount is empty then
      ckConclude "speed", "skipped", "Nothing could be timed."
      ckAfterPart
      exit ckSpeedEnd
   end if
   repeat for each item tName in "Script" & tab & "Drawing" & tab & "Files" & tab & "Database" & tab & "Start"
      if tCount[tName] is a number then
         put round(exp(tSum[tName] / tCount[tName])) into tIndex
         ckLine "speed", "index" && tName, tIndex
         put toLower(tName) && tIndex & comma & space after tSaid
      end if
   end repeat
   put round(exp(tAll / tAllCount)) into sFound["speed"]["index"]
   ckLine "speed", "index", sFound["speed"]["index"]
   ckConclude "speed", "good", "Speed" && sFound["speed"]["index"] && "(" & char 1 to -3 of tSaid & "). 100 is a six-core desktop PC of 2019."
   ckAfterPart
end ckSpeedEnd

-- The benchmarks that need the IDE's engine and a window's drawing. The rest
-- are in runner.livecodescript.

on ckReady_redraw
   local tIndex, tLeft, tTop
   put empty into sBenchObjects
   set the defaultStack to "Beyond Checkup Workshop"
   create group "Bench"
   set the rect of group "Bench" to 0, 80, 700, 500
   repeat with tIndex = 0 to 99
      put 10 + 68 * (tIndex mod 10) into tLeft
      put 90 + 40 * (tIndex div 10) into tTop
      if tIndex mod 3 is 0 then
         create button ("Bench" && tIndex) in group "Bench"
         set the rect of it to tLeft, tTop, tLeft + 64, tTop + 26
      else if tIndex mod 3 is 1 then
         create field ("Bench" && tIndex) in group "Bench"
         set the rect of it to tLeft, tTop, tLeft + 64, tTop + 26
         set the text of it to "Text" && tIndex
      else
         create graphic ("Bench" && tIndex) in group "Bench"
         set the style of it to "oval"
         set the opaque of it to true
         set the backgroundColor of it to 40 + tIndex, 90, 220 - tIndex
         set the rect of it to tLeft, tTop, tLeft + 64, tTop + 26
      end if
      put it & return after sBenchObjects
   end repeat
end ckReady_redraw

on ckBench_redraw
   local tPicture
   repeat 6 times
      export snapshot from group "Bench" of card 1 of stack "Beyond Checkup Workshop" to tPicture
   end repeat
end ckBench_redraw

on ckBench_manyObjects
   local tObject, tBy
   lock screen
   repeat for each item tBy in "1,-1,1,-1,1,-1,1,-1,1,-1,1,-1"
      repeat for each line tObject in sBenchObjects
         set the left of tObject to the left of tObject + tBy
      end repeat
   end repeat
   unlock screen
end ckBench_manyObjects

on ckAway_manyObjects
   delete group "Bench" of card 1 of stack "Beyond Checkup Workshop"
end ckAway_manyObjects

on ckReady_scrolling
   local tText, tIndex
   set the defaultStack to "Beyond Checkup Workshop"
   create field "Bench Long"
   set the rect of field "Bench Long" to 10, 80, 690, 490
   repeat with tIndex = 1 to 3000
      put "Line" && tIndex && "of a long field, with words enough to fill it" & return after tText
   end repeat
   put tText into field "Bench Long"
end ckReady_scrolling

on ckBench_scrolling
   local tPicture, tIndex, tField
   put the long id of field "Bench Long" of card 1 of stack "Beyond Checkup Workshop" into tField
   repeat with tIndex = 1 to 6
      set the scroll of tField to tIndex * 2000
      export snapshot from tField to tPicture
   end repeat
end ckBench_scrolling

on ckAway_scrolling
   delete field "Bench Long" of card 1 of stack "Beyond Checkup Workshop"
end ckAway_scrolling

on ckReady_bigPicture
   local tData, tRow, tX, tY
   set the defaultStack to "Beyond Checkup Workshop"
   create image "Bench Picture"
   set the rect of image "Bench Picture" to 0, 0, 1024, 1024
   repeat with tX = 0 to 1023
      put numToByte(0) & numToByte(tX mod 256) & numToByte(tX div 4) & numToByte(128) after tRow
   end repeat
   repeat 1024 times
      put tRow after tData
   end repeat
   set the imageData of image "Bench Picture" to tData
   set the lockLoc of image "Bench Picture" to true
end ckReady_bigPicture

on ckBench_bigPicture
   local tPicture, tImage, tWidth
   put the long id of image "Bench Picture" of card 1 of stack "Beyond Checkup Workshop" into tImage
   repeat for each item tWidth in "400,640,320"
      set the rect of tImage to 0, 0, tWidth, tWidth
      export snapshot from tImage to tPicture
   end repeat
end ckBench_bigPicture

on ckAway_bigPicture
   delete image "Bench Picture" of card 1 of stack "Beyond Checkup Workshop"
end ckAway_bigPicture

local sDatabase

private command ckSql pStatement
   get revdb_execute(sDatabase, pStatement)
   if it is not a number then
      throw it
   end if
end ckSql

on ckReady_databaseWrite
   put revOpenDatabase("sqlite", ":memory:") into sDatabase
   if sDatabase is not a number then
      throw "no database"
   end if
   ckSql "CREATE TABLE things (id INTEGER PRIMARY KEY, name TEXT, amount REAL)"
end ckReady_databaseWrite

on ckBench_databaseWrite
   local tIndex
   ckSql "DELETE FROM things"
   ckSql "BEGIN"
   repeat with tIndex = 1 to 5000
      ckSql "INSERT INTO things VALUES (" & tIndex & ",'name" & tIndex & "'," & tIndex / 3 & ")"
   end repeat
   ckSql "COMMIT"
end ckBench_databaseWrite

on ckBench_databaseRead
   local tRows
   repeat 5 times
      put revDataFromQuery(tab, return, sDatabase, "SELECT id, name, amount FROM things WHERE amount > 100 ORDER BY name") into tRows
   end repeat
   if the number of lines of tRows < 4000 then
      throw "too few rows"
   end if
end ckBench_databaseRead

on ckAway_databaseRead
   if sDatabase is a number then
      revCloseDatabase sDatabase
   end if
   put empty into sDatabase
end ckAway_databaseRead

################################################################################
#
# The report
#

-- pOptions: "without" (items: parts not wanted), "stacks" and "fonts" (true:
-- the names go in), "words" and "name" (what the user typed)
function ckReport pOptions
   local tOut, tPart, tLines
   put "Beyond Checkup report" & return into tOut
   put "checkup" & tab & kCheckupVersion && "for" && the uMadeFor of me & return after tOut
   put "made" & tab & ckUtc() & return after tOut
   if word 1 to -1 of pOptions["name"] is not empty then
      put "from" & tab & ckOneLine(word 1 to -1 of pOptions["name"]) & return after tOut
   end if
   put return & "[computer]" & return & ckRedact(sComputer) & return after tOut
   repeat for each item tPart in kParts
      if tPart is among the items of pOptions["without"] or sFound[tPart]["state"] is empty then
         next repeat
      end if
      put return & "[" & tPart & "]" && sFound[tPart]["state"] & return after tOut
      put "summary" & tab & sFound[tPart]["headline"] & return after tOut
      put sFound[tPart]["lines"] into tLines
      if pOptions["stacks"] is true then
         put sFound[tPart]["private"]["stacks"] after tLines
      end if
      if pOptions["fonts"] is true then
         put sFound[tPart]["private"]["fonts"] after tLines
      end if
      put ckRedact(tLines) after tOut
   end repeat
   if word 1 to -1 of pOptions["words"] is not empty then
      put return & "[words]" & return & word 1 to -1 of pOptions["words"] & return after tOut
   end if
   return tOut
end ckReport

-- A few lines to paste into a post
function ckSummary
   local tOut, tPart, tLine, tComputer, tWhat
   put ckRedact(sComputer) into tComputer
   set the itemDelimiter to tab
   repeat for each line tLine in tComputer
      put item 2 of tLine into tWhat[item 1 of tLine]
   end repeat
   put "Beyond Checkup:" && tWhat["program"] && tWhat["version"] & ", build" && tWhat["build"] & return into tOut
   put tWhat["system"] & "," && tWhat["processor"] & ", screen" && tWhat["screens"] & return after tOut
   repeat for each item tPart in "install" & tab & "engine" & tab & "text" & tab & "response" & tab & "speed"
      if sFound[tPart]["state"] is not empty then
         put "-" && ckPartName(tPart) & ":" && ckStateWord(sFound[tPart]["state"]) & "." && sFound[tPart]["headline"] & return after tOut
      end if
   end repeat
   return ckRedact(line 1 to -1 of tOut)
end ckSummary

function ckStateWord pState
   switch pState
      case "good"
         return "Good"
      case "look"
         return "Worth a look"
      case "bad"
         return "Problem"
      case "skipped"
         return "Skipped"
      case "running"
         return "Running"
   end switch
   return "Not run"
end ckStateWord

-- Whether a part found a problem
function ckHasProblem
   local tPart
   repeat for each item tPart in kParts
      if sFound[tPart]["state"] is "bad" then
         return true
      end if
   end repeat
   return false
end ckHasProblem

-- An issue on GitHub about what was found: its "title", its "body" and the
-- "address" that opens it, filled in, in a browser; empty in a program whose
-- issues are not ours. pWords is what the user says went wrong
function ckIssueNow pWords
   return ckIssue(sFound, sComputer, pWords)
end ckIssueNow

-- The most characters of an address: Windows hands a browser about 2,000
constant kLongestAddress = 1900

function ckIssue pFound, pComputer, pWords
   local tIssue, tWhat, tLine, tPart, tProblems, tFailed, tNames, tCount, tSystem, tPlace, tMost, tTests, tSaid
   set the itemDelimiter to tab
   repeat for each line tLine in ckRedact(pComputer)
      put item 2 of tLine into tWhat[item 1 of tLine]
   end repeat
   put ckRepository(tWhat["program"]) into tPlace
   if tPlace is empty then
      return empty
   end if
   repeat for each line tLine in ckRedact(pFound["engine"]["lines"])
      put item 1 of tLine into tSaid
      if char 1 to 3 of tSaid is "   " and tSaid contains ".livecodescript " and not (item 2 of tLine begins with "passes by itself") then
         put "  -" && word 1 to 2 of tSaid && item 2 of tLine & return after tFailed
         put word 2 of tSaid & comma & space after tNames
         add 1 to tCount
      end if
   end repeat
   -- The same problem has the same title on each computer with that system, so
   -- that GitHub shows the issues there are about it
   put word 1 of tWhat["system"] into tSystem
   if tCount is 1 then
      put "Checkup:" && char 1 to -3 of tNames && "fails on" && tSystem into tIssue["title"]
   else if tCount > 1 then
      put "Checkup:" && tCount && "engine tests fail on" && tSystem && "(" & word 1 to 2 of tNames into tIssue["title"]
      if the last char of tIssue["title"] is comma then
         delete the last char of tIssue["title"]
      end if
      if tCount > 2 then
         put ", ..." after tIssue["title"]
      end if
      put ")" after tIssue["title"]
   else
      set the itemDelimiter to comma
      repeat for each item tPart in kParts
         if pFound[tPart]["state"] is "bad" then
            put toLower(ckPartName(tPart)) & comma & space after tProblems
         end if
      end repeat
      put word 1 to -1 of line 1 of (word 1 to -1 of pWords) into tSaid
      if tProblems is empty and tSaid is not empty then
         if the number of chars of tSaid > 60 then
            put char 1 to 57 of tSaid & "..." into tSaid
         end if
         put "Checkup:" && tSaid && "(" & tSystem & ")" into tIssue["title"]
      else if tProblems is empty then
         put "Checkup: a problem on" && tSystem into tIssue["title"]
      else
         put "Checkup: a problem with" && char 1 to -3 of tProblems && "on" && tSystem into tIssue["title"]
      end if
   end if

   -- As many of the failed tests as the address has room for: the report,
   -- which the user pastes, has them all
   repeat with tMost = min(12, the number of lines of tFailed) down to 0
      put line 1 to tMost of tFailed into tTests
      if tMost is 0 then
         put empty into tTests
      end if
      if tMost < the number of lines of tFailed then
         if tTests is not empty then
            put return after tTests
         end if
         put "  - and" && (the number of lines of tFailed - tMost) && "more, in the report" after tTests
      end if
      put ckIssueBody(pFound, tWhat, tTests, pWords) into tIssue["body"]
      put "https://github.com/" & tPlace & "/issues/new?title=" & ckEncoded(tIssue["title"]) & "&body=" & ckEncoded(tIssue["body"]) into tIssue["address"]
      if the number of chars of tIssue["address"] <= kLongestAddress then
         exit repeat
      end if
   end repeat
   return tIssue
end ckIssue

private function ckIssueBody pFound, pWhat, pTests, pWords
   local tOut, tPart
   put word 1 to -1 of pWords into pWords
   if pWords is not empty then
      if the number of chars of pWords > 300 then
         put char 1 to 297 of pWords & "..." into pWords
      end if
      put "**What went wrong**" & return & return & pWords & return & return into tOut
   end if
   put "**What Beyond Checkup found**" & return & return after tOut
   repeat for each item tPart in kParts
      if pFound[tPart]["state"] is "bad" then
         put "-" && ckPartName(tPart) & ":" && ckRedact(pFound[tPart]["headline"]) & return after tOut
         if tPart is "engine" and pTests is not empty then
            put pTests & return after tOut
         end if
      end if
   end repeat
   if the last line of tOut is empty then
      put "- No problem" & return after tOut
   end if
   put return & pWhat["program"] && pWhat["version"] & ", build" && pWhat["build"] & return after tOut
   put pWhat["system"] & "," && pWhat["processor"] & return & return after tOut
   put "**The whole report** is on your clipboard. Please paste it between the lines below." & return & return after tOut
   put "```text" & return & return & "```" & return after tOut
   return tOut
end ckIssueBody

-- Where the issues of a program are
private function ckRepository pProgram
   if pProgram contains "OXT-Beyond" then
      if pProgram contains "Experimental" then
         return "SethMorrowSoftware/beyond-experimental"
      end if
      return "SethMorrowSoftware/OpenXTalk-Beyond"
   end if
   return empty
end ckRepository

private function ckEncoded pText
   put urlEncode(textEncode(pText, "UTF-8")) into pText
   -- (it writes a line's end as two)
   replace "%0D%0A" with "%0A" in pText
   return pText
end ckEncoded

-- The text sample as a PNG picture, or empty
function ckTextPicture
   return sFound["text"]["picture"]
end ckTextPicture

-- Takes the user's and the computer's names out of lines of the report. The
-- word before a tab names the line and is ours.
function ckRedact pText, pHome, pComputer
   local tLine, tOut, tUser, tValue, tHome, tBack, tComputer
   put pHome into tHome
   if tHome is empty then
      put specialFolderPath("home") into tHome
   end if
   if tHome is empty then
      put $USERPROFILE into tHome
   end if
   if tHome is empty then
      put $HOME into tHome
   end if
   replace "\" with "/" in tHome
   put tHome into tBack
   replace "/" with "\" in tBack
   set the itemDelimiter to "/"
   put item -1 of tHome into tUser
   put pComputer into tComputer
   if tComputer is empty then
      set the itemDelimiter to ":"
      put item 1 of the address into tComputer
   end if
   set the itemDelimiter to tab
   repeat for each line tLine in pText
      put tLine into tValue
      if tLine contains tab then
         put item 2 to -1 of tLine into tValue
      end if
      if the number of chars of tHome > 3 then
         replace tHome with "~" in tValue
         replace tBack with "~" in tValue
      end if
      if tUser is not empty then
         replace "/" & tUser & "/" with "/(user)/" in tValue
         replace "\" & tUser & "\" with "\(user)\" in tValue
      end if
      if the number of chars of tComputer > 3 then
         replace tComputer with "(computer)" in tValue
      end if
      if tLine contains tab then
         put item 1 of tLine & tab & tValue & return after tOut
      else
         put tValue & return after tOut
      end if
   end repeat
   if the last char of pText is not return then
      delete the last char of tOut
   end if
   return tOut
end ckRedact

private function ckUtc
   local tDays, tSeconds, tYear, tMonth, tDay, tA, tB, tC, tD, tE
   -- (the date of a number of days since 1970, by the calendar's own sums:
   -- convert knows this computer's zone only)
   put the seconds into tSeconds
   put tSeconds div 86400 + 2440588 into tDays
   put tDays + 32044 into tA
   put (4 * tA + 3) div 146097 into tB
   put tA - (146097 * tB) div 4 into tC
   put (4 * tC + 3) div 1461 into tD
   put tC - (1461 * tD) div 4 into tE
   put (5 * tE + 2) div 153 into tMonth
   put tE - (153 * tMonth + 2) div 5 + 1 into tDay
   put 100 * tB + tD - 4800 + tMonth div 10 into tYear
   put tMonth + 3 - 12 * (tMonth div 10) into tMonth
   put tSeconds mod 86400 into tSeconds
   return format("%04d-%02d-%02d %02d:%02d UTC", tYear, tMonth, tDay, tSeconds div 3600, (tSeconds mod 3600) div 60)
end ckUtc

private function ckPlural pCount, pWord
   if pCount is 1 then
      return pWord
   end if
   return pWord & "s"
end ckPlural

private function ckDoes pCount, pWord
   if pCount is 1 then
      return pWord & "es"
   end if
   return pWord
end ckDoes

private function ckThousands pNumber
   local tOut
   put round(pNumber) into tOut
   if tOut < 1000 then
      return tOut
   end if
   return char 1 to -4 of tOut & comma & char -3 to -1 of tOut
end ckThousands

################################################################################
#
# By itself
#

on openStack
   local tOptions
   if $OXT_CHECKUP_OUT is not empty then
      -- (some parts only, for whoever works on one of them)
      put $OXT_CHECKUP_PARTS into tOptions["parts"]
      ckStart tOptions
   end if
end openStack

on closeStack
   ckStop
   pass closeStack
end closeStack
