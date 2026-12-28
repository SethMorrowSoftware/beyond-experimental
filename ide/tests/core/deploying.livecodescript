script "WhatBuildingAStandaloneReads"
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

-- OXT-Beyond: "_internal deploy" attaches a stack to an engine that was made
-- for it, and "_internal extract" reads a part of a Mac app. The engines here
-- are the least of one that these take: the headers, and some bytes for what
-- the engine would do.

local sFolder

on TestSetup
   put the tempname into sFolder
   create folder sFolder
end TestSetup

on TestTeardown
   local tFile
   repeat for each line tFile in files(sFolder)
      delete file sFolder & "/" & tFile
   end repeat
   delete folder sFolder
end TestTeardown

private command _Write pFile, pBytes
   put pBytes into url ("binfile:" & sFolder & "/" & pFile)
end _Write

private function _Read pFile
   return url ("binfile:" & sFolder & "/" & pFile)
end _Read

private function _Bytes pByte, pHowMany
   local tBytes
   repeat pHowMany times
      put numToByte(pByte) after tBytes
   end repeat
   return tBytes
end _Bytes

-- A number in so many bytes, the least of them first
private function _Number pNumber, pInBytes
   local tBytes
   repeat pInBytes times
      put numToByte(pNumber mod 256) after tBytes
      put pNumber div 256 into pNumber
   end repeat
   return tBytes
end _Number

private function _NumberAt pBytes, pAt, pInBytes
   local tNumber, i
   put 0 into tNumber
   repeat with i = pInBytes down to 1
      put tNumber * 256 + byteToNum(byte pAt + i of pBytes) into tNumber
   end repeat
   return tNumber
end _NumberAt

private function _Padded pBytes, pHowMany
   return pBytes & _Bytes(0, pHowMany - the number of bytes of pBytes)
end _Padded

-- How often this engine has a file open. Only Linux tells; that the file can
-- be deleted is asked everywhere, and Windows says no while it is open
private function _TimesOpen pFile
   if the platform is not "Linux" then
      return 0
   end if
   get shell("ls -l /proc/" & the processID & "/fd")
   filter lines of it with "*" & sFolder & "/" & pFile
   return the number of lines of it
end _TimesOpen

private command _TestIsClosed pFile
   TestAssertIs pFile && "is closed", _TimesOpen(pFile), 0
   delete file sFolder & "/" & pFile
   TestAssertIs "   and can be deleted", the result, empty
end _TestIsClosed

private function _Deploy pPlatform, pParameters
   local tKey
   repeat for each item tKey in "engine,stackfile,appicon,docicon,manifest,output"
      if pParameters[tKey] is not empty then
         put sFolder & "/" before pParameters[tKey]
      end if
   end repeat
   if pPlatform is "windows" then
      _internal deploy windows pParameters
   else if pPlatform is "macosx" then
      _internal deploy macosx pParameters
   else
      _internal deploy linux pParameters
   end if
   return the result
end _Deploy

----------------------------------------------------------------
-- An app for Windows

private function _Section pName, pAddress, pSize, pAt
   return _Padded(pName, 8) & _Number(pSize, 4) & _Number(pAddress, 4) & _Number(pSize, 4) & _Number(pAt, 4) \
         & _Bytes(0, 12) & _Number(64, 4)
end _Section

-- A folder of resources with one thing in it: where it is, or where the
-- folder is that is meant
private function _ResourceFolder pID, pAt, pIsFolder
   if pIsFolder then
      add 2 ^ 31 to pAt
   end if
   return _Bytes(0, 14) & _Number(1, 2) & _Number(pID, 4) & _Number(pAt, 4)
end _ResourceFolder

-- One resource, "what was there": of kind 10, number 1, in English
private function _Resources pAddress
   return _ResourceFolder(10, 24, true) & _ResourceFolder(1, 48, true) & _ResourceFolder(1033, 72, false) \
         & _Number(pAddress + 88, 4) & _Number(14, 4) & _Bytes(0, 8) & "what was there"
end _Resources

