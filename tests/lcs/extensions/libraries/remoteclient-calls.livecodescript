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

local sPort, sRequests, sBuffers, sAnswerWith, sAsyncAnswers, sFlaky
-- answers for the requests to come, each given once, in their order
local sAnswerQueue
-- the status line of the answers, where it is not "200 OK"
local sStatusWith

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
   put empty into sStatusWith
   put empty into sAnswerQueue
   put 0 into sFlaky
   accept connections on port 0 with message "callsServerAccept"
   put it into sPort
   remoteConnect empty
end TestSetup

on TestTeardown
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
      if sAnswerWith is not empty or sAnswerQueue is not empty then
         put callsAnswer(sRequests[tCall]["head"], textDecode(pBody, "UTF-8")) into tAnswer
      else
         put "{" & q("v") & ":1," & q("ok") & ":true," & q("result") & ":" & q("at last") & "}" into tAnswer
      end if
   else
      put callsAnswer(sRequests[tCall]["head"], textDecode(pBody, "UTF-8")) into tAnswer
   end if
   put textEncode(tAnswer, "UTF-8") into tAnswer
   write "HTTP/1.1" && callsStatus() & crlf & "Content-Type: application/json" & crlf & \
         "Content-Length:" && the number of bytes of tAnswer & crlf & "Connection: close" & crlf & crlf & tAnswer \
         to socket pSocket
   close socket pSocket
end callsServerBody

-- The status line of the answers: 200, or what a test asks for
function callsStatus
   if sStatusWith is empty then return "200 OK"
   return sStatusWith
end callsStatus

-- What a Beyond Remote server answers a call with: status 200 and the
-- error in the body, as the client asks (X-Beyond-Remote-Errors: body)
function callsAnswer pHead, pBody
   local tNext
   if sAnswerQueue is not empty then
      put line 1 of sAnswerQueue into tNext
      delete line 1 of sAnswerQueue
      return tNext
   end if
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

-- An answer with a result, and one with an error, as a server writes them
function callsOk pResultJSON
   return "{" & q("v") & ":1," & q("ok") & ":true," & q("result") & ":" & pResultJSON & "}"
end callsOk

function callsNot pStatus, pCode, pMessage
   return "{" & q("v") & ":1," & q("ok") & ":false," & q("error") & ":{" & q("status") & ":" & pStatus & "," & \
         q("code") & ":" & q(pCode) & "," & q("message") & ":" & q(pMessage) & "}}"
end callsNot

-- The answer to a request of several calls: the answers to each, with commas
function callsResults pAnswers
   return "{" & q("v") & ":1," & q("ok") & ":true," & q("results") & ":[" & pAnswers & "]}"
end callsResults

-- What the request pCall was, read as the server reads it
function callsRequest pCall
   return jsonDecode(textDecode(sRequests[pCall]["body"], "UTF-8"))
end callsRequest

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

-- What came instead of an answer is there for whoever sets the server up
-- (neville, openxtalk.org p=28021)
on TestRemoteClientBadAnswerIsKept
   local tInfo, tPage
   remoteConnect callsUrl(), "token"
   put "<html>Sorry, you have been blocked" && numToCodepoint(233) & "</html>" into tPage
   put tPage into sAnswerWith
   put "403 Forbidden" into sStatusWith
   get remoteCall("quoteFor", 1)
   put remoteErrorInfo() into tInfo
   TestDiagnostic "a page of a 403:" && tInfo["code"] && tInfo["status"] && tInfo["message"]
   if the platform is "android" then
      -- (the engine gives a script no page that comes with an HTTP error)
      TestAssert "a page of a 403 is an error of the network", tInfo["code"] is "network"
      TestAssert "with no answer kept", "answer" is not among the keys of tInfo
   else
      TestAssert "a page of a 403 is a bad answer", tInfo["code"] is "bad_answer"
      TestAssert "whose text is kept as it came", tInfo["answer"] is tPage
   end if
   TestAssert "with its status", tInfo["status"] is 403
   TestAssert "and is not in the words for the user", not (remoteErrorMessage() contains "blocked")
   put empty into sStatusWith
   get remoteCall("quoteFor", 1)
   put remoteErrorInfo() into tInfo
   TestAssert "one of a 200 has that status", tInfo["code"] is "bad_answer" and tInfo["status"] is 200
   repeat 12 times
      put tPage after tPage
   end repeat
   put tPage into sAnswerWith
   get remoteCall("quoteFor", 1)
   put remoteErrorInfo() into tInfo
   TestAssert "of a long one the first 2000 characters are kept", tInfo["answer"] is char 1 to 2000 of tPage
   put empty into sAnswerWith
   get remoteCall("quoteFor", 1)
   TestAssert "a call that works leaves nothing of it", remoteErrorInfo() is empty
   get remoteCall("notThere")
   TestAssert "nor does one that the server refuses", "answer" is not among the keys of remoteErrorInfo()
