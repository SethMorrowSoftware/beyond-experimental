script "TestRemoteClientCalls"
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

-- The Remote Client Library (Beyond Remote, experimental) calling a
-- server over HTTP, on every engine these tests run on, Android's
-- included: its other tests (extensions/script-libraries/remoteclient
-- /tests) make no call that is answered, and tools/ci/remote_check.py,
-- which calls a real server engine, runs on the desktops only. The
-- server here is this process: a socket that reads a call and answers
-- as a Beyond Remote server does, to protocol 1 (tools/remote/README.md).
-- What it is sent is kept, so the tests also hold the client to what it
-- sends: the headers, the body, and the sign-in token of the mode
-- "token", which is the mode for a desktop or mobile app.

local sPort, sRequests, sBuffers, sAnswerWith, sAsyncAnswers, sFlaky, sTickStart, sTickId, sLogShown

on TestSetup
   -- a browser's page cannot listen on a socket
   TestSkipIf "platform", "HTML5"
   TestSkipIf "environment", "server"

   if not TestIsInStandalone() then
      send "extensionInitialize" to stack (TestGetEngineRepositoryPath() & "/ide-support/revliburl.livecodescript")
   end if
   start using stack (TestGetEngineRepositoryPath() & "/extensions/script-libraries/jsoncodec/jsoncodec.livecodescript")
   start using stack (TestGetEngineRepositoryPath() & "/extensions/script-libraries/remoteclient/remoteclient.livecodescript")
   put empty into sRequests
   put empty into sBuffers
   put empty into sAnswerWith
   put 0 into sFlaky
   accept connections on port 0 with message "callsServerAccept"
   put it into sPort
   remoteConnect empty
end TestSetup

on TestTeardown
   callsStopTicking
   if sPort is not empty then close socket sPort
   put empty into sPort
   local tName
   repeat for each line tName in remoteConnections()
      remoteDisconnect tName
   end repeat
   remoteConnect empty
   remoteSetTimeout empty
   remoteSetRetries 0
   set the httpHeaders to empty
end TestTeardown

----------------------------------------------------------------------
-- The server

on callsServerAccept pSocket
   TestDiagnostic "server: accepted" && pSocket
   put empty into sBuffers[pSocket]
   read from socket pSocket until crlf & crlf with message "callsServerHead"
end callsServerAccept

on callsServerHead pSocket, pHead
   local tLine, tLength
   put pHead into sBuffers[pSocket]
   put 0 into tLength
   repeat for each line tLine in replaceText(pHead, crlf, return)
      if tLine begins with "Content-Length:" then put word 2 of tLine into tLength
   end repeat
   if tLength > 0 then
      read from socket pSocket for tLength with message "callsServerBody"
   else
      callsServerBody pSocket, empty
   end if
end callsServerHead

on callsServerBody pSocket, pBody
   local tRequest, tAnswer, tCall
   put the number of elements of sRequests + 1 into tCall
   put sBuffers[pSocket] into sRequests[tCall]["head"]
   put pBody into sRequests[tCall]["body"]
   -- a call named "slow" is never answered, and "flaky" not the first time
   if textDecode(pBody, "UTF-8") contains (q("call") & ":" & q("slow")) then
      TestDiagnostic "server: request" && tCall && "(slow) read on" && pSocket & ", not answered"
      exit callsServerBody
   end if
   if textDecode(pBody, "UTF-8") contains (q("call") & ":" & q("flaky")) then
      add 1 to sFlaky
      if sFlaky is 1 then
         TestDiagnostic "server: request" && tCall && "(flaky, the first) read on" && pSocket & ", not answered"
         exit callsServerBody
      end if
      TestDiagnostic "server: request" && tCall && "(flaky" && sFlaky & ") read on" && pSocket & ", answered"
      put "{" & q("v") & ":1," & q("ok") & ":true," & q("result") & ":" & q("at last") & "}" into tAnswer
   else
      put callsAnswer(sRequests[tCall]["head"], textDecode(pBody, "UTF-8")) into tAnswer
   end if
   put textEncode(tAnswer, "UTF-8") into tAnswer
   write "HTTP/1.1 200 OK" & crlf & "Content-Type: application/json" & crlf & \
         "Content-Length:" && the number of bytes of tAnswer & crlf & "Connection: close" & crlf & crlf & tAnswer \
         to socket pSocket
   close socket pSocket
