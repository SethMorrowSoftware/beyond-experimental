script "RemoteCheckHookApp"
-- An application script of tools/ci/remote_check.py's own
-- (check_hooks): webhooks, the requests another service sends
-- (remoteServeHook). Every handler leaves a record of the delivery in
-- the store, so that the check can count how often it ran. Not part of
-- the kit.

private function seen pEvent, pWhat
   local tRecord
   put pWhat into tRecord["what"]
   put pEvent["id"] into tRecord["id"]
   put pEvent["scheme"] into tRecord["scheme"]
   put pEvent["json"]["type"] into tRecord["type"]
   put remoteUser() into tRecord["user"]
   put remoteCallKey() into tRecord["key"]
   put remoteStoreAdd("events", tRecord) into tRecord["number"]
   return tRecord
end seen

-- what a page for clients reads back (exposed on remote.lc of the check)
function countEvents
   return the number of lines of remoteStoreKeys("events")
end countEvents

function allEvents
   return remoteStoreAll("events")
end allEvents

-- a handler that answers nothing: the plain "handled" (the engine
-- leaves what seen() returned in the result, which is not the answer)
on paymentEvent pEvent
   get seen(pEvent, "payment")
end paymentEvent

-- a command that returns something all the same
on loudEvent pEvent
   get seen(pEvent, "loud")
   return "words of the handler's own"
end loudEvent

-- a function that returns nothing
function quietEvent pEvent
   get seen(pEvent, "quiet")
   return empty
end quietEvent

-- a handler that answers what it was given, for the check to read
function echoEvent pEvent
   local tAnswer, tHex
   put seen(pEvent, "echo") into tAnswer["record"]
   put pEvent["json"] into tAnswer["json"]
   put pEvent["form"] into tAnswer["form"]
   put pEvent["text"] into tAnswer["text"]
   put pEvent["headers"] into tAnswer["headers"]
   put pEvent["id"] into tAnswer["id"]
   put pEvent["timestamp"] into tAnswer["timestamp"]
   put pEvent["scheme"] into tAnswer["scheme"]
   put the number of bytes in pEvent["body"] into tAnswer["bytes"]
   get binaryDecode("H*", messageDigest(pEvent["body"], "sha-256"), tHex)
   put tHex into tAnswer["digest"]
   put the paramCount into tAnswer["params"]
   return tAnswer
end echoEvent

-- a handler that answers a text (a service that wants its own words back)
function textEvent pEvent
   get seen(pEvent, "text")
   return "challenge:" && pEvent["json"]["challenge"]
end textEvent

-- a handler that refuses, in the application's own words
function failingEvent pEvent
   get seen(pEvent, "failing")
   remoteFail "not_now", "The shop is closed."
end failingEvent

-- a handler that stops with an error
function brokenEvent pEvent
   get seen(pEvent, "broken")
   return 1 / 0
end brokenEvent

-- a handler that fails the first time a delivery comes and works the
-- second, as one does whose database was away for a moment
function flakyEvent pEvent
   local tTries, tRecord
   put remoteStoreGet("tries", pEvent["id"]) into tTries
   if tTries is empty then put 0 into tTries
   add 1 to tTries
   remoteStorePut "tries", pEvent["id"], tTries
   if tTries < 2 then throw "the database is away"
   put seen(pEvent, "flaky") into tRecord
   put tTries into tRecord["tries"]
   return tRecord
end flakyEvent

-- a handler that takes its time
function slowEvent pEvent
   local tRecord
   put seen(pEvent, "slow") into tRecord
   wait 3 seconds
   return tRecord
end slowEvent

-- a handler whose request dies under it, the first time a delivery
-- comes: sent again, the delivery is handled
function dyingEvent pEvent
   local tRecord
   if remoteStoreGet("died", pEvent["id"]) is empty then
      remoteStorePut "died", pEvent["id"], "once"
      quit 3
   end if
   put seen(pEvent, "dying") into tRecord
   return tRecord
end dyingEvent

-- a handler that would give a secret away
function secretEvent pEvent
   get seen(pEvent, "secret")
   return "the key is" && remoteSecret("other-key")
end secretEvent

-- a note for the server's log (remoteLog), from a call and from a
-- webhook's handler, and one that would write a secret there
function noteOf pText
   remoteLog pText
   return "noted"
end noteOf

function noteSecret
   remoteLog "the key is" && remoteSecret("other-key") & ", they say"
   return "noted"
end noteSecret

-- a note with the secret where the cut at 2000 characters goes through it
function noteSecretLate
   local tPad
   repeat 1990
      put "x" after tPad
   end repeat
   remoteLog tPad & remoteSecret("other-key")
   return "noted"
end noteSecretLate

on notedEvent pEvent
   get seen(pEvent, "noted")
   remoteLog "an event for an order nobody has:" && pEvent["id"]
end notedEvent

-- a handler that would sign someone in: there is nobody to sign in
function signInEvent pEvent
   get seen(pEvent, "sign-in")
   remoteSignIn "ada"
   return remoteUser()
end signInEvent

-- a handler that ends a user's sign-ins, as for "the account was closed"
function signOutEvent pEvent
   local tRecord
   put seen(pEvent, "sign-out") into tRecord
   remoteSignOutEverywhere "ada"
   return tRecord
end signOutEvent

-- a handler that signs out: nobody is signed in, and no session begins
function signOutSelfEvent pEvent
   local tRecord
   put seen(pEvent, "sign-out-self") into tRecord
   remoteSignOut
   return tRecord
end signOutSelfEvent

-- a handler with a long answer
function bigEvent pEvent
   local tText
   get seen(pEvent, "big")
   repeat 30000
      put "0123456789" after tText
   end repeat
   return tText
end bigEvent

-- a handler that leaves a store locked
function lockEvent pEvent
   get seen(pEvent, "lock")
   remoteStoreLock "events"
   return 1 / 0
end lockEvent

-- a handler that signs something of its own with remoteHmac
function signedEvent pEvent
   local tAnswer
   put remoteHmac(pEvent["json"]["data"], pEvent["json"]["key"]) into tAnswer["hex"]
   put remoteHmac(pEvent["json"]["data"], pEvent["json"]["key"], "base64") into tAnswer["base64"]
   put the number of bytes in remoteHmac(pEvent["json"]["data"], pEvent["json"]["key"], "bytes") into tAnswer["bytes"]
   put remoteHmac(pEvent["body"], "k") into tAnswer["ofBody"]
   return tAnswer
end signedEvent

-- (for the page that clients call) the vectors of RFC 4231, and a
-- sign-in for the check of what a webhook leaves alone
function hmacOf pDataHex, pKeyHex
   return remoteHmac(binaryEncode("H*", pDataHex), binaryEncode("H*", pKeyHex))
end hmacOf

function hmacBad pHow
   switch pHow
      case "key"
         return remoteHmac("data", empty)
      case "encoding"
         return remoteHmac("data", "key", "octal")
      case "array"
         put "x" into pHow["a"]
         return remoteHmac(pHow, "key")
   end switch
end hmacBad

function signIn pName
   remoteSignIn pName
   return remoteUser()
end signIn

function whoAmI
   return remoteUser()
end whoAmI

-- clears away what the library no longer needs, as a job would
function tidy
   remoteTidy
   return "tidied"
end tidy