end TestRemoteClientBadAnswerIsKept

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
   TestAssert "and not the engine's bare word for it", not (remoteErrorMessage() contains "(error)")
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
   put the socketTimeoutInterval into tInterval
   remoteConnect callsUrl(), "token"
   TestAssert "no timeout of its own at first", remoteTimeout() is empty and remoteRetries() is 0
   remoteSetTimeout 1
   TestAssert "a timeout is set", remoteTimeout() is 1
   put the milliseconds into tStart
   put remoteCall("slow") into tValue
   TestDiagnostic "slow:" && remoteError() && remoteErrorMessage() && (the milliseconds - tStart) & "ms"
   TestAssert "a call the server does not answer gives up", tValue is empty and remoteError() is "timeout"
   TestAssert "in about the time set", the milliseconds - tStart < 6000
   TestAssert "with words a user can be shown", remoteErrorMessage() is "The server did not answer in time."
   TestAssert "the engine's socketTimeoutInterval is put back", the socketTimeoutInterval is tInterval
   TestAssert "it was sent once", the number of elements of sRequests is 1
   put remoteCall("quoteFor", 1) into tValue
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
   put the openSockets into tSockets
   replace return with ", " in tSockets
   TestDiagnostic pLabel & ":" && (the milliseconds - pStart) & "ms" && \
         "error:" && remoteError() && "requests:" && the number of elements of sRequests && \
         "sockets:" && tSockets && "pending:" && the number of lines of the pendingMessages
end callsStep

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

-- A call that may be sent again goes under a key, the same each time,
-- which lets a server run it once (remoteOnce); and a call can be given
-- a key of the stack's own.
on TestRemoteClientCallOnce
   local tValue, tKey, tInfo, tLong
   remoteConnect callsUrl(), "token"
   put remoteNewKey() into tKey
   TestAssert "a key is 32 letters and digits", matchText(tKey, "^[0-9a-f]{32}$")
   TestAssert "and another the next time", remoteNewKey() is not tKey

   put remoteCallOnce(tKey, "quoteFor", 250, "gold") into tValue
   TestDiagnostic "quoteFor under a key:" && remoteError() && remoteErrorMessage()
   TestAssert "a call under a key is answered", remoteError() is empty and tValue["total"] is 616.78
   TestAssert "its body names the key after the call and its parameters", \
         textDecode(sRequests[1]["body"], "UTF-8") is ("{" & q("v") & ":1," & q("call") & ":" & q("quoteFor") & "," & \
         q("params") & ":[250," & q("gold") & "]," & q("once") & ":" & q(tKey) & "}")
   put remoteCall("quoteFor", 250, "gold") into tValue
   TestAssert "a call without a key sends none", not (textDecode(sRequests[2]["body"], "UTF-8") contains q("once"))

   put empty into sRequests
   get remoteCallOnce("short", "quoteFor", 1)
   TestAssert "a key that is too short is refused, and gives nothing", it is empty and remoteError() is "bad_request"
   get remoteCallOnce("a key with spaces in it", "quoteFor", 1)
   TestAssert "one with other characters too", remoteError() is "bad_request"
   repeat 129
      put "k" after tLong
   end repeat
   get remoteCallOnce(tLong, "quoteFor", 1)
   TestAssert "and one that is too long", remoteError() is "bad_request"
   get remoteCallOnce(empty, "quoteFor", 1)
   TestAssert "and none at all", remoteError() is "bad_request"
   TestAssert "nothing was sent for them", the number of elements of sRequests is 0
   get remoteCallOnce(char 1 to 128 of tLong, "quoteFor", 1)
   TestAssert "the longest key is taken", remoteError() is empty and the number of elements of sRequests is 1

   put callsNot(422, "once_mismatch", "This key came before, with another call.") into sAnswerWith
   put remoteCallOnce(tKey, "quoteFor", 1, "silver") into tValue
   put remoteErrorInfo() into tInfo
   TestAssert "a key the server refuses is the call's error", tValue is empty and remoteError() is "once_mismatch" \
         and tInfo["status"] is 422
