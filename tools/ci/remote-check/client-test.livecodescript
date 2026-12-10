script "BeyondRemoteClientTest"
-- Beyond Remote: the xTalk client against a running server
-- (tools/ci/remote_check.py runs it with a standalone engine and -ui).
-- REMOTE_CHECK_URL is the server's page and REMOTE_CHECK_REPO the
-- checkout. Each check prints "PASS name" or "FAIL name: why"; the last
-- line is DONE.

on startup
   local tRepo, tUrl
   put $REMOTE_CHECK_REPO into tRepo
   put $REMOTE_CHECK_URL into tUrl
   try
      start using stack (tRepo & "/ide-support/revliburl.livecodescript")
      start using stack (tRepo & "/extensions/script-libraries/jsoncodec/jsoncodec.livecodescript")
      start using stack (tRepo & "/tools/remote/client/beyond-remote-client.livecodescript")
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

   remoteConnect "http://127.0.0.1:9/remote.lc"
   get remoteCall("quoteFor", 1, "gold")
   check "xtalk no server", it is empty and remoteError() is "network", remoteError()
end runChecks