private function _WindowsEngine
   local tEngine
   put "MZ" & _Bytes(0, 58) & _Number(64, 4) into tEngine
   put "PE" & _Bytes(0, 2) & _Number(34404, 2) & _Number(3, 2) & _Bytes(0, 12) & _Number(240, 2) & _Bytes(0, 2) after tEngine
   put _Padded(_Padded(_Number(523, 2), 128) & _Number(12288, 4) & _Number(4096, 4), 240) after tEngine
   put _Section(".text", 4096, 512, 512) & _Section(".project", 8192, 4096, 1024) & _Section(".rsrc", 12288, 4096, 5120) after tEngine
   put _Padded(tEngine, 512) & _Bytes(84, 512) & _Bytes(80, 4096) & _Padded(_Resources(12288), 4096) into tEngine
   return tEngine
end _WindowsEngine

-- An icon in sizes that have as many bytes as said: 1, 2, 3 ... of them
private function _Icon pSizes
   local tIcon, tImages, tSize, tByte
   put _Number(0, 2) & _Number(1, 2) & _Number(the number of items of pSizes, 2) into tIcon
   repeat for each item tSize in pSizes
      add 1 to tByte
      put _Number(tByte, 1) & _Number(tByte, 1) & _Bytes(0, 2) & _Number(1, 2) & _Number(32, 2) & _Number(tSize, 4) \
            & _Number(6 + 16 * (the number of items of pSizes) + the number of bytes of tImages, 4) after tIcon
      put _Bytes(tByte, tSize) after tImages
   end repeat
   return tIcon & tImages
end _Icon

-- The resources of an app, each by kind/number/language
private function _ResourcesOf pApp
   local tAddress, tAt, tResources
   put _NumberAt(pApp, 64 + 24 + 128, 4) into tAddress
   put _NumberAt(pApp, 64 + 24 + 240 + 80 + 20, 4) into tAt
   _AddResources byte tAt + 1 to -1 of pApp, tAddress, 0, empty, tResources
   return tResources
end _ResourcesOf

private command _AddResources pBytes, pAddress, pFolder, pPath, @xResources
   local tCount, i, tID, tAt, tFrom
   put _NumberAt(pBytes, pFolder + 12, 2) + _NumberAt(pBytes, pFolder + 14, 2) into tCount
   repeat with i = 0 to tCount - 1
      put _NumberAt(pBytes, pFolder + 16 + 8 * i, 4) into tID
      put _NumberAt(pBytes, pFolder + 20 + 8 * i, 3) into tAt
      if _NumberAt(pBytes, pFolder + 23 + 8 * i, 1) is 128 then
         _AddResources pBytes, pAddress, tAt, pPath & tID & "/", xResources
      else
         put _NumberAt(pBytes, tAt, 4) - pAddress into tFrom
         put byte tFrom + 1 to tFrom + _NumberAt(pBytes, tAt + 4, 4) of pBytes into xResources[pPath & tID]
      end if
   end repeat
end _AddResources

on TestAnAppForWindowsGetsItsResources
   local tParameters, tApp, tResources
   _Write "engine.exe", _WindowsEngine()
   _Write "app.ico", _Icon("40,1000")
   _Write "document.ico", _Icon("77")
   _Write "app.manifest", "<assembly/>"
   put "engine.exe" into tParameters["engine"]
   put "app.exe" into tParameters["output"]
   put "app.ico" into tParameters["appicon"]
   put "document.ico" into tParameters["docicon"]
   put "app.manifest" into tParameters["manifest"]
   put "2.3.4.5" into tParameters["version"]["FileVersion"]
   put "What the app is" into tParameters["version"]["FileDescription"]
   TestAssertIs "the app is made", _Deploy("windows", tParameters), empty

   put _Read("app.exe") into tApp
   TestAssert "with the engine's code", byte 513 to 5120 of tApp is byte 513 to 5120 of _WindowsEngine()
   put _ResourcesOf(tApp) into tResources
   TestAssertIs "what the engine had", tResources["10/1/1033"], "what was there"
   TestAssert "the app's icon", tResources["3/1/1033"] is _Bytes(1, 40) and tResources["3/2/1033"] is _Bytes(2, 1000)
   TestAssert "the documents'", tResources["3/3/1033"] is _Bytes(1, 77)
   TestAssert "   which sizes each has", _NumberAt(tResources["14/111/1033"], 4, 2) is 2 and _NumberAt(tResources["14/112/1033"], 4, 2) is 1
   TestAssertIs "the manifest", tResources["24/1/1033"], "<assembly/>"
   TestAssertIs "the version", _NumberAt(tResources["16/1/1033"], 48, 4) && _NumberAt(tResources["16/1/1033"], 52, 4), 131075 && 262149
   TestAssert "   and what is said about the app", tResources["16/1/1033"] contains textEncode("What the app is", "UTF-16LE")