end TestRemoteClientCallOnce

on onceArrived pId, pValue, pCode
   put pId & "|" & pValue & "|" & pCode & return after sAsyncAnswers
end onceArrived

on onceAsyncBadKey
   remoteCallOnceAsync "short", "quoteFor", "onceArrived", the long id of me
end onceAsyncBadKey

on TestRemoteClientCallOnceAsync
   local tKey, tId, tUntil, tRequest
   remoteConnect callsUrl(), "token"
   put empty into sAsyncAnswers
   put remoteNewKey() into tKey
   put callsOk(q("ordered")) into sAnswerWith
   remoteCallOnceAsync tKey, "placeOrder", "onceArrived", the long id of me, "tea", 2
   put the result into tId
   remoteCallAsync "placeOrder", "onceArrived", the long id of me, "tea", 2
   put the milliseconds + 20000 into tUntil
   repeat while the number of lines of sAsyncAnswers < 2 and the milliseconds < tUntil
      wait 5 milliseconds with messages
   end repeat
   TestAssert "a call under a key that does not wait is answered by its message", line 1 of sAsyncAnswers is (tId & "|ordered|")
   put callsRequest(1) into tRequest
   TestAssert "and went under its key, with its parameters", tRequest["once"] is tKey and tRequest["call"] is "placeOrder" \
         and tRequest["params"][1] is "tea" and tRequest["params"][2] is 2
   put callsRequest(2) into tRequest
   TestAssert "the call after it, made without one, has none", tRequest["once"] is empty and tRequest["call"] is "placeOrder"
   TestAssertThrow "a key that is none is an error", "onceAsyncBadKey", the long id of me, empty
end TestRemoteClientCallOnceAsync

on TestRemoteClientRetriesUnderAKey
   local tValue, tFirst, tSecond, tKey, tCall
   remoteConnect callsUrl(), "token"
   remoteSetTimeout 1
   remoteSetRetries 2, 0
   put remoteCall("flaky") into tValue
   put callsRequest(1) into tFirst
   put callsRequest(2) into tSecond
   TestAssert "a call sent again is answered", tValue is "at last" and the number of elements of sRequests is 2
   TestAssert "each time under the same key, which the library made", matchText(tFirst["once"], "^[0-9a-f]{32}$") \
         and tSecond["once"] is tFirst["once"]

   put empty into sRequests
   put 0 into sFlaky
   put remoteNewKey() into tKey
   put remoteCallOnce(tKey, "flaky") into tValue
   put callsRequest(1) into tFirst
   put callsRequest(2) into tSecond
   TestAssert "a key of the stack's own is the one sent each time", tValue is "at last" and tFirst["once"] is tKey \
         and tSecond["once"] is tKey

   put empty into sRequests
   get remoteCall("quoteFor", 1)
   get remoteCall("quoteFor", 1)
   put callsRequest(1) into tFirst
   put callsRequest(2) into tSecond
   TestAssert "each call has a key of its own", tFirst["once"] is not empty and tSecond["once"] is not empty \
         and tFirst["once"] is not tSecond["once"]

   put empty into sRequests
   remoteSetRetries 2, 0, "flaky"
   get remoteCall("quoteFor", 1)
   put callsRequest(1) into tFirst
   TestAssert "a call that would not be sent again goes under no key", tFirst["once"] is empty and tFirst["call"] is "quoteFor"
   remoteSetRetries 0
   get remoteCall("quoteFor", 1)
   put callsRequest(2) into tFirst
   TestAssert "nor does any call without retries", tFirst["once"] is empty and tFirst["call"] is "quoteFor"

   -- the first try is still running on the server when the second comes
   put empty into sRequests
   remoteSetRetries 3, 0
   put callsNot(409, "once_running", "This call is still being worked on.") & return & \
         callsNot(409, "once_running", "This call is still being worked on.") & return & callsOk(q("done at last")) into sAnswerQueue
   put remoteCall("quoteFor", 1) into tValue
   put callsRequest(1) into tFirst
   put callsRequest(3) into tSecond
   TestAssert "a call the server is still working on is asked for again", tValue is "done at last" and remoteError() is empty \
         and the number of elements of sRequests is 3
   TestAssert "under its key", tFirst["once"] is not empty and tSecond["once"] is tFirst["once"]
   put empty into sRequests
   remoteSetRetries 0
   put callsNot(409, "once_running", "This call is still being worked on.") into sAnswerQueue
   put remoteCallOnce(tKey, "quoteFor", 1) into tValue
   TestAssert "but not without retries", tValue is empty and remoteError() is "once_running" \
         and the number of elements of sRequests is 1
