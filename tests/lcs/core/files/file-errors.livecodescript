script "CoreFilesFileErrors"
/*
Copyright (C) 2026 OXT-Beyond contributors.

This file is part of OXT-Beyond, a fork of LiveCode Community.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

-- What scripts get when a file or a folder cannot be used: it is not
-- there, it is there already, it is read-only, locked, open, or refused to
-- this user. These tests write down what the engine does, odd answers too,
-- so that a change to its file code that would alter one shows up here.

local sFolder

on TestSetup
   TestSkipIfNot "write"
   put TestMakeFolder() into sFolder
end TestSetup

on TestTeardown
   TestRemoveFolder sFolder
end TestTeardown

-- What is in a URL, or the result when it is not empty: "(why)"
private function __Get pURL
   local tData, tResult
   put url pURL into tData
   put the result into tResult
   if tResult is not empty then
      return "(" & tResult & ")" & tData
   end if
   return tData
end __Get

-- The result of putting pData into a URL
private function __Put pData, pURL
   put pData into url pURL
   return the result
end __Put

private function __Create pPath
   create folder pPath
   return the result
end __Create

private function __Rename pFrom, pTo
   rename file pFrom to pTo
   return the result
end __Rename

private function __Delete pPath
   delete file pPath
   return the result
end __Delete

private function __DeleteFolder pPath
   delete folder pPath
   return the result
end __DeleteFolder

-- The result of opening a file, which is closed again
private function __Open pPath, pMode
   local tResult
   switch pMode
      case "read"
         open file pPath for binary read
         break
      case "write"
         open file pPath for binary write
         break
      case "append"
         open file pPath for binary append
         break
      case "update"
         open file pPath for binary update
         break
   end switch
   put the result into tResult
   if tResult is empty then
      close file pPath
   end if
   return tResult
end __Open

private function __Shell pCommand
   local tNative
   put sFolder into tNative
   if the platform is "Win32" then
      replace "/" with "\" in tNative
      set the hideConsoleWindows to true
      return shell("cd /d " & quote & tNative & quote & " && " & pCommand)
   end if
   return shell("cd '" & tNative & "' && " & pCommand)
end __Shell

-- (nothing is refused to root, whom a container may run the tests as)
private function __IsRoot
   return word 1 of __Shell("touch root; chmod 000 root; cat root 2>/dev/null && echo yes; rm -f root") is "yes"
end __IsRoot

--------------------------------------------------------------------------------
-- Not there, or there already

on TestFileThatIsNotThere
   local tPath
   put sFolder & "/nofile.txt" into tPath
   TestAssertIs "url file:", __Get("file:" & tPath), "(can't open file)"
   TestAssertIs "url binfile:", __Get("binfile:" & tPath), "(can't open file)"
   TestAssertIs "open for read", __Open(tPath, "read"), "can't open that file"
   TestAssertIs "delete file", __Delete(tPath), "can't delete that file"
   TestAssertIs "delete folder", __DeleteFolder(tPath), "can't delete that file"
   TestAssertIs "rename", __Rename(tPath, sFolder & "/new.txt"), "can't rename file"
   TestAssertIs "files", files(tPath), empty
   TestAssertIs "nothing was made", files(sFolder), empty
end TestFileThatIsNotThere

-- What a URL of a file sets is its own: nothing is left of the result of the
-- command before it
on TestResultOfTheCommandBefore
   local tPath, tNone
   put sFolder & "/a.txt" into tPath
   put sFolder & "/none/a.txt" into tNone
   repeat for each item tScheme in "file:,binfile:"
      delete file tNone
      TestAssertIs "there is a result", the result, "can't delete that file"
      put "one" into url (tScheme & tPath)
      TestAssertIs tScheme && "written", the result, empty
      delete file tNone
      get url (tScheme & tPath)
      TestAssertIs tScheme && "read", it & "," & the result, "one,"
      delete file tNone
      put "two" after url (tScheme & tPath)
      TestAssertIs tScheme && "written after", the result, empty
      TestAssertIs tScheme && "has both", __Get(tScheme & tPath), "onetwo"
      put "x" into url (tScheme & tNone)
      TestAssertIs tScheme && "not written", the result, "can't open file"
      get url (tScheme & tPath)
      TestAssertIs tScheme && "read after that", it & "," & the result, "onetwo,"
      get url (tScheme & tNone)
      TestAssertIs tScheme && "not read", it & "," & the result, ",can't open file"
      put "one" into url (tScheme & tPath)
      TestAssertIs tScheme && "written after that", the result, empty

      -- To write after a file that is not there makes it
      delete file tPath
      put "new" after url (tScheme & tPath)
      TestAssertIs tScheme && "written after no file", the result, empty
      TestAssertIs tScheme && "made it", __Get(tScheme & tPath), "new"
      delete file tPath
   end repeat
end TestResultOfTheCommandBefore

on TestOpenMakesTheFile
   local tMode
   repeat for each item tMode in "write,append,update"
      TestAssertIs "open for" && tMode, __Open(sFolder & slash & tMode, tMode), empty
      TestAssertIs "open for" && tMode && "made it, empty", item 2 of files(sFolder, "detailed"), 0
      delete file (sFolder & slash & tMode)
   end repeat
end TestOpenMakesTheFile

on TestFolderThatIsNotThere
   local tPath, tMode
   put sFolder & "/nofolder/file.txt" into tPath
   TestAssertIs "url binfile: read", __Get("binfile:" & tPath), "(can't open file)"
   TestAssertIs "url binfile: written", __Put("x", "binfile:" & tPath), "can't open file"
   TestAssertIs "url file: written", __Put("x", "file:" & tPath), "can't open file"
   repeat for each item tMode in "read,write,append,update"
      TestAssertIs "open for" && tMode, __Open(tPath, tMode), "can't open that file"
   end repeat
   TestAssertIs "create folder", __Create(tPath), "can't create that directory"
   put "x" into url ("binfile:" & sFolder & "/here.txt")
   TestAssertIs "rename into it", __Rename(sFolder & "/here.txt", tPath), "can't rename file"
   TestAssert "the file is where it was", there is a file (sFolder & "/here.txt")
end TestFolderThatIsNotThere

on TestFolderThatIsThere
   create folder (sFolder & "/folder")
   put "in" into url ("binfile:" & sFolder & "/folder/in.txt")
   TestAssertIs "create folder", __Create(sFolder & "/folder"), "can't create that directory"
   TestAssertIs "what is in it is still there", __Get("binfile:" & sFolder & "/folder/in.txt"), "in"
   put "x" into url ("binfile:" & sFolder & "/file")
   TestAssertIs "create folder where a file is", __Create(sFolder & "/file"), "can't create that directory"
   TestAssertIs "delete a folder that is not empty", __DeleteFolder(sFolder & "/folder"), "can't delete that file"
   TestAssertIs "delete file, a folder that is not empty", __Delete(sFolder & "/folder"), "can't delete that file"
   TestAssertIs "still there", __Get("binfile:" & sFolder & "/folder/in.txt"), "in"
   delete file (sFolder & "/folder/in.txt")
   TestAssertIs "delete file, an empty folder", __Delete(sFolder & "/folder"), empty
   TestAssert "is gone", there is no folder (sFolder & "/folder")
   TestAssertIs "delete folder, a file", __DeleteFolder(sFolder & "/file"), empty
   TestAssert "is gone too", there is no file (sFolder & "/file")
end TestFolderThatIsThere

on TestFolderUsedAsAFile
   local tMode
   create folder (sFolder & "/folder")
   TestAssertIs "url binfile: written", __Put("x", "binfile:" & sFolder & "/folder"), "can't open file"
   repeat for each item tMode in "write,append,update"
      TestAssertIs "open for" && tMode, __Open(sFolder & "/folder", tMode), "can't open that file"
   end repeat
   switch the platform
      case "Win32"
         TestAssertIs "url binfile: read", __Get("binfile:" & sFolder & "/folder"), "(can't open file)"
         TestAssertIs "open for read", __Open(sFolder & "/folder", "read"), "can't open that file"
         break
      case "MacOS"
      case "Linux"
         -- the system opens a folder for read, and then does not read it
         TestAssertIs "url binfile: read", __Get("binfile:" & sFolder & "/folder"), "(error reading file)"
         TestAssertIs "open for read", __Open(sFolder & "/folder", "read"), empty
         break
   end switch
end TestFolderUsedAsAFile

--------------------------------------------------------------------------------
-- Rename

on TestRenameOntoAFile
   TestSkipIfNot "desktop"
   put "from" into url ("binfile:" & sFolder & "/from.txt")
   put "to" into url ("binfile:" & sFolder & "/to.txt")
   if the platform is "Win32" then
      TestAssertIs "is refused", __Rename(sFolder & "/from.txt", sFolder & "/to.txt"), "can't rename file"
      TestAssertIs "both are as they were", __Get("binfile:" & sFolder & "/from.txt") & __Get("binfile:" & sFolder & "/to.txt"), "fromto"
   else
      TestAssertIs "replaces it", __Rename(sFolder & "/from.txt", sFolder & "/to.txt"), empty
      TestAssertIs "with what was renamed", __Get("binfile:" & sFolder & "/to.txt"), "from"
      TestAssertIs "there is one file", files(sFolder), "to.txt"
   end if
end TestRenameOntoAFile

on TestRenameFolders
   create folder (sFolder & "/one")
   put "1" into url ("binfile:" & sFolder & "/one/in.txt")
   create folder (sFolder & "/two")
   put "2" into url ("binfile:" & sFolder & "/two/in.txt")
   TestAssertIs "onto a folder that is not empty", __Rename(sFolder & "/one", sFolder & "/two"), "can't rename file"
   TestAssertIs "both are as they were", __Get("binfile:" & sFolder & "/one/in.txt") & __Get("binfile:" & sFolder & "/two/in.txt"), "12"
   TestAssertIs "into itself", __Rename(sFolder & "/one", sFolder & "/one/two"), "can't rename file"
   TestAssertIs "into another", __Rename(sFolder & "/one", sFolder & "/two/one"), empty
   TestAssertIs "with what is in it", __Get("binfile:" & sFolder & "/two/one/in.txt"), "1"
   TestAssertIs "to its own name", __Rename(sFolder & "/two", sFolder & "/two"), empty
   TestAssertIs "with a slash after both", __Rename(sFolder & "/two/", sFolder & "/three/"), empty
   TestAssertIs "with what is in it too", __Get("binfile:" & sFolder & "/three/one/in.txt"), "1"
end TestRenameFolders

on TestRenameToAnotherVolume
   -- /dev/shm is a volume of its own on Linux: the system does not rename
   -- from one to another, and the engine does not copy
   local tOther
   TestSkipIfNot "platform", "Linux"
   if there is no folder "/dev/shm" then
      TestSkip "rename to another volume", "no /dev/shm"
      exit TestRenameToAnotherVolume
   end if
   put "/dev/shm/oxt-" & uuid() into tOther
   put "x" into url ("binfile:" & sFolder & "/file.txt")
   TestAssertIs "is refused", __Rename(sFolder & "/file.txt", tOther), "can't rename file"
   TestAssertIs "the file is as it was", __Get("binfile:" & sFolder & "/file.txt"), "x"
   TestAssert "none was made there", there is no file tOther
end TestRenameToAnotherVolume

--------------------------------------------------------------------------------
-- Read-only and locked

on TestReadOnlyFile
   local tPath
   TestSkipIfNot "desktop"
   put sFolder & "/readonly.txt" into tPath
   put "ro" into url ("binfile:" & tPath)
   if the platform is "Win32" then
      get __Shell("attrib +r readonly.txt")
      TestAssertIs "its permissions", item 10 of files(sFolder, "detailed"), 555
   else
      if __IsRoot() then
         TestSkip "a read-only file", "nothing is read-only for root"
         exit TestReadOnlyFile
      end if
      get __Shell("chmod 444 readonly.txt")
      TestAssertIs "its permissions", item 10 of files(sFolder, "detailed"), 444
   end if
   TestAssertIs "read", __Get("binfile:" & tPath), "ro"
   TestAssertIs "open for read", __Open(tPath, "read"), empty
   TestAssertIs "written", __Put("new", "binfile:" & tPath), "can't open file"
   TestAssertIs "open for write", __Open(tPath, "write"), "can't open that file"
   TestAssertIs "open for append", __Open(tPath, "append"), "can't open that file"
   TestAssertIs "open for update", __Open(tPath, "update"), "can't open that file"
   TestAssertIs "is as it was", __Get("binfile:" & tPath), "ro"
   TestAssertIs "renamed", __Rename(tPath, sFolder & "/renamed.txt"), empty
   if the platform is "Win32" then
      TestAssertIs "deleted", __Delete(sFolder & "/renamed.txt"), "can't delete that file"
      TestAssertIs "is still there", files(sFolder), "renamed.txt"
   else
      TestAssertIs "deleted", __Delete(sFolder & "/renamed.txt"), empty
      TestAssertIs "is gone", files(sFolder), empty
   end if
end TestReadOnlyFile

on TestReadOnlyFolder
   local tPath
   TestSkipIfNot "platform", "MacOS,Linux"
   if __IsRoot() then
      TestSkip "a read-only folder", "nothing is read-only for root"
      exit TestReadOnlyFolder
   end if
   put sFolder & "/folder" into tPath
   create folder tPath
   put "in" into url ("binfile:" & tPath & "/in.txt")
   get __Shell("chmod 555 folder")
   TestAssertIs "its files", files(tPath), "in.txt"
   TestAssertIs "a file made in it", __Put("x", "binfile:" & tPath & "/new.txt"), "can't open file"
   TestAssertIs "a file in it is written", __Put("new", "binfile:" & tPath & "/in.txt"), empty
   TestAssertIs "a file in it is deleted", __Delete(tPath & "/in.txt"), "can't delete that file"
   TestAssertIs "a file in it is renamed", __Rename(tPath & "/in.txt", tPath & "/out.txt"), "can't rename file"
   TestAssertIs "a folder made in it", __Create(tPath & "/new"), "can't create that directory"
   create alias (tPath & "/alias") to file (tPath & "/in.txt")
   TestAssertIs "an alias made in it", the result, "can't create that alias"
   TestAssertIs "nothing changed", files(tPath) & folders(tPath), "in.txt.."
end TestReadOnlyFolder

on TestRefusedFolder
   local tPath
   TestSkipIfNot "platform", "MacOS,Linux"
   if __IsRoot() then
      TestSkip "a refused folder", "nothing is refused to root"
      exit TestRefusedFolder
   end if
   put sFolder & "/folder" into tPath
   create folder tPath
   put "in" into url ("binfile:" & tPath & "/in.txt")
   get __Shell("chmod 000 folder")
   TestAssert "there is a folder", there is a folder tPath
   TestAssertIs "its files", files(tPath), empty
   TestAssertIs "its folders", folders(tPath), empty
   TestAssert "there is no file in it", there is no file (tPath & "/in.txt")
   TestAssertIs "a file in it is read", __Get("binfile:" & tPath & "/in.txt"), "(can't open file)"
   set the defaultFolder to tPath
   TestAssertIs "set the defaultFolder to it", the result, "can't open directory"
   get __Shell("chmod 111 folder")
   -- a folder that can be entered and not listed
   TestAssertIs "not listed: its files", files(tPath), empty
   TestAssert "not listed: there is a file in it", there is a file (tPath & "/in.txt")
   TestAssertIs "not listed: the file is read", __Get("binfile:" & tPath & "/in.txt"), "in"
end TestRefusedFolder

on TestRefusedFile
   local tPath
   TestSkipIfNot "platform", "MacOS,Linux"
   if __IsRoot() then
      TestSkip "a refused file", "nothing is refused to root"
      exit TestRefusedFile
   end if
   put sFolder & "/file.txt" into tPath
   put "x" into url ("binfile:" & tPath)
   get __Shell("chmod 000 file.txt")
   TestAssert "there is a file", there is a file tPath
   TestAssertIs "is listed", files(sFolder), "file.txt"
   TestAssertIs "read", __Get("binfile:" & tPath), "(can't open file)"
   TestAssertIs "open for read", __Open(tPath, "read"), "can't open that file"
   TestAssertIs "written", __Put("y", "binfile:" & tPath), "can't open file"
end TestRefusedFile

-- "Locked" in the Finder's Get Info
on TestLockedFileOnMac
   local tPath
   TestSkipIfNot "platform", "MacOS"
   put sFolder & "/locked.txt" into tPath
   put "x" into url ("binfile:" & tPath)
   get __Shell("chflags uchg locked.txt")
   TestAssertIs "read", __Get("binfile:" & tPath), "x"
   TestAssertIs "written", __Put("y", "binfile:" & tPath), "can't open file"
   TestAssertIs "deleted", __Delete(tPath), "can't delete that file"
   TestAssertIs "renamed", __Rename(tPath, sFolder & "/new.txt"), "can't rename file"
   TestAssertIs "is as it was", __Get("binfile:" & tPath), "x"
end TestLockedFileOnMac

--------------------------------------------------------------------------------
-- Files that are open

on TestFileThisEngineHasOpen
   local tPath
   TestSkipIfNot "desktop"
   put sFolder & "/open.txt" into tPath
   open file tPath for binary write
   write "abc" to file tPath
   TestAssert "is there", there is a file tPath
   open file tPath for binary read
   TestAssertIs "opened again, for read: the result", the result, empty
   read from file tPath until EOF
   TestAssertIs "it was closed first, with what was written", it, "abc"
   TestAssertIs "it is in the openFiles once", the openFiles, tPath
   open file tPath for binary append
   TestAssertIs "read another way", __Get("binfile:" & tPath), "abc"
   TestAssertIs "written another way", __Put("other", "binfile:" & tPath), empty
   if the platform is "Win32" then
      TestAssertIs "renamed", __Rename(tPath, sFolder & "/new.txt"), "can't rename file"
   else
      TestAssertIs "renamed", __Rename(tPath, sFolder & "/new.txt"), empty
      TestAssertIs "and still open, by its old name", the openFiles, tPath
      TestAssertIs "renamed back", __Rename(sFolder & "/new.txt", tPath), empty
   end if
   TestAssertIs "deleted", __Delete(tPath), empty
   TestAssertIs "which closes it first", the openFiles, empty
   TestAssertIs "nothing is left", files(sFolder), empty
end TestFileThisEngineHasOpen

-- A file another program has open, and shares with nobody
on TestFileAnotherProgramLocksOnWindows
   local tPath, tProcess, tNative
   TestSkipIfNot "platform", "Win32"
   put sFolder & "/locked.txt" into tPath
   put "locked" into url ("binfile:" & tPath)
   put tPath into tNative
   replace "/" with "\" in tNative
   put "powershell -NoProfile -Command " & quote & "$f = [IO.File]::Open('" & tNative & \
         "', 'Open', 'ReadWrite', 'None'); 'ready'; [Console]::In.ReadLine() | Out-Null; $f.Close()" & quote into tProcess
   set the hideConsoleWindows to true
   open process tProcess for update
   read from process tProcess until return in 60000 milliseconds
   if not (it contains "ready") then
      TestSkip "a file another program locks", "PowerShell did not lock it:" && word 1 to 20 of it && the result
      close process tProcess
      exit TestFileAnotherProgramLocksOnWindows
   end if
   TestAssert "there is a file", there is a file tPath
   TestAssertIs "is listed, with its size", item 2 of files(sFolder, "detailed"), 6
   TestAssertIs "read", __Get("binfile:" & tPath), "(can't open file)"
   TestAssertIs "written", __Put("y", "binfile:" & tPath), "can't open file"
   TestAssertIs "open for read", __Open(tPath, "read"), "can't open that file"
   TestAssertIs "open for update", __Open(tPath, "update"), "can't open that file"
   TestAssertIs "renamed", __Rename(tPath, sFolder & "/new.txt"), "can't rename file"
   TestAssertIs "deleted", __Delete(tPath), "can't delete that file"
   write return to process tProcess
   close process tProcess
   -- (PowerShell may take a moment to let it go)
   repeat 50 times
      if __Get("binfile:" & tPath) is "locked" then
         exit repeat
      end if
      wait 100 milliseconds
   end repeat
   TestAssertIs "read once let go", __Get("binfile:" & tPath), "locked"
end TestFileAnotherProgramLocksOnWindows

--------------------------------------------------------------------------------
-- The sysError: the system's own number for what went wrong

on TestSysError
   local tNoFile, tMissing, tExists, tNotEmpty
   TestSkipIfNot "desktop"
   put sFolder & "/nofile.txt" into tNoFile
   create folder (sFolder & "/folder")
   create folder (sFolder & "/folder/in")
   -- file not found; path not found; already there; not empty
   switch the platform
      case "Win32"
         put 2 into tMissing
         put 183 into tExists
         put 145 into tNotEmpty
         break
      case "MacOS"
         put 2 into tMissing
         put 17 into tExists
         put 66 into tNotEmpty
         break
      default
         put 2 into tMissing
         put 17 into tExists
         put 39 into tNotEmpty
   end switch
   get __Get("binfile:" & tNoFile)
   TestAssertIs "url binfile: not there", the sysError, tMissing
   get __Open(tNoFile, "read")
   TestAssertIs "open file, not there", the sysError, tMissing
   get __Delete(tNoFile)
   TestAssertIs "delete file, not there", the sysError, tMissing
   get __Rename(tNoFile, sFolder & "/new.txt")
   TestAssertIs "rename, not there", the sysError, tMissing
   get __Create(sFolder & "/folder")
   TestAssertIs "create folder, there already", the sysError, tExists
   get __DeleteFolder(sFolder & "/folder")
   TestAssertIs "delete folder, not empty", the sysError, tNotEmpty
end TestSysError

--------------------------------------------------------------------------------
-- The permissions of what is made: the umask

on TestPermissionsOfNewFiles
   TestSkipIfNot "platform", "MacOS,Linux"
   TestDiagnostic "the umask:" && the umask
   -- (as decimal numbers: 022 and 077 are 18 and 63)
   set the umask to 18
   put "x" into url ("binfile:" & sFolder & "/a")
   create folder (sFolder & "/b")
   TestAssertIs "a file, umask 022", item 10 of files(sFolder, "detailed"), 644
   TestAssertIs "a folder, umask 022", item 10 of line 2 of folders(sFolder, "detailed"), 755
   delete file (sFolder & "/a")
   delete folder (sFolder & "/b")
   set the umask to 63
   open file (sFolder & "/a") for write
   close file (sFolder & "/a")
   create folder (sFolder & "/b")
   TestAssertIs "a file, umask 077", item 10 of files(sFolder, "detailed"), 600
   TestAssertIs "a folder, umask 077", item 10 of line 2 of folders(sFolder, "detailed"), 700
   -- a file that is there keeps its own
   get __Shell("chmod 640 a")
   put "y" into url ("binfile:" & sFolder & "/a")
   TestAssertIs "a file written again", item 10 of files(sFolder, "detailed"), 640
end TestPermissionsOfNewFiles