end TestAnAppForWindowsGetsItsResources

on TestAnIconForAnEngineThatHasNone
   local tParameters, tResources
   _Write "engine.exe", _WindowsEngine()
   _Write "app.ico", _Icon("40,1000")
   put "engine.exe" into tParameters["engine"]
   put "app.exe" into tParameters["output"]
   put "app.ico" into tParameters["appicon"]
   TestAssertIs "the app is made", _Deploy("windows", tParameters), empty
   put _ResourcesOf(_Read("app.exe")) into tResources
   TestAssertIs "what the engine had", tResources["10/1/1033"], "what was there"
   TestAssert "the icon", tResources["3/1/1033"] is _Bytes(1, 40) and tResources["3/2/1033"] is _Bytes(2, 1000)
   TestAssert "   which sizes it has", _NumberAt(tResources["14/111/1033"], 4, 2) is 2
end TestAnIconForAnEngineThatHasNone

on TestAnIconThatIsCutShortIsAnError
   local tParameters, tIcon
   put _Icon("40,1000") into tIcon
   _Write "engine.exe", _WindowsEngine()
   _Write "short.ico", byte 1 to 500 of tIcon
   _Write "huge.ico", byte 1 to 30 of tIcon & _Number(4294967280, 4) & byte 35 to -1 of tIcon
   put "engine.exe" into tParameters["engine"]
   put "app.exe" into tParameters["output"]
   put "short.ico" into tParameters["appicon"]
   TestAssertIs "one that ends early", _Deploy("windows", tParameters), "could not load app icon"
   put "huge.ico" into tParameters["appicon"]
   TestAssertIs "one that says it is of 4 GB", _Deploy("windows", tParameters), "could not load app icon"
end TestAnIconThatIsCutShortIsAnError

----------------------------------------------------------------
-- An app for the Mac

private function _Segment pName, pSectionName, pAt, pSize
   local tSection, tHasSection
   put 0 into tHasSection
   if pSectionName is not empty then
      put _Padded(pSectionName, 16) & _Padded(pName, 16) & _Number(pAt, 8) & _Number(pSize, 8) & _Number(pAt, 4) & _Bytes(0, 28) into tSection
      put 1 into tHasSection
   end if
   return _Command(25, _Padded(pName, 16) & _Number(pAt, 8) & _Number(pSize, 8) & _Number(pAt, 8) & _Number(pSize, 8) \
         & _Bytes(0, 8) & _Number(tHasSection, 4) & _Bytes(0, 4) & tSection)
end _Segment

private function _Command pKind, pBytes
   return _Number(pKind, 4) & _Number(the number of bytes of pBytes + 8, 4) & pBytes
end _Command

-- For a 64-bit Intel Mac: that it uses Cocoa, where the stack goes, what
-- follows it, and a number for the app
private function _MacEngine
   local tCommands
   put _Command(12, _Number(24, 4) & _Bytes(0, 12) & _Padded("/System/Library/Frameworks/Cocoa.framework/Versions/A/Cocoa", 64)) \
         & _Segment("__PROJECT", "__project", 4096, 4096) & _Segment("__LINKEDIT", empty, 8192, 16) & _Command(27, _Bytes(7, 16)) into tCommands
   return _Padded(_Number(4277009103, 4) & _Number(16777223, 4) & _Number(3, 4) & _Number(2, 4) & _Number(4, 4) \
         & _Number(the number of bytes of tCommands, 4) & _Bytes(0, 8) & tCommands, 4096) \
         & _Padded("the project" & numToByte(255), 4096) & "what follows it."