end TestRemoteClientRetriesUnderAKey

-- Several calls in one request
on batchTooManyParameters
   remoteBatchAdd "quoteFor", 1, 2, 3, 4, 5, 6, 7, 8, 9
end batchTooManyParameters

on batchBadKey
   remoteBatchAddOnce "short", "quoteFor", 1
end batchBadKey

on TestRemoteClientBatch
   local tAnswers, tKey, tRequest
   remoteConnect callsUrl(), "token"
   put remoteNewKey() into tKey
   remoteBatchAdd "quoteFor", 250, "gold"
   TestAssert "a call added is the first", the result is 1
   remoteBatchAdd "notThere"
   remoteBatchAddOnce tKey, "placeOrder", "tea"
   TestAssert "and the one under a key the third", the result is 3
   TestAssert "nothing is sent until asked", the number of elements of sRequests is 0
   put callsResults(callsOk("{" & q("total") & ":5}") & "," & callsNot(404, "no_such_call", "There is no such call.") & "," & \
         callsOk(q("ordered"))) into sAnswerWith
   put "," & q("token") & ":" & q("tok-9") & "}" into the last char of sAnswerWith
   put remoteBatchSend() into tAnswers
   TestDiagnostic "batch:" && remoteError() && remoteErrorMessage()
   TestAssert "the calls went as one request", the number of elements of sRequests is 1
   TestAssert "its body lists them, each as a call is written", \
         textDecode(sRequests[1]["body"], "UTF-8") is ("{" & q("v") & ":1," & q("calls") & ":[{" & q("call") & ":" & q("quoteFor") & "," & \
         q("params") & ":[250," & q("gold") & "]},{" & q("call") & ":" & q("notThere") & "," & q("params") & ":[]},{" & \
         q("call") & ":" & q("placeOrder") & "," & q("params") & ":[" & q("tea") & "]," & q("once") & ":" & q(tKey) & "}]}")
   TestAssert "the request was answered", remoteError() is empty and the number of elements of tAnswers is 3
   TestAssert "a call that worked has its value", tAnswers[1]["ok"] is true and tAnswers[1]["value"]["total"] is 5 \
         and tAnswers[3]["ok"] is true and tAnswers[3]["value"] is "ordered"
   TestAssert "a call that was refused has its error", tAnswers[2]["ok"] is false and tAnswers[2]["code"] is "no_such_call" \
         and tAnswers[2]["message"] is "There is no such call." and tAnswers[2]["status"] is 404 and tAnswers[2]["value"] is empty
   TestAssert "a token the answer brought is kept", remoteSignInToken() is "tok-9"

   put empty into sRequests
   put remoteBatchSend() into tAnswers
   TestAssert "the list was emptied: a second send has nothing to send", tAnswers is empty and remoteError() is "bad_request" \
         and the number of elements of sRequests is 0
   remoteBatchAdd "quoteFor", 1
   remoteBatchClear
   put remoteBatchSend() into tAnswers
   TestAssert "nor has one after remoteBatchClear", remoteError() is "bad_request" and the number of elements of sRequests is 0

   remoteBatchAdd "quoteFor", 1
   put callsNot(400, "bad_request", "A request brings from 1 to 10 calls.") into sAnswerWith
   put remoteBatchSend() into tAnswers
   TestAssert "a request the server refuses whole gives nothing, and its error", tAnswers is empty \
         and remoteError() is "bad_request" and remoteErrorMessage() contains "10 calls"
   remoteBatchAdd "quoteFor", 1
   remoteBatchAdd "quoteFor", 2
   put callsResults(callsOk(1)) into sAnswerWith
   put remoteBatchSend() into tAnswers
   TestAssert "fewer answers than calls is no answer", tAnswers is empty and remoteError() is "bad_answer"
   remoteBatchAdd "quoteFor", 1
   put callsOk(1) into sAnswerWith
   put remoteBatchSend() into tAnswers
   TestAssert "nor is one call's answer", tAnswers is empty and remoteError() is "bad_answer"

   TestAssertThrow "more than eight parameters are refused", "batchTooManyParameters", the long id of me, empty
   TestAssertThrow "and a key that is none", "batchBadKey", the long id of me, empty
   put empty into sRequests
   put remoteBatchSend() into tAnswers
   TestAssert "neither added a call", remoteError() is "bad_request" and the number of elements of sRequests is 0
