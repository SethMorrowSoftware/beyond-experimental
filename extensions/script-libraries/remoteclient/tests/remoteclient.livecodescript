script "TestRemoteClientLibrary"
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
along with OXT-Beyond.  If not see <http://www.gnu.org/licenses/>.
*/

-- The Remote Client library (com.livecode.library.remoteclient) with no
-- server to call: what it refuses, what it says of a call it could not
-- make, and how the calls of remoteCallAsync wait, are taken back and are
-- answered. The calls that reach a server are run by tools/ci/remote_check.py
-- (in a standalone and in the IDE's engine) and tools/ci/remote_web_check.py
-- (in a web standalone).

-- What remoteCallAsync's messages brought, in the order they came
local sCame

constant kWaitSeconds = 30

on TestSetup
   local tRepo
   put TestGetEngineRepositoryPath() into tRepo
   start using stack (tRepo & "/extensions/script-libraries/jsoncodec/jsoncodec.livecodescript")
   start using stack (tRepo & "/extensions/script-libraries/remoteclient/remoteclient.livecodescript")
   put empty into sCame
   -- no server named, nothing waiting, no error
   remoteConnect empty
end TestSetup

on remoteAnswered pId, pValue, pError, pMessage
   put pId & tab & pValue & tab & pError & tab & the paramCount & return after sCame
end remoteAnswered

on remoteAnsweredBadly pId
   put pId & tab & "threw" & return after sCame
   throw "the target's own error"
end remoteAnsweredBadly

private command waitForAnswers pCount
   local tUntil
   put the milliseconds + kWaitSeconds * 1000 into tUntil
   repeat while the number of lines of sCame < pCount and the milliseconds < tUntil
      wait 5 milliseconds with messages
   end repeat
end waitForAnswers

on connectWithABadMode
   remoteConnect "http://127.0.0.1:9/remote.lc", "basic"
end connectWithABadMode

on asyncWithoutAMessage
   remoteCallAsync "work", empty, the long id of me
end asyncWithoutAMessage

on asyncWithTwoWords
   remoteCallAsync "work", "answered now", the long id of me
end asyncWithTwoWords

on asyncWithoutATarget
   remoteCallAsync "work", "remoteAnswered", empty
end asyncWithoutATarget

on asyncWithATargetThatIsNotThere
   remoteCallAsync "work", "remoteAnswered", "button 9999 of me"
end asyncWithATargetThatIsNotThere

on asyncWithTooMany
   remoteCallAsync "work", "remoteAnswered", the long id of me, 1, 2, 3, 4, 5, 6, 7, 8, 9
end asyncWithTooMany

on TestRemoteClientModes
   TestAssertThrow "a mode that is neither cookie nor token is refused", "connectWithABadMode", the long id of me
   TestAssertDoesNotThrow "cookie mode", "connectCookie", the long id of me
   TestAssertDoesNotThrow "token mode", "connectToken", the long id of me
   TestAssert "a new connection has no sign-in token", remoteSignInToken() is empty
   remoteSetSignInToken "kept-from-last-time"
   TestAssert "a token given is the token kept", remoteSignInToken() is "kept-from-last-time"
   remoteConnect "http://127.0.0.1:9/remote.lc", "token"
   TestAssert "connecting again forgets the token", remoteSignInToken() is empty
end TestRemoteClientModes

on connectCookie
   remoteConnect "http://127.0.0.1:9/remote.lc", "cookie"
end connectCookie

on connectToken
   remoteConnect "http://127.0.0.1:9/remote.lc", "token"
end connectToken

on TestRemoteClientFiles
   local tBytes, tText, tAnswer, tIndex
   repeat with tIndex = 0 to 299
      put numToByte((tIndex * 7) mod 256) after tBytes
   end repeat
   put remoteFileParam(tBytes) into tText
   TestAssert "a file's parameter is one line of base64", the number of lines of tText is 1 and matchText(tText, "^[A-Za-z0-9+/]+={0,2}$") and the length of tText is 400
   TestAssert "and holds the bytes", base64Decode(tText) is tBytes
   TestAssert "no bytes are no text", remoteFileParam(empty) is empty
   put true into tAnswer["beyondRemoteFile"]
   put tText into tAnswer["base64"]
   put "a.bin" into tAnswer["name"]
   TestAssert "a file given back is its bytes", remoteFileData(tAnswer) is tBytes
   delete variable tAnswer["beyondRemoteFile"]
   TestAssert "an array that is not a file is empty", remoteFileData(tAnswer) is empty
   TestAssert "and so is text", remoteFileData("abc") is empty
end TestRemoteClientFiles

on TestRemoteClientLinks
   local tLink, tBad
   put "remote.lc?l=1797336132.-.28c7e296bfa081d8c0b66cc43085ae727c2cb24c.ZmlsZQ.IuxW5hdo-mbPfZ_9lVP6" into tLink
   remoteConnect "http://127.0.0.1:9/app/remote.lc"
   TestAssert "a link is beside the server's page", remoteLinkUrl(tLink) is "http://127.0.0.1:9/app/" & tLink
   remoteConnect "https://example.org/remote.lc?x=1#here"
   TestAssert "without what followed the page's name", remoteLinkUrl(tLink) is "https://example.org/" & tLink
   remoteConnect "https://example.org/app/remote.lc?next=/a/b#/c/d"
   TestAssert "a slash in what followed is no part of where the page is", remoteLinkUrl(tLink) is "https://example.org/app/" & tLink
   remoteConnect "https://example.org/app/remote.lc#/c/d"
   TestAssert "after a place in the page either", remoteLinkUrl(tLink) is "https://example.org/app/" & tLink
   remoteConnect "https://example.org"
   TestAssert "and after a server named without a page", remoteLinkUrl(tLink) is "https://example.org/" & tLink
   remoteConnect "http://127.0.0.1:9/app/remote.lc", "cookie", "second"
   remoteConnect "http://127.0.0.1:7/remote.lc"
   remoteUseConnection "second"
   TestAssert "on the connection in use", remoteLinkUrl(tLink) is "http://127.0.0.1:9/app/" & tLink
   -- (what each is, in words: a "#" in a test's name ends the name)
   set the itemDelimiter to tab
   repeat for each line tBad in "another site's address" & tab & "https://elsewhere.example/x?l=1" \
         & return & "an address with no scheme" & tab & "//elsewhere.example/x?l=1" \
         & return & "a page in the folder above" & tab & "../x.lc?l=1" \
         & return & "a page in a folder" & tab & "a/remote.lc?l=1" \
         & return & "a link and more" & tab & "remote.lc?l=1&m=2" \
         & return & "a link of nothing" & tab & "remote.lc?l=" \
         & return & "the page alone" & tab & "remote.lc" \
         & return & "a page whose name begins with a dot" & tab & ".hidden?l=1" \
         & return & "a link with a place in the page after it" & tab & "remote.lc?l=1#x" \
         & return & "a link with a space in it" & tab & "remote.lc?l=a b"
      TestAssert "no address for what is no link:" && item 1 of tBad, remoteLinkUrl(item 2 of tBad) is empty
   end repeat
   TestAssert "nor for two lines", remoteLinkUrl(tLink & return & "x") is empty
   put "x" into tBad["l"]
   TestAssert "nor for an array", remoteLinkUrl(tBad) is empty
   TestAssert "nor for nothing", remoteLinkUrl(empty) is empty
   remoteDisconnect "second"
   remoteConnect empty
   TestAssert "nor with no server named", remoteLinkUrl(tLink) is empty
end TestRemoteClientLinks

on TestRemoteClientUploadRefusals
   local tValue, tArray
   remoteConnect empty
   put remoteUpload(1, "work", "the bytes") into tValue
   TestAssert "an upload with no server named returns empty", tValue is empty and remoteError() is "not_connected"
   put remoteUpload(0, "work", "the bytes") into tValue
   TestAssert "the place nought names no parameter", tValue is empty and remoteError() is "bad_request"
   put remoteUpload(2, "work", "the bytes") into tValue
   TestAssert "nor does a place past the parameters given", remoteError() is "bad_request"
   put remoteUpload("one", "work", "the bytes") into tValue
   TestAssert "nor a word", remoteError() is "bad_request"
   put remoteUpload("1.0", "work", "the bytes") into tValue
   TestAssert "nor a number with a point", remoteError() is "bad_request"
   put remoteUpload(empty, "work", "the bytes") into tValue
   TestAssert "nor nothing", remoteError() is "bad_request"
   put "x" into tArray["a"]
   put remoteUpload(1, "work", tArray) into tValue
   TestAssert "a file that is an array is no file", remoteError() is "bad_request"
   put remoteUpload(1, "work", 1, 2, 3, 4, 5, 6, 7, 8, 9) into tValue
   TestAssert "nine parameters are one too many", remoteError() is "bad_request"
   put remoteUpload(8, "work", 1, 2, 3, 4, 5, 6, 7, "the bytes") into tValue
   TestAssert "eight are not (the upload goes on to the next refusal)", remoteError() is "not_connected"
   put remoteUpload(1, "work", empty) into tValue
   TestAssert "a file of no bytes goes on too", remoteError() is "not_connected"
end TestRemoteClientUploadRefusals

on TestRemoteClientNotConnected
   local tValue, tInfo
   TestAssert "no error before a call", remoteError() is empty and remoteErrorMessage() is empty
   put remoteCall("work", 1) into tValue
   TestAssert "a call with no server named returns empty", tValue is empty
   TestAssert "and says not_connected", remoteError() is "not_connected"
   TestAssert "with words for the user", remoteErrorMessage() is not empty
   put remoteErrorInfo() into tInfo
   TestAssert "and the whole error as an array", tInfo["code"] is "not_connected" and tInfo["status"] is 0 and "ref" is not among the keys of tInfo
   put remoteCallWith("work", "x", "string") into tValue
   TestAssert "remoteCallWith says the same", tValue is empty and remoteError() is "not_connected"
   get remoteHello()
   TestAssert "remoteHello says the same", remoteError() is "not_connected"
end TestRemoteClientNotConnected

on TestRemoteClientTooManyParameters
   local tValue
   put remoteCall("work", 1, 2, 3, 4, 5, 6, 7, 8, 9) into tValue
   TestAssert "nine parameters are one too many", tValue is empty and remoteError() is "bad_request"
   put remoteCall("work", 1, 2, 3, 4, 5, 6, 7, 8) into tValue
   TestAssert "eight are not (the call goes on to the next refusal)", remoteError() is "not_connected"
end TestRemoteClientTooManyParameters

on TestRemoteClientAsyncRefusals
   TestAssertThrow "no message name", "asyncWithoutAMessage", the long id of me
   TestAssertThrow "a message name of two words", "asyncWithTwoWords", the long id of me
   TestAssertThrow "no target", "asyncWithoutATarget", the long id of me
   TestAssertThrow "a target that is not there", "asyncWithATargetThatIsNotThere", the long id of me
   TestAssertThrow "nine parameters", "asyncWithTooMany", the long id of me
   TestAssert "a refused call is not waiting", remotePending() is 0
end TestRemoteClientAsyncRefusals

on TestRemoteClientAsyncQueue
   local tFirst, tSecond, tThird
   remoteCallAsync "work", "remoteAnswered", the long id of me, 1
   put the result into tFirst
   remoteCallAsync "work", "remoteAnswered", the long id of me, 2
   put the result into tSecond
   remoteCallAsync "work", "remoteAnswered", the long id of me, 3
   put the result into tThird
   TestAssert "each call has its own id", tFirst is not empty and tFirst is not tSecond and tSecond is not tThird
   TestAssert "nothing is sent before the script ends its turn", sCame is empty
   TestAssert "three are waiting", remotePending() is 3
   TestAssert "the second is taken back", remoteCancel(tSecond) is true
   TestAssert "only once", remoteCancel(tSecond) is false
   TestAssert "an id never given is not taken back", remoteCancel("no-such-call") is false
   TestAssert "two are waiting", remotePending() is 2
   waitForAnswers 2
   wait 100 milliseconds with messages
   TestAssert "two messages came", the number of lines of sCame is 2
   set the itemDelimiter to tab
   TestAssert "in the order of the calls", item 1 of line 1 of sCame is tFirst and item 1 of line 2 of sCame is tThird
   TestAssert "each with its id, no value, the error's code and four parameters", \
         line 1 of sCame is (tFirst & tab & empty & tab & "not_connected" & tab & 4)
   TestAssert "none is waiting", remotePending() is 0
   TestAssert "an answered call is not taken back", remoteCancel(tFirst) is false
end TestRemoteClientAsyncQueue

on TestRemoteClientAsyncTargetThrows
   local tFirst, tSecond
   remoteCallAsync "work", "remoteAnsweredBadly", the long id of me
   put the result into tFirst
   remoteCallAsync "work", "remoteAnswered", the long id of me
   put the result into tSecond
   waitForAnswers 2
   set the itemDelimiter to tab
   TestAssert "an error of the target's own does not stop the calls behind it", \
         the number of lines of sCame is 2 and item 1 of line 2 of sCame is tSecond
   TestAssert "nothing is left waiting", remotePending() is 0
end TestRemoteClientAsyncTargetThrows

on TestRemoteClientConnectEmptiesTheQueue
   remoteCallAsync "work", "remoteAnswered", the long id of me
   TestAssert "one is waiting", remotePending() is 1
   remoteConnect empty
   TestAssert "a new connection has none waiting", remotePending() is 0
   wait 200 milliseconds with messages
   TestAssert "and its message never comes", sCame is empty
end TestRemoteClientConnectEmptiesTheQueue

on TestRemoteClientLeavesTheHeadersAlone
   set the httpHeaders to "X-Mine: 1"
   get remoteCall("work")
   TestAssert "the stack's own httpHeaders are as they were", the httpHeaders is "X-Mine: 1"
   set the httpHeaders to empty
end TestRemoteClientLeavesTheHeadersAlone

-- Connections of their own: a stack that names none shares the default
-- one, as before there were names
on TestRemoteClientConnectionsByName
   TestAssert "the default connection is in use at first", remoteConnection() is empty
   TestAssert "and no connection has a name", remoteConnections() is empty
   remoteConnect "http://127.0.0.1:9/remote.lc", "token", "first"
   remoteSetSignInToken "token-of-first"
   remoteConnect "http://127.0.0.1:9/other.lc", "token", "second"
   TestAssert "the last one made is in use", remoteConnection() is "second"
   TestAssert "with no sign-in of the other's", remoteSignInToken() is empty
   remoteUseConnection "first"
   TestAssert "the first one keeps its sign-in", remoteConnection() is "first" and remoteSignInToken() is "token-of-first"
   TestAssert "both have names", the number of lines of remoteConnections() is 2
   remoteUseConnection empty
   TestAssert "the default one has none of theirs", remoteSignInToken() is empty
   get remoteCall("work")
   TestAssert "and still names no server", remoteError() is "not_connected"
   remoteDisconnect "first"
   remoteDisconnect "second"
   TestAssert "forgotten, they are not listed", remoteConnections() is empty
   TestAssertThrow "a connection that is not there cannot be chosen", "useAConnectionNotMade", the long id of me
   TestAssertThrow "a name with a space is refused", "connectWithASpace", the long id of me
end TestRemoteClientConnectionsByName

on useAConnectionNotMade
   remoteUseConnection "first"
end useAConnectionNotMade

on connectWithASpace
   remoteConnect "http://127.0.0.1:9/remote.lc", "token", "a name"
end connectWithASpace

-- A queued call goes on the connection it was made on, and remoteConnect
-- takes back only the calls of the connection it makes again
on TestRemoteClientQueuedCallsKeepTheirConnection
   remoteConnect "http://127.0.0.1:9/remote.lc", "token", "kept"
   remoteCallAsync "work", "remoteAnswered", the long id of me
   remoteConnect empty
   remoteCallAsync "work", "remoteAnswered", the long id of me
   TestAssert "two are waiting", remotePending() is 2
   remoteConnect empty
   TestAssert "the default one's is taken back, the named one's stays", remotePending() is 1
   remoteDisconnect "kept"
   TestAssert "forgetting the connection takes back its call", remotePending() is 0
   wait 200 milliseconds with messages
   TestAssert "and no message comes", sCame is empty
end TestRemoteClientQueuedCallsKeepTheirConnection

-- A timeout and retries are of the connection in use, and none are set
-- unless a script sets them
on TestRemoteClientTimeoutAndRetries
   TestAssert "no timeout of its own at first", remoteTimeout() is empty
   TestAssert "and no retries", remoteRetries() is 0
   remoteSetTimeout 5
   remoteSetRetries 2, 10
   TestAssert "they are set", remoteTimeout() is 5 and remoteRetries() is 2
   remoteConnect "http://127.0.0.1:9/remote.lc", "token", "own"
   TestAssert "a named connection has none of the default one's", remoteTimeout() is empty and remoteRetries() is 0
   remoteDisconnect "own"
   TestAssert "the default one kept them", remoteTimeout() is 5 and remoteRetries() is 2
   remoteConnect "http://127.0.0.1:9/remote.lc"
   TestAssert "and keeps them over remoteConnect", remoteTimeout() is 5 and remoteRetries() is 2
   remoteSetTimeout empty
   remoteSetRetries 0
   TestAssert "they are taken away", remoteTimeout() is empty and remoteRetries() is 0
   TestAssertThrow "a timeout of none is refused", "timeoutOfNothing", the long id of me
end TestRemoteClientTimeoutAndRetries

on timeoutOfNothing
   remoteSetTimeout 0
end timeoutOfNothing

-- A key, a call under one and several calls in one request, with no
-- server: what is refused before anything is sent
on TestRemoteClientKeysAndBatches
   local tKey, tValue, tAnswers
   put remoteNewKey() into tKey
   TestAssert "a key is 32 letters and digits", matchText(tKey, "^[0-9a-f]{32}$")
   TestAssert "and never the one before", remoteNewKey() is not tKey
   put remoteCallOnce("short", "work", 1) into tValue
   TestAssert "what is no key is refused before the call", tValue is empty and remoteError() is "bad_request"
   put remoteCallOnce(tKey & " ", "work", 1) into tValue
   TestAssert "a key with a space in it too", remoteError() is "bad_request"
   put remoteCallOnce(tKey, "work", 1, 2, 3, 4, 5, 6, 7, 8, 9) into tValue
   TestAssert "nine parameters are one too many under a key as well", remoteError() is "bad_request"
   put remoteCallOnce(tKey, "work", 1) into tValue
   TestAssert "a call under a key goes on to the next refusal", tValue is empty and remoteError() is "not_connected"
   remoteCallOnceAsync tKey, "work", "remoteAnswered", the long id of me, 1
   TestAssert "a call under a key that does not wait is queued like any", the result is not empty and remotePending() is 1
   waitForAnswers 1
   set the itemDelimiter to tab
   TestAssert "and answered like any", item 3 of line 1 of sCame is "not_connected"
   TestAssertThrow "a key that is none is an error there", "asyncOnceWithABadKey", the long id of me

   put remoteBatchSend() into tAnswers
   TestAssert "with no call added nothing is sent", tAnswers is empty and remoteError() is "bad_request"
   remoteBatchAdd "work", 1
   TestAssert "a call added is the first", the result is 1
   remoteBatchAddOnce tKey, "work", 2
   TestAssert "one under a key the second", the result is 2
   put remoteBatchSend() into tAnswers
   TestAssert "the request fails as a call does where no server is named", tAnswers is empty and remoteError() is "not_connected"
   put remoteBatchSend() into tAnswers
   TestAssert "and the list was emptied", remoteError() is "bad_request"
   remoteBatchAdd "work", 1
   remoteBatchClear
   put remoteBatchSend() into tAnswers
   TestAssert "as remoteBatchClear empties it", remoteError() is "bad_request"
   TestAssertThrow "nine parameters are refused", "batchWithTooMany", the long id of me
   TestAssertThrow "and a key that is none", "batchWithABadKey", the long id of me
   put remoteBatchSend() into tAnswers
   TestAssert "neither added a call", remoteError() is "bad_request"
end TestRemoteClientKeysAndBatches

on asyncOnceWithABadKey
   remoteCallOnceAsync "short", "work", "remoteAnswered", the long id of me
end asyncOnceWithABadKey

on batchWithTooMany
   remoteBatchAdd "work", 1, 2, 3, 4, 5, 6, 7, 8, 9
end batchWithTooMany

on batchWithABadKey
   remoteBatchAddOnce "no key", "work"
end batchWithABadKey
