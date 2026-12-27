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
   TestSkipIf "platform", "mac"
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
   TestSkipIf "platform", "mac"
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

on TestRequestWithoutAnEvent
   TestSkipIfNot "platform", "mac"
   request appleEvent class
   TestAssertIs "it", it, "No current Apple event"
end TestRequestWithoutAnEvent

on TestALanguageThatIsNotThere
   __SayNothing
   do "beep" as "no such language"
   TestAssertIs "do", the result, "alternate language not found"
   TestAssertIs "it is not in the list", "no such language" is among the lines of the alternateLanguages, false
   TestAssertIs "asked as a function", alternateLanguages(), the alternateLanguages
end TestALanguageThatIsNotThere
