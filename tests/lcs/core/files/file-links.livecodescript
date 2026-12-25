script "CoreFilesFileLinks"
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

-- What scripts get for links to files and folders: symbolic links on macOS
-- and Linux, the Finder's aliases, and the shortcuts, junctions and
-- symbolic links of Windows. These tests write down what the engine does,
-- odd answers too, so that a change to its file code that would alter one
-- shows up here.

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

-- Runs a command in the test's folder
private function __Shell pCommand
   if the platform is "Win32" then
      local tNative
      put sFolder into tNative
      replace "/" with "\" in tNative
      set the hideConsoleWindows to true
      return shell("cd /d " & quote & tNative & quote & " && " & pCommand)
   end if
   return shell("cd '" & sFolder & "' && " & pCommand)
end __Shell

-- What a link points to, as ls gives it: empty when it is no link
private function __LinkText pName
   return line 1 of __Shell("readlink '" & pName & "'")
end __LinkText

-- Is there something of that name, a link that points nowhere too?
private function __IsThere pName
   return line 1 of __Shell("ls -d '" & pName & "' 2>/dev/null") is pName
end __IsThere

-- The aliasReference, or the result when it is not empty: "(why)"
private function __AliasReference pPath
   local tPath, tResult
   put the aliasReference of pPath into tPath
   put the result into tResult
   if tResult is not empty then return "(" & tResult & ")" & tPath
   return tPath
end __AliasReference

-- target.txt and folder/in.txt, with a symbolic link to each, a link to a
-- link, a link that points nowhere and one that points to itself
private command __MakeLinks
   TestSkipIfNot "platform", "MacOS,Linux"
   put "target" into url ("binfile:" & sFolder & "/target.txt")
   create folder (sFolder & "/folder")
   put "in" into url ("binfile:" & sFolder & "/folder/in.txt")
   get __Shell("ln -s target.txt filelink; ln -s folder folderlink; " & \
         "ln -s filelink linklink; ln -s nowhere.txt dangling; ln -s loop loop; " & \
         "ln -s ../target.txt folder/uplink")
end __MakeLinks

--------------------------------------------------------------------------------
-- Symbolic links on macOS and Linux

on TestLinkToAFile
   __MakeLinks
   TestAssert "there is a file", there is a file (sFolder & "/filelink")
   TestAssert "there is no folder", there is no folder (sFolder & "/filelink")
   TestAssertIs "read", __Get("binfile:" & sFolder & "/filelink"), "target"
   TestAssertIs "read through two links", __Get("binfile:" & sFolder & "/linklink"), "target"
   TestAssertIs "read through a link that goes up", __Get("binfile:" & sFolder & "/folder/uplink"), "target"
   put "new" into url ("binfile:" & sFolder & "/filelink")
   TestAssertIs "what is written goes to the file it points to", __Get("binfile:" & sFolder & "/target.txt"), "new"
   TestAssertIs "and the link stays a link", __LinkText("filelink"), "target.txt"
   open file (sFolder & "/filelink") for append
   write "er" to file (sFolder & "/filelink")
   close file (sFolder & "/filelink")
   TestAssertIs "so does what is appended", __Get("binfile:" & sFolder & "/target.txt"), "newer"
end TestLinkToAFile

on TestLinkToAFolder
   __MakeLinks
   TestAssert "there is a folder", there is a folder (sFolder & "/folderlink")
   TestAssert "there is no file", there is no file (sFolder & "/folderlink")
   TestAssert "its files", "in.txt" is among the lines of files(sFolder & "/folderlink")
   TestAssertIs "a file in it", __Get("binfile:" & sFolder & "/folderlink/in.txt"), "in"
   put "made" into url ("binfile:" & sFolder & "/folderlink/made.txt")
   TestAssertIs "a file made in it", __Get("binfile:" & sFolder & "/folder/made.txt"), "made"
   set the defaultFolder to sFolder & "/folderlink"
   TestAssertIs "the defaultFolder is the folder it points to", the defaultFolder, sFolder & "/folder"
   -- .. is worked out by the system, from the folder the link points to
   TestAssert "above it", there is a file (sFolder & "/folderlink/../target.txt")
end TestLinkToAFolder

