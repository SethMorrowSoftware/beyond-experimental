script "CoreFilesFilePaths"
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


-- What scripts get for the ways to write a path: relative, home, root and
-- drive paths, long paths, and the network and device paths of Windows.
-- These tests write down what the engine does, odd answers too, so that a
-- change to its file code that would alter one shows up here.

local sFolder

on TestSetup
   TestSkipIfNot "write"
   put TestMakeFolder() into sFolder
end TestSetup

on TestTeardown
   TestRemoveFolder sFolder
end TestTeardown

local sOldFolder

-- a.txt, sub/b.txt and sub/deeper in the test's folder, which is made the
-- current one
private command __MakeTree
   put the defaultFolder into sOldFolder
   put "a" into url ("binfile:" & sFolder & "/a.txt")
   create folder (sFolder & "/sub")
   create folder (sFolder & "/sub/deeper")
   put "b" into url ("binfile:" & sFolder & "/sub/b.txt")
   set the defaultFolder to sFolder
end __MakeTree

private function __Leaf pPath
   set the itemDelimiter to slash
   return item -1 of pPath
end __Leaf

-- The defaultFolder after it is set to pPath from the test's folder
private function __FolderAfter pPath
   local tFolder
   set the defaultFolder to sFolder
   set the defaultFolder to pPath
   if the result is not empty then
      put "(" & the result & ")" into tFolder
   else
      put the defaultFolder into tFolder
   end if
   set the defaultFolder to sFolder
   return tFolder
end __FolderAfter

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

--------------------------------------------------------------------------------

on TestRelativeFilePaths
   local tPath
   __MakeTree
   repeat for each item tPath in "a.txt,./a.txt,sub/../a.txt,sub/./../a.txt,sub/deeper/../../a.txt,.//a.txt"
      TestAssert "there is a file" && tPath, there is a file tPath
      TestAssertIs "url file:" & tPath, url ("file:" & tPath), "a"
   end repeat
   put "../" & __Leaf(sFolder) & "/a.txt" into tPath
   TestAssert "up and down again", there is a file tPath
   repeat for each item tPath in "sub/b.txt,sub//b.txt,sub///b.txt,./sub/./b.txt"
      TestAssert "there is a file" && tPath, there is a file tPath
      TestAssertIs "url binfile:" & tPath, url ("binfile:" & tPath), "b"
   end repeat
   repeat for each item tPath in "b.txt,sub/a.txt,nofolder/a.txt"
      TestAssert "there is no file" && tPath, there is no file tPath
   end repeat
   TestAssert "a folder is not a file", there is no file "sub"
   TestAssert "a file is not a folder", there is no folder "a.txt"
end TestRelativeFilePaths

on TestRelativeFolderPaths
   local tPath
   __MakeTree
   repeat for each item tPath in "sub,sub/,./sub,sub/deeper,sub/deeper/,sub//deeper,.,./,..,../,sub/.."
      TestAssert "there is a folder" && tPath, there is a folder tPath
   end repeat
   TestAssert "no folder of that name", there is no folder "deeper"
   TestAssertIs "files of sub", files("sub"), "b.txt"
   TestAssertIs "files of sub/", files("sub/"), "b.txt"
   TestAssertIs "files of sub/..", files("sub/.."), "a.txt"
   TestAssertIs "files of .", files("."), "a.txt"
   TestAssertIs "folders of sub", folders("sub"), ".." & return & "deeper"
end TestRelativeFolderPaths

on TestEmptyPath
   __MakeTree
   TestAssert "the empty path is no file", there is no file empty
   TestAssert "the empty path is no folder", there is no folder empty
   TestAssertIs "files of the empty path are the current folder's", files(empty), "a.txt"
   TestAssertIs "folders of the empty path are the current folder's", folders(empty), ".." & return & "sub"
   TestAssertIs "setting the defaultFolder to empty", __FolderAfter(empty), sFolder
end TestEmptyPath

