script "RemoteCheckUsersApp"
-- An application script of tools/ci/remote_check.py's own (check_users):
-- what a signed-in user's counts and a session's new id at sign-in need,
-- which the sample has no reason to hold. Not part of the kit.

function signInAs pName
   remoteSignIn pName
   return pName
end signInAs

command leave
   remoteSignOut
   return true
end leave

function work
   return remoteUser()
end work

function report
   return remoteUser()
end report

-- three tries at one account, whoever makes them
function tryAccount pName
   local tWait
   put remoteTooMany("sign-in" && pName, 3, 600) into tWait
   if tWait > 0 then
      remoteFail "locked", "Try again in" && tWait && "seconds."
   end if
   return "tried"
end tryAccount

function badCount
   return remoteTooMany(empty, 3, 600)
end badCount

-- something kept in the session before anyone is signed in
function keep pValue
   -- (remoteUser opens the session a request came with)
   get remoteUser()
   put pValue into $_SESSION["kept"]
   return true
end keep

function kept
   get remoteUser()
   return $_SESSION["kept"]
end kept
