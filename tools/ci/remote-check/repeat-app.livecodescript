script "RemoteCheckRepeatApp"
-- An application script of tools/ci/remote_check.py's own
-- (check_repeat): calls that are run once for a key (remoteOnce), and
-- several calls in one request. Every handler that "orders" leaves a
-- record in the store, so that the check can count how often it ran.
-- Not part of the kit.

private function orderMade pWhat
   local tOrder
   put pWhat into tOrder["what"]
   put remoteUser() into tOrder["user"]
   put remoteCallKey() into tOrder["key"]
   put remoteStoreAdd("orders", tOrder) into tOrder["number"]
   return tOrder
end orderMade

-- (signedIn, once)
function placeOrder pWhat, pCount
   return orderMade(pWhat && pCount)
end placeOrder

-- (public, once)
function publicOrder pWhat
   return orderMade(pWhat)
end publicOrder

-- (public, once, and its one parameter described)
function checkedOrder pCount
   return orderMade("checked" && pCount)
end checkedOrder

-- (public, never once: a key that comes with it is not looked at)
function plainOrder pWhat
   return orderMade(pWhat)
end plainOrder

function countOrders
   return the number of lines of remoteStoreKeys("orders")
end countOrders

-- (public, once) an order that takes its time
function slowOrder pSeconds
   local tOrder
   put orderMade("slow" && pSeconds) into tOrder
   wait pSeconds seconds
   return tOrder
end slowOrder

-- (public, once) an order the application refuses after making it
function failingOrder pWhat
   get orderMade(pWhat)
   remoteFail "sold_out", "There is none left of" && pWhat & "."
end failingOrder

-- (public, once) an order whose handler stops with an error
function brokenOrder pWhat
   get orderMade(pWhat)
   return 1 / 0
end brokenOrder

-- (public, once) an order whose request dies before it answers
function dyingOrder pWhat
   get orderMade(pWhat)
   quit 3
end dyingOrder

-- (public, once) a sign-in: its answer is not kept
function signInOnce pName
   remoteSignIn pName
   return remoteUser()
end signInOnce

-- (public)
function signInPlain pName
   remoteSignIn pName
   return remoteUser()
end signInPlain

function signOutPlain
   remoteSignOut
   return true
end signOutPlain

function whoAmI
   return remoteUser()
end whoAmI

-- users of the library's own
function signUp pName, pPassword
   remoteUserAdd pName, pPassword
   return the result
end signUp

function signIn pName, pPassword
   if not remoteUserSignIn(pName, pPassword) then
      remoteFail "sign_in_failed", "That name and password do not match."
   end if
   return remoteUser()
end signIn

function removeUser pName
   remoteUserRemove pName
   return the result
end removeUser

-- (signedIn)
function forgetMe
   remoteForgetUserData remoteUser()
   return true
end forgetMe

function needsUser
   return "for" && remoteUser()
end needsUser

-- (public, once) an answer longer than is kept
function bigAnswer pBytes
   local tText
   get orderMade("big" && pBytes)
   repeat pBytes div 10
      put "0123456789" after tText
   end repeat
   return tText
end bigAnswer

-- (public, once) an answer that holds a secret: never sent, never kept
function secretOrder
   get orderMade("secret")
   return "the key is" && remoteSecret("payments")
end secretOrder

-- (public, once)
function echoOnce pValue
   local tAnswer
   put pValue into tAnswer["value"]
   put orderMade("echo") into tAnswer["order"]
   return tAnswer
end echoOnce

function echo pValue
   return pValue
end echo

-- an answer that takes its time, and touches nothing
function slowEcho pSeconds
   wait pSeconds seconds
   return "after" && pSeconds
end slowEcho

-- (public, once) and (public)
function keyOf
   return remoteCallKey()
end keyOf

function keyPlain
   return remoteCallKey()
end keyPlain

-- (public, three in ten minutes for one address)
function limited
   return "counted"
end limited

function tidy
   remoteTidy
   return true
end tidy

-- an empty list, said to be one, and an empty text after it
function emptyList
   remoteResultShape "sequence"
   return empty
end emptyList

function nothing
   return empty
end nothing

-- a store's lock taken and never given back
function lockAndStop
   remoteStoreLock "orders"
   return 1 / 0
end lockAndStop

function lockAgain
   remoteStoreLock "orders", 1
   remoteStoreUnlock "orders"
   return true
end lockAgain
