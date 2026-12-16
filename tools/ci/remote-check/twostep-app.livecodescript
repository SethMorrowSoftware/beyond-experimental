script "RemoteCheckTwoStepApp"
-- An application script of tools/ci/remote_check.py's own
-- (check_twostep): two-step sign-in, as an application offers it to its
-- users, and what a check needs to look at it from outside. Not part of
-- the kit.

function signUp pName, pPassword
   remoteUserAdd pName, pPassword
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return true
end signUp

-- as the library's own comments show it
function signIn pName, pPassword, pCode
   if remoteUserSignIn(pName, pPassword, pCode) then return remoteUser()
   if remoteUserCodeWanted() then
      remoteFail "code_wanted", "Enter the code your app shows."
   end if
   remoteFail "sign_in_failed", "That name and password do not match."
end signIn

-- the two-parameter sign-in of every application written before
function signInOld pName, pPassword
   if not remoteUserSignIn(pName, pPassword) then
      remoteFail "sign_in_failed", "That name and password do not match."
   end if
   return remoteUser()
end signInOld

-- what remoteUserCodeWanted says after a sign-in that worked or failed
function wantedAfter pName, pPassword, pCode
   get remoteUserSignIn(pName, pPassword, pCode)
   return remoteUserCodeWanted()
end wantedAfter

function whoAmI
   return remoteUser()
end whoAmI

function twoStepBegin
   return remoteUserTwoStepBegin(remoteUser(), "Check App")
end twoStepBegin

function twoStepConfirm pCode
   local tCodes
   put remoteUserTwoStepConfirm(remoteUser(), pCode) into tCodes
   if tCodes is empty then remoteFail "bad_code", "That code is not right. Try the newest one."
   return tCodes
end twoStepConfirm

function newCodes pCode
   if not remoteUserTwoStepCheck(remoteUser(), pCode) then remoteFail "bad_code", "That code is not right."
   return remoteUserRecoveryCodes(remoteUser())
end newCodes

function twoStepOff pCode
   if not remoteUserTwoStepCheck(remoteUser(), pCode) then remoteFail "bad_code", "That code is not right."
   remoteUserTwoStepOff remoteUser()
   return the result
end twoStepOff

-- for a check: what an admin would do, and what a handler can ask
function offFor pName
   remoteUserTwoStepOff pName
   return the result
end offFor

function beginFor pName
   return remoteUserTwoStepBegin(pName)
end beginFor

function confirmFor pName, pCode
   return remoteUserTwoStepConfirm(pName, pCode)
end confirmFor

function hasTwoStep pName
   return remoteUserHasTwoStep(pName)
end hasTwoStep

function codesLeft pName
   return remoteUserRecoveryLeft(pName)
end codesLeft

function newCodesFor pName
   return remoteUserRecoveryCodes(pName)
end newCodesFor

function info pName
   return remoteUserInfo(pName)
end info

function codeAt pSecret, pSeconds
   remoteResultShape "string"
   return remoteTwoStepCode(pSecret, pSeconds)
end codeAt

function disableUser pName
   remoteUserDisable pName
   return the result
end disableUser

function checkFor pName, pPassword
   return remoteUserCheck(pName, pPassword)
end checkFor

-- signing in by a mailed code --------------------------------------------

function setEmailFor pName, pEmail
   remoteUserSetEmail pName, pEmail
   return the result
end setEmailFor

function confirmEmailFor pName
   remoteUserConfirmEmail pName, remoteUserConfirmCode(pName)
   return the result
end confirmEmailFor

function askCode pName
   remoteUserSendSignInCode pName, "Check App"
   return the result
end askCode

-- as the library's own comments show it
function signInByCode pName, pCode, pTwoStepCode
   if remoteUserSignInByCode(pName, pCode, pTwoStepCode) then return remoteUser()
   if remoteUserCodeWanted() then remoteFail "code_wanted", "Enter the code your app shows as well."
   remoteFail "bad_code", "That code is wrong, used or too old. Ask for a new one."
end signInByCode

function signInCodeFor pName
   return remoteUserSignInCode(pName)
end signInCodeFor
