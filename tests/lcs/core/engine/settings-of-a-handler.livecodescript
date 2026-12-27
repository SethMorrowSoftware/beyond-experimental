script "CoreEngineSettingsOfAHandler"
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
Settings of the handler that runs, and value() and "stop using" with an object or its
name.
*/

on TestTeardown
   if there is a stack "HandlerLibrary" then delete stack "HandlerLibrary"
end TestTeardown

private command __AssertRefused pLine, pName, pWhat
   local tError
   try
      do pLine
   catch tError
   end try
   TestAssert pWhat, TestErrorMatches(tError, pName)
end __AssertRefused

on TestNumberFormatIsRead
   -- as it was set, but for what does not count
   TestAssertIs "at first", the numberFormat, "0.######"
   set the numberFormat to "0.000"
   TestAssertIs "forced places", the numberFormat, "0.000"
   TestAssertIs "forced places in use", 1 / 3 & empty, "0.333"
   set the numberFormat to "00.0#"
   TestAssertIs "a width, and a place that may be", the numberFormat, "00.0#"
   TestAssertIs "a width in use", 1.5 & empty, "1.5"
   -- (without a dot the last place is left out when it is read)
   set the numberFormat to "00"
   TestAssertIs "two places in use", 7 / 2 - 0.5 & empty, "03"
   TestAssertIs "two places", the numberFormat, "0"
   set the numberFormat to "0"
   TestAssertIs "one place", the numberFormat, empty
end TestNumberFormatIsRead

on TestTheNumberFormatIsTheHandlers
   set the numberFormat to "0.00"
   __SetNoFormat
   TestAssertIs "it is as it was", the numberFormat, "0.00"
end TestTheNumberFormatIsTheHandlers

private command __SetNoFormat
   TestAssertIs "another handler has its own", the numberFormat, "0.######"
   set the numberFormat to "0"
end __SetNoFormat

on TestUseSystemDateAndUseUnicode
   TestAssertIs "useSystemDate at first", the useSystemDate, false
   set the useSystemDate to true
   TestAssertIs "useSystemDate set", the useSystemDate, true
   set the useSystemDate to false
   TestAssertIs "useUnicode at first", the useUnicode, false
   TestAssertIs "a number of a letter", charToNum("A"), 65
   set the useUnicode to true
   TestAssertIs "useUnicode set", the useUnicode, true
   TestAssertIs "a character is two bytes then", numToChar(955), textEncode(numToCodepoint(955), "UTF-16")
   set the useUnicode to false
end TestUseSystemDateAndUseUnicode

on TestStackLimit
   TestAssert "stackLimit", the stackLimit > 0
   TestAssertIs "the effective one", the effective stackLimit, the stackLimit
end TestStackLimit

on TestLongTicks
   local tLong, tShort
   put the ticks into tShort
   put the long ticks into tLong
   TestAssert "a part of a tick", tLong is a number and tLong >= tShort
   TestAssert "the same moment", tLong - tShort < 600
end TestLongTicks

on TestStopUsingByName
   create invisible stack "HandlerLibrary"
   set the script of stack "HandlerLibrary" to "function handlerLibraryAnswer" & return & "return 42" & \
         return & "end handlerLibraryAnswer"
   start using stack "HandlerLibrary"
   TestAssertIs "in use", value("handlerLibraryAnswer()"), 42
   stop using "HandlerLibrary"
   TestAssert "by its name", "HandlerLibrary" is not among the lines of the stacksInUse
   __AssertRefused "stop using" && quote & "Nobody" & quote, "EE_START_BADTARGET", "a stack that is not there"
end TestStopUsingByName

on TestValueOfAnObject
   create invisible stack "HandlerLibrary"
   set the defaultStack to "HandlerLibrary"
   create button "B"
   set the script of button "B" to "function whoAnswers" & return & "return the short name of me" & \
         return & "end whoAnswers"
   TestAssertIs "an object", value("whoAnswers()", button "B"), "B"
   TestAssertIs "me", value("the short name of me", button "B"), "B"
   TestAssertIs "an object by its id", value("whoAnswers()", the long id of button "B"), "B"
   __AssertRefused "get value(" & quote & "1" & quote & "," & quote & "Nobody" & quote & ")", \
         "EE_CHUNK_BADOBJECTEXP", "an object that is not there"
end TestValueOfAnObject
