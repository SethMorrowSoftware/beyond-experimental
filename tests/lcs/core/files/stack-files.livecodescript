script "CoreFilesStackFiles"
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

-- What saving a stack does to its file: the "~" copy, the permissions,
-- links, and what is said when it cannot be saved. These tests write down
-- what the engine does, odd answers too, so that a change to its file code
-- that would alter one shows up here. (The formats are in save and
-- stack-formats, and what a script-only save that fails leaves in
-- save-script-only.)

local sFolder

on TestSetup
   TestSkipIfNot "write"
   put TestMakeFolder() into sFolder
end TestSetup

on TestTeardown
   TestRemoveFolder sFolder
end TestTeardown

constant kStack = "CoreFilesStackFilesStack"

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

private function __IsRoot
   return word 1 of __Shell("touch root; chmod 000 root; cat root 2>/dev/null && echo yes; rm -f root") is "yes"
end __IsRoot

private command __MakeStack pScriptOnly
   create invisible stack kStack
   if pScriptOnly then
      set the scriptOnly of stack kStack to true
      set the script of stack kStack to "on test" & return & "end test"
   end if
end __MakeStack

private function __Save pPath
   if pPath is empty then
      save stack kStack
   else
      save stack kStack as pPath
   end if
   return the result
end __Save

private function __IsStackFile pPath
   return byte 1 to 4 of url ("binfile:" & pPath) is "REVO"
end __IsStackFile

private function __Mode pName
   local tList
   put files(sFolder, "detailed") into tList
   filter tList with (pName & ",*")
   return item 10 of tList
end __Mode

--------------------------------------------------------------------------------

on TestSaveAsAndSaveAgain
   __MakeStack false
   TestAssertIs "save as: the result", __Save(sFolder & "/one.livecode"), empty
   TestAssertIs "one file is made", files(sFolder), "one.livecode"
   TestAssert "it is a stack", __IsStackFile(sFolder & "/one.livecode")
   TestAssertIs "the filename", the filename of stack kStack, sFolder & "/one.livecode"
   set the cSaved of stack kStack to "again"
   TestAssertIs "save: the result", __Save(), empty
   TestAssertIs "no ~ file is left", files(sFolder), "one.livecode"
   delete stack kStack
   TestAssertIs "what was saved", the cSaved of stack (sFolder & "/one.livecode"), "again"
end TestSaveAsAndSaveAgain

on TestSaveOverAFileThatIsNoStack
   __MakeStack false
   put "text" into url ("binfile:" & sFolder & "/one.livecode")
   put "older" into url ("binfile:" & sFolder & "/one.livecode~")
   TestAssertIs "the result", __Save(sFolder & "/one.livecode"), empty
   TestAssert "it is a stack now", __IsStackFile(sFolder & "/one.livecode")
   TestAssertIs "a ~ file that was there is gone", files(sFolder), "one.livecode"
end TestSaveOverAFileThatIsNoStack

on TestSaveWithARelativePath
   __MakeStack false
   set the defaultFolder to sFolder
   TestAssertIs "the result", __Save("relative.livecode"), empty
   TestAssertIs "is in the defaultFolder", files(sFolder), "relative.livecode"
   TestAssertIs "the filename is the relative path", the filename of stack kStack, "relative.livecode"
end TestSaveWithARelativePath

on TestSaveInALongPath
   local tPath
   put sFolder into tPath
   repeat 6 times
      put "/" & format("%050d", 1) after tPath
      create folder tPath
   end repeat
   put "/stack.livecode" after tPath
   __MakeStack false
   TestAssertIs "save as: the result", __Save(tPath), empty
   TestAssert "is there", __IsStackFile(tPath)
   TestAssertIs "save: the result", __Save(), empty
   delete stack kStack
   TestAssert "opens", there is a stack tPath
end TestSaveInALongPath

on TestSaveWithAnAccentAndAnEmoji
   local tPath
   put sFolder & "/caf" & numToCodepoint(0xE9) & numToCodepoint(0x1F600) & ".livecode" into tPath
   __MakeStack false
   TestAssertIs "save as: the result", __Save(tPath), empty
   TestAssertIs "save: the result", __Save(), empty
   TestAssertIs "is there", sFolder & slash & files(sFolder), tPath
   delete stack kStack
   TestAssert "opens", there is a stack tPath
end TestSaveWithAnAccentAndAnEmoji