end _MacEngine

private function _Project pFile
   _internal extract "__PROJECT" "__project" from (sFolder & "/" & pFile)
   return it
end _Project

on TestAnAppForTheMacGetsAStack
   local tParameters, tApp, tProject
   _Write "engine", _MacEngine()
   _Write "stack.livecodescript", "script `TheStackOfTheApp`"
   put "engine" into tParameters["engine"]
   put "stack.livecodescript" into tParameters["stackfile"]
   put "app" into tParameters["output"]
   put "61626364-6566-6768-696a-6b6c6d6e6f70" into tParameters["uuid"]
   TestAssertIs "the app is made", _Deploy("macosx", tParameters), empty

   put _Read("app") into tApp
   put _Project("app") into tProject
   TestAssert "with a stack", the number of bytes of tProject > 0 and tProject is not _Project("engine")
   TestAssert "   where the engine's was", byte 4097 to 4096 + the number of bytes of tProject of tApp is tProject
   TestAssertIs "what follows it", byte 4097 + the number of bytes of tProject to -1 of tApp, "what follows it."
   TestAssert "a number of its own", byte 1 to 4096 of tApp contains "abcdefghijklmnop"
end TestAnAppForTheMacGetsAStack

-- What has no parts is no error, and the next thing that is built has none
on TestWhatHasNoPartsIsNoErrorOfTheNextApp
   local tParameters
   _Write "none", "this is no app, and has no parts"
   TestAssertIs "no part of it", _Project("none"), empty
   _Write "engine.exe", _WindowsEngine()
   _Write "app.ico", _Icon("40")
   put "engine.exe" into tParameters["engine"]
   put "app.exe" into tParameters["output"]
   put "app.ico" into tParameters["appicon"]
   TestAssertIs "the next app is made", _Deploy("windows", tParameters), empty
end TestWhatHasNoPartsIsNoErrorOfTheNextApp

----------------------------------------------------------------
-- What is open when all is done

on TestTheFilesOfAnAppForWindowsAreClosed
   local tParameters
   _Write "engine.exe", _WindowsEngine()
   _Write "app.ico", _Icon("40")
   _Write "document.ico", _Icon("77")
   _Write "app.manifest", "<assembly/>"
   put "engine.exe" into tParameters["engine"]
   put "app.exe" into tParameters["output"]
   put "app.ico" into tParameters["appicon"]
   put "document.ico" into tParameters["docicon"]
   put "app.manifest" into tParameters["manifest"]
   TestAssertIs "the app is made", _Deploy("windows", tParameters), empty
   _TestIsClosed "engine.exe"
   _TestIsClosed "app.ico"
   _TestIsClosed "document.ico"
   _TestIsClosed "app.manifest"
   _TestIsClosed "app.exe"
end TestTheFilesOfAnAppForWindowsAreClosed

-- What is looked at first is whether the engine is one of 32 bits or of 64
on TestTheEngineOfAnAppForLinuxIsClosed
   local tParameters, tClass
   repeat with tClass = 1 to 2
      put "engine" & tClass into tParameters["engine"]
      put "app" into tParameters["output"]
      _Write tParameters["engine"], numToByte(127) & "ELF" & numToByte(tClass) & _Bytes(0, 11)
      TestAssertIs "an engine that is a header and no more, of class" && tClass, _Deploy("linux", tParameters), "invalid linux standalone engine file"
      _TestIsClosed tParameters["engine"]
   end repeat
end TestTheEngineOfAnAppForLinuxIsClosed

on TestWhatAPartIsReadFromIsClosed
   _Write "app", _MacEngine()
   TestAssertIs "a part of an app", byte 1 to 13 of _Project("app"), "the project" & numToByte(255) & numToByte(0)
   _TestIsClosed "app"

   _Write "app", "this is no app, and has no parts"
   TestAssertIs "what is no app has none", _Project("app"), empty
   _TestIsClosed "app"
end TestWhatAPartIsReadFromIsClosed
