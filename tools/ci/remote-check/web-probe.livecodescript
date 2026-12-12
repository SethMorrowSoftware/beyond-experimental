script "RemoteWebProbe"
-- Beyond Remote: the stack client in a web standalone, against the
-- server the page came from (tools/ci/remote_web_check.py builds the
-- standalone with the JSON Codec and Beyond Remote client libraries,
-- puts it in a kit's site folder and opens it in a browser). The browser
-- keeps the session's cookie; this script never sees it. Each case
-- writes "PROBE name ok detail" or "PROBE name FAIL detail" to the
-- page's console, and "PROBE done failures" ends the run.

local sFailures, sArrived, sProbe

on openStack
   send "probeBegin" to me in 100 milliseconds
end openStack

private command say pName, pOk, pDetail
   local tLine
   if pOk is true then
      put "PROBE" && pName && "ok" && pDetail into tLine
   else
      put "PROBE" && pName && "FAIL" && pDetail into tLine
      add 1 to sFailures
   end if
   replace return with "\n" in tLine
   write tLine & return to stdout
end say

on probeBegin
   local tError
   put 0 into sFailures
   try
      probeRun
   catch tError
      say "run", false, tError
   end try
   write "PROBE done" && sFailures & return to stdout
end probeBegin

command probeRun
   local tUrl, tValue, tInfo, tIds, tTries, tCookie

   do "window.location.origin" as "JavaScript"
   put the result & "/remote.lc" into tUrl
   say "where", tUrl begins with "http", tUrl & "; platform" && the platform

   -- the two libraries, loaded by name as the Standalone Builder's
   -- startup lines load the ones a standalone includes
   say "libraries", jsonEncode("x") is (quote & "x" & quote) and remoteError() is empty, the backScripts

   set the httpHeaders to "X-Mine: 1"
   remoteConnect tUrl
   put remoteCall("quoteFor", 250, "gold") into tValue
   say "call", tValue["total"] is 2374.24 and tValue["finish"] is "gold" and remoteError() is empty, \
         tValue["total"] && remoteError() && remoteErrorMessage()
   say "headers-put-back", the httpHeaders is "X-Mine: 1", the httpHeaders

   -- (the name in two halves: the check looks for it whole in what a browser is given)
   get remoteCall("qaSecret" & "Formula")
   put remoteErrorInfo() into tInfo
   say "unexposed", remoteError() is "no_such_call" and tInfo["status"] is 404, remoteError() && tInfo["status"]

   get remoteCall("quoteFor", 0, "gold")
   say "application-error", remoteError() is "bad_quantity" and remoteErrorMessage() contains "whole number", \
         remoteError() && remoteErrorMessage()

   get remoteCall("brokenCall")
   put remoteErrorInfo() into tInfo
   say "script-error", remoteError() is "internal" and the length of tInfo["ref"] is 12 \
         and not (remoteErrorMessage() contains "brokenCall"), remoteError() && remoteErrorMessage()

   get remoteCall("loyaltyQuote", 10, "plain")
   say "before-sign-in", remoteError() is "sign_in", remoteError()

   get remoteCall("signIn", "ada", "wrong")
   say "wrong-password", remoteError() is "sign_in_failed", remoteError()

   put remoteCall("signIn", "ada", "lovelace-1843") into tValue
   say "sign-in", tValue is "ada" and remoteError() is empty, tValue && remoteError() && remoteErrorMessage()

   -- the cookie is the browser's: a script of the page cannot read it
   do "document.cookie" as "JavaScript"
   put the result into tCookie
   say "cookie-not-readable", not (tCookie contains "LCSESSION"), tCookie

   put remoteCall("loyaltyQuote", 10, "plain") into tValue
   say "signed-in-call", tValue["customer"] is "ada" and tValue["total"] is 51.81, \
         tValue["total"] && remoteError() && remoteErrorMessage()

   put remoteHello() into tValue
   say "hello", tValue["user"] is "ada" and tValue["protocol"] is 1, tValue["user"] && remoteError()

   -- calls that do not make the script wait
   put empty into sArrived
   remoteCallAsync "quoteFor", "quoteArrived", the long id of me, 250, "gold"
   put the result into tIds
   remoteCallAsync "quoteFor", "quoteArrived", the long id of me, 0, "gold"
   put "," & the result after tIds
   remoteCallAsync "loyaltyQuote", "quoteArrived", the long id of me, 10, "plain"
   put "," & the result after tIds
   say "async-queued", sArrived is empty and remotePending() is 3, remotePending() && sArrived
   repeat with tTries = 1 to 600
      if the number of lines of sArrived >= 3 then exit repeat
      wait 50 milliseconds with messages
   end repeat
   say "async-in-order", sArrived is (item 1 of tIds & "|2374.24|" & return & item 2 of tIds & "||bad_quantity" & return \
         & item 3 of tIds & "|51.81|" & return), sArrived

   -- a second call while the first waits for its answer
   put empty into sProbe
   send "busyProbe" to me in 0 milliseconds
   put remoteCall("quoteFor", 250, "gold") into tValue
   say "first-call-answered", tValue["total"] is 2374.24 and remoteError() is empty, tValue["total"] && remoteError()
   -- (a browser may give the engine no turn for the message during the
   -- call: then the second call ran after it, and was answered)
   wait 200 milliseconds with messages
   say "second-call-refused-or-after", sProbe is "busy" or sProbe is "answered", sProbe

   put remoteCall("signOut") into tValue
   say "sign-out", tValue is true, tValue && remoteError()
   get remoteCall("loyaltyQuote", 10, "plain")
   say "after-sign-out", remoteError() is "sign_in", remoteError()

   remoteConnect char 1 to -10 of tUrl & "no-such-page.lc"
   get remoteCall("quoteFor", 1, "gold")
   say "no-such-page", it is empty and remoteError() is not empty, remoteError() && remoteErrorMessage()
end probeRun

on quoteArrived pId, pValue, pErrorCode, pErrorMessage
   put pId & "|" & pValue["total"] & "|" & pErrorCode & return after sArrived
end quoteArrived

on busyProbe
   local tValue
   put remoteCall("quoteFor", 1, "gold") into tValue
   if remoteError() is "busy" then
      put "busy" into sProbe
   else if tValue["total"] is not empty then
      put "answered" into sProbe
   else
      put "error" && remoteError() into sProbe
   end if
end busyProbe
