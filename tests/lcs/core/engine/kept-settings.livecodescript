script "CoreEngineKeptSettings"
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
Settings that the engine only keeps: a script sets one and reads it back, and
nothing else comes of it. What most of them were for is gone (HyperCard's blind
typing, the X server's shared memory, the sound card's channels, QuickTime's
idle rate), but old stacks still set them and read them. So what each begins
as, and what a script reads back, stay what they were in LiveCode's engines.
*/

private function _Setting pName
   local tValue
   do "put the" && pName && "into tValue"
   return tValue
end _Setting

-- The error of setting it, empty when it was set
private function _Set pName, pValue
   local tError
   try
      do "set the" && pName && "to pValue"
   catch tError
   end try
   return tError
end _Set

-- What it begins as: in a standalone (the web's, Android's) the tests share
-- one engine, and another may have set it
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

private command _TestTrueOrFalse pName, pBegins
   local tBefore, tValue
   put _Setting(pName) into tBefore
   _TestBegins pName, pBegins
   repeat for each item tValue in "true,false,true"
      _TestReadsBack pName, tValue, tValue
      _TestRefuses pName, "sometimes"
      _TestRefuses pName, empty
      _TestRefuses pName, 1
   end repeat
   get _Set(pName, tBefore)
end _TestTrueOrFalse

on TestKeptTrueOrFalseSettings
   _TestTrueOrFalse "blindTyping", true
   _TestTrueOrFalse "powerKeys", true
   _TestTrueOrFalse "longWindowTitles", false
   _TestTrueOrFalse "pointerFocus", true
   _TestTrueOrFalse "dontUseNS", false
   _TestTrueOrFalse "screenSharedMemory", false
   _TestTrueOrFalse "screenVCSharedMemory", false
end TestKeptTrueOrFalseSettings

-- A whole number from 0 (or pLeast) to 65535
private command _TestNumber pName, pBegins, pLeast
   local tBefore
   put _Setting(pName) into tBefore
   _TestBegins pName, pBegins
   _TestReadsBack pName, 3, 3
   _TestReadsBack pName, 65535, 65535
   _TestReadsBack pName, 2.6, 3
   _TestReadsBack pName, 0, pLeast
   _TestReadsBack pName, 7, 7
   _TestReadsBack pName, -5, pLeast
   _TestReadsBack pName, 8, 8
   _TestReadsBack pName, empty, pLeast
   _TestReadsBack pName, 9, 9
   _TestRefuses pName, 65536
   _TestRefuses pName, "nine"
   get _Set(pName, tBefore)
end _TestNumber

on TestKeptNumbers
   _TestNumber "revRuntimeBehaviour", 0, 0
   _TestNumber "scriptTextSize", 0, 0
   _TestNumber "soundChannel", 0, 0
   _TestNumber "userLevel", 8, 0
   -- (milliseconds, of which there is always one)
   _TestNumber "qtIdleRate", 50, 1
end TestKeptNumbers

private command _TestText pName, pBegins
   local tBefore
   put _Setting(pName) into tBefore
   _TestBegins pName, pBegins
   _TestReadsBack pName, "Courier", "Courier"
   _TestReadsBack pName, "a b" & tab & "c:d", "a b" & tab & "c:d"
   _TestReadsBack pName, numToCodepoint(0x65E5) & numToCodepoint(0x1F600), numToCodepoint(0x65E5) & numToCodepoint(0x1F600)
   _TestReadsBack pName, empty, empty
   get _Set(pName, tBefore)
end _TestText

on TestKeptTexts
   local tPlayer
   -- (the X11 engine's player of video clips)
   if the platform is "Linux" and the environment is not "server" then put "xanim" into tPlayer
   _TestText "vcPlayer", tPlayer
   _TestText "scriptTextFont", empty
end TestKeptTexts

-- The userModify can be set, and is always true
on TestUserModifyIsAlwaysTrue
   TestAssertIs "the userModify begins as true", the userModify, true
   _TestReadsBack "userModify", false, true
   _TestReadsBack "userModify", true, true
   _TestRefuses "userModify", "sometimes"
end TestUserModifyIsAlwaysTrue

-- The lzwKey took a key that let MetaCard write GIF files packed by LZW,
-- whose patents have ended. It takes any text, and is always empty
on TestLzwKeyIsAlwaysEmpty
   TestAssertIs "the lzwKey begins as empty", the lzwKey, empty
   -- (eight characters whose numbers add up to 800: a key)
   _TestReadsBack "lzwKey", "dddddddd", empty
   _TestReadsBack "lzwKey", "dddddddc", empty
   _TestReadsBack "lzwKey", "key", empty
   _TestReadsBack "lzwKey", empty, empty
end TestLzwKeyIsAlwaysEmpty

-- Each takes any value, and keeps its own
private command _TestKeepsItsOwn pName, pOwn
   local tValue, tArray, tError
   TestAssertIs "the" && pName && "is" && pOwn, _Setting(pName), pOwn
   repeat for each item tValue in "true,false,,sometimes,1"
      _TestReadsBack pName, tValue, pOwn
   end repeat
   put "value" into tArray["key"]
   put _Set(pName, tArray) into tError
   TestAssertIs "the" && pName && "is set to an array", tError, empty
   TestAssertIs "   and is" && pOwn, _Setting(pName), pOwn
end _TestKeepsItsOwn

-- Reading or setting any of the next seven was an error from LiveCode 7 on

-- For the scripts of SuperCard, where they did something
on TestSuperCardSettings
   _TestKeepsItsOwn "editScripts", true
   _TestKeepsItsOwn "allowKeyInField", true
   _TestKeepsItsOwn "allowFieldRedraw", false
   _TestKeepsItsOwn "remapColor", true
   -- Whether the screen has colors: an engine without windows has no screen
   _TestKeepsItsOwn "colorWorld", the screenDepth > 1
end TestSuperCardSettings

on TestColorTableSettings
   _TestTrueOrFalse "lockColorMap", false
   _TestTrueOrFalse "privateColors", false

   local tBefore
   put the lockColorMap into tBefore
   lock colorMap
   TestAssertIs "lock colorMap sets the lockColorMap", the lockColorMap, true
   unlock colorMap
   TestAssertIs "unlock colorMap sets it to false", the lockColorMap, false
   set the lockColorMap to tBefore
end TestColorTableSettings

-- The ftpProxy, a host and a port
on TestFtpProxy
   local tBefore
   put the ftpProxy into tBefore
   _TestBegins "ftpProxy", empty
   _TestReadsBack "ftpProxy", "proxy.example.com:8080", "proxy.example.com:8080"
   _TestReadsBack "ftpProxy", "10.0.0.1:21", "10.0.0.1:21"
   _TestReadsBack "ftpProxy", empty, empty
   set the ftpProxy to tBefore
end TestFtpProxy