end callsServerBody

-- What a Beyond Remote server answers a call with: status 200 and the
-- error in the body, as the client asks (X-Beyond-Remote-Errors: body)
function callsAnswer pHead, pBody
   if sAnswerWith is not empty then return sAnswerWith
   if pBody contains (quote & "call" & quote & ":" & quote & "remote.hello" & quote) then
      return "{" & q("v") & ":1," & q("ok") & ":true," & q("result") & ":{" & q("app") & ":" & q("Calls") & "}," & \
            q("token") & ":" & q("tok-1") & "}"
   end if
   if pBody contains (quote & "call" & quote & ":" & quote & "quoteFor" & quote) then
      return "{" & q("v") & ":1," & q("ok") & ":true," & q("result") & ":{" & q("total") & ":616.78," & \
            q("lines") & ":[" & q("first") & "," & q("d" & backslash & "u00e9j" & backslash & "u00e0") & "]," & q("gold") & ":true}," & \
            q("token") & ":" & q("tok-2") & "}"
   end if
   return "{" & q("v") & ":1," & q("ok") & ":false," & q("error") & ":{" & q("code") & ":" & q("no_such_call") & "," & \
         q("message") & ":" & q("There is no such call.") & "," & q("status") & ":404}}"
end callsAnswer

-- (JSON's escape of a character is put together where it is used: this
-- file is ASCII)
function q pText
   return quote & pText & quote
end q

function callsUrl
   return "http://127.0.0.1:" & sPort & "/remote.lc"
end callsUrl

function callsHeader pCall, pName
   local tLine
   repeat for each line tLine in replaceText(sRequests[pCall]["head"], crlf, return)
      if toLower(tLine) begins with toLower(pName) & ":" then return word 2 to -1 of tLine
   end repeat
   return empty
end callsHeader

----------------------------------------------------------------------

on TestRemoteClientCallAnswered
   local tHello, tQuote
   remoteConnect callsUrl(), "token"
   put remoteHello() into tHello
   TestDiagnostic "hello:" && remoteError() && remoteErrorMessage()
   TestAssert "the server's hello is answered", remoteError() is empty and tHello["app"] is "Calls"
   TestAssert "the call went as a POST to the page", line 1 of sRequests[1]["head"] begins with "POST /remote.lc HTTP/1."
   TestAssert "the call names the protocol", callsHeader(1, "X-Beyond-Remote") is 1
   TestAssert "the call is JSON", callsHeader(1, "Content-Type") begins with "application/json"
   TestAssert "the call asks for errors in the body", callsHeader(1, "X-Beyond-Remote-Errors") is "body"
   TestAssert "the call asks for a token, not a cookie", callsHeader(1, "X-Beyond-Remote-Auth") is "token" \
         and callsHeader(1, "Cookie") is empty
   TestAssert "the first call has no token to send", callsHeader(1, "X-Beyond-Token") is empty
   TestAssert "the token the server gave is kept", remoteSignInToken() is "tok-1"

   put remoteCall("quoteFor", 250, "gold") into tQuote
   TestDiagnostic "quoteFor:" && remoteError() && remoteErrorMessage()
   TestAssert "a call is answered with its result", remoteError() is empty and tQuote["total"] is 616.78 \
         and tQuote["gold"] is true
   TestAssert "a list in the result is an array by number, its text as it was", \
         tQuote["lines"][1] is "first" and tQuote["lines"][2] is ("d" & numToCodepoint(233) & "j" & numToCodepoint(224))
   TestAssert "the next call sends the token", callsHeader(2, "X-Beyond-Token") is "tok-1"
   TestAssert "the call's body names the call and its parameters", \
         textDecode(sRequests[2]["body"], "UTF-8") is ("{" & q("v") & ":1," & q("call") & ":" & q("quoteFor") & "," & \
         q("params") & ":[250," & q("gold") & "]}")
   TestAssert "a new token from the server replaces the old one", remoteSignInToken() is "tok-2"
   TestAssert "the httpHeaders are left as they were", the httpHeaders is empty
