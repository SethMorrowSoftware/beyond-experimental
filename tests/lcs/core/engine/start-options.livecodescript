script "CoreEngineStartOptions"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond.

OXT-Beyond is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

OXT-Beyond is distributed in the hope that it will be useful, but WITHOUT
ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.  */

/*
What the engine is told as it starts: whether scripts may use files and
programs, whether it may map a file into memory, and which stacks to open. Each
test runs _start-options.livecodescript in an engine of its own, which says what
came of it.
*/

private function _Folder
   local tFolder
   put the effective filename of me into tFolder
   set the itemDelimiter to slash
   delete item -1 of tFolder
   return tFolder
end _Folder

-- What the stack says when the engine starts with these options
private function _Started pOptions, pArguments
   local tOptions
   if the environment contains "command line" then
      put "-ui" into tOptions
   end if
   TestRunStack tOptions && pOptions, _Folder() & "/_start-options.livecodescript", pArguments
   return it
end _Started

private command _StartsStacks
   TestSkipIfNot "shell"
   TestSkipIfNot "write"
   if the environment is "server" then
      throw "SKIP the server engine has other options"
   end if
   set the hideConsoleWindows to true
end _StartsStacks

private function _Nothing
   return "secureMode: true" & return & "securityPermissions: " & return & \
         "a file: not allowed" & return & "a program: not allowed" & return
end _Nothing

private function _Everything
   return "secureMode: false" & return & "securityPermissions: " & \
         "applescript,disk,doalternate,extension,external,network,printing,privacy," & \
         "process,registryRead,registryWrite" & return & \
         "a file: yes" & return & "a program: yes" & return
end _Everything

on TestFilesAndPrograms
   _StartsStacks
   TestAssertIs "without an option", _Started("", "permissions"), _Everything()
   TestAssertIs "with -files", _Started("-files", "permissions"), _Nothing()
   TestAssertIs "with -f", _Started("-f", "permissions"), _Nothing()
   TestAssertIs "with -files after the stack", _Started("", "-files permissions"), _Nothing()
end TestFilesAndPrograms

on TestFilesAndProgramsInTheEnvironment
   _StartsStacks
   put "1" into $MCNOFILES
   TestAssertIs "with MCNOFILES", _Started("", "permissions"), _Nothing()
   put "yes" into $MCNOFILES
   TestAssertIs "whatever it is", _Started("", "permissions"), _Nothing()
   put "0" into $MCNOFILES
   TestAssertIs "but 0", _Started("", "permissions"), _Everything()
end TestFilesAndProgramsInTheEnvironment

on TestFilesAndProgramsOfAScript
   _StartsStacks
   TestAssertIs "set the secureMode to true", _Started("", "secure permissions"), _Nothing()
   TestAssertIs "set the secureMode to false does the same", _Started("", "insecure permissions"), _Nothing()

   local tSome
   put _Started("", "some permissions") into tSome
   TestAssertIs "with some of the securityPermissions", tSome, \
         "secureMode: false" & return & "securityPermissions: " & \
         "disk,extension,network" & return & \
         "a file: yes" & return & "a program: not allowed" & return
   TestAssertIs "nothing that was taken away comes back", _Started("", "some all permissions"), tSome
   TestAssertIs "with none of the securityPermissions", _Started("", "none permissions"), _Nothing()
end TestFilesAndProgramsOfAScript

-- A folder with a file and a folder in it
private function _FolderToChange
   local tFolder
   put the tempName into tFolder
   create folder tFolder
   create folder tFolder & "/folder"
   put "old" into url ("binfile:" & tFolder & "/file")
   return tFolder
end _FolderToChange

private function _HasWhatItHad pFolder
   return files(pFolder) is "file" and folders(pFolder) is ".." & return & "folder"
end _HasWhatItHad

on TestFilesThatAScriptMayNotChange
   _StartsStacks
   local tFolder, tCommand, tNothing, tRights
   put _FolderToChange() into tFolder
   repeat for each item tCommand in "rename file,rename folder,rename,create folder,delete folder,delete file"
      put tCommand & ": not allowed" & return after tNothing
   end repeat
   repeat for each item tRights in "secure,none,network"
      TestAssertIs "with" && tRights, _Started("", tRights && "changes" && quote & tFolder & quote), tNothing
      TestAssert "nothing was changed with" && tRights, _HasWhatItHad(tFolder)
   end repeat
   replace " not allowed" with " " in tNothing
   TestAssertIs "with all rights", _Started("", "changes" && quote & tFolder & quote), tNothing
   TestAssert "all was changed", files(tFolder) is empty and folders(tFolder) is ".." & return & "folder 3"
   delete folder tFolder & "/folder 3"
   delete folder tFolder
end TestFilesThatAScriptMayNotChange

