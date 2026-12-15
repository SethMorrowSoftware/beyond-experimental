script "RemoteCheckBackendApp"
-- An application script of tools/ci/remote_check.py's own (check_backend):
-- it uses the store, the users and the declared parameters of the server
-- library as an application would. Not part of the kit.

-- the store ----------------------------------------------------------

function keep pStore, pKey, pValue
   remoteStorePut pStore, pKey, pValue
   return remoteStoreGet(pStore, pKey)
end keep

function fetch pStore, pKey
   local tAnswer
   put remoteStoreHas(pStore, pKey) into tAnswer["has"]
   put remoteStoreGet(pStore, pKey) into tAnswer["value"]
   return tAnswer
end fetch

function keysOf pStore
   return remoteStoreKeys(pStore)
end keysOf

function allOf pStore
   return remoteStoreAll(pStore)
end allOf

function forget pStore, pKey
   remoteStoreDelete pStore, pKey
   return remoteStoreHas(pStore, pKey)
end forget

function addTo pStore, pValue
   return remoteStoreAdd(pStore, pValue)
end addTo

-- a counter that many calls at once must not lose a step of
function countUp pName
   local tNumber
   remoteStoreLock "counters"
   put remoteStoreGet("counters", pName) + 1 into tNumber
   -- (long enough that calls overlap)
   wait 30 milliseconds
   remoteStorePut "counters", pName, tNumber
   remoteStoreUnlock "counters"
   return tNumber
end countUp

-- the same without the lock: what the lock is for
function countUpLoose pName
   local tNumber
   put remoteStoreGet("loose", pName) + 1 into tNumber
   wait 30 milliseconds
   remoteStorePut "loose", pName, tNumber
   return tNumber
end countUpLoose

-- takes the lock and fails: the lock must not outlive the request
function lockAndFail
   local tNothing
   remoteStoreLock "counters"
   return 1 / tNothing["none"]
end lockAndFail

-- waits for a lock at most pSeconds
function lockSoon pSeconds
   remoteStoreLock "counters", pSeconds
   return "held"
end lockSoon

function mine pKey, pValue
   remoteStorePut remoteMine("notes"), pKey, pValue
   return remoteStoreKeys(remoteMine("notes"))
end mine

function mineKeys
   return remoteStoreKeys(remoteMine("notes"))
end mineKeys

-- the users ----------------------------------------------------------

function signUp pName, pPassword, pRoles
   remoteUserAdd pName, pPassword, pRoles
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return remoteUserInfo(pName)
end signUp

function signIn pName, pPassword
   if not remoteUserSignIn(pName, pPassword) then
      remoteFail "sign_in_failed", "That name and password do not match."
   end if
   return remoteUser()
end signIn

command signOut
   remoteSignOut
   return true
end signOut

function whereFrom
   return remoteAddress()
end whereFrom

function whoAmI
   local tAnswer
   put remoteUser() into tAnswer["user"]
   put remoteUserRoles(remoteUser()) into tAnswer["roles"]
   put remoteHasRole("admin") into tAnswer["admin"]
   return tAnswer
end whoAmI

function changePassword pOld, pNew
   if not remoteUserCheck(remoteUser(), pOld) then
      remoteFail "sign_in_failed", "That is not your password."
   end if
   remoteUserSetPassword remoteUser(), pNew
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return true
end changePassword

-- for admins only (the page exposes them as "role:admin")
function listUsers
   return remoteUserNames()
end listUsers

function adminDo pWhat, pName, pValue
   switch pWhat
      case "roles"
         remoteUserSetRoles pName, pValue
         break
      case "disable"
         remoteUserDisable pName
         break
      case "enable"
         remoteUserEnable pName
         break
      case "remove"
         remoteUserRemove pName
         break
      case "password"
         remoteUserSetPassword pName, pValue
         break
      case "info"
         return remoteUserInfo(pName)
      case "exists"
         return remoteUserExists(pName)
      default
         remoteFail "bad_what", "Not something an admin does."
   end switch
   if the result is not empty then remoteFail the result, remoteUserProblem(the result)
   return true
end adminDo

function staffOnly
   return "staff" && remoteUser()
end staffOnly

-- the parameters -----------------------------------------------------

function order pQuantity, pFinish, pNote, pRush
   return pQuantity && pFinish && "[" & pNote & "]" && pRush
end order

function price pAmount
   return pAmount * 2
end price

function ping
   return "pong"
end ping

function shape pList, pAny
   return the number of elements of pList
end shape

function loose pA, pB
   return pA & "/" & pB
end loose

-- files: a picture or a document taken as a parameter and kept
function putFile pStore, pKey, pData, pType
   remoteFilePut pStore, pKey, pData, pType
   return remoteFileInfo(pStore, pKey)
end putFile

function putPicture pData
   remoteFilePut "pictures", "one", pData, "image/" & remoteFileKind(pData)
   return remoteFileInfo("pictures", "one")
end putPicture

function getFile pStore, pKey, pName, pType
   if remoteFileInfo(pStore, pKey) is empty then remoteFail "no_file", "There is no such file."
   return remoteFileAnswer(remoteFileGet(pStore, pKey), pName, pType)
end getFile

function fileKeys pStore
   return remoteFileKeys(pStore)
end fileKeys

function dropFile pStore, pKey
   remoteFileDelete pStore, pKey
   return remoteFileInfo(pStore, pKey) is empty
end dropFile

-- what the handler is given for a file: its bytes, counted and summed
function fileSeen pData
   local tSeen, tHex
   put the number of bytes of pData into tSeen["bytes"]
   put pData is strictly a binary string into tSeen["binary"]
   get binaryDecode("H*", sha1Digest(pData), tHex)
   put tHex into tSeen["sha1"]
   put remoteFileKind(pData) into tSeen["kind"]
   return tSeen
end fileSeen

-- everything kept, as one file, and back again (for an admin alone)
function backupAll
   return remoteFileAnswer(remoteBackupData(), "all.brbackup")
end backupAll

function restoreAll pData, pReplace
   return remoteRestoreData(pData, pReplace)
end restoreAll

function myFile pData
   remoteFilePut remoteMine("files"), "mine", pData, "text/plain"
   return the number of lines of remoteFileKeys(remoteMine("files"))
end myFile

function myFileBack
   return remoteFileAnswer(remoteFileGet(remoteMine("files"), "mine"), "mine.txt", "text/plain")
end myFileBack

-- links: a file by an address that is signed, for whoever has it
function linkTo pStore, pKey, pSeconds, pOptions
   return remoteFileLink(pStore, pKey, pSeconds, pOptions)
end linkTo

function myLink pSeconds
   return remoteFileLink(remoteMine("files"), "mine", pSeconds)
end myLink

function forgetLinks
   remoteForgetLinks
   return true
end forgetLinks

-- a webhook's handler that answers with a link: one read from the page
-- that clients call, which a webhook's page is not
function linkEvent pEvent
   local tOptions
   if pEvent["json"]["page"] is not empty then put pEvent["json"]["page"] into tOptions["page"]
   return remoteFileLink("pictures", "dot", 60, tOptions)
end linkEvent
