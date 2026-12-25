script "BeyondRemoteClientTest"
-- Beyond Remote: the xTalk client against a running server
-- (tools/ci/remote_check.py runs it with a standalone engine and -ui).
-- REMOTE_CHECK_URL is the server's page and REMOTE_CHECK_REPO the
-- checkout. Each check prints "PASS name" or "FAIL name: why"; the last
-- line is DONE.

local sArrived, sProbe

on startup
   local tRepo, tUrl
   put $REMOTE_CHECK_REPO into tRepo
   put $REMOTE_CHECK_URL into tUrl
   try
      start using stack (tRepo & "/ide-support/revliburl.livecodescript")
      start using stack (tRepo & "/extensions/script-libraries/jsoncodec/jsoncodec.livecodescript")
      start using stack (tRepo & "/extensions/script-libraries/remoteclient/remoteclient.livecodescript")
      runChecks tUrl
   catch tError
      replace return with " / " in tError
      emit "FAIL xtalk run:" && tError
   end try
   emit "DONE"
   quit 0
end startup

on errorDialog pError
   replace return with " / " in pError
   emit "FAIL xtalk run:" && pError
   emit "DONE"
   quit 1
end errorDialog

command emit pLine
   write pLine & return to stdout
end emit

command check pName, pOk, pWhy
   if pOk is true then
      emit "PASS" && pName
   else
      emit "FAIL" && pName & ":" && pWhy
   end if
end check