on TestLinkThatPointsNowhere
   local tPath
   __MakeLinks
   put sFolder & "/dangling" into tPath
   TestAssert "is no file", there is no file tPath
   TestAssert "is no folder", there is no folder tPath
   TestAssertIs "cannot be read", __Get("binfile:" & tPath), "(can't open file)"
   delete file tPath
   TestAssertIs "cannot be deleted", the result, "can't delete that file"
   TestAssert "is still there", __IsThere("dangling")
end TestLinkThatPointsNowhere

on TestWriteToALinkThatPointsNowhere
   local tPath, tTarget
   __MakeLinks
   put sFolder & "/dangling" into tPath
   put sFolder & "/nowhere.txt" into tTarget
   -- (on macOS nothing was made, and url said nothing of it)
   put "made" into url ("binfile:" & tPath)
   TestAssertIs "url: the result", the result, empty
   TestAssertIs "url: the file it points to is made", __Get("binfile:" & tTarget), "made"
   delete file tTarget
   open file tPath for write
   TestAssertIs "open file: the result", the result, empty
   close file tPath
   TestAssertIs "open file: the file it points to is made", __Get("binfile:" & tTarget), empty
   TestAssertIs "the link is as it was", __LinkText("dangling"), "nowhere.txt"
end TestWriteToALinkThatPointsNowhere

on TestLinkThatPointsToItself
   local tPath
   __MakeLinks
   put sFolder & "/loop" into tPath
   TestAssert "is no file", there is no file tPath
   TestAssert "is no folder", there is no folder tPath
   TestAssertIs "cannot be read", __Get("binfile:" & tPath), "(can't open file)"
   TestAssertIs "has no files", files(tPath), empty
   delete file tPath
   TestAssertIs "cannot be deleted", the result, "can't delete that file"
end TestLinkThatPointsToItself

on TestLinksInLists
   local tFiles, tFolders, tDetails
   __MakeLinks
   get __Shell("rm dangling loop")
   put files(sFolder) into tFiles
   sort lines of tFiles
   put folders(sFolder) into tFolders
   sort lines of tFolders
   put files(sFolder, "detailed") into tDetails
   filter tDetails with "filelink,*"
   if the platform is "MacOS" then
      -- every link is a file, one to a folder too, and has its own size
      TestAssertIs "files", tFiles, "filelink" & return & "folderlink" & return & "linklink" & return & "target.txt"
      TestAssertIs "folders", tFolders, ".." & return & "folder"
      TestAssertIs "a link's size", item 2 of tDetails, the number of chars of "target.txt"
      TestAssertIs "a link's creator and type", item 11 of tDetails, "rhapslnk"
   else
      TestAssertIs "files", tFiles, "filelink" & return & "linklink" & return & "target.txt"
      TestAssertIs "folders", tFolders, ".." & return & "folder" & return & "folderlink"
      TestAssertIs "a link's size is that of the file", item 2 of tDetails, the number of chars of "target"
   end if
end TestLinksInLists

on TestLinksThatPointNowhereInLists
   local tFiles, tFolders
   __MakeLinks
   get __Shell("rm loop")
   put files(sFolder) into tFiles
   put folders(sFolder) into tFolders
   -- (on Linux it was what the one before it in the folder is)
   TestAssert "is in the files", "dangling" is among the lines of tFiles
   TestAssert "is not in the folders", "dangling" is not among the lines of tFolders
   get files(sFolder, "detailed")
   filter it with "dangling,*"
   TestAssertIs "has its own size", item 2 of it, the number of chars of "nowhere.txt"
end TestLinksThatPointNowhereInLists

-- The same without a shell, so that Android runs it too: the file that an
-- alias points to is deleted
on TestAliasToADeletedFileInLists
   local tTarget, tFolders
   TestSkipIfNot "platform", "Linux,Android"
   create folder (sFolder & "/folder")
   put sFolder & "/target.txt" into tTarget
   put "target" into url ("binfile:" & tTarget)
   create alias (sFolder & "/alias") to file tTarget
   TestAssertIs "create alias", the result, empty
   delete file tTarget
   put folders(sFolder) into tFolders
   sort lines of tFolders
   TestAssertIs "is in the files", files(sFolder), "alias"
   TestAssertIs "is not in the folders", tFolders, ".." & return & "folder"
   TestAssertIs "has its own size", item 2 of files(sFolder, "detailed"), \
         the number of bytes of textEncode(tTarget, "UTF-8")
