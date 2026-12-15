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
end runChecks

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