command runChecks pUrl
   local tValue, tInfo

   get remoteCall("quoteFor", 1, "gold")
   check "xtalk before remoteConnect", remoteError() is "not_connected", remoteError()

   set the httpHeaders to "X-Mine: 1"
   remoteConnect pUrl

   put remoteCall("quoteFor", 250, "gold") into tValue
   check "xtalk call", tValue["total"] is 2374.24 and tValue["finish"] is "gold" and remoteError() is empty, \
         tValue["total"] && remoteError() && remoteErrorMessage()
   check "xtalk httpHeaders put back", the httpHeaders is "X-Mine: 1", the httpHeaders

   put remoteCall("qaSecretFormula") into tValue
   put remoteErrorInfo() into tInfo
   check "xtalk unexposed", tValue is empty and remoteError() is "no_such_call" and tInfo["status"] is 404, remoteError()

   get remoteCall("quoteFor", 0, "gold")
   check "xtalk application error", remoteError() is "bad_quantity" and remoteErrorMessage() contains "whole number", remoteError()

   get remoteCall("brokenCall")
   put remoteErrorInfo() into tInfo
   check "xtalk script error", remoteError() is "internal" and the length of tInfo["ref"] is 12 \
         and not (remoteErrorMessage() contains "brokenCall"), remoteError() && remoteErrorMessage()

   get remoteCall("quoteFor", 1, 2, 3, 4, 5, 6, 7, 8, 9)
   check "xtalk nine parameters", remoteError() is "bad_request", remoteError()

   get remoteCall("loyaltyQuote", 10, "plain")
   check "xtalk signed-in call before sign-in", remoteError() is "sign_in", remoteError()

   get remoteCall("signIn", "ada", "wrong")
   check "xtalk wrong password", remoteError() is "sign_in_failed", remoteError()

   put remoteCall("signIn", "ada", "lovelace-1843") into tValue
   check "xtalk sign in", tValue is "ada" and remoteError() is empty, tValue && remoteError()

   put remoteCall("loyaltyQuote", 10, "plain") into tValue
   check "xtalk signed-in call", tValue["customer"] is "ada" and tValue["total"] is 51.81, tValue["total"] && remoteError()

   put remoteHello() into tValue
   check "xtalk hello", tValue["user"] is "ada" and tValue["protocol"] is 1, tValue["user"] && remoteError()

   put remoteCallWith("quoteFor", 3) into tValue
   check "xtalk callWith", remoteError() is "bad_finish", remoteError()

   put remoteCall("signOut") into tValue
   check "xtalk sign out", tValue is true, tValue && remoteError()
   get remoteCall("loyaltyQuote", 10, "plain")
   check "xtalk signed-in call after sign-out", remoteError() is "sign_in", remoteError()

   -- the same with a token in place of the cookie
   remoteConnect pUrl, "token"
   get remoteCall("loyaltyQuote", 10, "plain")
   check "xtalk token: signed-in call before sign-in", remoteError() is "sign_in", remoteError()
   put remoteCall("signIn", "ada", "lovelace-1843") into tValue
   check "xtalk token: sign in gives a token", tValue is "ada" and the length of remoteSignInToken() is 64, \
         tValue && remoteError() && remoteSignInToken()
   put remoteCall("loyaltyQuote", 10, "plain") into tValue
   check "xtalk token: signed-in call", tValue["customer"] is "ada", tValue["customer"] && remoteError()
   put remoteSignInToken() into tInfo
   remoteConnect pUrl, "token"
   remoteSetSignInToken tInfo
   put remoteHello() into tValue
   check "xtalk token: kept and given back", tValue["user"] is "ada", tValue["user"] && remoteError()
   put remoteCall("signOut") into tValue
   check "xtalk token: sign out", tValue is true, tValue && remoteError()
   get remoteCall("loyaltyQuote", 10, "plain")
   check "xtalk token: the token is dead after sign-out", remoteError() is "sign_in", remoteError()

   -- calls that do not make the script wait
   local tIds, tTries, tThrew
   remoteConnect pUrl
   put empty into sArrived
   remoteCallAsync "quoteFor", "quoteArrived", the long id of me, 250, "gold"
   put the result into tIds
   remoteCallAsync "quoteFor", "quoteArrived", the long id of me, 0, "gold"
   put "," & the result after tIds
   remoteCallAsync "quoteFor", "quoteArrived", the long id of me, 9, "gold"
   put the result into tInfo
   remoteCallAsync "qaSecretFormula", "quoteArrived", the long id of me
   put "," & the result after tIds
   check "xtalk async: ids in order", item 1 of tIds < item 2 of tIds and item 2 of tIds < tInfo \
         and tInfo < item 3 of tIds, tIds && tInfo
   check "xtalk async: nothing is sent before the handler ends", sArrived is empty and remotePending() is 4, \
         remotePending() && sArrived
   check "xtalk async: a waiting call taken back", remoteCancel(tInfo) is true and remoteCancel(tInfo) is false \
         and remotePending() is 3, remotePending()
   repeat with tTries = 1 to 400
      if the number of lines of sArrived >= 3 then exit repeat
      wait 50 milliseconds with messages
   end repeat
   check "xtalk async: answers arrive in the order of the calls", \
         sArrived is (item 1 of tIds & "|2374.24||" & return & item 2 of tIds & "||bad_quantity|bad_quantity" & return \
         & item 3 of tIds & "||no_such_call|no_such_call" & return), sArrived
   check "xtalk async: none left", remotePending() is 0, remotePending()

   -- a second call while the first waits for its answer
   put empty into sProbe
   send "busyProbe" to me in 0 milliseconds
   put remoteCall("quoteFor", 250, "gold") into tValue
   check "xtalk busy: a call made during another is refused", sProbe is "busy", sProbe
   check "xtalk busy: the first call is answered all the same", tValue["total"] is 2374.24 and remoteError() is empty, \
         tValue["total"] && remoteError()

   -- an asynchronous call queued during a call waits for it
   put empty into sArrived
   send "asyncProbe" to me in 0 milliseconds
   put remoteCall("quoteFor", 250, "gold") into tValue
   repeat with tTries = 1 to 400
      if sArrived is not empty then exit repeat
      wait 50 milliseconds with messages
   end repeat
   check "xtalk async: queued during a call, sent after it", tValue["total"] is 2374.24 \
         and sArrived contains "|2374.24||", sArrived

   put false into tThrew
   try
      remoteCallAsync "quoteFor", "", the long id of me, 1, "gold"
   catch tInfo
      put true into tThrew
   end try
   check "xtalk async: no message name is an error", tThrew, tThrew
   put false into tThrew
   try
      remoteCallAsync "quoteFor", "quoteArrived", "button 99 of card 1 of me", 1, "gold"
   catch tInfo
      put true into tThrew
   end try
   check "xtalk async: no such target is an error", tThrew and remotePending() is 0, tThrew && remotePending()

   remoteConnect "http://127.0.0.1:9/remote.lc"
   get remoteCall("quoteFor", 1, "gold")
   check "xtalk no server", it is empty and remoteError() is "network", remoteError()
   check "xtalk no server: words a user can be shown", remoteErrorMessage() begins with "The server could not be reached", remoteErrorMessage()
   check "xtalk no server: which server, and not the engine's bare 'error'", \
         remoteErrorMessage() contains "no answer from 127.0.0.1:9" or remoteErrorMessage() contains "can't connect to host", \
         remoteErrorMessage()
   remoteConnect "http://someone:hidden@127.0.0.1:9/remote.lc?x=1"
   get remoteCall("quoteFor", 1, "gold")
   check "xtalk no server: no password in the words", remoteError() is "network" and not (remoteErrorMessage() contains "hidden"), \
         remoteErrorMessage()

   -- a server that answers with a redirect (REMOTE_CHECK_REDIRECT, of
   -- the check's own): a call fails and says so, and nothing of it is
   -- sent on to where the redirect leads. The check looks at what came
   -- there.
   local tBase, tCode, tToken
   put $REMOTE_CHECK_REDIRECT into tBase
   if tBase is not empty then
      put "c0ffee00c0ffee00c0ffee00c0ffee00c0ffee00c0ffee00c0ffee00c0ffee00" into tToken
      repeat for each item tCode in "303,301,302,307,308"
         remoteConnect tBase & "/r" & tCode, "token"
         remoteSetSignInToken tToken
         put remoteCall("quoteFor", 1, "gold") into tValue
         put remoteErrorInfo() into tInfo
         check "xtalk redirect" && tCode & ": the call fails, and says why", tValue is empty and remoteError() is "redirect" \
               and tInfo["status"] is tCode and remoteErrorMessage() contains "redirect", remoteError() && tInfo["status"]
      end repeat
      check "xtalk redirect: the token is kept for the address the app names next", remoteSignInToken() is tToken, remoteSignInToken()
      check "xtalk redirect: libURL follows redirects after a call as before it", libUrlFollowsHttpRedirects() is true, \
            libUrlFollowsHttpRedirects()
      remoteSetRetries 2, 10
      remoteConnect tBase & "/r302again", "token"
      remoteSetSignInToken tToken
      get remoteCall("quoteFor", 1, "gold")
      check "xtalk redirect: with retries asked for", remoteError() is "redirect", remoteError()
      remoteSetRetries 0
      -- an application that turned following off keeps that
      libUrlFollowHttpRedirects false
      remoteConnect tBase & "/r307", "token"
      remoteSetSignInToken tToken
      get remoteCall("quoteFor", 1, "gold")
      check "xtalk redirect: an application that follows none keeps that", remoteError() is "redirect" \
            and libUrlFollowsHttpRedirects() is false, remoteError() && libUrlFollowsHttpRedirects()
      libUrlFollowHttpRedirects true
      -- and a request of the application's own goes on as it always did
      post "x" to url (tBase & "/r303")
      check "xtalk redirect: the application's own post is led on as before", it contains "caught" and the result is empty, \
            it && the result
   end if
   repeatChecks pUrl, $REMOTE_CHECK_LOSING
   uploadChecks pUrl, $REMOTE_CHECK_LOSING
end runChecks

-- Uploads: a call whose file goes as it is after the call, against a
-- page of the check's own (u.lc, whose handlers say what arrived and
-- leave a record each, so that how often one ran can be counted).
command uploadChecks pUrl, pLosing
   local tPage, tData, tBig, tIndex, tHex, tValue, tCode, tBase, tCount, tLabel
   put pUrl into tPage
   replace "remote.lc" with "u.lc" in tPage
   remoteConnect tPage
   remoteSetRetries 0
   -- every byte value, and the ends of lines that a text would change
   repeat with tIndex = 0 to 767
      put numToByte(tIndex mod 256) after tData
   end repeat
   put numToByte(13) & numToByte(10) & numToByte(26) & numToByte(0) & numToByte(13) & numToByte(10) after tData
   get binaryDecode("H*", sha1Digest(tData), tHex)
   -- (a label beyond ASCII: the call's length before it is in bytes)
   put "from a stack" && numToCodepoint(253) & numToCodepoint(9731) into tLabel
   put remoteUpload(2, "takeFile", tLabel, tData, "a note") into tValue
   check "xtalk upload: a file sent as it is arrives whole, every byte value in it", remoteError() is empty \
         and tValue["sha1"] is tHex and tValue["size"] is the number of bytes in tData and tValue["label"] is tLabel \
         and tValue["note"] is "a note", remoteError() && tValue["size"]
   put tData into tBig
   repeat 11 times
      put tBig after tBig
   end repeat
   get binaryDecode("H*", sha1Digest(tBig), tHex)
   put remoteUpload(2, "takeFile", "large", tBig) into tValue
   check "xtalk upload: and" && the number of bytes in tBig && "bytes", remoteError() is empty and tValue["sha1"] is tHex, \
         remoteError() && tValue["size"]
   put remoteUpload(1, "takeFile", tData, "x") into tValue
   check "xtalk upload: the bytes go only where the page says a file goes", tValue is empty and remoteError() is "bad_params", \
         remoteError() && remoteErrorMessage()
   put remoteUpload(1, "takePicture", tData) into tValue
   check "xtalk upload: what the page says a file may be holds", tValue is empty and remoteError() is "bad_params" \
         and remoteErrorMessage() contains "of one of these kinds: png, gif", remoteErrorMessage()
   put remoteCall("runs") into tBase
   put remoteUpload(3, "takeFile", "x", tData) into tValue
   put remoteError() into tCode
   put remoteUpload(0, "takeFile", "x", tData) into tValue
   put tCode & comma & remoteError() into tCode
   put remoteUpload("two", "takeFile", "x", tData) into tValue
   put tCode & comma & remoteError() into tCode
   put remoteCall("runs") into tCount
   check "xtalk upload: a place that names no parameter given is refused, and nothing is sent", \
         tCode is "bad_request,bad_request,bad_request" and tCount is tBase, tCode && tCount - tBase

   if pLosing is empty then exit uploadChecks
   -- a server from before uploads is sent the file inside the call
   remoteConnect pLosing & "/before/u.lc"
   get binaryDecode("H*", sha1Digest(tData), tHex)
   put remoteUpload(2, "takeFile", "before", tData) into tValue
   check "xtalk upload: a server from before uploads gets the file inside the call", remoteError() is empty \
         and tValue["sha1"] is tHex and tValue["label"] is "before", remoteError() && tValue["sha1"]
   put remoteUpload(2, "takeFile", "before again", tData) into tValue
   check "xtalk upload: and is asked once", remoteError() is empty and tValue["sha1"] is tHex, remoteError()
   -- an answer lost on the way back: the upload is sent again under
   -- its key, and the handler (named with remoteOnce) runs once
   remoteConnect pLosing & "/u.lc"
   remoteSetRetries 2, 20
   -- (the first upload asks the server whether it takes them)
   put remoteUpload(2, "takeFile", "first through", tData) into tValue
   check "xtalk upload: through a server in front", remoteError() is empty and tValue["sha1"] is tHex, remoteError()
   put remoteCall("runs") into tBase
   get url (pLosing & "/lose/1")
   put remoteUpload(1, "takeOnce", tData, "lost once") into tValue
   put remoteError() into tCode
   put remoteCall("runs") into tCount
   check "xtalk upload: sent again after a lost answer, it runs once", tCode is empty and tValue["sha1"] is tHex \
         and tValue["label"] is "lost once" and tCount is tBase + 1, tCode && tCount - tBase
   remoteSetRetries 0
end uploadChecks

-- Calls under a key, calls sent again and several calls in one
-- request, against a page of the check's own (repeat.lc, where every
-- "order" leaves a record, so that how often a handler ran can be
-- counted). REMOTE_CHECK_LOSING is a server of the check's own in
-- front of that page, which loses as many answers as it is told to.
command repeatChecks pUrl, pLosing
   local tPage, tKey, tFirst, tSecond, tBase, tCount, tValue, tAnswers, tInfo, tCode, tTries, tIndex
   local tAddress, tBytes, tWhy

   put pUrl into tPage
   replace "remote.lc" with "repeat.lc" in tPage
   remoteConnect tPage
   remoteSetRetries 0

   -- a link to a file (the server's remoteFileLink): its address, and
   -- the file fetched from it as any url is
   put remoteCall("pictureLink", 60) into tValue
   put remoteLinkUrl(tValue) into tAddress
   check "xtalk link: remoteLinkUrl puts the link beside the server's page", tValue begins with "repeat.lc?l=" \
         and tAddress is replaceText(tPage, "repeat\.lc$", empty) & tValue, tValue && tAddress
   put url tAddress into tBytes
   put the result into tWhy
   check "xtalk link: the address gives the file, with no call and no sign-in", tBytes is base64Decode("iVBORw0KGgoAAAANSUhEUgAAAAIAAAADCAIAAAA2iEnWAAAAEElEQVR42mM4YSMHRAwoFABLbwbN7hMTSwAAAABJRU5ErkJggg==") \
         and tWhy is empty, the number of bytes of tBytes && tWhy
   check "xtalk link: no address for a text that is no link", remoteLinkUrl("https://elsewhere.example/x?l=1") is empty \
         and remoteLinkUrl(tAddress) is empty and remoteLinkUrl(empty) is empty, remoteLinkUrl(tAddress)

   put remoteNewKey() into tKey
   check "xtalk once: a key nobody had", matchText(tKey, "^[0-9a-f]{32}$") and remoteNewKey() is not tKey, tKey
   put remoteCall("countOrders") into tBase
   put remoteCallOnce(tKey, "publicOrder", "tea") into tFirst
   put remoteError() into tCode
   put remoteCallOnce(tKey, "publicOrder", "tea") into tSecond
   put remoteCall("countOrders") into tCount
   check "xtalk once: a call under a key runs once, and is answered the same again", tFirst["what"] is "tea" and tCode is empty \
         and tFirst["number"] is not empty and tSecond["number"] is tFirst["number"] and tCount is tBase + 1, \
         tFirst["number"] && tSecond["number"] && tCount - tBase && tCode
   put remoteCallOnce(tKey, "publicOrder", "coffee") into tValue
   put remoteErrorInfo() into tInfo
   check "xtalk once: the key with another call is refused", tValue is empty and remoteError() is "once_mismatch" \
         and tInfo["status"] is 422, remoteError() && tInfo["status"]
   get remoteCallOnce("short", "publicOrder", "tea")
   put remoteError() into tCode
   put remoteCall("countOrders") into tCount
   check "xtalk once: what is no key is refused here, and nothing is sent", tCode is "bad_request" and tCount is tBase + 1, tCode && tCount - tBase
   get remoteCallOnce(remoteNewKey(), "failingOrder", "cake")
   check "xtalk once: a refusal under a key is a refusal", remoteError() is "sold_out", remoteError()

   -- without waiting
   put empty into sArrived
   put remoteNewKey() into tKey
   put remoteCall("countOrders") into tBase
   remoteCallOnceAsync tKey, "publicOrder", "orderArrived", the long id of me, "async"
   remoteCallOnceAsync tKey, "publicOrder", "orderArrived", the long id of me, "async"
   repeat with tTries = 1 to 400
      if the number of lines of sArrived >= 2 then exit repeat
      wait 50 milliseconds with messages
   end repeat
   put remoteCall("countOrders") into tCount
   check "xtalk once: two calls under one key that do not wait are one order", the number of lines of sArrived is 2 \
         and line 1 of sArrived is line 2 of sArrived and line 1 of sArrived ends with "|async|" and tCount is tBase + 1, \
         sArrived && tCount - tBase

   -- several calls in one request
   put remoteCall("countOrders") into tBase
   put remoteNewKey() into tKey
   remoteBatchAdd "echo", "one"
   remoteBatchAdd "publicOrder", "in a batch"
   remoteBatchAdd "failingOrder", "buns"
   remoteBatchAdd "noSuchCall"
   remoteBatchAddOnce tKey, "publicOrder", "keyed"
   remoteBatchAdd "countOrders"
   put remoteBatchSend() into tAnswers
   put remoteError() into tCode
   check "xtalk batch: several calls go in one request and come back in their order", tCode is empty \
         and the number of elements of tAnswers is 6 and tAnswers[1]["ok"] is true and tAnswers[1]["value"] is "one" \
         and tAnswers[2]["value"]["what"] is "in a batch" and tAnswers[5]["value"]["what"] is "keyed" \
         and tAnswers[6]["value"] is tBase + 3, tCode && the number of elements of tAnswers && tAnswers[6]["value"] - tBase
   check "xtalk batch: a call that was refused is told as one, with its error", tAnswers[3]["ok"] is false \
         and tAnswers[3]["code"] is "sold_out" and tAnswers[3]["status"] is 422 and tAnswers[3]["message"] contains "buns" \
         and tAnswers[4]["code"] is "no_such_call" and tAnswers[4]["status"] is 404, tAnswers[3]["code"] && tAnswers[4]["code"]
   put remoteCallOnce(tKey, "publicOrder", "keyed") into tValue
   check "xtalk batch: a key that went with one of them is that call's key", \
         tValue["number"] is tAnswers[5]["value"]["number"] and tValue["number"] is not empty, tValue["number"]
   get remoteBatchSend()
   check "xtalk batch: nothing added, nothing sent", it is empty and remoteError() is "bad_request", remoteError()
   repeat with tIndex = 1 to 11
      remoteBatchAdd "echo", tIndex
   end repeat
   put remoteBatchSend() into tAnswers
   check "xtalk batch: more calls than the server's page takes are refused whole", tAnswers is empty \
         and remoteError() is "bad_request" and remoteErrorMessage() contains "10", remoteError() && remoteErrorMessage()

   -- a sign-in among them ends the request, and holds
   remoteBatchAdd "echo", "before"
   remoteBatchAdd "signInPlain", "ada"
   remoteBatchAdd "needsUser"
   put remoteBatchSend() into tAnswers
   put remoteCall("needsUser") into tValue
   check "xtalk batch: after a sign-in the rest are not run, and the sign-in holds", tAnswers[1]["value"] is "before" \
         and tAnswers[2]["value"] is "ada" and tAnswers[3]["code"] is "not_run" and tAnswers[3]["status"] is 409 \
         and tValue is "for ada", tAnswers[3]["code"] && tValue && remoteError()
   remoteBatchAdd "needsUser"
   remoteBatchAdd "whoAmI"
   remoteBatchAddOnce remoteNewKey(), "placeOrder", "tea", 1
   put remoteBatchSend() into tAnswers
   check "xtalk batch: the calls of a signed-in user", tAnswers[1]["value"] is "for ada" and tAnswers[2]["value"] is "ada" \
         and tAnswers[3]["value"]["user"] is "ada", tAnswers[1]["code"] && tAnswers[3]["code"]
   remoteBatchAdd "signOutPlain"
   remoteBatchAdd "needsUser"
   put remoteBatchSend() into tAnswers
   get remoteCall("needsUser")
   check "xtalk batch: a sign-out ends it as well", tAnswers[1]["value"] is true and tAnswers[2]["code"] is "not_run" \
         and remoteError() is "sign_in", tAnswers[2]["code"] && remoteError()
   remoteConnect tPage, "token"
   remoteBatchAdd "signInPlain", "cy"
   remoteBatchAdd "needsUser"
   put remoteBatchSend() into tAnswers
   put remoteCall("needsUser") into tValue
   check "xtalk batch: a sign-in among several calls gives its token", tAnswers[1]["value"] is "cy" \
         and tAnswers[2]["code"] is "not_run" and matchText(remoteSignInToken(), "^[0-9a-f]{64}$") and tValue is "for cy", \
         tAnswers[2]["code"] && tValue

   -- answers that are lost on the way back
   if pLosing is empty then exit repeatChecks
   remoteConnect pLosing & "/repeat.lc"
   remoteSetRetries 0
   put remoteCall("countOrders") into tBase
   get url (pLosing & "/lose/1")
   put remoteCall("publicOrder", "lost") into tValue
   put remoteError() into tCode
   put remoteCall("countOrders") into tCount
   check "xtalk retry: without retries a lost answer is the end of the call, which was carried out", tValue is empty \
         and tCode is "network" and tCount is tBase + 1, tCode && tCount - tBase

   remoteSetRetries 2, 20
   put remoteCall("countOrders") into tBase
   get url (pLosing & "/lose/1")
   put remoteCall("publicOrder", "kept") into tValue
   put remoteError() into tCode
   put remoteCall("countOrders") into tCount
   check "xtalk retry: with retries the call is sent again, and the handler runs once", tValue["what"] is "kept" \
         and tCode is empty and tCount is tBase + 1, tCode && tCount - tBase
   get url (pLosing & "/lose/2")
   put remoteCallOnce(remoteNewKey(), "publicOrder", "own") into tValue
   put remoteCall("countOrders") into tCount
   check "xtalk retry: so with a key of the stack's own", tValue["what"] is "own" and tCount is tBase + 2, tCount - tBase
   get url (pLosing & "/lose/5")
   put remoteCall("publicOrder", "never") into tValue
   put remoteError() into tCode
   get url (pLosing & "/lose/0")
   put remoteCall("countOrders") into tCount
   check "xtalk retry: after the retries the call fails as it would have", tValue is empty and tCode is "network" \
         and tCount is tBase + 3, tCode && tCount - tBase
   get url (pLosing & "/lose/1")
   get remoteCall("plainOrder", "twice")
   put remoteCall("countOrders") into tCount
   check "xtalk retry: a handler the page did not name with remoteOnce runs each time", tCount is tBase + 5, tCount - tBase

   -- a request of several calls, lost once
   put remoteCall("countOrders") into tBase
   get url (pLosing & "/lose/1")
   remoteBatchAdd "publicOrder", "a"
   remoteBatchAdd "publicOrder", "b"
   remoteBatchAdd "publicOrder", "c"
   put remoteBatchSend() into tAnswers
   put remoteError() into tCode
   put remoteCall("countOrders") into tCount
   check "xtalk batch: sent again, each call runs once", tCode is empty and tAnswers[1]["value"]["what"] is "a" \
         and tAnswers[3]["value"]["what"] is "c" and tCount is tBase + 3, tCode && tCount - tBase
   remoteSetRetries 0
end repeatChecks

on orderArrived pId, pValue, pErrorCode
   put pValue["number"] & "|" & pValue["what"] & "|" & pErrorCode & return after sArrived
end orderArrived

on quoteArrived pId, pValue, pErrorCode, pErrorMessage
   put pId & "|" & pValue["total"] & "|" & pErrorCode & "|" & remoteError() & return after sArrived
end quoteArrived

on busyProbe
   get remoteCall("quoteFor", 1, "gold")
   put remoteError() into sProbe
end busyProbe

on asyncProbe
   remoteCallAsync "quoteFor", "quoteArrived", the long id of me, 250, "gold"
end asyncProbe