end TestAliasToADeletedFileInLists

-- "delete file" takes a link's path to be the path it points to: the file
-- is deleted, and the link stays and points nowhere
on TestDeleteALinkToAFile
   __MakeLinks
   delete file (sFolder & "/filelink")
   TestAssertIs "the result", the result, empty
   TestAssert "the file it points to is gone", not __IsThere("target.txt")
   TestAssert "the link is still there", __IsThere("filelink")
end TestDeleteALinkToAFile

on TestDeleteALinkToAFolder
   __MakeLinks
   delete folder (sFolder & "/folderlink")
   TestAssertIs "a folder that is not empty: the result", the result, "can't delete that file"
   delete file (sFolder & "/folder/in.txt")
   get __Shell("rm folder/uplink")
   delete folder (sFolder & "/folderlink")
   TestAssertIs "an empty folder: the result", the result, empty
   TestAssert "the folder it points to is gone", not __IsThere("folder")
   TestAssert "the link is still there", __IsThere("folderlink")
end TestDeleteALinkToAFolder

on TestRenameALink
   __MakeLinks
   rename file (sFolder & "/filelink") to (sFolder & "/moved.txt")
   TestAssertIs "the result", the result, empty
   TestAssert "the file it points to has the new name", __IsThere("moved.txt") and __LinkText("moved.txt") is empty
   TestAssert "and no longer the old one", not __IsThere("target.txt")
   TestAssertIs "the link is as it was", __LinkText("filelink"), "target.txt"
end TestRenameALink

on TestRenameOntoALink
   __MakeLinks
   put "other" into url ("binfile:" & sFolder & "/other.txt")
   rename file (sFolder & "/other.txt") to (sFolder & "/filelink")
   TestAssertIs "the result", the result, empty
   TestAssertIs "the file it points to is replaced", __Get("binfile:" & sFolder & "/target.txt"), "other"
   TestAssertIs "the link is as it was", __LinkText("filelink"), "target.txt"
end TestRenameOntoALink

on TestLongFilePathOfALink
   __MakeLinks
   TestAssertIs "of a link to a file", the longFilePath of (sFolder & "/filelink"), sFolder & "/target.txt"
   TestAssertIs "of a path through a link to a folder", the longFilePath of (sFolder & "/folderlink/in.txt"), sFolder & "/folderlink/in.txt"
end TestLongFilePathOfALink

--------------------------------------------------------------------------------
-- create alias, and the aliasReference

on TestCreateAliasOnLinux
   TestSkipIfNot "platform", "Linux"
   __MakeLinks
   create alias (sFolder & "/newlink") to file (sFolder & "/target.txt")
   TestAssertIs "to a file: the result", the result, empty
   TestAssertIs "to a file: a symbolic link to the whole path", __LinkText("newlink"), sFolder & "/target.txt"
   create alias (sFolder & "/newfolderlink") to folder (sFolder & "/folder")
   TestAssertIs "to a folder: the result", the result, empty
   TestAssertIs "to a folder: a symbolic link to the whole path", __LinkText("newfolderlink"), sFolder & "/folder"
   create alias (sFolder & "/newlink") to file (sFolder & "/target.txt")
   TestAssertIs "where there is one", the result, "can't create that alias"
   create alias (sFolder & "/target.txt") to folder (sFolder & "/folder")
   TestAssertIs "where there is a file", the result, "can't create that alias"
   TestAssertIs "the file is as it was", __Get("binfile:" & sFolder & "/target.txt"), "target"
   create alias (sFolder & "/tonothing") to file (sFolder & "/nofile.txt")
   TestAssertIs "to a file that is not there: the result", the result, empty
   TestAssertIs "to a file that is not there", __LinkText("tonothing"), sFolder & "/nofile.txt"
   create alias (sFolder & "/tolink") to file (sFolder & "/filelink")
   TestAssertIs "to a link: points to the file", __LinkText("tolink"), sFolder & "/target.txt"
   set the defaultFolder to sFolder
   create alias "relative" to file "target.txt"
   TestAssertIs "relative paths: the result", the result, empty
   TestAssertIs "relative paths: the link has the whole path", __LinkText("relative"), sFolder & "/target.txt"
   create alias (sFolder & "/nofolder/link") to file (sFolder & "/target.txt")
   TestAssertIs "in a folder that is not there", the result, "can't create that alias"