end TestRemoteClientCallAnswered

on TestRemoteClientCallRefused
   local tValue
   remoteConnect callsUrl(), "token"
   put remoteCall("notThere") into tValue
   TestAssert "a call the server refuses gives nothing", tValue is empty
   TestAssert "and its error is the server's code", remoteError() is "no_such_call"
   TestAssert "and the server's words", remoteErrorMessage() is "There is no such call."
   put remoteErrorInfo() into tValue
   TestAssert "and the status the server named", tValue["status"] is 404
end TestRemoteClientCallRefused

on TestRemoteClientNotAServer
   local tValue
   remoteConnect callsUrl(), "token"
   put "<html>Not Found</html>" into sAnswerWith
   put remoteCall("quoteFor", 1) into tValue
   TestAssert "an answer that is not a Beyond Remote server's gives nothing", tValue is empty
   TestAssert "and is said to be a bad answer", remoteError() is "bad_answer"
   put "{" & q("v") & ":2," & q("ok") & ":true," & q("result") & ":1}" into sAnswerWith
   put remoteCall("quoteFor", 1) into tValue
   TestAssert "another protocol's answer is a bad answer too", tValue is empty and remoteError() is "bad_answer"
end TestRemoteClientNotAServer

-- What the server gives as a token goes out again as a header's value:
-- one with a line break in it would add lines of the server's choosing
-- to every later request, and is not taken (a security review, 2026-12-11)
on TestRemoteClientTokenWithALineBreak
   local tValue, tCall, tHead
   remoteConnect callsUrl(), "token"
   get remoteHello()
   TestAssert "a plain token is kept", remoteSignInToken() is "tok-1"
   put "{" & q("v") & ":1," & q("ok") & ":true," & q("result") & ":1," & q("token") & ":" & \
         q("evil" & backslash & "r" & backslash & "nX-Evil: 1") & "}" into sAnswerWith
   put remoteCall("quoteFor", 1) into tValue
   TestAssert "the call is answered", tValue is 1 and remoteError() is empty
   TestAssert "a token with a line break in it is not taken", remoteSignInToken() is "tok-1"
   put empty into sAnswerWith
   put remoteCall("quoteFor", 1) into tValue
   put the number of elements of sRequests into tCall
   put sRequests[tCall]["head"] into tHead
   TestAssert "and no line of its choosing goes out", not (tHead contains "X-Evil") and callsHeader(tCall, "X-Beyond-Token") is "tok-1"

   remoteSetSignInToken "kept" & return & "X-Evil: 2"
   TestAssert "a kept token with a line break in it is no token", remoteSignInToken() is empty
   remoteSetSignInToken "kept-0123456789abcdef"
   TestAssert "a kept plain token is set", remoteSignInToken() is "kept-0123456789abcdef"
end TestRemoteClientTokenWithALineBreak

on connectWithALineBreak
   remoteConnect "http://127.0.0.1:" & sPort & "/remote.lc" & return & "X-Evil: 3", "token"
end connectWithALineBreak

on TestRemoteClientAddressWithALineBreak
   TestAssertThrow "an address with a line break in it is refused", "connectWithALineBreak", the long id of me, empty
end TestRemoteClientAddressWithALineBreak

