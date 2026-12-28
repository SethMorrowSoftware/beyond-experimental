script "CoreEngineOtherPrograms"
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
The words that speak to other programs, with Apple events and in other languages, on
systems that have none of these: they say so, and the script goes on.
*/

-- (A command that says nothing, so that the result is empty after it)
private command __SayNothing
end __SayNothing

private command __AssertRefused pLine, pName, pWhat
   local tError
   try
      do pLine
   catch tError
   end try
   TestAssert pWhat, TestErrorMatches(tError, pName)
end __AssertRefused

on TestSendAndReply
   TestSkipIf "platform", "MacOS"
   __SayNothing
   send "beep" to program "Nobody"
   TestAssertIs "send", the result, "not supported"
   __SayNothing
   reply "yes"
   TestAssertIs "reply", the result, "not supported"
   __SayNothing
   reply "yes" with keyword "data"
   TestAssertIs "reply with a keyword", the result, "not supported"
   __SayNothing
   reply error "no"
   TestAssertIs "reply error", the result, "not supported"
end TestSendAndReply

on TestSendAnEventWithAShortName
   __AssertRefused "send" && quote & "x" & quote && "to program" && quote & "Nobody" & quote && \
         "with" && quote & "dosc" & quote, "EE_SEND_BADEXP", "a class and an id are eight characters"
end TestSendAnEventWithAShortName

-- In LiveCode each of these ends the engine where there are no Apple events
on TestRequest
   TestSkipIf "platform", "MacOS"
   local tIt, tSaid
   request "2 + 2" from program "Nobody"
   put it into tIt
   put the result into tSaid
   TestAssertIs "from a program", tSaid, "not supported"
   TestAssertIs "from a program: it", tIt, empty
   repeat for each item tWhat in "class,data,id,sender,returnId"
      do "request appleEvent" && tWhat & return & "put it into tIt" & return & "put the result into tSaid"
      TestAssertIs tWhat && "of the event", tSaid, "not supported"
      TestAssertIs tWhat && "of the event: it", tIt, empty
   end repeat
   request appleEvent data with keyword "abcd"
   put it into tIt
   TestAssertIs "data with a keyword: it", tIt, empty
end TestRequest

on TestRequestOnAMac
   TestSkipIfNot "platform", "MacOS"
   local tIt
   request "2 + 2" from program "Nobody"
   put it into tIt
   TestAssertIs "from a program", the result, "no such program"
   TestAssertIs "from a program: it", tIt, empty

   -- (What was in memory decided whether a program was looked for at all, and whether
   -- the engine crashed as it gave back what it had not got)
   local tFound
   repeat for each item tName in "Nobody,Zone:Machine:Nobody,:Nobody,No" & numToCodepoint(0x30C6) & "body"
      repeat 5 times
         request "2 + 2" from program tName
         if the result is not "no such program" then
            put "request from" && tName & ":" && the result & return after tFound
         end if
         send "beep 0" to program tName without reply
         if the result is not "no such program" then
            put "send to" && tName & ":" && the result & return after tFound
         end if
      end repeat
   end repeat
   TestAssertIs "a program that does not run", tFound, empty
end TestRequestOnAMac

-- (The system sends the engine an event when it starts. When that had been handled, the
-- words asked about what was left of it, which could end the engine)
on TestRequestWithoutAnEvent
   TestSkipIfNot "platform", "MacOS"
   local tIt
   repeat for each item tWhat in "class,data,id,sender,returnId,data with keyword 'abcd'"
      replace "'" with quote in tWhat
      do "request appleEvent" && tWhat & return & "put it into tIt"
      TestAssertIs tWhat, tIt, "No current Apple event"
   end repeat
end TestRequestWithoutAnEvent

on TestALanguageThatIsNotThere
   __SayNothing
   do "beep" as "no such language"
   TestAssertIs "do", the result, "alternate language not found"
   TestAssertIs "it is not in the list", "no such language" is among the lines of the alternateLanguages, false
   TestAssertIs "asked as a function", alternateLanguages(), the alternateLanguages
end TestALanguageThatIsNotThere