end TestCreateAliasOnLinux

on TestAliasReferenceOnLinux
   local tPath
   TestSkipIfNot "platform", "Linux"
   __MakeLinks
   TestAssertIs "of a link", the aliasReference of (sFolder & "/filelink"), sFolder & "/target.txt"
   TestAssertIs "of a link to a link", the aliasReference of (sFolder & "/linklink"), sFolder & "/target.txt"
   TestAssertIs "of a link to a folder", the aliasReference of (sFolder & "/folderlink"), sFolder & "/folder"
   TestAssertIs "of a file that is no link", the aliasReference of (sFolder & "/target.txt"), sFolder & "/target.txt"
   put the aliasReference of (sFolder & "/dangling") into tPath
   TestAssertIs "of a link that points nowhere", tPath, sFolder & "/dangling"
   put the aliasReference of (sFolder & "/nofile") into tPath
   TestAssertIs "of a file that is not there", tPath, sFolder & "/nofile"
end TestAliasReferenceOnLinux

-- The Finder's aliases, which are files of their own that macOS itself does
-- not follow
on TestCreateAliasOnMac
   local tAlias, tDetails
   TestSkipIfNot "platform", "MacOS"
   __MakeLinks
   put sFolder & "/alias" into tAlias
   create alias tAlias to file (sFolder & "/target.txt")
   TestAssertIs "to a file: the result", the result, empty
   TestAssert "is a file", there is a file tAlias
   TestAssert "is no symbolic link", __LinkText("alias") is empty
   TestAssertIs "the aliasReference", the aliasReference of tAlias, sFolder & "/target.txt"
   TestAssertIs "is in the files", "alias" is among the lines of files(sFolder), true
   TestAssert "is not the file it points to", __Get("binfile:" & tAlias) is not "target"
   -- (it had no bytes in its data fork, and what it is in its resources)
   TestAssertIs "is a bookmark, as the Finder's", byte 1 to 4 of url ("binfile:" & tAlias), "book"
   TestAssertIs "and has no resource fork", __Get("resfile:" & tAlias), "(can't open resource fork)"
   -- (with a type it would not have the icon of what it is for)
   put files(sFolder, "detailed") into tDetails
   filter tDetails with "alias,*"
   TestAssertIs "has no creator and type", item 11 of tDetails, empty
   create alias (sFolder & "/folderalias") to folder (sFolder & "/folder")
   TestAssertIs "to a folder: the result", the result, empty
   TestAssert "to a folder: is a file", there is a file (sFolder & "/folderalias")
   TestAssert "to a folder: is no folder", there is no folder (sFolder & "/folderalias")
   TestAssertIs "to a folder: the aliasReference", the aliasReference of (sFolder & "/folderalias"), sFolder & "/folder"
   create alias tAlias to file (sFolder & "/target.txt")
   TestAssertIs "where there is one", the result, "can't create that alias"
   create alias (sFolder & "/tonothing") to file (sFolder & "/nofile.txt")
   TestAssertIs "to a file that is not there", the result, "can't create that alias"
   create alias (sFolder & "/nofolder/alias") to file (sFolder & "/target.txt")
   TestAssertIs "in a folder that is not there", the result, "can't create that alias"
   delete file tAlias
   TestAssertIs "deleted: the result", the result, empty
   TestAssert "deleted: the alias is gone", not __IsThere("alias")
   TestAssert "deleted: the file is not", __IsThere("target.txt")
end TestCreateAliasOnMac

