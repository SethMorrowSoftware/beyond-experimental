script "RemoteCheckSignInsApp"
-- An application script of tools/ci/remote_check.py's own
-- (check_signins): where a user is signed in, as an application shows
-- it to its users, and what a check needs to look at it from outside.
-- Not part of the kit.

function signUp pName, pPassword
   remoteUserAdd pName, pPassword
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return true
end signUp

function signIn pName, pPassword
   if not remoteUserSignIn(pName, pPassword) then
      remoteFail "sign_in_failed", "That name and password do not match."
   end if
   return remoteUser()
end signIn

-- (any text a page signs in, as remoteSignIn takes it)
function signInAs pName
   remoteSignIn pName
   return remoteSignInId()
end signInAs

function whoAmI
   return remoteUser()
end whoAmI

-- as the library's own comments show it
function mySignIns
   return remoteSignIns(remoteUser())
end mySignIns

function myId
   return remoteSignInId()
end myId

function endSignIn pId
   local tWhy
   remoteSignInEnd remoteUser(), pId
   put the result into tWhy
   return tWhy & "|" & remoteUser()
end endSignIn

function leave
   remoteSignOut
   return remoteUser()
end leave

function leaveEverywhere
   remoteSignOutEverywhere remoteUser()
   return remoteUser()
end leaveEverywhere

-- a session as one signed in before the list was kept is: with no
-- sign-in of its own
function asBefore
   delete variable $_SESSION["beyondRemote.signIn"]
   return remoteUser()
end asBefore

-- a sign-in and a sign-out in one request
function inAndOut pName
   remoteSignIn pName
   remoteSignOut
   return remoteSignIns(pName)
end inAndOut

-- two sign-ins in one request
function twiceIn pName
   remoteSignIn pName
   remoteSignIn pName
   return the number of elements of remoteSignIns(pName)
end twiceIn

-- for a check: what an admin or a script on the server would do
function signInsFor pName
   return remoteSignIns(pName)
end signInsFor

function endFor pName, pId
   remoteSignInEnd pName, pId
   return the result
end endFor

function setPasswordFor pName, pPassword
   remoteUserSetPassword pName, pPassword
   return the result
end setPasswordFor

function removeUser pName
   remoteUserRemove pName
   return the result
end removeUser
