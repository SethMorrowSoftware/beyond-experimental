script "RemoteCheckToolsApp"
-- An application script of tools/ci/remote_check.py's own (check_tools):
-- the extensions a deployment carries, passwords kept as Argon2id,
-- secrets, calls out to another server and mail through a mail server.
-- Not part of the kit. (Several of its handlers hand a caller's text to
-- what an application would only ever give its own: that is what is
-- being tried.)

-- extensions ------------------------------------------------------------

function useExtension pName
   remoteUseExtension pName
   return "loaded"
end useExtension

function hasExtension pName
   return remoteHasExtension(pName)
end hasExtension

function sodiumVersion
   remoteUseExtension "org.openxtalk.library.sodium"
   return sxVersion()
end sodiumVersion

function curlVersion
   remoteUseExtension "org.openxtalk.library.curl"
   return cuLibraryVersion()
end curlVersion

-- a script library, loaded twice, is in use once
function helpersInUse
   local tCount, tLine
   remoteUseExtension "org.openxtalk.library.curl"
   remoteUseExtension "curlHelpers"
   remoteUseExtension "curlHelpers"
   put 0 into tCount
   repeat for each line tLine in the stacksInUse
      if tLine is "curlHelpers" then add 1 to tCount
   end repeat
   return tCount
end helpersInUse

-- passwords -------------------------------------------------------------

function hashOf pPassword
   return remotePasswordHash(pPassword)
end hashOf

function matches pPassword, pStored
   local tStarted, tAnswer
   put the milliseconds into tStarted
   put remotePasswordMatches(pPassword, pStored) into tAnswer["matches"]
   put the milliseconds - tStarted into tAnswer["milliseconds"]
   return tAnswer
end matches

function signUp pName, pPassword
   remoteUserAdd pName, pPassword
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return remoteUserInfo(pName)
end signUp

function signIn pName, pPassword
   local tStarted, tAnswer
   put the milliseconds into tStarted
   if not remoteUserSignIn(pName, pPassword) then
      if remoteUserTriesWait(pName) > 0 then remoteFail "too_many_tries", "Too many wrong passwords."
      remoteFail "sign_in_failed", "That name and password do not match."
   end if
   put remoteUser() into tAnswer["user"]
   put the milliseconds - tStarted into tAnswer["milliseconds"]
   return tAnswer
end signIn

function userInfo pName
   return remoteUserInfo(pName)
end userInfo

-- secrets ---------------------------------------------------------------

function secretLength pName
   return the number of chars of remoteSecret(pName)
end secretLength

function hasSecret pName
   return remoteHasSecret(pName)
end hasSecret

-- what no application should do, and the library stops
function secretOf pName
   return remoteSecret(pName)
end secretOf

function secretInside pName
   local tAnswer
   put "here" into tAnswer["note"]
   put "it is" && remoteSecret(pName) & "!" into tAnswer["deep"]["list"][2]
   return tAnswer
end secretInside

-- asked for and not said: answers like any other call
function secretKept pName
   get remoteSecret(pName)
   return "kept"
end secretKept

-- calls out -------------------------------------------------------------

-- remoteFetch with what the caller says, and its answer whole (the
-- body as base64, which JSON can carry)
function fetchIt pAddress, pOptions
   local tAnswer
   if pOptions["bodyBase64"] is not empty then
      put base64Decode(pOptions["bodyBase64"]) into pOptions["body"]
      delete variable pOptions["bodyBase64"]
   end if
   put remoteFetch(pAddress, pOptions) into tAnswer
   if "body" is among the keys of tAnswer then put base64Encode(tAnswer["body"]) into tAnswer["body"]
   return tAnswer
end fetchIt

-- as an application does: the key from a secret, and of the answer
-- only what the client is to see. pWhole gives the other server's
-- whole answer, which says the key back.
function fetchWithKey pAddress, pWhole
   local tOptions, tAnswer
   put "Bearer" && remoteSecret("upstream") into tOptions["headers"]["Authorization"]
   put "ping" into tOptions["json"]["ask"]
   put remoteFetch(pAddress, tOptions) into tAnswer
   if pWhole is true then return tAnswer["json"]
   return tAnswer["status"]
end fetchWithKey

-- mail ------------------------------------------------------------------

function sendMail pTo, pSubject, pBody
   remoteMail pTo, pSubject, pBody
   return the result
end sendMail

function mailReady
   return remoteMailReady()
end mailReady