-- (An alias lost its file when that got another name or folder)
on TestAliasToAMovedFileOnMac
   local tAlias
   TestSkipIfNot "platform", "MacOS"
   __MakeLinks
   put sFolder & "/alias" into tAlias
   create alias tAlias to file (sFolder & "/target.txt")
   rename file (sFolder & "/target.txt") to (sFolder & "/renamed.txt")
   TestAssertIs "renamed", __AliasReference(tAlias), sFolder & "/renamed.txt"
   rename file (sFolder & "/renamed.txt") to (sFolder & "/folder/moved.txt")
   TestAssertIs "moved", __AliasReference(tAlias), sFolder & "/folder/moved.txt"
   delete file (sFolder & "/folder/moved.txt")
   TestAssertIs "deleted", __AliasReference(tAlias), "(can't get alias)"
end TestAliasToAMovedFileOnMac

on TestAliasReferenceOnMac
   TestSkipIfNot "platform", "MacOS"
   __MakeLinks
   TestAssertIs "of a symbolic link", __AliasReference(sFolder & "/filelink"), "(can't get alias)"
   TestAssertIs "of a symbolic link to a folder", __AliasReference(sFolder & "/folderlink"), "(can't get alias)"
   TestAssertIs "of a file that is no alias", __AliasReference(sFolder & "/target.txt"), "(can't get alias)"
   TestAssertIs "of a file that is not there", __AliasReference(sFolder & "/nofile"), "(file not found)"
end TestAliasReferenceOnMac

--------------------------------------------------------------------------------
-- Windows

on TestCreateAliasOnWindows
   local tLink, tPath
   TestSkipIfNot "platform", "Win32"
   put "target" into url ("binfile:" & sFolder & "/target.txt")
   create folder (sFolder & "/folder")
   put sFolder & "/link.lnk" into tLink
   create alias tLink to file (sFolder & "/target.txt")
   TestAssertIs "to a file: the result", the result, empty
   TestAssert "is a file", there is a file tLink
   TestAssertIs "is in the files", files(sFolder), "link.lnk" & return & "target.txt"
   TestAssert "is a shortcut, not the file it points to", byteToNum(byte 1 of url ("binfile:" & tLink)) is 76
   -- (the path in a shortcut may come back with short names)
   TestAssertIs "the aliasReference", the longFilePath of the aliasReference of tLink, sFolder & "/target.txt"
   create alias (sFolder & "/folder.lnk") to folder (sFolder & "/folder")
   TestAssertIs "to a folder: the result", the result, empty
   TestAssertIs "to a folder: the aliasReference", the longFilePath of the aliasReference of (sFolder & "/folder.lnk"), sFolder & "/folder"
   create alias tLink to folder (sFolder & "/folder")
   TestAssertIs "where there is one: the result", the result, empty
   TestAssertIs "where there is one: it is replaced", the longFilePath of the aliasReference of tLink, sFolder & "/folder"
   create alias (sFolder & "/nofolder/link.lnk") to file (sFolder & "/target.txt")
   TestAssertIs "in a folder that is not there", the result, "can't create that alias"
   delete file tLink
   TestAssert "deleted: the shortcut is gone", there is no file tLink
   TestAssert "deleted: the folder it points to is not", there is a folder (sFolder & "/folder")
   put the aliasReference of (sFolder & "/target.txt") into tPath
   TestAssertIs "of a file that is no shortcut: the result", the result, "can't get"
   TestAssertIs "of a file that is no shortcut", tPath, empty
   put the aliasReference of (sFolder & "/nofile.lnk") into tPath
   TestAssertIs "of a file that is not there: the result", the result, "can't get"
   TestAssertIs "of a file that is not there", tPath, empty
end TestCreateAliasOnWindows

on TestCreateAliasToNothingOnWindows
   local tPath
   TestSkipIfNot "platform", "Win32"
   create alias (sFolder & "/tonothing.lnk") to file (sFolder & "/nofile.txt")
   TestAssertIs "the result", the result, empty
   TestAssert "the shortcut is made", there is a file (sFolder & "/tonothing.lnk")
   create alias (sFolder & "/nameonly") to file (sFolder & "/nofile.txt")
   TestAssertIs "a name with no .lnk: the result", the result, empty
   TestAssertIs "a name with no .lnk", files(sFolder), "nameonly" & return & "tonothing.lnk"
end TestCreateAliasToNothingOnWindows