end TestRemoteClientBatch

-- The calls gathered are their connection's: a stack with a server of
-- its own does not send another stack's along
on TestRemoteClientBatchOfItsConnection
   local tAnswers, tRequest
   remoteConnect callsUrl(), "token"
   remoteBatchAdd "quoteFor", 1
   remoteConnect callsUrl(), "token", "other"
   remoteBatchAdd "priceLadder"
   TestAssert "a connection with a name gathers calls of its own", the result is 1
   put callsResults(callsOk(1)) into sAnswerWith
   put remoteBatchSend() into tAnswers
   put callsRequest(1) into tRequest
   TestAssert "and sends only them", remoteError() is empty and the number of elements of sRequests is 1 \
         and the number of elements of tRequest["calls"] is 1 and tRequest["calls"][1]["call"] is "priceLadder"
   remoteUseConnection empty
   put empty into sRequests
   put remoteBatchSend() into tAnswers
   put callsRequest(1) into tRequest
   TestAssert "the default connection's waited for it", remoteError() is empty and the number of elements of tRequest["calls"] is 1 \
         and tRequest["calls"][1]["call"] is "quoteFor"
   remoteUseConnection "other"
   remoteBatchAdd "priceLadder"
   remoteUseConnection empty
   remoteBatchAdd "quoteFor", 2
   remoteBatchClear
   remoteUseConnection "other"
   put empty into sRequests
   put remoteBatchSend() into tAnswers
   TestAssert "remoteBatchClear empties the list of the connection in use alone", remoteError() is empty \
         and the number of elements of sRequests is 1
   remoteBatchAdd "priceLadder"
   remoteConnect callsUrl(), "token", "other"
   put empty into sRequests
   put remoteBatchSend() into tAnswers
   TestAssert "remoteConnect empties the list of its connection", remoteError() is "bad_request" \
         and the number of elements of sRequests is 0
   remoteBatchAdd "priceLadder"
   remoteDisconnect "other"
   remoteConnect callsUrl(), "token", "other"
   put remoteBatchSend() into tAnswers
   TestAssert "and so does remoteDisconnect", remoteError() is "bad_request" and the number of elements of sRequests is 0
   remoteDisconnect "other"
end TestRemoteClientBatchOfItsConnection