--------------------------------------------------------------------------------
-- When it cannot be saved

on TestSaveWhereThereIsNoFolder
   __MakeStack false
   TestAssertIs "a stack", __Save(sFolder & "/nofolder/one.livecode"), "can't open stack file"
end TestSaveWhereThereIsNoFolder

on TestSaveScriptOnlyWhereThereIsNoFolder
   __MakeStack true
   TestAssertIs "a script-only stack", __Save(sFolder & "/nofolder/one.livecodescript"), "can't open stack script file"
end TestSaveScriptOnlyWhereThereIsNoFolder

on TestSaveOverAReadOnlyFile
   local tPath
   TestSkipIfNot "desktop"
   if the platform is not "Win32" and __IsRoot() then
      TestSkip "a read-only file", "nothing is read-only for root"
      exit TestSaveOverAReadOnlyFile
   end if
   put sFolder & "/one.livecode" into tPath
   __MakeStack false
   TestAssertIs "saved once", __Save(tPath), empty
   if the platform is "Win32" then
      get __Shell("attrib +r one.livecode")
   else
      get __Shell("chmod 444 one.livecode")
   end if
   set the cSaved of stack kStack to "again"
   if the platform is "MacOS" then
      -- (macOS's engine does not look at the permissions: the folder lets
      -- the file be replaced, and it is)
      TestAssertIs "is saved", __Save(), empty
   else
      TestAssertIs "is refused", __Save(), "can't open stack file, no permission"
   end if
   TestAssertIs "no ~ file is left", files(sFolder), "one.livecode"
   TestAssert "it is a stack", __IsStackFile(tPath)
end TestSaveOverAReadOnlyFile

on TestSaveInAReadOnlyFolder
   TestSkipIfNot "platform", "MacOS,Linux"
   if __IsRoot() then
      TestSkip "a read-only folder", "nothing is read-only for root"
      exit TestSaveInAReadOnlyFolder
   end if
   __MakeStack false
   TestAssertIs "saved once", __Save(sFolder & "/one.livecode"), empty
   get __Shell("chmod 555 .")
   TestAssertIs "save", __Save(), "can't open stack backup file"
   TestAssertIs "save as", __Save(sFolder & "/two.livecode"), "can't open stack file"
   TestAssertIs "what was there is", files(sFolder), "one.livecode"
   TestAssert "and is a stack", __IsStackFile(sFolder & "/one.livecode")
end TestSaveInAReadOnlyFolder

-- Saves that fail part way, in an engine of its own that may write no file
-- longer than a few kilobytes, as on a full disk (_save-stack-limited)
private function __SaveLimited pPath
   local tChild, tEngine, tOptions
   put the effective filename of me into tChild
   set the itemDelimiter to slash
   put "_save-stack-limited.livecodescript" into item -1 of tChild
   set the itemDelimiter to ":"
   -- (the address is <host>:<engine path>)
   put item 2 to -1 of the address into tEngine
   if the environment contains "command line" then put "-ui" into tOptions
   -- (16 blocks are 8 or 16 KB, as the shell counts them)
   return __Shell(format("ulimit -f 16; trap '' XFSZ; OXT_SAVE_TEST_FILE='%s' exec \"%s\" %s \"%s\"", \
         pPath, tEngine, tOptions, tChild))
end __SaveLimited

private command __CheckLimited pOutput
   local tLine, tSaved, tFailed, tWrong
   put 0 into tSaved
   put 0 into tFailed
   repeat for each line tLine in pOutput
      if tLine is "saved, opens" then
         add 1 to tSaved
      else if tLine is "Error writing stack (disk full?), as it was" then
         add 1 to tFailed
      else
         put tLine & return after tWrong
      end if
   end repeat
   TestAssertIs "each save works or says it did not, and leaves the file", tWrong, empty
   TestAssert "some are saved", tSaved > 0
   TestAssert "some are not", tFailed > 0
end __CheckLimited

on TestSaveThatFailsPartWay
   TestSkipIfNot "platform", "MacOS,Linux"
   TestSkipIf "standalone"
   __CheckLimited __SaveLimited(sFolder & "/one.livecode")
   TestAssertIs "no ~ file is left", files(sFolder), "one.livecode"
end TestSaveThatFailsPartWay