on TestRemoteClientNobodyListening
   local tValue, tUrl
   put callsUrl() into tUrl
   close socket sPort
   put empty into sPort
   remoteConnect tUrl, "token"
   put remoteCall("quoteFor", 1) into tValue
   TestDiagnostic "nobody listening:" && remoteError() && remoteErrorMessage()
   TestAssert "a call to a port nothing listens on gives nothing", tValue is empty
   TestAssert "and an error of the network or of the answer, not a script error", \
         remoteError() is among the items of "network,bad_answer"
   TestAssert "and words a user can be shown", \
         remoteError() is not "network" or remoteErrorMessage() begins with "The server could not be reached"
end TestRemoteClientNobodyListening

----------------------------------------------------------------------
-- Connections of their own (remoteConnect's third parameter)

function callsPath pCall
   return word 2 of line 1 of sRequests[pCall]["head"]
end callsPath

on TestRemoteClientNamedConnections
   local tValue
   TestAssert "at first the default connection is in use", remoteConnection() is empty and remoteConnections() is empty
   remoteConnect callsUrl() & "?a", "token", "shop"
   TestAssert "a named connection is in use once made", remoteConnection() is "shop"
   get remoteHello()
   TestAssert "its call goes to its own page", callsPath(1) is "/remote.lc?a"
   TestAssert "it keeps its own sign-in", remoteSignInToken() is "tok-1"

   remoteConnect callsUrl() & "?b", "token", "desk.2"
   TestAssert "a second one is in use once made", remoteConnection() is "desk.2"
   TestAssert "and has no sign-in of the first", remoteSignInToken() is empty
   put remoteCall("quoteFor", 1) into tValue
   TestAssert "its call goes to its page, with no token", callsPath(2) is "/remote.lc?b" \
         and callsHeader(2, "X-Beyond-Token") is empty and tValue["total"] is 616.78
   TestAssert "the token its server gave is its own", remoteSignInToken() is "tok-2"

   remoteUseConnection "shop"
   TestAssert "the first is chosen again", remoteConnection() is "shop" and remoteSignInToken() is "tok-1"
   get remoteCall("quoteFor", 1)
   TestAssert "and its call goes to its page with its token", callsPath(3) is "/remote.lc?a" \
         and callsHeader(3, "X-Beyond-Token") is "tok-1"
   TestAssert "both are listed", remoteConnections() is among the items of ("shop" & return & "desk.2,desk.2" & return & "shop") \
         and the number of lines of remoteConnections() is 2

   remoteUseConnection empty
   TestAssert "the default connection is chosen with no name", remoteConnection() is empty
   put remoteCall("quoteFor", 1) into tValue
   TestAssert "and it names no server, as before", tValue is empty and remoteError() is "not_connected"
   TestAssert "nothing was sent for it", the number of elements of sRequests is 3

   remoteConnect callsUrl(), "token"
   TestAssert "remoteConnect with no name makes the default one in use", remoteConnection() is empty
   get remoteHello()
   TestAssert "its call goes to its page", callsPath(4) is "/remote.lc" and callsHeader(4, "X-Beyond-Token") is empty
   remoteUseConnection "desk.2"
   TestAssert "the named ones were left as they were", remoteSignInToken() is "tok-2"

   remoteDisconnect "desk.2"
   TestAssert "a connection forgotten is not listed", remoteConnections() is "shop"
   TestAssert "and calls go to the default one after it", remoteConnection() is empty and remoteSignInToken() is "tok-1"
   remoteDisconnect "nothing.here"
   TestAssert "forgetting a name that is no connection's does nothing", remoteConnections() is "shop"
end TestRemoteClientNamedConnections

on connectWithABadName
   remoteConnect callsUrl(), "token", "no spaces"
end connectWithABadName

on useAMissingConnection
   remoteUseConnection "not.made"
end useAMissingConnection

on TestRemoteClientConnectionNames
   TestAssertThrow "a name with a space is refused", "connectWithABadName", the long id of me, empty
   TestAssertThrow "a connection never made cannot be chosen", "useAMissingConnection", the long id of me, empty
   TestAssert "and nothing was made", remoteConnections() is empty and remoteConnection() is empty
end TestRemoteClientConnectionNames

on callsAsyncAnswer pId, pValue, pCode, pMessage
   put pValue["total"] & "," & pCode into sAsyncAnswers[pId]
end callsAsyncAnswer

function callsAsyncDone pCount
   return the number of elements of sAsyncAnswers >= pCount
end callsAsyncDone

on TestRemoteClientAsyncKeepsItsConnection
   local tA, tB, tStart
   put empty into sAsyncAnswers
   remoteConnect callsUrl() & "?a", "token", "shop"
   remoteCallAsync "quoteFor", "callsAsyncAnswer", the long id of me, 1
   put the result into tA
   remoteConnect callsUrl() & "?b", "token", "desk"
   remoteCallAsync "quoteFor", "callsAsyncAnswer", the long id of me, 2
   put the result into tB
   put the milliseconds into tStart
   repeat until callsAsyncDone(2) or the milliseconds - tStart > 10000
      wait 20 milliseconds with messages
   end repeat
   TestAssert "both calls were answered", sAsyncAnswers[tA] is "616.78," and sAsyncAnswers[tB] is "616.78,"
   TestAssert "each went to the connection in use when it was made", \
         callsPath(1) is "/remote.lc?a" and callsPath(2) is "/remote.lc?b"
   remoteUseConnection "shop"
   TestAssert "the answer's token is kept by its own connection", remoteSignInToken() is "tok-2"
end TestRemoteClientAsyncKeepsItsConnection

-- remoteConnect with no name takes back the calls queued for the default
-- connection, as it always did, and leaves those of named ones
on TestRemoteClientConnectTakesBackItsQueue
   local tA, tB, tStart
   put empty into sAsyncAnswers
   remoteConnect callsUrl() & "?a", "token", "shop"
   remoteCallAsync "quoteFor", "callsAsyncAnswer", the long id of me, 1
   put the result into tA
   remoteConnect callsUrl() & "?d", "token"
   remoteCallAsync "quoteFor", "callsAsyncAnswer", the long id of me, 2
   put the result into tB
   remoteConnect callsUrl() & "?d", "token"
   TestAssert "the default one's call is taken back", not remoteCancel(tB)
   put the milliseconds into tStart
   repeat until callsAsyncDone(1) or the milliseconds - tStart > 10000
      wait 20 milliseconds with messages
   end repeat
   wait 100 milliseconds with messages
   TestAssert "the named one's call still went", sAsyncAnswers[tA] is "616.78," and callsPath(1) is "/remote.lc?a"
   TestAssert "and only it", the number of elements of sRequests is 1 and sAsyncAnswers[tB] is empty
end TestRemoteClientConnectTakesBackItsQueue

----------------------------------------------------------------------
-- A timeout and retries (remoteSetTimeout, remoteSetRetries)

on TestRemoteClientTimeout
   local tStart, tValue, tInterval
   callsStartTicking
   put the socketTimeoutInterval into tInterval
   remoteConnect callsUrl(), "token"
   TestAssert "no timeout of its own at first", remoteTimeout() is empty and remoteRetries() is 0
   remoteSetTimeout 1
   TestAssert "a timeout is set", remoteTimeout() is 1
   put the milliseconds into tStart
   callsStep "before slow", tStart
   put remoteCall("slow") into tValue
   callsStep "after slow", tStart
   TestDiagnostic "slow:" && remoteError() && remoteErrorMessage() && (the milliseconds - tStart) & "ms"
   TestAssert "a call the server does not answer gives up", tValue is empty and remoteError() is "timeout"
   TestAssert "in about the time set", the milliseconds - tStart < 6000
   TestAssert "with words a user can be shown", remoteErrorMessage() is "The server did not answer in time."
   TestAssert "the engine's socketTimeoutInterval is put back", the socketTimeoutInterval is tInterval
   TestAssert "it was sent once", the number of elements of sRequests is 1
   callsStep "before quoteFor", tStart
   put remoteCall("quoteFor", 1) into tValue
   callsStep "after quoteFor", tStart
   TestAssert "a call answered in time is answered", tValue["total"] is 616.78 and remoteError() is empty
   remoteConnect callsUrl(), "token"
   TestAssert "remoteConnect keeps the timeout", remoteTimeout() is 1
   remoteConnect callsUrl(), "token", "other"
   TestAssert "another connection has its own", remoteTimeout() is empty
   remoteUseConnection empty
   remoteSetTimeout empty
   TestAssert "the timeout is taken away with empty", remoteTimeout() is empty
end TestRemoteClientTimeout

-- One line of the log for a step of a test that calls a server that
-- may not answer: how long since pStart, the error, how many requests
-- the server read, the engine's open sockets and pending messages. A
-- run that hangs still shows the last step it reached.
command callsStep pLabel, pStart
   local tSockets
   callsShowLibUrlLog
   put the openSockets into tSockets
   replace return with ", " in tSockets
   TestDiagnostic pLabel & ":" && (the milliseconds - pStart) & "ms" && \
         "error:" && remoteError() && "requests:" && the number of elements of sRequests && \
         "sockets:" && tSockets && "pending:" && the number of lines of the pendingMessages
end callsStep

-- A line in the log every two seconds while a test that may hang runs:
-- if the lines go on during a hang, the engine's loop is alive and only
-- the call's timeout is missing; if they stop, the engine is stuck.
command callsStartTicking
   put the milliseconds into sTickStart
   callsStartLibUrlLog
   callsTick
end callsStartTicking

-- The names of the pending messages, and how many there are.
function callsPendingNames
   local tLine, tNames
   repeat for each line tLine in the pendingMessages
      put item 3 of tLine & " " after tNames
   end repeat
   return the number of lines of the pendingMessages && "(" & word 1 to -1 of tNames & ")"
end callsPendingNames

-- libURL's own log (libUrlSetLogField) goes into a field of a stack of
-- the test's, and each new line of it into the test's log as a step or
-- a tick comes: what libURL did, and whether a socket timeout reached it.
command callsStartLibUrlLog
   local tWas
   put the defaultStack into tWas
   if there is no stack "RemoteClientCallsLog" then
      create invisible stack "RemoteClientCallsLog"
      set the defaultStack to "RemoteClientCallsLog"
      create field "log"
   end if
   put empty into field "log" of stack "RemoteClientCallsLog"
   put 0 into sLogShown
   libUrlSetLogField the long id of field "log" of stack "RemoteClientCallsLog"
   set the defaultStack to tWas
end callsStartLibUrlLog

command callsShowLibUrlLog
   local tText, tLine
   if there is no field "log" of stack "RemoteClientCallsLog" then exit callsShowLibUrlLog
   put field "log" of stack "RemoteClientCallsLog" into tText
   if the number of chars of tText <= sLogShown then exit callsShowLibUrlLog
   put char sLogShown + 1 to -1 of tText into tText
   add the number of chars of tText to sLogShown
   repeat for each line tLine in tText
      if tLine is not empty then TestDiagnostic "libURL:" && tLine
   end repeat
end callsShowLibUrlLog

on callsTick
   local tSockets
   put the openSockets into tSockets
   replace return with ", " in tSockets
   if sTickStart is not empty and the milliseconds - sTickStart > 0 then
      callsShowLibUrlLog
      TestDiagnostic "tick:" && (the milliseconds - sTickStart) & "ms sockets:" && tSockets && \
            "socketTimeoutInterval:" && the socketTimeoutInterval && "pending:" && callsPendingNames()
   end if
   send "callsTick" to me in 2 seconds
   put the result into sTickId
end callsTick

command callsStopTicking
   callsShowLibUrlLog
   libUrlSetLogField empty
   if sTickId is not empty then cancel sTickId
   put empty into sTickId
   put empty into sTickStart
end callsStopTicking

-- The pending messages, each with the seconds until it is due.
command callsPending pLabel
   local tLine
   repeat for each line tLine in the pendingMessages
      TestDiagnostic pLabel & ":" && item 3 of tLine && "to" && item 4 of tLine && \
            "in" && round(item 2 of tLine - the long seconds, 3) & "s"
   end repeat
end callsPending

on TestRemoteClientRetries
   local tValue, tStart
   callsStartTicking
   remoteConnect callsUrl(), "token"
   remoteSetTimeout 1

   -- first by hand, step by step, what a retry does: a call that gets no
   -- answer, the wait before the next try, and the next try
   put the milliseconds into tStart
   remoteSetRetries 0
   callsStep "by hand, before the first try", tStart
   put remoteCall("flaky") into tValue
   callsStep "by hand, after the first try", tStart
   TestAssert "by hand: a call that got no answer gives up", tValue is empty and remoteError() is "timeout"
   callsPending "by hand, pending before the wait"
   wait 0 milliseconds with messages
   callsStep "by hand, after the wait", tStart
   put remoteCall("flaky") into tValue
   callsStep "by hand, after the second try", tStart
   TestAssert "by hand: the same call sent again is answered", tValue is "at last" and remoteError() is empty
   TestAssert "by hand: two requests in all", the number of elements of sRequests is 2

   -- then the same, done by the library
   put empty into sRequests
   put 0 into sFlaky
   put the milliseconds into tStart
   remoteSetRetries 2, 0
   TestAssert "the retries are set", remoteRetries() is 2
   callsStep "retries, before the call", tStart
   put remoteCall("flaky") into tValue
   callsStep "retries, after the call", tStart
   TestDiagnostic "flaky:" && remoteError() && remoteErrorMessage()
   TestAssert "a call that got no answer is sent again, and answered", tValue is "at last" and remoteError() is empty
   TestAssert "twice in all", the number of elements of sRequests is 2

   put empty into sRequests
   callsStep "retries, before slow", tStart
   put remoteCall("slow") into tValue
   callsStep "retries, after slow", tStart
   TestAssert "a call never answered is tried as many times as set, and more", \
         tValue is empty and remoteError() is "timeout" and the number of elements of sRequests is 3

   put empty into sRequests
   callsStep "retries, before notThere", tStart
   put remoteCall("notThere") into tValue
   callsStep "retries, after notThere", tStart
   TestAssert "a call the server answered with an error is not sent again", \
         remoteError() is "no_such_call" and the number of elements of sRequests is 1

   put empty into sRequests
   remoteSetRetries 2, 0, "quoteFor, flaky"
   callsStep "retries, before slow not retried", tStart
   put remoteCall("slow") into tValue
   callsStep "retries, after slow not retried", tStart
   TestAssert "a call not named among those to retry is sent once", \
         remoteError() is "timeout" and the number of elements of sRequests is 1

   remoteSetRetries 0
   TestAssert "no retries", remoteRetries() is 0
end TestRemoteClientRetries

on retriesTooMany
   remoteSetRetries 11
end retriesTooMany

on retriesBadCall
   remoteSetRetries 1, 0, "quoteFor" & return & "x"
end retriesBadCall

on timeoutNotANumber
   remoteSetTimeout "soon"
end timeoutNotANumber

on TestRemoteClientOptionsRefused
   TestAssertThrow "more than ten retries are refused", "retriesTooMany", the long id of me, empty
   TestAssertThrow "a name that is no handler's is refused", "retriesBadCall", the long id of me, empty
   TestAssertThrow "a timeout that is not a number is refused", "timeoutNotANumber", the long id of me, empty
end TestRemoteClientOptionsRefused