on TestRemoteClientBatchAskedAgain
   local tAnswers, tFirst, tSecond, tThird
   -- the calls refused for the session's token: once more, and only they
   remoteConnect callsUrl()
   put callsResults(callsNot(403, "csrf", "The session token is missing or old.") & "," & callsOk(q("second"))) & return & \
         "{" & q("v") & ":1," & q("ok") & ":true," & q("result") & ":{" & q("user") & ":" & q("ada") & "}," & q("csrf") & ":" & q("t-2") & "}" & return & \
         callsResults(callsOk(q("first at last"))) into sAnswerQueue
   remoteBatchAdd "needsUser"
   remoteBatchAdd "quoteFor", 1
   put remoteBatchSend() into tAnswers
   put callsRequest(2) into tSecond
   put callsRequest(3) into tThird
   TestAssert "a call refused for the session's token is asked once more", remoteError() is empty \
         and tAnswers[1]["ok"] is true and tAnswers[1]["value"] is "first at last"
   TestAssert "the call that worked keeps its answer, and is not sent again", tAnswers[2]["value"] is "second" \
         and the number of elements of sRequests is 3 and tSecond["call"] is "remote.hello" \
         and the number of elements of tThird["calls"] is 1 and tThird["calls"][1]["call"] is "needsUser"
   TestAssert "with the token the hello gave", callsHeader(3, "X-Beyond-CSRF") is "t-2" and callsHeader(1, "X-Beyond-CSRF") is empty

   put empty into sRequests
   put callsResults(callsNot(403, "csrf", "The session token is missing or old.")) & return & \
         "{" & q("v") & ":1," & q("ok") & ":true," & q("result") & ":{" & q("user") & ":" & q("ada") & "}," & q("csrf") & ":" & q("t-3") & "}" & return & \
         callsResults(callsNot(403, "csrf", "The session token is missing or old.")) into sAnswerQueue
   remoteBatchAdd "needsUser"
   put remoteBatchSend() into tAnswers
   TestAssert "refused a second time, it is told so and not asked a third", remoteError() is empty \
         and tAnswers[1]["ok"] is false and tAnswers[1]["code"] is "csrf" and the number of elements of sRequests is 3

   -- a request that got no answer is sent again, each call under a key
   remoteConnect callsUrl(), "token"
   remoteSetTimeout 1
   remoteSetRetries 2, 0
   put empty into sRequests
   put 0 into sFlaky
   put callsResults(callsOk(q("one")) & "," & callsOk(q("two"))) into sAnswerWith
   remoteBatchAdd "flaky"
   remoteBatchAdd "quoteFor", 1
   put remoteBatchSend() into tAnswers
   put callsRequest(1) into tFirst
   put callsRequest(2) into tSecond
   TestAssert "a request that got no answer is sent again", remoteError() is empty and tAnswers[1]["value"] is "one" \
         and tAnswers[2]["value"] is "two" and the number of elements of sRequests is 2
   TestAssert "each of its calls under a key of its own, the same each time", \
         matchText(tFirst["calls"][1]["once"], "^[0-9a-f]{32}$") and matchText(tFirst["calls"][2]["once"], "^[0-9a-f]{32}$") \
         and tFirst["calls"][1]["once"] is not tFirst["calls"][2]["once"] and sRequests[1]["body"] is sRequests[2]["body"]

   put empty into sRequests
   put 0 into sFlaky
   remoteSetRetries 2, 0, "flaky"
   remoteBatchAdd "flaky"
   remoteBatchAdd "quoteFor", 1
   put remoteBatchSend() into tAnswers
   put callsRequest(1) into tFirst
   TestAssert "but not when one of its calls may not be", tAnswers is empty and remoteError() is "timeout" \
         and the number of elements of sRequests is 1 and tFirst["calls"][1]["once"] is empty

   -- the calls the server is still working on are asked for by themselves
   put empty into sRequests
   put empty into sAnswerWith
   remoteSetRetries 2, 0
   put callsResults(callsOk(q("one")) & "," & callsNot(409, "once_running", "This call is still being worked on.")) & return & \
         callsResults(callsOk(q("two at last"))) into sAnswerQueue
   remoteBatchAdd "quoteFor", 1
   remoteBatchAdd "placeOrder", "tea"
   put remoteBatchSend() into tAnswers
   put callsRequest(1) into tFirst
   put callsRequest(2) into tSecond
   TestAssert "a call the server is still working on is asked for again, by itself", remoteError() is empty \
         and tAnswers[1]["value"] is "one" and tAnswers[2]["value"] is "two at last" and the number of elements of sRequests is 2 \
         and the number of elements of tSecond["calls"] is 1 and tSecond["calls"][1]["call"] is "placeOrder"
   TestAssert "under the key it went with", tSecond["calls"][1]["once"] is not empty \
         and tSecond["calls"][1]["once"] is tFirst["calls"][2]["once"]
   remoteSetRetries 0
end TestRemoteClientBatchAskedAgain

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