-- The URLs of files tell it in the result, where other commands throw an error
on TestUrlsOfFilesOfAScript
   _StartsStacks
   local tFile, tForks, tExpected
   put the tempName into tFile
   put "old" into url ("binfile:" & tFile)
   put "not supported" into tForks
   if the platform is "MacOS" then
      put "can't open file" into tForks
   end if
   put "file: read [] can't open file" & return & "file: write can't open file" & return & \
         "binfile: read [] can't open file" & return & "binfile: write can't open file" & return & \
         "resfile: read []" && tForks & return & "resfile: write" && tForks & return into tExpected
   TestAssertIs "without the right to files", _Started("", "none urls" && quote & tFile & quote), tExpected
   TestAssertIs "nothing was written", url ("binfile:" & tFile), "old"
   TestAssert "with it they are read and written", \
         _Started("", "urls" && quote & tFile & quote) begins with "file: read [old]" && return & "file: write" && return
   TestAssertIs "written", url ("binfile:" & tFile), "new"
   delete file tFile
end TestUrlsOfFilesOfAScript

-- (A script that needs it can tell by this)
on TestTheEnvironment
   _StartsStacks
   if the environment contains "command line" then
      TestAssertIs "without windows", _Started("", "environment"), "command line" & return
      TestAssertIs "without windows and files", _Started("-files", "environment"), "command line" & return
      TestAssertIs "-u is -ui", _Started("-u", "environment"), "command line" & return
   else
      TestAssertIs "with windows", _Started("", "environment"), "standalone application" & return
      TestAssertIs "without files", _Started("-files", "environment"), "helper application" & return
      TestAssertIs "without windows", _Started("-ui", "environment"), "command line" & return
   end if
   TestAssertIs "with some of the securityPermissions it stays", _Started("", "some environment"), \
         _Started("", "environment")
   TestAssertIs "with none of them too", _Started("", "none environment"), _Started("", "environment")
end TestTheEnvironment

-- A file of more than one page, which the engine maps into memory
on TestFilesThatAreNotMapped
   _StartsStacks
   local tFile, tExpected
   put the tempName into tFile
   put "file:" & tFile into tFile
   repeat with tLine = 1 to 20000
      put "line" && tLine && numToCodepoint(228) & return after tExpected
   end repeat
   put textEncode(tExpected, "UTF-8") into tExpected
   put tExpected into url ("bin" & tFile)
   delete char 1 to 5 of tFile

   put "20000" && base64Encode(sha1Digest(tExpected)) && "line 20000" & return into tExpected
   TestAssertIs "mapped", _Started("", "read" && quote & tFile & quote), tExpected
   TestAssertIs "with -mmap", _Started("-mmap", "read" && quote & tFile & quote), tExpected
   TestAssertIs "with -m", _Started("-m", "read" && quote & tFile & quote), tExpected
   delete file tFile
end TestFilesThatAreNotMapped

on TestMoreThanOneStack
   _StartsStacks
   -- An app plays one, and has the others for arguments
   TestAssertIs "an app opens the first", \
         _Started("", quote & _Folder() & "/_start-options-2.livecodescript" & quote && "stacks"), \
         "_start-options" & return
end TestMoreThanOneStack

-- The engine of the IDE is next to that of the apps where the tests run in the
-- folder of a build
on TestMoreThanOneStackOfTheIDE
   _StartsStacks
   TestSkipIfNot "environment", "command line"

   local tEngine
   put the address into tEngine
   set the itemDelimiter to ":"
   delete item 1 of tEngine
   set the itemDelimiter to slash
   if the platform is "MacOS" then
      delete item -4 to -1 of tEngine
      put "/LiveCode-Community.app/Contents/MacOS/LiveCode-Community" after tEngine
   else
      put "LiveCode-Community" into item -1 of tEngine
      if the platform is "Win32" then
         put ".exe" after tEngine
      end if
   end if
   if there is no file tEngine then
      throw "SKIP there is no engine of the IDE here"
   end if

   local tStacks
   put format("\"%s/_start-options.livecodescript\" \"%s/_start-options-2.livecodescript\" ", \
         _Folder(), _Folder()) into tStacks
   get shell(format("\"%s\" -ui %s stacks", tEngine, tStacks))
   TestAssertIs "it opens them all", it, "_start-options" & return & "_start-options-2" & return
   get shell(format("\"%s\" -ui %s environment", tEngine, tStacks))
   TestAssertIs "its environment", it, "development command line" & return
   get shell(format("\"%s\" -ui -files %s permissions", tEngine, tStacks))
   TestAssertIs "without files", it, _Nothing()
   get shell(format("\"%s\" -ui", tEngine))
   TestDiagnostic it
   TestAssert "without a stack it says that there is nothing to run", \
         it contains "cannot run in command line mode"
end TestMoreThanOneStackOfTheIDE