on TestDefaultFolderFromRelativePaths
   __MakeTree
   TestAssertIs "the folder is the defaultFolder", the folder, sFolder
   TestAssertIs "to a name", __FolderAfter("sub"), sFolder & "/sub"
   TestAssertIs "to a name and a slash", __FolderAfter("sub/"), sFolder & "/sub"
   TestAssertIs "to a path", __FolderAfter("sub/deeper"), sFolder & "/sub/deeper"
   TestAssertIs "to a path with two slashes", __FolderAfter("sub//deeper"), sFolder & "/sub/deeper"
   TestAssertIs "to .", __FolderAfter("."), sFolder
   TestAssertIs "to a path and ..", __FolderAfter("sub/deeper/.."), sFolder & "/sub"
   TestAssertIs "to the whole path", __FolderAfter(sFolder & "/sub"), sFolder & "/sub"
   TestAssertIs "to a file", __FolderAfter("a.txt"), "(can't open directory)"
   TestAssertIs "to a folder that is not there", __FolderAfter("nofolder"), "(can't open directory)"
   set the defaultFolder to "sub"
   set the defaultFolder to ".."
   TestAssertIs "in and out again", the defaultFolder, sFolder
end TestDefaultFolderFromRelativePaths

on TestRelativePathsFollowTheDefaultFolder
   __MakeTree
   set the defaultFolder to (sFolder & "/sub")
   TestAssert "b.txt is here now", there is a file "b.txt"
   TestAssert "a.txt is not", there is no file "a.txt"
   TestAssert "a.txt is above", there is a file "../a.txt"
   put "new" into url "binfile:c.txt"
   create folder "made"
   rename file "c.txt" to "../c.txt"
   TestAssertIs "rename to a relative path", the result, empty
   TestAssertIs "it is above", url ("binfile:" & sFolder & "/c.txt"), "new"
   TestAssert "a folder made by its name", there is a folder (sFolder & "/sub/made")
   delete folder "made"
   TestAssert "and deleted by its name", there is no folder (sFolder & "/sub/made")
end TestRelativePathsFollowTheDefaultFolder

-- A slash after a file's name
on TestSlashAfterAFile
   __MakeTree
   switch the platform
      case "Win32"
         -- there is a file, it says, and yet it is not read
         TestAssert "is a file", there is a file "a.txt/"
         TestAssert "is no folder", there is no folder "a.txt/"
         TestAssertIs "cannot be read", __Get("file:a.txt/"), "(can't open file)"
         break
      case "MacOS"
      case "Linux"
         TestAssert "is no file", there is no file "a.txt/"
         TestAssert "is no folder", there is no folder "a.txt/"
         TestAssertIs "cannot be read", __Get("file:a.txt/"), "(can't open file)"
         break
      default
         TestSkip "a slash after a file's name", the platform
   end switch
end TestSlashAfterAFile

--------------------------------------------------------------------------------
-- The longFilePath and the shortFilePath

on TestLongFilePathOfPaths
   TestSkipIfNot "platform", "MacOS,Linux"
   __MakeTree
   TestAssertIs "of a whole path", the longFilePath of (sFolder & "/a.txt"), sFolder & "/a.txt"
   TestAssertIs "of a relative path", the longFilePath of "a.txt", sFolder & "/a.txt"
   TestAssertIs "of a path with ..", the longFilePath of "sub/../a.txt", sFolder & "/a.txt"
   TestAssertIs "of a file that is not there", the longFilePath of "nofile.txt", sFolder & "/nofile.txt"
   TestAssertIs "of a file in a folder that is not there", the longFilePath of "no/../sub/nofile.txt", sFolder & "/sub/nofile.txt"
   TestAssertIs "of ~", the longFilePath of "~", $HOME
   TestAssertIs "the shortFilePath is the same", the shortFilePath of "sub/../a.txt", sFolder & "/a.txt"
end TestLongFilePathOfPaths

