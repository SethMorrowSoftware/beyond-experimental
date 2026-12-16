script "RemoteCheckApiKeysApp"
-- An application script of tools/ci/remote_check.py's own
-- (check_apikeys): keys for programs, as an application offers them to
-- its users, and what a check needs to look at them from outside. Not
-- part of the kit.

function signUp pName, pPassword, pRoles
   remoteUserAdd pName, pPassword, pRoles
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return true
end signUp

function signIn pName, pPassword
   if not remoteUserSignIn(pName, pPassword) then
      remoteFail "sign_in_failed", "That name and password do not match."
   end if
   return remoteUser()
end signIn

function whoAmI
   return remoteUser()
end whoAmI

-- what a call sees of the key it came with
function listOrders
   local tAnswer, tShape
   put remoteUser() into tAnswer["user"]
   put remoteApiKey() into tAnswer["key"]
   put jsonGuessShape(tAnswer) into tShape
   jsonSetKind tShape, "user", "string"
   jsonSetKind tShape, "key", "string"
   remoteResultShape tShape
   return tAnswer
end listOrders

function addOrder pWhat
   return remoteUser() && "ordered" && pWhat
end addOrder

function publicCall
   return remoteUser()
end publicCall

function adminOnly
   return "admin" && remoteUser()
end adminOnly

-- as the library's own comments show it
function makeKey pLabel, pCalls, pDays
   local tKey
   put remoteUserApiKeyMake(remoteUser(), pLabel, pCalls, pDays) into tKey
   if tKey is not an array then remoteFail tKey, "That key could not be made."
   return tKey
end makeKey

function myKeys
   return remoteUserApiKeys(remoteUser())
end myKeys

function endKey pId
   remoteUserApiKeyEnd remoteUser(), pId
   return the result
end endKey

function endAll
   remoteUserApiKeysEnd remoteUser()
   return the result
end endAll

-- a handler a key must not reach, whatever it may call
function changePassword pPassword
   if remoteApiKey() is not empty then remoteFail "forbidden", "Not with a key."
   remoteUserSetPassword remoteUser(), pPassword
   return the result
end changePassword

function leave
   remoteSignOut
   return remoteUser()
end leave

function leaveEverywhere
   remoteSignOutEverywhere remoteUser()
   return remoteUser()
end leaveEverywhere

-- for a check: what an admin or a script on the server would do
function setPasswordFor pName, pPassword
   remoteUserSetPassword pName, pPassword
   return the result
end setPasswordFor

function disableUser pName
   remoteUserDisable pName
   return the result
end disableUser

function enableUser pName
   remoteUserEnable pName
   return the result
end enableUser

function removeUser pName
   remoteUserRemove pName
   return the result
end removeUser

function keysFor pName
   return remoteUserApiKeys(pName)
end keysFor

function makeKeyFor pName, pLabel, pCalls, pDays
   return remoteUserApiKeyMake(pName, pLabel, pCalls, pDays)
end makeKeyFor

function endKeyFor pName, pId
   remoteUserApiKeyEnd pName, pId
   return the result
end endKeyFor

function info pName
   return remoteUserInfo(pName)
end info
