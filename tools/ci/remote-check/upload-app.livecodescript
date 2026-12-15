script "RemoteCheckUploadApp"
-- An application script of tools/ci/remote_check.py's own
-- (check_uploads): handlers that take a file and say what arrived, so
-- that the check can tell a file that came whole from one that did not,
-- whichever way it was sent: as it is after its call (an upload), or as
-- base64 text inside the call. Every handler that takes one leaves a
-- record, so that the check can count how often it ran. Not part of
-- the kit.

private function whatCame pData, pLabel, pNote
   local tAnswer, tHex
   put the number of bytes in pData into tAnswer["size"]
   get binaryDecode("H*", sha1Digest(pData), tHex)
   put tHex into tAnswer["sha1"]
   put remoteFileKind(pData) into tAnswer["kind"]
   put pLabel into tAnswer["label"]
   put pNote into tAnswer["note"]
   put remoteUser() into tAnswer["user"]
   put remoteCallKey() into tAnswer["key"]
   put remoteStoreAdd("uploads", tAnswer) into tAnswer["number"]
   return tAnswer
end whatCame

-- ("text 100", "file 3000000", "optional text 100")
function takeFile pLabel, pData, pNote
   return whatCame(pData, pLabel, pNote)
end takeFile

-- ("file 2000 png,gif")
function takePicture pData
   return whatCame(pData, "picture")
end takePicture

-- (once; "file 100000", "text 100")
function takeOnce pData, pLabel
   return whatCame(pData, pLabel)
end takeOnce

-- ("file 1000", "file 1000")
function takeTwo pFirst, pSecond
   local tAnswer
   put whatCame(pFirst, "first") into tAnswer[1]
   put whatCame(pSecond, "second") into tAnswer[2]
   return tAnswer
end takeTwo

-- (nothing said of its parameters)
function takeAny pFirst, pSecond
   return whatCame(pSecond, pFirst)
end takeAny

-- ("text 100", "optional file 1000")
function maybeFile pLabel, pData
   return whatCame(pData, pLabel)
end maybeFile

-- (signedIn; "file 100000")
function myUpload pData
   return whatCame(pData, "mine")
end myUpload

-- ("text 100", "file 3000000", "optional text 100"): kept, and a link to it
function keepFile pKey, pData, pType
   remoteFilePut "kept", pKey, pData, pType
   return remoteFileLink("kept", pKey, 300)
end keepFile

function runs
   return the number of lines of remoteStoreKeys("uploads")
end runs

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
