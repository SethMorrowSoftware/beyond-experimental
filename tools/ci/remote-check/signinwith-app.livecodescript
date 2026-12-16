script "RemoteCheckSignInWithApp"
-- An application script of tools/ci/remote_check.py's own
-- (check_signinwith): signing in with another account, as an
-- application offers it, and what a check needs to look at it from
-- outside. Not part of the kit.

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

function whoAmI
   return remoteUser()
end whoAmI

-- the page's ?signin=pending&handover=: with the code of two-step
-- sign-in, or with the app's PKCE verifier
function handOver pHandOver, pCode, pVerifier
   local tDone
   put remoteSignInHandOver(pHandOver, pCode, pVerifier) into tDone
   if not tDone and remoteUserCodeWanted() then remoteFail "code_wanted", "Give the code your app shows."
   return tDone
end handOver

function myLinks
   return remoteUserLinks(remoteUser())
end myLinks

function unlink pProvider
   remoteUserUnlink remoteUser(), pProvider
   return the result
end unlink

-- for a check: what an admin would do
function linkFor pName, pProvider, pSubject, pEmail
   remoteUserLinkAccount pName, pProvider, pSubject, pEmail
   return the result
end linkFor

function linksOf pName
   return remoteUserLinks(pName)
end linksOf

function removeUser pName
   remoteUserRemove pName
   return the result
end removeUser

function disableUser pName
   remoteUserDisable pName
   return the result
end disableUser

function enableUser pName
   remoteUserEnable pName
   return the result
end enableUser

function beginFor pName
   return remoteUserTwoStepBegin(pName)
end beginFor

function confirmFor pName, pCode
   return remoteUserTwoStepConfirm(pName, pCode)
end confirmFor

function codeAt pSecret
   remoteResultShape "string"
   return remoteTwoStepCode(pSecret)
end codeAt

function infoOf pName
   return remoteUserInfo(pName)
end infoOf

-- what the library gave accountUser last
function lastAccount
   local tAccount
   put remoteStoreGet("accounts", "last") into tAccount
   return tAccount
end lastAccount

-- the providers remoteSignInProvider refuses: what each threw
function providerRefusals
   local tOptions, tError, tThrown
   put empty into tOptions
   try
      remoteSignInProvider "Bad Name", "id", "secret", tOptions
   catch tError
      put tError into tThrown[1]
   end try
   try
      remoteSignInProvider "check", "id", empty, tOptions
   catch tError
      put tError into tThrown[2]
   end try
   put "x" into tOptions["unknown"]
   try
      remoteSignInProvider "check", "id", "secret", tOptions
   catch tError
      put tError into tThrown[3]
   end try
   put empty into tOptions
   put "http://example.org/a" into tOptions["authorize"]
   put "https://example.org/t" into tOptions["token"]
   put "https://example.org" into tOptions["issuer"]
   try
      remoteSignInProvider "check", "id", "secret", tOptions
   catch tError
      put tError into tThrown[4]
   end try
   delete variable tOptions["issuer"]
   put "https://example.org/a" into tOptions["authorize"]
   try
      remoteSignInProvider "check", "id", "secret", tOptions
   catch tError
      put tError into tThrown[5]
   end try
   put empty into tOptions
   put "a b" into tOptions["tenant"]
   try
      remoteSignInProvider "microsoft", "id", "secret", tOptions
   catch tError
      put tError into tThrown[6]
   end try
   put empty into tOptions
   put "x" into tOptions["prompt"]
   try
      remoteSignInProvider "github", "id", "secret", tOptions
      put "none" into tThrown[7]
   catch tError
      put tError into tThrown[7]
   end try
   return tThrown
end providerRefusals

-- The signInWithHandler of signin2.lc: an account whose address the
-- provider says is its own, and of example.org, is the user named by
-- the address before the @, made the first time. Any other: nobody.
function accountUser pAccount
   local tName
   remoteStorePut "accounts", "last", pAccount
   if pAccount["emailVerified"] is not true then return empty
   if not matchText(pAccount["email"], "^([a-z]+)@example\.org\z", tName) then return empty
   if not remoteUserExists(tName) then
      remoteUserAdd tName, "made-by-a-sign-in-" & random(1000000) & "-" & random(1000000)
   end if
   return tName
end accountUser
