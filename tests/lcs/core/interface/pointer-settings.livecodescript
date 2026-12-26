script "CoreInterfacePointerSettings"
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
The settings of the interface that the system or the engine itself sets too:
what counts as a double click and as a drag, how often the caret blinks and
idle is sent, how fast drags go, and what the arrow keys do in fields. What each
begins as, what it takes and gives back, and what it does where a script can see
it. (The others are in interface-settings.livecodescript, and what the
relayerGroupedControls does is in relayer.livecodescript.)
*/

constant kStack = "PointerSettingsTest"
constant kNumbers = "doubleClickDelta,doubleClickInterval,dragDelta,blinkRate,idleRate,dragSpeed,extendKey"
constant kSwitches = "relayerGroupedControls,textArrows,screenNoPixmaps,lowResolutionTimers"

local sBefore, sIdles, sPending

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
   local tName
   repeat for each item tName in (kNumbers & comma & kSwitches)
      put _Setting(tName) into sBefore[tName]
   end repeat
   put empty into sPending
   put 0 into sIdles
end TestSetup

on TestTeardown
   local tName
   repeat for each item tName in (kNumbers & comma & kSwitches)
      get _Set(tName, sBefore[tName])
   end repeat
   if there is a stack kStack then
      delete stack kStack
   end if
end TestTeardown

private command _MakeStack
   create invisible stack kStack
   set the rect of stack kStack to 100,100,400,300
   set the defaultStack to kStack
   go invisible stack kStack
end _MakeStack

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

on TestPointerSettingsBegin
   _TestBegins "doubleClickDelta", 4
   _TestBegins "idleRate", 200
   _TestBegins "idleTicks", 12
   _TestBegins "dragSpeed", 0
   _TestBegins "extendKey", 5
   _TestBegins "relayerGroupedControls", false
   _TestBegins "textArrows", true
   _TestBegins "screenNoPixmaps", false
   _TestBegins "lowResolutionTimers", false
   if the platform is not "Win32" then
      _TestBegins "dragDelta", 4
   end if
   -- (Windows and macOS have settings for these)
   if the platform is not among the items of "Win32,MacOS" or the environment is "server" then
      _TestBegins "doubleClickInterval", 250
      _TestBegins "blinkRate", 600
   end if
end TestPointerSettingsBegin

on TestPointerSettingsNumbers
   local tName, tLeast
   repeat for each item tName in kNumbers
      put 0 into tLeast
      if tName is among the items of "blinkRate,idleRate" then
         -- (milliseconds, of which there is always one)
         put 1 into tLeast
      end if
      _TestReadsBack tName, 3, 3
      _TestReadsBack tName, 40000, 40000
      _TestReadsBack tName, 2.6, 3
      _TestReadsBack tName, 0, tLeast
      _TestReadsBack tName, 7, 7
      _TestReadsBack tName, -5, tLeast
      _TestRefuses tName, "nine"
   end repeat
end TestPointerSettingsNumbers

-- The idleTicks are the idleRate in sixtieths of a second
on TestPointerSettingsIdleTicks
   set the idleTicks to 60
   TestAssertIs "the idleRate of 60 ticks", the idleRate, 1000
   set the idleTicks to 1
   TestAssertIs "the idleRate of 1 tick", the idleRate, 16
   TestAssertIs "which is less than a tick", the idleTicks, 0
   set the idleTicks to 0
   TestAssertIs "the idleRate of 0 ticks", the idleRate, 1
   set the idleRate to 500
   TestAssertIs "the idleTicks of 500 milliseconds", the idleTicks, 30
end TestPointerSettingsIdleTicks

on TestPointerSettingsTrueOrFalse
   local tName, tValue
   repeat for each item tName in kSwitches
      repeat for each item tValue in "true,false,true"
         _TestReadsBack tName, tValue, tValue
         _TestRefuses tName, "sometimes"
         _TestRefuses tName, empty
      end repeat
   end repeat
end TestPointerSettingsTrueOrFalse

----------------------------------------------------------------
-- What they do

-- The dragSpeed lasts as long as the message that a script sets it in: another
-- that comes in the meantime has none, and leaves it as it was
on TestPointerSettingsDragSpeed
   set the dragSpeed to 500
   send "psPending" to me in 0 milliseconds
   repeat 100 times
      if sPending is not empty then exit repeat
      wait 10 milliseconds with messages
   end repeat
   TestAssertIs "another message begins with no dragSpeed", sPending, 0
   TestAssertIs "and leaves this one's as it was", the dragSpeed, 500
end TestPointerSettingsDragSpeed

on psPending
   put the dragSpeed into sPending
   set the dragSpeed to 99
end psPending

-- How often a card is told that nothing goes on
on TestPointerSettingsIdleRate
   local tOften, tSeldom
   TestSkipIf "environment", "server"
   _MakeStack
   set the script of card 1 of stack kStack to "on idle" & return & "send" && quote & "psIdle" & quote && "to stack" && quote & the short name of me & quote & return & "end idle"
   put _Idles(20) into tOften
   put _Idles(20000) into tSeldom
   TestDiagnostic "idle was sent" && tOften && "times and" && tSeldom && "times"
   TestAssert "a short idleRate sends idle more often than a long one", tOften > tSeldom + 5
end TestPointerSettingsIdleRate

on psIdle
   add 1 to sIdles
end psIdle

private function _Idles pRate
   set the idleRate to pRate
   -- (the one that is on its way comes at the rate before)
   wait 300 milliseconds with messages
   put 0 into sIdles
   wait 400 milliseconds with messages
   return sIdles
end _Idles