on TestSaveThroughALinkThatFailsPartWay
   TestSkipIfNot "platform", "MacOS,Linux"
   TestSkipIf "standalone"
   put "text" into url ("binfile:" & sFolder & "/target")
   get __Shell("ln -s target link.livecode")
   __CheckLimited __SaveLimited(sFolder & "/link.livecode")
   TestAssertIs "the link is still a link", line 1 of __Shell("readlink link.livecode"), "target"
   TestAssertIs "no ~ file is left", word 1 to -1 of __Shell("ls"), "link.livecode" & return & "target"
end TestSaveThroughALinkThatFailsPartWay

-- The ~ file of a file that is not there may be all that is left of a stack
on TestSaveThatFailsKeepsALoneCopy
   TestSkipIfNot "platform", "MacOS,Linux"
   if __IsRoot() then
      TestSkip "a read-only folder", "nothing is read-only for root"
      exit TestSaveThatFailsKeepsALoneCopy
   end if
   -- (a file in a folder of its own, which a link names; the folder is
   -- read-only, that of the link is not)
   __MakeStack false
   create folder sFolder & "/folder"
   get __Shell("chmod 555 folder && ln -s folder/target link.livecode")
   put "all that is left" into url ("binfile:" & sFolder & "/link.livecode~")
   TestAssertIs "the result", __Save(sFolder & "/link.livecode"), "can't open stack file"
   TestAssertIs "the ~ file is kept", url ("binfile:" & sFolder & "/link.livecode~"), "all that is left"
end TestSaveThatFailsKeepsALoneCopy

on TestSaveThatFailsKeepsALoneCopyOnWindows
   local tResult
   TestSkipIfNot "platform", "Win32"
   __MakeStack false
   put "all that is left" into url ("binfile:" & sFolder & "/one.livecode~")
   -- (nobody can make a file in the folder, but the one there can be deleted)
   TestDiagnostic __Shell("icacls . /deny *S-1-1-0:(WD)")
   put __Save(sFolder & "/one.livecode") into tResult
   TestDiagnostic __Shell("icacls . /remove:d *S-1-1-0")
   TestAssertIs "the result", tResult, "can't open stack file"
   TestAssertIs "the ~ file is kept", url ("binfile:" & sFolder & "/one.livecode~"), "all that is left"
end TestSaveThatFailsKeepsALoneCopyOnWindows

--------------------------------------------------------------------------------
-- Permissions and links

-- Each save makes a new file. On Linux it is one that can be run, whatever
-- the old one's permissions were; on macOS they are what any new file's are
on TestPermissionsOfASavedStack
   local tMode, tPrivateMode
   TestSkipIfNot "platform", "MacOS,Linux"
   if the platform is "MacOS" then
      put 644 into tMode
      put 600 into tPrivateMode
   else
      put 755 into tMode
      put 700 into tPrivateMode
   end if
   set the umask to 18
   __MakeStack false
   TestAssertIs "saved", __Save(sFolder & "/one.livecode"), empty
   TestAssertIs "new, umask 022", __Mode("one.livecode"), tMode
   get __Shell("chmod 600 one.livecode")
   TestAssertIs "saved again", __Save(), empty
   TestAssertIs "mode 600, saved again", __Mode("one.livecode"), tMode
   set the umask to 63
   TestAssertIs "saved a third time", __Save(), empty
   TestAssertIs "umask 077, saved again", __Mode("one.livecode"), tPrivateMode
end TestPermissionsOfASavedStack

on TestPermissionsOfASavedScriptOnlyStack
   TestSkipIfNot "platform", "MacOS,Linux"
   set the umask to 18
   __MakeStack true
   TestAssertIs "saved", __Save(sFolder & "/one.livecodescript"), empty
   TestAssertIs "new, umask 022", __Mode("one.livecodescript"), 644
   get __Shell("chmod 600 one.livecodescript")
   TestAssertIs "saved again", __Save(), empty
   TestAssertIs "mode 600, saved again", __Mode("one.livecodescript"), 600
end TestPermissionsOfASavedScriptOnlyStack