on TestLongFilePathOnWindows
   local tShort, tPath
   TestSkipIfNot "platform", "Win32"
   __MakeTree
   TestAssertIs "of a whole path", the longFilePath of (sFolder & "/a.txt"), sFolder & "/a.txt"
   TestAssertIs "gives the case on the disk", the longFilePath of (sFolder & "/A.TXT"), sFolder & "/a.txt"
   TestAssertIs "of a relative path", the longFilePath of "a.txt", sFolder & "/a.txt"
   TestAssertIs "of a path with ..", the longFilePath of "sub/../a.txt", sFolder & "/a.txt"
   TestAssertIs "of a folder with a slash after it", the longFilePath of "sub/", sFolder & "/sub"
   put the longFilePath of "nofile.txt" into tPath
   TestAssertIs "of a file that is not there: the result", the result, "can't get"
   TestAssertIs "of a file that is not there", tPath, empty
   put the shortFilePath of "nofile.txt" into tPath
   TestAssertIs "the shortFilePath of a file that is not there: the result", the result, "can't get"
   TestAssertIs "the shortFilePath of a file that is not there", tPath, empty
   put the shortFilePath of sFolder into tShort
   TestDiagnostic "short:" && tShort
   TestAssert "the short path is the same folder", there is a file (tShort & "/a.txt")
   TestAssertIs "and long again", the longFilePath of tShort, sFolder
end TestLongFilePathOnWindows

--------------------------------------------------------------------------------
-- Home

on TestHomePaths
   local tHome, tName
   TestSkipIfNot "platform", "MacOS,Linux"
   __MakeTree
   put $HOME into tHome
   TestAssert "there is a folder ~", there is a folder "~"
   TestAssert "there is a folder ~/", there is a folder "~/"
   TestAssertIs "setting the defaultFolder to ~", __FolderAfter("~"), tHome
   TestAssertIs "setting the defaultFolder to ~/", __FolderAfter("~/"), tHome
   TestAssert "no user of that name", there is no folder "~oxtnosuchuser"
   -- a name that only begins with ~ and is in no path is a file's
   put "~" & uuid() into tName
   put "h" into url ("binfile:~/" & tName)
   TestAssertIs "written in ~", the result, empty
   TestAssertIs "read by the home folder's path", url ("binfile:" & tHome & slash & tName), "h"
   delete file ("~/" & tName)
   TestAssert "deleted in ~", there is no file (tHome & slash & tName)
end TestHomePaths

on TestTildeIsANameOnWindows
   TestSkipIfNot "platform", "Win32"
   __MakeTree
   TestAssert "~ is no folder", there is no folder "~"
   create folder "~"
   TestAssertIs "but it can be the name of one", the result, empty
   put "t" into url "binfile:~/t.txt"
   TestAssertIs "with a file in it", url ("binfile:" & sFolder & "/~/t.txt"), "t"
end TestTildeIsANameOnWindows

--------------------------------------------------------------------------------
-- Root, drives and backslashes

on TestRootPaths
   TestSkipIfNot "platform", "MacOS,Linux"
   __MakeTree
   TestAssert "there is a folder /", there is a folder "/"
   TestAssertIs "setting the defaultFolder to /", __FolderAfter("/"), "/"
   TestAssertIs "above the root is the root", __FolderAfter("/.."), "/"
   set the defaultFolder to "/"
   TestAssert "a relative path from the root", there is a folder (char 2 to -1 of sFolder)
   set the defaultFolder to sFolder
   TestAssert "a path that begins with two slashes", there is a file (slash & sFolder & "/a.txt")
   TestAssertIs "url file:// and a whole path", url ("file://" & sFolder & "/a.txt"), "a"
end TestRootPaths

