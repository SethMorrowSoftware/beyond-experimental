script "CoreFilesSpecialFolders"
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

-- What scripts get from specialFolderPath: every name, the numbers of
-- Windows and the four letter codes of macOS, checked against what the
-- system itself says. These tests write down what the engine does, odd
-- answers too, so that a change to its file code that would alter one
-- shows up here. ("downloads" is in specialfolderpath-downloads.)

on TestSetup
   TestSkipIfNot "desktop"
end TestSetup

-- The path, or the result when it is not empty: "(why)"
private function __Folder pName
   local tPath, tResult
   put specialFolderPath(pName) into tPath
   put the result into tResult
   if tResult is not empty then
      return "(" & tResult & ")" & tPath
   end if
   return tPath
end __Folder

on TestUnknownNames
   local tNames
   put "oxtnosuchfolder,desktops, desktop,99999,-1,trash" into tNames
   repeat for each item tName in tNames
      TestAssertIs quote & tName & quote, __Folder(tName), "(folder not found)"
   end repeat
   if the platform is "Win32" then
      -- (the empty name is a number to the engine, 0, which is the desktop's)
      TestAssertIs "the empty name", __Folder(empty), __Folder("desktop")
   else
      TestAssertIs "the empty name", __Folder(empty), "(folder not found)"
   end if
end TestUnknownNames

on TestNamesInAnyCase
   repeat for each item tName in "desktop,documents,home,temporary,engine,resources"
      TestAssertIs tName && "in capitals", __Folder(toUpper(tName)), __Folder(tName)
      TestAssert tName && "has a path", char 1 of __Folder(tName) is not "("
   end repeat
end TestNamesInAnyCase

on TestEngineAndResourcesFolders
   local tEngine
   TestSkipIf "standalone"
   -- the address is the computer's name, a colon and the engine's path
   put the address into tEngine
   delete char 1 to offset(":", tEngine) of tEngine
   set the itemDelimiter to slash
   delete last item of tEngine
   TestAssertIs "the engine's folder", __Folder("engine"), tEngine
   if the platform is "MacOS" then
      TestAssertIs "the resources' folder is beside it", __Folder("resources"), replaceText(tEngine, "/MacOS$", "/Resources/_MacOS")
   else
      TestAssertIs "the resources' folder is the same", __Folder("resources"), tEngine
   end if
end TestEngineAndResourcesFolders

--------------------------------------------------------------------------------
-- Linux

on TestNamesOnLinux
   local tHome
   TestSkipIfNot "platform", "Linux"
   put $HOME into tHome
   TestAssertIs "home", __Folder("home"), tHome
   TestAssertIs "temporary", __Folder("temporary"), "/tmp"
   TestAssertIs "desktop", __Folder("desktop"), __UserFolder("DESKTOP", "Desktop")
   TestAssertIs "documents", __Folder("documents"), __UserFolder("DOCUMENTS", "Documents")
   -- names that other systems have
   repeat for each item tName in "fonts,preferences,system,support,start,cache,library,desk,asup,0,26,0x001a"
      TestAssertIs "name" && tName, __Folder(tName), "(folder not found)"
   end repeat
end TestNamesOnLinux

-- The user's folder in user-dirs.dirs, or pDefault in the home folder
private function __UserFolder pKey, pDefault
   local tFile, tPath
   put $XDG_CONFIG_HOME into tFile
   if tFile is empty then
      put $HOME & "/.config" into tFile
   end if
   put $HOME & slash & pDefault into tPath
   repeat for each line tLine in url ("file:" & tFile & "/user-dirs.dirs")
      if tLine begins with ("XDG_" & pKey & "_DIR=") then
         put char (offset("=", tLine) + 2) to -2 of tLine into tPath
         replace "$HOME" with $HOME in tPath
      end if
   end repeat
   return tPath
end __UserFolder

--------------------------------------------------------------------------------
-- macOS

on TestNamesOnMac
   local tHome
   TestSkipIfNot "platform", "MacOS"
   put $HOME into tHome
   TestAssertIs "home", __Folder("home"), tHome
   TestAssertIs "desktop", __Folder("desktop"), tHome & "/Desktop"
   TestAssertIs "documents", __Folder("documents"), tHome & "/Documents"
   TestAssertIs "preferences", __Folder("preferences"), tHome & "/Library/Preferences"
   TestAssertIs "support", __Folder("support"), tHome & "/Library/Application Support"
   TestAssertIs "fonts", __Folder("fonts"), "/System/Library/Fonts"
   TestAssertIs "system", __Folder("system"), "/System"
   TestAssertIs "temporary", __Folder("temporary"), "/private" & line 1 of shell("getconf DARWIN_USER_TEMP_DIR") & "TemporaryItems"
   repeat for each item tName in "start,cache,library,0,26"
      TestAssertIs "name" && tName, __Folder(tName), "(folder not found)"
   end repeat
end TestNamesOnMac

-- The folder types of Carbon's Folder Manager, which scripts give as they
-- are: four letters, whose case counts
on TestCodesOnMac
   local tCodes, tCode, tPath
   TestSkipIfNot "platform", "MacOS"
   put "desk ~/Desktop,docs ~/Documents,cusr ~,trsh ~/.Trash,empt ~/.Trash," & \
         "pref ~/Library/Preferences,logs ~/Library/Logs,usrs /Users," & \
         "sdat /Users/Shared,apps /Applications,asup /Library/Application Support," & \
         "cach /Library/Caches,dlib /Library,macs /System,root /System,dtop /System," & \
         "font /System/Library/Fonts,sprf /System/Library/PreferencePanes," & \
         "csrv /System/Library/CoreServices,fram /System/Library/Frameworks," & \
         "pfrm /System/Library/PrivateFrameworks,klay /System/Library/Keyboard Layouts," & \
         "kext /System/Library/Extensions,ssnd /System/Library/Sounds," & \
         "sync /System/Library/ColorSync,prof /System/Library/ColorSync/Profiles" into tCodes
   repeat for each item tItem in tCodes
      put word 1 of tItem into tCode
      put word 2 to -1 of tItem into tPath
      if char 1 of tPath is "~" then put $HOME into char 1 of tPath
      TestAssertIs "code" && tCode, __Folder(tCode), tPath
   end repeat
   TestAssertIs "code temp", __Folder("temp"), __Folder("temporary")
   -- folders the user need not have
   put "down Downloads,pdoc Pictures,mdoc Movies,pubb Public,site Sites," & \
         numToChar(181) & "doc Music" into tCodes
   repeat for each item tItem in tCodes
      put word 1 of tItem into tCode
      put $HOME & slash & word 2 of tItem into tPath
      if there is no folder tPath then put "(folder not found)" into tPath
      TestAssertIs "code for" && word 2 of tItem, __Folder(tCode), tPath
   end repeat
   -- folders of the old Mac OS, and codes that are none
   repeat for each item tItem in "flnt,vtmp,extn,ctrl,appr,amnu,strt,shdf,walk,DESK,oops"
      TestAssertIs "no code" && tItem, __Folder(tItem), "(folder not found)"
   end repeat
end TestCodesOnMac

--------------------------------------------------------------------------------
-- Windows

-- What PowerShell says of each folder .NET knows, a line for each: the
-- number (its CSIDL), a tab and the path
private function __WindowsFolders
   local tList
   set the hideConsoleWindows to true
   put shell("powershell -NoProfile -Command " & quote & "[Console]::OutputEncoding = [Text.Encoding]::UTF8; " & \
         "[Enum]::GetValues([Environment+SpecialFolder]) | Sort-Object -Unique | " & \
         "ForEach-Object { '' + [int]$_ + [char]9 + [Environment]::GetFolderPath($_) }" & quote) into tList
   put textDecode(tList, "UTF-8") into tList
   replace "\" with "/" in tList
   return tList
end __WindowsFolders

on TestNamesOnWindows
   local tFolders
   TestSkipIfNot "platform", "Win32"
   put __WindowsFolders() into tFolders
   split tFolders by return and tab
   TestAssertIs "desktop", __Folder("desktop"), tFolders[0]
   TestAssertIs "documents", __Folder("documents"), tFolders[5]
   TestAssertIs "start", __Folder("start"), tFolders[11]
   TestAssertIs "fonts", __Folder("fonts"), tFolders[20]
   TestAssertIs "support", __Folder("support"), tFolders[26]
   TestAssertIs "system", __Folder("system"), tFolders[36]
   TestAssertIs "home", __Folder("home"), tFolders[40]
   TestAssertIs "temporary", __Folder("temporary"), the longFilePath of replaceText($TEMP, "\\", slash)
   repeat for each item tName in "preferences,cache,library,desk,asup"
      TestAssertIs "name" && tName, __Folder(tName), "(folder not found)"
   end repeat
end TestNamesOnWindows

on TestNumbersOnWindows
   local tCount, tExpected, tFolder, tHex
   TestSkipIfNot "platform", "Win32"
   set the itemDelimiter to tab
   repeat for each line tLine in __WindowsFolders()
      if item 1 of tLine is not an integer then next repeat
      add 1 to tCount
      put item 2 of tLine into tExpected
      if tExpected is empty then
         put "(folder not found)" into tExpected
      else if there is a folder tExpected then
         -- (.NET may say system32 for System32)
         put the longFilePath of tExpected into tExpected
      end if
      -- (whatever the case: .NET and the engine ask Windows in two ways, and
      -- one says resources where the other says Resources)
      put __Folder(item 1 of tLine) into tFolder
      TestAssert "number" && item 1 of tLine && "is" && tExpected & ", got" && tFolder, tFolder is tExpected
      -- scripts give them in hexadecimal too
      put __Folder("0x" & format("%04x", item 1 of tLine)) into tHex
      TestAssertIs "number" && item 1 of tLine && "in hexadecimal", tHex, tFolder
   end repeat
   TestAssert "there were numbers to ask for:" && tCount, tCount > 30
end TestNumbersOnWindows