-- The stack goes into the file the link points to. On macOS it could not be
-- saved, and the file moved aside for it was deleted by the next save
on TestSaveThroughALink
   TestSkipIfNot "platform", "MacOS,Linux"
   __MakeStack false
   put "text" into url ("binfile:" & sFolder & "/target")
   get __Shell("ln -s target link.livecode")
   TestAssertIs "the result", __Save(sFolder & "/link.livecode"), empty
   TestAssertIs "again", __Save(), empty
   TestAssertIs "the link is still a link", line 1 of __Shell("readlink link.livecode"), "target"
   TestAssert "what it points to is the stack", __IsStackFile(sFolder & "/target")
   TestAssertIs "no ~ file is left", word 1 to -1 of __Shell("ls"), "link.livecode" & return & "target"
   TestAssertIs "the filename is the link's", the filename of stack kStack, sFolder & "/link.livecode"
   delete stack kStack
   TestAssert "opens through the link", there is a stack (sFolder & "/link.livecode")
end TestSaveThroughALink

on TestSaveThroughALinkToALink
   TestSkipIfNot "platform", "MacOS,Linux"
   __MakeStack false
   create folder sFolder & "/folder"
   put "text" into url ("binfile:" & sFolder & "/folder/target")
   get __Shell("ln -s folder/target one && ln -s one two.livecode")
   TestAssertIs "the result", __Save(sFolder & "/two.livecode"), empty
   TestAssertIs "the links are still links", __Shell("readlink two.livecode one"), "one" & return & "folder/target" & return
   TestAssert "what they point to is the stack", __IsStackFile(sFolder & "/folder/target")
   TestAssertIs "no ~ file is left", files(sFolder & "/folder"), "target"
end TestSaveThroughALinkToALink

-- Makes a folder on another disk, and returns its path, or empty when there can
-- be none. Linux has a second disk in memory; on macOS it is a disk image, with
-- HFS+, the format of Macs before APFS.
private function __MakeFolderOnAnotherDisk
   local tOther
   if the platform is "MacOS" then
      put sFolder & "/disk" into tOther
      repeat 3 times
         get __Shell("hdiutil create -quiet -ov -size 20m -fs HFS+ -volname OXTDisk disk.dmg && hdiutil attach -quiet -nobrowse -mountpoint disk disk.dmg && echo made")
         if it contains "made" then exit repeat
         wait 1 second
      end repeat
      if not (it contains "made") then return empty
      put "/folder" after tOther
      create folder tOther
      return tOther
   end if
   put "/dev/shm/" & the last item of replaceText(sFolder, slash, comma) into tOther
   get __Shell("mkdir " & tOther & " && stat -c %d . " & tOther)
   if the number of lines of it is not 2 or line 1 of it is line 2 of it then
      get shell("rm -rf " & tOther)
      return empty
   end if
   return tOther
end __MakeFolderOnAnotherDisk

private command __RemoveFolderOnAnotherDisk pOther
   if the platform is "MacOS" then
      get __Shell("hdiutil detach -quiet -force disk; rm -f disk.dmg")
   else
      get shell("rm -rf '" & pOther & "'")
   end if
end __RemoveFolderOnAnotherDisk

-- A link to a file on another disk, where no file can be moved from the one to
-- the other. (It could not be saved: "can't open stack backup file".)
on TestSaveThroughALinkToAnotherDisk
   local tOther, tPath
   TestSkipIfNot "platform", "MacOS,Linux"
   put __MakeFolderOnAnotherDisk() into tOther
   if tOther is empty then
      TestSkip "a link to another disk", "there is no other disk"
      exit TestSaveThroughALinkToAnotherDisk
   end if
   __MakeStack false
   put tOther & "/target" into tPath
   put "text" into url ("binfile:" & tPath)
   get __Shell("ln -s '" & tPath & "' link.livecode")
   TestAssertIs "the result", __Save(sFolder & "/link.livecode"), empty
   TestAssertIs "again", __Save(), empty
   TestAssert "what it points to is the stack", __IsStackFile(tPath)
   TestAssertIs "no ~ file is left beside it", files(tOther), "target"
   TestAssert "nor beside the link", there is no file (sFolder & "/link.livecode~")
   put "other" into url ("binfile:" & tPath & "~")
   TestAssertIs "when there is a ~ file beside it", __Save(), "can't open stack backup file"
   TestAssert "it is as it was", __IsStackFile(tPath)
   TestAssertIs "and so is the ~ file", url ("binfile:" & tPath & "~"), "other"
   __RemoveFolderOnAnotherDisk tOther
end TestSaveThroughALinkToAnotherDisk

