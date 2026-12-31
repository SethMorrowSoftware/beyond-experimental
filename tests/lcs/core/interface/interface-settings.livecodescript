script "CoreInterfaceInterfaceSettings"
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
The settings of the interface that belong to no object: how fast things go,
which windows come to the front, what the keys and the pointer tool do, and
what pictures and stacks are saved as. What each begins as, what it takes and
gives back, and what it does where a script can see it. (The paint tools' are
in paint-tools.livecodescript.)
*/

constant kStack = "InterfaceSettingsTest"
constant kRates = "repeatRate,repeatDelay,typingRate,syncRate,effectRate,moveSpeed,toolTipDelay,doubleClickDelta"
constant kWindows = "raiseMenus,raisePalettes,activatePalettes,hidePalettes,raiseWindows,hideBackdrop"
-- (LiveCode has none of these)
constant kNewer = "useSystemWindowColor,useDesktopAppearance,modifierRawKeys"
constant kDialogs = "systemFileSelector,systemColorSelector,systemPrintSelector"
constant kControls = "emacsKeyBindings,navigationArrows,allowInlineInput,selectGroupedControls,proportionalThumbs,showInvisibles"
constant kOthers = "selectionMode,defaultCursor,screenGamma,jpegQuality,paintCompression,stackFileVersion,dragSpeed"

local sBefore

private function _Setting pName
   local tValue
   do "put the" && pName && "into tValue"
   return tValue
end _Setting

private function _Set pName, pValue
   local tError
   try
      do "set the" && pName && "to pValue"
   catch tError
   end try
   return tError
end _Set

