script "CoreFilesLaunchDocument"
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
On Linux, `launch document` and `launch url` hand what they open to
xdg-open (OXTLinuxOpenWithDesktop, engine/src/dsklnx.cpp). These tests put a
stand-in xdg-open first on the PATH: it writes the argument it was given to
a file, after "there" or "absent" (whether a file or folder of that path is
there, so a path in any encoding is checked), and then stays running for a
while, as the real xdg-open does while the file manager it started
(pcmanfm, on Raspberry Pi OS) has its window open.

Up to 0.2.9 the engine ran xdg-open with `launch ... with`, which refuses a
program that is still open: a second launch while the first window was open
did nothing, with "process is already open" in the result, and the first
folder's window stayed in front (openxtalk.org, LittleNemo, p=27541). The
document also went into a script's text in quotes, so a path holding a
quote opened nothing. And `launch url` writes every byte outside a URL's
characters as %XX, so a bare path with a space or an accented letter, which
xdg-open also opens, was a path that is not there.

tools/ci/launch_folder_check.sh checks the same with the real xdg-open and
pcmanfm, on a screen.
*/

local sFolder, sLog, sOldPath

on TestSetup
   if the platform is not "Linux" then
      exit TestSetup
   end if
   put the temporary folder & "/oxt-launch-" & the seconds & "-" & random(1000000) into sFolder
   create folder sFolder
   put sFolder & "/opened.txt" into sLog
   put "#!/bin/sh" & lf & \
         "if [ -e " & quote & "$1" & quote & " ]; then t=there; else t=absent; fi" & lf & \
         "printf '%s\t%s\n' " & quote & "$t" & quote && quote & "$1" & quote & \
         " >> " & quote & "$OXT_LAUNCH_TEST_LOG" & quote & lf & \
         "sleep 15" & lf into URL ("binfile:" & sFolder & "/xdg-open")
   get shell("chmod 755 " & quote & sFolder & "/xdg-open" & quote)
   put sLog into $OXT_LAUNCH_TEST_LOG
   put $PATH into sOldPath
   put sFolder & ":" & $PATH into $PATH
end TestSetup

on TestTearDown
   if sFolder is empty then
      exit TestTearDown
   end if
   put sOldPath into $PATH
   -- the stand-ins still sleeping
   get shell("pkill -f " & quote & sFolder & "/xdg-open" & quote)
   get shell("rm -rf " & quote & sFolder & quote)
   put empty into sFolder
end TestTearDown

-- The lines the stand-in xdg-open has written, waiting up to five seconds
-- for pCount of them
private function _Opened pCount
   local tText
   repeat 50 times
      if there is a file sLog then
         put URL ("file:" & sLog) into tText
         if the number of lines of tText >= pCount then
            exit repeat
         end if
      end if
      wait 100 milliseconds with messages
   end repeat
   return tText
end _Opened

-- Line pLine of what the stand-in wrote: "there" or "absent", a tab, and
-- the argument
private function _Line pLine, pCount
   return line pLine of _Opened(pCount)
end _Line

private function _Expect pState, pArgument
   return pState & tab & pArgument
end _Expect

private function _MakeFolder pName
   local tPath
   put sFolder & "/" & pName into tPath
   create folder tPath
   return tPath
end _MakeFolder

on TestLaunchDocumentFolder
   TestSkipIfNot "platform", "Linux"
   local tPath, tResult
   put _MakeFolder("Images") into tPath
   launch document tPath
   put the result into tResult
   TestAssert "the result is empty", tResult is empty
   TestAssert "xdg-open is given the folder", _Line(1, 1) is _Expect("there", tPath)
end TestLaunchDocumentFolder

-- The report: a second launch while the program the first started is
-- still running
on TestLaunchDocumentTwice
   TestSkipIfNot "platform", "Linux"
   local tFirst, tSecond, tResult
   put _MakeFolder("Images") into tFirst
   put _MakeFolder("Other") into tSecond
   launch document tFirst
   get _Opened(1)
   launch document tSecond
   put the result into tResult
   TestAssert "the second launch's result is empty", tResult is empty
   TestAssert "xdg-open is given the second folder too", _Line(2, 2) is _Expect("there", tSecond)
   TestAssert "xdg-open is not among the openProcesses", \
         "xdg-open" is not among the lines of the openProcesses
end TestLaunchDocumentTwice

on TestLaunchUrlTwice
   TestSkipIfNot "platform", "Linux"
   local tResult
   launch url "https://example.com/one"
   get _Opened(1)
   launch url "https://example.com/two"
   put the result into tResult
   TestAssert "the second launch's result is empty", tResult is empty
   TestAssert "xdg-open is given the second URL too", \
         _Line(2, 2) is _Expect("absent", "https://example.com/two")
end TestLaunchUrlTwice

-- A quote, a dollar sign and a backquote are the path's own characters
on TestLaunchDocumentQuoteInPath
   TestSkipIfNot "platform", "Linux"
   local tPath
   put _MakeFolder("My " & quote & "Quoted" & quote & " $HOME `id` folder") into tPath
   launch document tPath
   TestAssert "the result is empty", the result is empty
   TestAssert "xdg-open is given the path as it is", _Line(1, 1) is _Expect("there", tPath)
end TestLaunchDocumentQuoteInPath

-- launch url of a bare path that is there, with a space
on TestLaunchUrlPathWithSpace
   TestSkipIfNot "platform", "Linux"
   local tPath
   put _MakeFolder("My Pictures") into tPath
   launch url tPath
   TestAssert "the result is empty", the result is empty
   TestAssert "xdg-open is given the path, not My%20Pictures", _Line(1, 1) is _Expect("there", tPath)
end TestLaunchUrlPathWithSpace

-- ... and with accented letters (Telechargements, with e acute). The
-- engine writes the path in the system's encoding, so the test asks only
-- whether xdg-open was given a path that is there
on TestLaunchUrlPathWithAccents
   TestSkipIfNot "platform", "Linux"
   local tName, tPath
   put "T" & numToCodepoint(233) & "l" & numToCodepoint(233) & "chargements" into tName
   put _MakeFolder(tName) into tPath
   launch url tPath
   TestAssert "the result is empty", the result is empty
   set the itemDelimiter to tab
   TestAssert "xdg-open is given a path that is there", item 1 of _Line(1, 1) is "there"
end TestLaunchUrlPathWithAccents

-- What was so before: a URL's unsafe characters are still written as %XX,
-- and so is a bare path that is not there
on TestLaunchUrlStillEscapes
   TestSkipIfNot "platform", "Linux"
   launch url "https://example.com/a b"
   TestAssert "a URL's space is written as %20", \
         _Line(1, 1) is _Expect("absent", "https://example.com/a%20b")
   launch url sFolder & "/not there"
   TestAssert "a path that is not there is passed on as before", \
         _Line(2, 2) is _Expect("absent", sFolder & "/not%20there")
end TestLaunchUrlStillEscapes

-- A file: URL is passed on as it is
on TestLaunchUrlFileUrl
   TestSkipIfNot "platform", "Linux"
   local tPath
   put _MakeFolder("Images") into tPath
   launch url "file://" & tPath
   TestAssert "xdg-open is given the file: URL", _Line(1, 1) is _Expect("absent", "file://" & tPath)
end TestLaunchUrlFileUrl