on TestDrivePathsOnWindows
   local tDrive, tRest
   TestSkipIfNot "platform", "Win32"
   __MakeTree
   put char 1 to 2 of sFolder into tDrive
   put char 3 to -1 of sFolder into tRest
   TestAssert "the drive's root is a folder", there is a folder (tDrive & slash)
   TestAssertIs "setting the defaultFolder to the drive's root", __FolderAfter(tDrive & slash), tDrive & slash
   TestAssert "the drive's letter in lower case", there is a file (toLower(tDrive) & tRest & "/a.txt")
   TestAssert "a path from the root is on the current drive", there is a file (tRest & "/a.txt")
   TestAssertIs "setting the defaultFolder to a path from the root", __FolderAfter(tRest & "/sub"), sFolder & "/sub"
   TestAssertIs "url file: and a path from the root", url ("file:" & tRest & "/a.txt"), "a"
   TestAssert "a drive that is not there", there is no folder "1:/"
   TestAssertIs "url file: and a drive that is not there", __Get("file:1:/a.txt"), "(can't open file)"
end TestDrivePathsOnWindows

-- A backslash does as well as a slash, in a path that is not long
on TestBackslashesOnWindows
   local tPath
   TestSkipIfNot "platform", "Win32"
   __MakeTree
   put sFolder & "/sub/b.txt" into tPath
   replace "/" with "\" in tPath
   TestAssert "a whole path", there is a file tPath
   TestAssertIs "url file:", __Get("file:" & tPath), "b"
   TestAssertIs "its longFilePath has them still", the longFilePath of tPath, tPath
   TestAssert "a relative path", there is a file "sub\b.txt"
   TestAssertIs "setting the defaultFolder", __FolderAfter("sub\deeper"), sFolder & "/sub/deeper"
   TestAssertIs "files", files("sub\"), "b.txt"
end TestBackslashesOnWindows

--------------------------------------------------------------------------------
-- Long paths

-- Folders with names of 40 characters in one another in the test's folder,
-- until the path of the last is longer than pLength
private function __MakeLongFolder pLength, @rResult
   local tPath, tCount
   put sFolder into tPath
   repeat while the length of tPath <= pLength
      add 1 to tCount
      put "/folder-" & format("%032d", tCount) after tPath
      create folder tPath
      if the result is not empty then
         put the result && "at" && the length of tPath into rResult
         return empty
      end if
   end repeat
   put empty into rResult
   return tPath
end __MakeLongFolder

private command __TestInFolder pFolder
   local tFile, tLength
   put "of" && the length of pFolder && "characters" into tLength
   TestAssert "there is a folder" && tLength, there is a folder pFolder
   put pFolder & "/long.txt" into tFile
   put "long" into url ("binfile:" & tFile)
   TestAssertIs "a file written in a folder" && tLength, the result, empty
   TestAssert "the file is there, in a folder" && tLength, there is a file tFile
   TestAssertIs "the file read, in a folder" && tLength, url ("binfile:" & tFile), "long"
   TestAssertIs "files of a folder" && tLength, files(pFolder), "long.txt"
   TestAssertIs "size in the detailed files of a folder" && tLength, item 2 of files(pFolder, "detailed"), 4
   rename file tFile to (tFile & ".new")
   TestAssertIs "a file renamed in a folder" && tLength, the result, empty
   open file (tFile & ".new") for binary read
   TestAssertIs "a file opened in a folder" && tLength, the result, empty
   read from file (tFile & ".new") until EOF
   TestAssertIs "a file read in a folder" && tLength, it, "long"
   close file (tFile & ".new")
   create folder (pFolder & "/inside")
   TestAssertIs "folders of a folder" && tLength, folders(pFolder), ".." & return & "inside"
   delete folder (pFolder & "/inside")
   TestAssertIs "a folder deleted in a folder" && tLength, the result, empty
   delete file (tFile & ".new")
   TestAssertIs "a file deleted in a folder" && tLength, the result, empty
   TestAssertIs "nothing is left in the folder" && tLength, files(pFolder), empty
end __TestInFolder

on TestPathsPast260Characters
   local tFolder, tResult
   __MakeTree
   put __MakeLongFolder(400, tResult) into tFolder
   TestAssertIs "folders made", tResult, empty
   __TestInFolder tFolder
end TestPathsPast260Characters

-- 260 is a limit of Windows' own, with the zero at the end counted: 245 to
-- 263 characters, one after another, for a file and for a folder (which
-- Windows limits to 248, so that a file of an 8.3 name fits in it)
on TestPathsAround260Characters
   local tFolder, tResult, tPath, tLength, tFailed, tFailedFolders
   __MakeTree
   put __MakeLongFolder(190, tResult) into tFolder
   TestAssertIs "folders made", tResult, empty
   repeat with tLength = 245 to 263
      put tFolder & slash into tPath
      repeat until the length of tPath is tLength
         put "x" after tPath
      end repeat
      put tLength into url ("binfile:" & tPath)
      if url ("binfile:" & tPath) is not tLength or there is no file tPath then
         put "file" && tLength & comma after tFailed
      end if
      delete file tPath
      if there is a file tPath then
         put "delete file" && tLength & comma after tFailed
      end if
      create folder tPath
      if the result is not empty or there is no folder tPath then
         put tLength & comma after tFailedFolders
      end if
      delete folder tPath
      if there is a folder tPath then
         put "delete folder" && tLength & comma after tFailed
      end if
   end repeat
   TestAssertIs "lengths that failed", tFailed, empty
   if the platform is "Win32" then
      TestAssertBroken "folders of every length are made", tFailedFolders is empty, \
            "create folder fails for paths of 248 to 258 characters on Windows"
      TestAssertIs "lengths of folders that are not made", tFailedFolders, \
            "248,249,250,251,252,253,254,255,256,257,258,"
   else
      TestAssertIs "lengths of folders that are not made", tFailedFolders, empty
   end if
end TestPathsAround260Characters

-- (Linux's limit for a path is 4095 bytes, macOS's 1023, and an engine that
-- keeps a path in a buffer of its own must have room for that)
on TestPathsNearTheSystemsLimit
   local tFolder, tResult, tLimit
   TestSkipIfNot "platform", "MacOS,Linux"
   __MakeTree
   if the platform is "MacOS" then
      put 900 into tLimit
   else
      put 3900 into tLimit
   end if
   put __MakeLongFolder(tLimit, tResult) into tFolder
   TestAssertIs "folders made", tResult, empty
   __TestInFolder tFolder
   TestAssertIs "the defaultFolder in it", __FolderAfter(tFolder), tFolder
end TestPathsNearTheSystemsLimit

on TestPathsPastTheSystemsLimit
   local tPath
   TestSkipIfNot "platform", "MacOS,Linux"
   put sFolder into tPath
   repeat 60 times
      put "/" after tPath
      repeat 100 times
         put "y" after tPath
      end repeat
   end repeat
   TestAssert "is no file", there is no file tPath
   TestAssert "is no folder", there is no folder tPath
   create folder tPath
   TestAssertIs "create folder", the result, "can't create that directory"
   put "x" into url ("file:" & tPath)
   TestAssertIs "url file:", the result, "can't open file"
   TestAssertIs "files", files(tPath), empty
end TestPathsPastTheSystemsLimit

-- A relative path that is short itself and long with the defaultFolder
on TestRelativePathMadeLongByTheDefaultFolder
   local tFolder, tResult, tName
   __MakeTree
   put __MakeLongFolder(190, tResult) into tFolder
   TestAssertIs "folders made", tResult, empty
   put "n" & format("%0100d", 1) into tName
   set the defaultFolder to tFolder
   TestAssertIs "the defaultFolder", the defaultFolder, tFolder
   put "relative" into url ("binfile:" & tName)
   TestAssertIs "written", the result, empty
   TestAssert "there is a file", there is a file tName
   TestAssertIs "read by its whole path", url ("binfile:" & tFolder & slash & tName), "relative"
   TestAssertIs "listed", the files, tName
   delete file tName
   TestAssertIs "deleted", the files, empty
end TestRelativePathMadeLongByTheDefaultFolder

-- Windows does not take a long path as the current folder
on TestDefaultFolderPast260Characters
   local tFolder, tResult
   __MakeTree
   put __MakeLongFolder(300, tResult) into tFolder
   TestAssertIs "folders made", tResult, empty
   if the platform is "Win32" then
      TestAssertIs "the defaultFolder is not set", __FolderAfter(tFolder), "(can't open directory)"
   else
      TestAssertIs "the defaultFolder is set", __FolderAfter(tFolder), tFolder
   end if
end TestDefaultFolderPast260Characters

-- A long path with backslashes: Windows takes a long path only with
-- backslashes, and the engine makes slashes of a script's
on TestLongPathWithBackslashesOnWindows
   local tFolder, tResult, tPath
   TestSkipIfNot "platform", "Win32"
   __MakeTree
   put __MakeLongFolder(300, tResult) into tFolder
   TestAssertIs "folders made", tResult, empty
   put "long" into url ("binfile:" & tFolder & "/long.txt")
   put tFolder & "/long.txt" into tPath
   TestAssertIs "with slashes, it is read", __Get("binfile:" & tPath), "long"
   replace "/" with "\" in tPath
   TestAssert "with backslashes, there is no file", there is no file tPath
   TestAssertIs "with backslashes, it is not read", __Get("binfile:" & tPath), "(can't open file)"
end TestLongPathWithBackslashesOnWindows

on TestLongestName
   local tName, tPath
   TestSkipIfNot "desktop"
   repeat 255 times
      put "n" after tName
   end repeat
   put sFolder & slash & tName into tPath
   put "255" into url ("binfile:" & tPath)
   TestAssertIs "a name of 255 characters is written", the result, empty
   TestAssertIs "and listed", files(sFolder), tName
   TestAssertIs "and read", url ("binfile:" & tPath), "255"
   delete file tPath
   put "256" into url ("binfile:" & tPath & "n")
   TestAssertIs "a name of 256 characters is not written", the result, "can't open file"
   TestAssert "a name of 256 characters is no file", there is no file (tPath & "n")
end TestLongestName

--------------------------------------------------------------------------------
-- Network paths: this computer's own drive by its network name, C$, which
-- is there for an administrator

private function __NetworkFolder
   local tPath
   put "//localhost/" & char 1 of sFolder & "$" & char 3 to -1 of sFolder into tPath
   if there is a folder tPath then
      return tPath
   end if
   return empty
end __NetworkFolder

on TestNetworkPathsOnWindows
   local tPath
   TestSkipIfNot "platform", "Win32"
   __MakeTree
   put __NetworkFolder() into tPath
   if tPath is empty then
      TestSkip "network paths", "the drive has no network name here"
      exit TestNetworkPathsOnWindows
   end if
   TestAssertIs "files", files(tPath), "a.txt"
   TestAssertIs "folders", folders(tPath), ".." & return & "sub"
   TestAssertIs "url file:", url ("file:" & tPath & "/a.txt"), "a"
   put "n" into url ("binfile:" & tPath & "/new.txt")
   TestAssertIs "a file written", url ("binfile:" & sFolder & "/new.txt"), "n"
   delete file (tPath & "/new.txt")
   TestAssert "a file deleted", there is no file (sFolder & "/new.txt")
   TestAssertIs "the longFilePath", the longFilePath of (tPath & "/A.TXT"), tPath & "/a.txt"
   TestAssertIs "the defaultFolder", __FolderAfter(tPath), tPath
   set the defaultFolder to tPath
   TestAssert "a relative path in it", there is a file "sub/b.txt"
   TestAssert "a relative path with .. in it", there is a file "sub/../a.txt"
   TestAssertIs "the files in it", the files, "a.txt"
   -- the current folder has no drive then
   TestAssert "a path from the root", there is no folder "/Windows"
end TestNetworkPathsOnWindows

on TestLongNetworkPathsOnWindows
   local tPath, tFolder, tResult
   TestSkipIfNot "platform", "Win32"
   put __NetworkFolder() into tPath
   if tPath is empty then
      TestSkip "network paths", "the drive has no network name here"
      exit TestLongNetworkPathsOnWindows
   end if
   put __MakeLongFolder(400, tResult) into tFolder
   TestAssertIs "folders made", tResult, empty
   __TestInFolder tPath & char (the length of sFolder + 1) to -1 of tFolder
end TestLongNetworkPathsOnWindows

on TestNetworkPathThatIsNotThereOnWindows
   TestSkipIfNot "platform", "Win32"
   TestAssert "is no folder", there is no folder "//localhost/oxt-no-such-share"
   TestAssert "is no file", there is no file "//localhost/oxt-no-such-share/a.txt"
   TestAssertIs "url file:", __Get("file://localhost/oxt-no-such-share/a.txt"), "(can't open file)"
end TestNetworkPathThatIsNotThereOnWindows

--------------------------------------------------------------------------------
-- Device paths

on TestExtendedPathsOnWindows
   TestSkipIfNot "platform", "Win32"
   __MakeTree
   TestAssert "a file by its //?/ path", there is a file ("//?/" & sFolder & "/a.txt")
   TestAssertIs "read by its //?/ path", url ("file://?/" & sFolder & "/a.txt"), "a"
   TestAssertIs "files of a //?/ path", files("//?/" & sFolder), "a.txt"
   TestAssert "a file by its //./ path is not found", there is no file ("//./" & sFolder & "/a.txt")
   TestAssertIs "nor read", __Get("file://./" & sFolder & "/a.txt"), "(can't open file)"
end TestExtendedPathsOnWindows

on TestDevicesOnWindows
   TestSkipIfNot "platform", "Win32"
   __MakeTree
   repeat for each item tDevice in "NUL,NUL:"
      TestAssert tDevice && "is no folder", there is no folder tDevice
      open file tDevice for binary write
      TestAssertIs tDevice && "opens for write", the result, empty
      write "nothing" to file tDevice
      TestAssertIs tDevice && "takes what is written", the result, empty
      close file tDevice
      open file tDevice for binary read
      TestAssertIs tDevice && "opens for read", the result, empty
      read from file tDevice until EOF
      TestAssertIs tDevice && "is at its end", the result, "eof"
      TestAssertIs tDevice && "has nothing to read", it, empty
      close file tDevice
   end repeat
   open file "COM250:" for binary read
   TestAssertIs "a port that is not there", the result, "can't open that file"
   TestAssertIs "no file was made", files(sFolder), "a.txt"
end TestDevicesOnWindows

on TestNullDevice
   TestSkipIfNot "platform", "MacOS,Linux"
   if the platform is "MacOS" then
      TestAssert "/dev/null is a file", there is a file "/dev/null"
   else
      TestAssert "/dev/null is no file", there is no file "/dev/null"
   end if
   TestAssert "/dev/null is no folder", there is no folder "/dev/null"
   put "nothing" into url "binfile:/dev/null"
   TestAssertIs "url binfile: takes what is put in it", the result, empty
   TestAssertIs "url binfile: has nothing in it", __Get("binfile:/dev/null"), empty
   open file "/dev/null" for binary write
   TestAssertIs "opens for write", the result, empty
   write "nothing" to file "/dev/null"
   TestAssertIs "takes what is written", the result, empty
   close file "/dev/null"
   open file "/dev/null" for binary read
   read from file "/dev/null" until EOF
   TestAssertIs "is at its end", the result, "eof"
   TestAssertIs "has nothing to read", it, empty
   close file "/dev/null"
end TestNullDevice

on TestReadFromADevice
   TestSkipIfNot "platform", "MacOS,Linux"
   open file "/dev/zero" for binary read
   TestAssertIs "/dev/zero opens", the result, empty
   read from file "/dev/zero" for 5
   TestAssert "five bytes of zero", it is numToByte(0) & numToByte(0) & numToByte(0) & numToByte(0) & numToByte(0)
   close file "/dev/zero"
end TestReadFromADevice