-- A junction is a folder that is another folder; anyone can make one
on TestJunctionOnWindows
   TestSkipIfNot "platform", "Win32"
   create folder (sFolder & "/folder")
   put "in" into url ("binfile:" & sFolder & "/folder/in.txt")
   get __Shell("mklink /J junction folder")
   TestAssert "is a folder", there is a folder (sFolder & "/junction")
   TestAssertIs "is in the folders", folders(sFolder), ".." & return & "folder" & return & "junction"
   TestAssertIs "its files", files(sFolder & "/junction"), "in.txt"
   TestAssertIs "a file in it", __Get("binfile:" & sFolder & "/junction/in.txt"), "in"
   TestAssertIs "the longFilePath is its own", the longFilePath of (sFolder & "/junction/in.txt"), sFolder & "/junction/in.txt"
   set the defaultFolder to sFolder & "/junction"
   TestAssertIs "the defaultFolder is its own", the defaultFolder, sFolder & "/junction"
   set the defaultFolder to sFolder
   rename folder (sFolder & "/junction") to (sFolder & "/renamed")
   TestAssertIs "renamed: the junction", folders(sFolder), ".." & return & "folder" & return & "renamed"
   -- the junction is deleted, and not the folder, though it is not empty
   delete folder (sFolder & "/renamed")
   TestAssertIs "deleted: the result", the result, empty
   TestAssertIs "deleted: the junction", folders(sFolder), ".." & return & "folder"
   TestAssertIs "what it was is still there", __Get("binfile:" & sFolder & "/folder/in.txt"), "in"
end TestJunctionOnWindows

-- Symbolic links need an administrator, or Windows' developer mode
on TestSymbolicLinksOnWindows
   local tDetails
   TestSkipIfNot "platform", "Win32"
   put "target" into url ("binfile:" & sFolder & "/target.txt")
   create folder (sFolder & "/folder")
   get __Shell("mklink filelink target.txt & mklink /D folderlink folder & mklink dangling nowhere.txt")
   if there is no file (sFolder & "/filelink") then
      TestSkip "symbolic links", "this user cannot make them"
      exit TestSymbolicLinksOnWindows
   end if
   TestAssertIs "a link to a file is read", __Get("binfile:" & sFolder & "/filelink"), "target"
   TestAssert "a link to a folder is a folder", there is a folder (sFolder & "/folderlink")
   TestAssertIs "the files", files(sFolder), "dangling" & return & "filelink" & return & "target.txt"
   TestAssertIs "the folders", folders(sFolder), ".." & return & "folder" & return & "folderlink"
   put files(sFolder, "detailed") into tDetails
   TestAssertIs "a link's size is its own", item 2 of line 2 of tDetails, 0
   TestAssert "a link that points nowhere is a file", there is a file (sFolder & "/dangling")
   TestAssertIs "a link that points nowhere is not read", __Get("binfile:" & sFolder & "/dangling"), "(can't open file)"
   -- here a link is deleted itself, and not what it points to
   delete file (sFolder & "/filelink")
   TestAssertIs "deleted: the result", the result, empty
   TestAssertIs "deleted: the link, not the file", files(sFolder), "dangling" & return & "target.txt"
   delete folder (sFolder & "/folderlink")
   TestAssertIs "deleted: the link, not the folder", folders(sFolder), ".." & return & "folder"
   delete file (sFolder & "/dangling")
   TestAssertIs "deleted: a link that points nowhere", files(sFolder), "target.txt"
end TestSymbolicLinksOnWindows

--------------------------------------------------------------------------------
-- A file with two names (a hard link) is one file

on TestHardLink
   TestSkipIfNot "desktop"
   put "one" into url ("binfile:" & sFolder & "/one.txt")
   if the platform is "Win32" then
      get __Shell("mklink /H two.txt one.txt")
   else
      get __Shell("ln one.txt two.txt")
   end if
   put "changed" into url ("binfile:" & sFolder & "/two.txt")
   TestAssertIs "writing one name writes the other", __Get("binfile:" & sFolder & "/one.txt"), "changed"
   delete file (sFolder & "/one.txt")
   TestAssertIs "deleting one name leaves the other", files(sFolder), "two.txt"
   TestAssertIs "with what is in it", __Get("binfile:" & sFolder & "/two.txt"), "changed"
end TestHardLink