on TestSetup
   local tName, tError
   repeat for each item tName in kRates & comma & kWindows & comma & kNewer & comma & kDialogs & comma & kControls & comma & kOthers
      try
         put _Setting(tName) into sBefore[tName]
      catch tError
         -- (LiveCode's engine on Android goes through these tests as well)
      end try
   end repeat
end TestSetup

on TestTeardown
   local tName
   choose browse tool
   repeat for each key tName in sBefore
      get _Set(tName, sBefore[tName])
   end repeat
   if there is a stack kStack then
      delete stack kStack
   end if
end TestTeardown

----------------------------------------------------------------
-- What each begins as, and what it takes

-- (in a standalone, the web's and Android's, the tests share one engine, and
-- another may have set it)
private command _TestBegins pName, pValue
   if not TestIsInStandalone() then
      TestAssertIs "the" && pName && "begins as" && quote & pValue & quote, _Setting(pName), pValue
   end if
end _TestBegins

private command _TestReadsBack pName, pValue, pRead
   local tError
   put _Set(pName, pValue) into tError
   TestAssertIs "the" && pName && "is set to" && quote & pValue & quote, tError, empty
   TestAssertIs "   and reads as" && quote & pRead & quote, _Setting(pName), pRead
end _TestReadsBack

private command _TestRefuses pName, pValue
   local tBefore, tError
   put _Setting(pName) into tBefore
   put _Set(pName, pValue) into tError
   TestAssert "the" && pName && "refuses" && quote & pValue & quote, tError is not empty
   TestAssertIs "   and stays as it was", _Setting(pName), tBefore
end _TestRefuses

private command _TestTrueOrFalse pName
   local tValue
   repeat for each item tValue in "true,false,true"
      _TestReadsBack pName, tValue, tValue
      _TestRefuses pName, "sometimes"
      _TestRefuses pName, empty
   end repeat
end _TestTrueOrFalse

on TestSettingsTrueOrFalse
   local tName
   repeat for each item tName in "raiseMenus,raisePalettes,activatePalettes,navigationArrows,allowInlineInput,proportionalThumbs"
      _TestBegins tName, true
   end repeat
   repeat for each item tName in "raiseWindows,hideBackdrop,emacsKeyBindings,selectGroupedControls,showInvisibles"
      _TestBegins tName, false
   end repeat
   _TestBegins "hidePalettes", the platform is "MacOS"
   -- The system's dialogs are used where the system has them, which it has not
   -- for an engine without windows
   repeat for each item tName in kDialogs
      _TestBegins tName, not (the environment ends with "command line" or the environment is "server")
   end repeat

   repeat for each item tName in kWindows & comma & kDialogs & comma & kControls
      -- A Mac's scrollbars have thumbs of its own kind, and it stays true
      if tName is "proportionalThumbs" and the platform is "MacOS" and the lookAndFeel is "Appearance Manager" then
         next repeat
      end if
      _TestTrueOrFalse tName
   end repeat
end TestSettingsTrueOrFalse

on TestSettingsThatLiveCodeHasNot
   local tName
   repeat for each item tName in kNewer
      _TestBegins tName, false
      _TestTrueOrFalse tName
   end repeat
end TestSettingsThatLiveCodeHasNot

-- A whole number up to 65535. pReads: pairs of what is set and what is read
private command _TestNumber pName, pBegins, pReads
   local tPair
   _TestBegins pName, pBegins
   repeat for each item tPair in pReads
      set the itemDelimiter to ":"
      _TestReadsBack pName, item 1 of tPair, item 2 of tPair
      set the itemDelimiter to comma
   end repeat
   _TestRefuses pName, 65536
   _TestRefuses pName, "nine"
end _TestNumber

on TestSettingsNumbers
   local tName
   _TestNumber "repeatDelay", 250, "3:3,2.6:3,65535:65535,-5:0,7:7,0:0,8:8,:0"
   _TestNumber "typingRate", 100, "3:3,2.6:3,65535:65535,-5:0,7:7,0:0,8:8,:0"
   _TestNumber "effectRate", 2000, "3:3,2.6:3,65535:65535,-5:0,7:7,0:0,8:8,:0"
   _TestNumber "moveSpeed", 200, "3:3,2.6:3,65535:65535,-5:0,7:7,0:0,8:8,:0"
   _TestNumber "toolTipDelay", 500, "3:3,2.6:3,65535:65535,-5:0,7:7,0:0,8:8,:0"
   _TestNumber "doubleClickDelta", 4, "3:3,2.6:3,65535:65535,-5:0,7:7,0:0,8:8,:0"
   -- At least 1
   _TestNumber "repeatRate", 50, "3:3,2.6:3,65535:65535,-5:1,7:7,0:1,8:8,:1"
   _TestNumber "syncRate", 20, "3:3,2.6:3,65535:65535,-5:1,7:7,0:1,8:8,:1"
   -- At most 100
   _TestNumber "jpegQuality", 100, "3:3,2.6:3,100:100,101:100,-5:0,7:7,65535:100,0:0,8:8,:0"
end TestSettingsNumbers

on TestSettingsOthers
   _TestBegins "selectionMode", "intersect"
   _TestReadsBack "selectionMode", "surround", "surround"
   _TestReadsBack "selectionMode", "Intersect", "intersect"
   _TestRefuses "selectionMode", "touch"
   _TestRefuses "selectionMode", empty

   _TestBegins "paintCompression", "rle"
   _TestReadsBack "paintCompression", "png", "png"
   _TestReadsBack "paintCompression", "JPEG", "jpeg"
   _TestReadsBack "paintCompression", "gif", "gif"
   _TestReadsBack "paintCompression", "rle", "rle"
   _TestRefuses "paintCompression", "zip"
   _TestRefuses "paintCompression", empty

   _TestBegins "screenGamma", 2.2
   _TestReadsBack "screenGamma", 1.5, 1.5
   _TestReadsBack "screenGamma", 2, 2
   _TestRefuses "screenGamma", "dark"

   _TestBegins "stackFileVersion", "8.1"
   _TestReadsBack "stackFileVersion", "2.7", "2.7"
   _TestReadsBack "stackFileVersion", "5.5", "5.5"
   _TestReadsBack "stackFileVersion", "7.0", "7.0"
   _TestReadsBack "stackFileVersion", "8.1", "8.1"

   _TestBegins "defaultCursor", 0
   _TestReadsBack "defaultCursor", 8, 8
   _TestReadsBack "defaultCursor", 0, 0
end TestSettingsOthers

----------------------------------------------------------------
-- What they do

private command _MakeStack
   create stack kStack
   set the defaultStack to kStack
   set the rect of stack kStack to 50,50,350,350
end _MakeStack

-- (Each test of a time sets it to longer than it begins as, and sees that it
-- takes at least that long. It may take longer: another program may be busy)
private command _TestTakes pWhat, pStart, pLeast
   local tTook
   put round(the long milliseconds - pStart) into tTook
   TestDiagnostic pWhat && "took" && tTook && "ms"
   TestAssert pWhat && "takes" && pLeast && "ms or more", tTook >= pLeast
end _TestTakes

on TestSettingsTypingRate
   local tStart
   _MakeStack
   create field "Words"
   focus on field "Words"
   set the typingRate to 250
   put the long milliseconds into tStart
   type "abc"
   _TestTakes "typing three characters with a typingRate of 250", tStart, 700
   TestAssertIs "they are in the field", field "Words", "abc"
end TestSettingsTypingRate

on TestSettingsMoveSpeed
   local tStart
   _MakeStack
   create button "Mover"
   set the moveSpeed to 50
   put the long milliseconds into tStart
   move button "Mover" from 100,100 to 130,100
   _TestTakes "a move of 30 pixels with a moveSpeed of 50", tStart, 550
   TestAssertIs "it is where it went", the loc of button "Mover", "130,100"
end TestSettingsMoveSpeed

-- How long the engine waits before the next step of what goes on, which is
-- one step here. (Anything that comes for the engine ends that wait early, so
-- the longest of a few counts, each after a pause that lets what is due go
-- by: on an Android emulator five in a row took 3 ms or less, all within what
-- came at one moment. A server's does not wait)
on TestSettingsSyncRate
   local tStart, tLongest
   TestSkipIf "environment", "server"
   _MakeStack
   set the dragSpeed to 10000
   set the syncRate to 300
   repeat 10
      wait 100 milliseconds with messages
      put the long milliseconds into tStart
      drag from 200,200 to 210,200
      put max(tLongest, the long milliseconds - tStart) into tLongest
      if tLongest >= 280 then
         exit repeat
      end if
   end repeat
   TestDiagnostic "the longest took" && round(tLongest) && "ms"
   TestAssert "a drag of one step with a syncRate of 300 takes 280 ms or more", tLongest >= 280
end TestSettingsSyncRate

on TestSettingsEffectRate
   local tStart
   TestSkipIfNot "ui"
   TestSkipIf "environment", "server"
   _MakeStack
   create card
   go stack kStack
   go card 1
   -- ("very fast" is a fifth of the effectRate)
   set the effectRate to 4000
   visual effect wipe left very fast
   put the long milliseconds into tStart
   go card 2
   _TestTakes "a very fast effect with an effectRate of 4000", tStart, 700
end TestSettingsEffectRate

-- The names of the selected controls
private function _Selected
   local tControl, tNames
   repeat for each line tControl in the selectedObjects
      put the short name of tControl & comma after tNames
   end repeat
   delete the last char of tNames
   return tNames
end _Selected

private command _MakeControls
   _MakeStack
   create button "Inside"
   set the rect of button "Inside" to 200,20,220,40
   create button "Across"
   set the rect of button "Across" to 230,20,260,40
   create button "Outside"
   set the rect of button "Outside" to 270,20,290,40
end _MakeControls

on TestSettingsSelectionMode
   _MakeControls
   set the selectGroupedControls to false
   choose pointer tool
   set the selectionMode to "intersect"
   drag from 180,10 to 245,50
   TestAssertIs "intersect: all that the pointer tool goes over", _Selected(), "Inside,Across"
   set the selectionMode to "surround"
   drag from 180,10 to 245,50
   TestAssertIs "surround: only what it goes round", _Selected(), "Inside"
end TestSettingsSelectionMode

on TestSettingsSelectGroupedControls
   _MakeControls
   group button "Inside" and button "Across"
   set the name of the last group to "Pair"
   choose pointer tool
   set the selectGroupedControls to false
   drag from 180,10 to 245,50
   TestAssertIs "false: the group", _Selected(), "Pair"
   set the selectGroupedControls to true
   drag from 180,10 to 245,50
   TestAssertIs "true: the controls in it", _Selected(), "Inside,Across"
end TestSettingsSelectGroupedControls

-- (On a Mac the keys are the system's)
on TestSettingsEmacsKeyBindings
   local tChunk
   TestSkipIf "platform", "MacOS"
   _MakeStack
   create field "Words"
   set the text of field "Words" to "one two"

   set the emacsKeyBindings to false
   select after char 3 of field "Words"
   put the selectedChunk into tChunk
   type "b" with controlKey
   TestAssertIs "false: Ctrl-B leaves the insertion point where it is", the selectedChunk, tChunk

   set the emacsKeyBindings to true
   type "b" with controlKey
   TestAssertIs "true: Ctrl-B goes back a character", word 2 of the selectedChunk, 3
   type "a" with controlKey
   TestAssertIs "   Ctrl-A to the start of the line", word 2 of the selectedChunk, 1
   type "d" with controlKey
   TestAssertIs "   and Ctrl-D deletes the character after it", the text of field "Words", "ne two"
end TestSettingsEmacsKeyBindings

on TestSettingsShowInvisibles
   _MakeStack
   set the showInvisibles to true
   TestAssertIs "true: for a stack that has no setting of its own", the effective showInvisibles of stack kStack, true
   set the showInvisibles to false
   TestAssertIs "false: the same", the effective showInvisibles of stack kStack, false
   set the showInvisibles of stack kStack to true
   TestAssertIs "false, and the stack's own is true", the effective showInvisibles of stack kStack, true
   set the showInvisibles to true
   set the showInvisibles of stack kStack to false
   TestAssertIs "true, and the stack's own is false", the effective showInvisibles of stack kStack, false
end TestSettingsShowInvisibles

private command _MakePicture
   local tX, tY, tData
   _MakeStack
   create image "Picture"
   set the rect of image "Picture" to 0,0,64,64
   repeat with tY = 0 to 63
      repeat with tX = 0 to 63
         put numToByte(255) & numToByte((tX * 37 + tY * 91) mod 256) & numToByte((tX * tY) mod 256) & numToByte((tX * 113) mod 256) after tData
      end repeat
   end repeat
   set the imageData of image "Picture" to tData
end _MakePicture

on TestSettingsJpegQuality
   local tSize, tQuality, tPicture
   _MakePicture
   repeat for each item tQuality in "5,50,100"
      set the jpegQuality to tQuality
      export image "Picture" to tPicture as jpeg
      put length(tPicture) into tSize[tQuality]
   end repeat
   TestDiagnostic "sizes:" && tSize[5] && tSize[50] && tSize[100]
   TestAssert "a quality of 50 is larger than one of 5", tSize[50] > tSize[5] * 1.5
   TestAssert "   and one of 100 is larger still", tSize[100] > tSize[50] * 1.5
end TestSettingsJpegQuality

-- A PNG says for which gamma it was made: 100,000 divided by it
on TestSettingsScreenGamma
   local tGamma, tPicture, tAt, tSays
   _MakePicture
   repeat for each item tGamma in "2.2,1,0.5"
      set the screenGamma to tGamma
      export image "Picture" to tPicture as png
      put byteOffset("gAMA", tPicture) into tAt
      get binaryDecode("M", byte tAt + 4 to tAt + 7 of tPicture, tSays)
      TestAssertIs "the gamma of a PNG with a screenGamma of" && tGamma, tSays, round(100000 / tGamma)
   end repeat
end TestSettingsScreenGamma

-- What an image that was painted is kept as
on TestSettingsPaintCompression
   local tPixels, tFormat
   _TestReadsBack "paintCompression", "none", "none"
   _MakePicture
   put the imageData of image "Picture" into tPixels
   set the paintCompression to "png"
   set the imageData of image "Picture" to tPixels
   TestAssertIs "png", byte 2 to 4 of the text of image "Picture", "PNG"
   TestAssertIs "   and its own", the paintCompression of image "Picture", "png"
   set the paintCompression to "gif"
   set the imageData of image "Picture" to tPixels
   TestAssertIs "gif", byte 1 to 3 of the text of image "Picture", "GIF"
   TestAssertIs "   and its own", the paintCompression of image "Picture", "gif"
   set the paintCompression to "jpeg"
   set the imageData of image "Picture" to tPixels
   TestAssert "jpeg", byte 1 to 2 of the text of image "Picture" is numToByte(0xFF) & numToByte(0xD8)
   TestAssertIs "   and its own", the paintCompression of image "Picture", "jpeg"
   -- "none" is packed when its data is asked for, and then as "rle" does it
   repeat for each item tFormat in "rle,none"
      set the paintCompression to tFormat
      set the imageData of image "Picture" to tPixels
      TestAssert tFormat, the text of image "Picture" is not empty
      TestAssertIs "   and its own", the paintCompression of image "Picture", "rle"
      TestAssert "   and its pixels are the same", the imageData of image "Picture" is tPixels
   end repeat
end TestSettingsPaintCompression