-- On HFS+ the file that a stack is saved over stays the file it is, with what
-- the Finder keeps of it. On APFS it is a new one.
on TestSaveOnHFSOnMac
   local tOther, tPath, tNumber
   TestSkipIfNot "platform", "MacOS"
   put __MakeFolderOnAnotherDisk() into tOther
   if tOther is empty then
      TestSkip "a save on HFS+", "there is no other disk"
      exit TestSaveOnHFSOnMac
   end if
   __MakeStack false
   repeat for each item tFolder in tOther & comma & sFolder
      put tFolder & "/one.livecode" into tPath
      put "text" into url ("binfile:" & tPath)
      get shell("xattr -w com.apple.metadata:test red '" & tPath & "'")
      put word 1 of shell("ls -i '" & tPath & "'") into tNumber
      TestAssertIs "the result", __Save(tPath), empty
      TestAssert "is the stack", __IsStackFile(tPath)
      TestAssertIs "is the same file", word 1 of shell("ls -i '" & tPath & "'") is tNumber, tFolder is tOther
      TestAssertIs "with what was kept of it", word 1 of shell("xattr -p com.apple.metadata:test '" & tPath & "' 2>/dev/null") is "red", tFolder is tOther
      TestAssert "no ~ file is left", there is no file (tPath & "~")
      TestAssertIs "again", __Save(tPath), empty
      TestAssert "is the stack still", __IsStackFile(tPath)
   end repeat
   __RemoveFolderOnAnotherDisk tOther
end TestSaveOnHFSOnMac

-- A link that points nowhere: the file it points to is made
on TestSaveThroughALinkThatPointsNowhere
   TestSkipIfNot "platform", "MacOS,Linux"
   __MakeStack false
   get __Shell("ln -s target link.livecode")
   put "all that is left" into url ("binfile:" & sFolder & "/link.livecode~")
   TestAssertIs "the result", __Save(sFolder & "/link.livecode"), empty
   TestAssert "what it points to is the stack", __IsStackFile(sFolder & "/target")
   TestAssert "a ~ file that was there is gone", there is no file (sFolder & "/link.livecode~")
   TestAssertIs "the link is still a link", line 1 of __Shell("readlink link.livecode"), "target"
end TestSaveThroughALinkThatPointsNowhere

on TestSaveScriptOnlyThroughALink
   TestSkipIfNot "platform", "MacOS,Linux"
   __MakeStack true
   put "text" into url ("binfile:" & sFolder & "/target")
   get __Shell("ln -s target link.livecodescript")
   TestAssertIs "the result", __Save(sFolder & "/link.livecodescript"), empty
   TestAssertIs "the link is still a link", line 1 of __Shell("readlink link.livecodescript"), "target"
   TestAssert "what it points to is the stack", url ("binfile:" & sFolder & "/target") contains "end test"
end TestSaveScriptOnlyThroughALink

on TestSaveAFileWithTwoNames
   TestSkipIfNot "desktop"
   __MakeStack false
   TestAssertIs "saved", __Save(sFolder & "/one.livecode"), empty
   if the platform is "Win32" then
      get __Shell("mklink /H two.livecode one.livecode")
   else
      get __Shell("ln one.livecode two.livecode")
   end if
   set the cSaved of stack kStack to "again"
   TestAssertIs "saved again", __Save(), empty
   TestAssert "the other name keeps the stack as it was", \
         url ("binfile:" & sFolder & "/one.livecode") is not url ("binfile:" & sFolder & "/two.livecode")
end TestSaveAFileWithTwoNames

-- A file open for read is no hindrance on Windows, as the engine reads it
-- through a mapping of it; one open for append is
on TestSaveWhileTheFileIsOpen
   local tPath
   TestSkipIfNot "desktop"
   put sFolder & "/one.livecode" into tPath
   __MakeStack false
   TestAssertIs "saved", __Save(tPath), empty
   open file tPath for binary read
   TestAssertIs "open for read, is saved", __Save(), empty
   close file tPath
   open file tPath for binary append
   if the platform is "Win32" then
      TestAssertIs "open for append, is refused", __Save(), "can't open stack backup file"
   else
      TestAssertIs "open for append, is saved", __Save(), empty
   end if
   close file tPath
   TestAssertIs "no ~ file is left", files(sFolder), "one.livecode"
   TestAssert "it is a stack", __IsStackFile(tPath)
end TestSaveWhileTheFileIsOpen
